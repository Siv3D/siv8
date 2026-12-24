//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include <bit>
# include <cstring>
# include <Siv3D/AudioFormat/M4AEncoder.hpp>
# include <Siv3D/FileSystem/AtomicFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/MediaTranscoder/IMediaTranscoder.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include "AACSampleRates.hpp"

namespace s3d
{
	namespace
	{
		constexpr uint32 FramesPerPacket = 1024;
		constexpr uint32 MaxPackets = (UINT32_MAX / FramesPerPacket);

		// stco は外側の Writer の先頭ではなく、埋め込まれた M4A の先頭からの相対位置。
		constexpr uint8 FileHeader[] = {
			0, 0, 0, 28, 'f','t','y','p', 'M','4','A',' ', 0, 0, 0, 0,
			'M','4','A',' ', 'm','p','4','2', 'i','s','o','m',
			0, 0, 0, 0, 'm','d','a','t'
		};

		[[nodiscard]]
		static constexpr uint32 BigEndian(const uint32 n) noexcept
		{
			if constexpr (std::endian::native == std::endian::big)
			{
				return n;
			}
			else
			{
				return std::byteswap(n);
			}
		}

		// 音声本体は直接書き、可変長パケットの境界だけを stsz 用に残す。
		class PacketWriter final : public IWriter
		{
		public:

			explicit PacketWriter(IWriter& writer, const size_t frames)
				: m_writer{ writer }
			{
				m_sizes.reserve((frames / FramesPerPacket) + 4);
			}

			bool isOpen() const noexcept override { return m_writer.isOpen(); }
			int64 size() const override { return m_size; }
			int64 getPos() const override { return m_size; }
			bool setPos(int64) override { return false; }

			int64 write(const void* src, const int64 bytes) override
			{
				if ((bytes <= 0) || ((UINT32_MAX - 8 - m_size) < bytes) || (m_sizes.size() >= MaxPackets))
				{
					return 0;
				}

				if (m_writer.write(src, bytes) != bytes)
				{
					return 0;
				}

				m_size += bytes;
				m_sizes << BigEndian(static_cast<uint32>(bytes));
				return bytes;
			}

			[[nodiscard]]
			std::span<const uint32> packetSizesBE() const noexcept { return m_sizes; }

		private:

			IWriter& m_writer;
			Array<uint32> m_sizes;
			int64 m_size = 0;
		};

		// 単一の音声トラックの moov。ボックスの長さは子ボックスを書き終えてから確定する。
		struct Movie
		{
			Blob bytes;
			// stsz のサイズ表は最後に直接出力し、メタデータの組み立て時にはコピーしない。
			uint32 trailingBytes = 0;

			template <class F>
			void box(const char (&type)[5], F write)
			{
				const size_t pos = bytes.size();
				words({ 0 });
				bytes.append(type, 4);
				write();
				const uint32 size = BigEndian(static_cast<uint32>(bytes.size() - pos) + trailingBytes);
				std::memcpy((bytes.data() + pos), &size, sizeof(size));
			}

			void words(const std::initializer_list<uint32> values)
			{
				for (const uint32 value : values)
				{
					const uint32 be = BigEndian(value);
					bytes.append(&be, sizeof(be));
				}
			}

			void matrix()
			{
				words({ 0x10000, 0, 0, 0, 0x10000, 0, 0, 0, 0x40000000 });
			}

			void description(const uint32 rate, const uint8 frequencyIndex, const uint32 bitRate)
			{
				box("stsd", [&]
				{
					words({ 0, 1 });
					box("mp4a", [&]
					{
						// 16.16 の欄に収まらない場合も mdhd と AudioSpecificConfig には実レートを記録する。
						const uint32 entryRate = ((rate <= 65535) ? rate : (rate / 2));
						words({ 0, 1, 0, 0, 0x00020010, 0, (entryRate << 16) });
						box("esds", [&]
						{
							// ES_Descriptor / DecoderConfigDescriptor / AudioSpecificConfig (AAC-LC, stereo)
							const uint8 descriptors[] = {
								0x03, 25, 0, 1, 0,
								0x04, 17, 0x40, 0x15, 0, 6, 0
							};
							words({ 0 });
							bytes.append(descriptors, sizeof(descriptors));
							words({ 0, bitRate });
							const uint8 config[] = {
								0x05, 2, static_cast<uint8>(0x10 | (frequencyIndex >> 1)),
								static_cast<uint8>(((frequencyIndex & 1) << 7) | 0x10),
								0x06, 1, 2
							};
							bytes.append(config, sizeof(config));
						});
					});
				});
			}

			void samples(const PacketWriter& packets, const uint32 rate, const uint8 frequencyIndex, const bool hasEdit)
			{
				const uint32 count = static_cast<uint32>(packets.packetSizesBE().size());
				const uint64 bits = (static_cast<uint64>(packets.size()) * 8);
				description(rate, frequencyIndex, static_cast<uint32>(bits * rate / (count * FramesPerPacket)));
				box("stts", [&] { words({ 0, 1, count, FramesPerPacket }); });
				box("stsc", [&] { words({ 0, 1, 1, count, 1 }); });
				box("stco", [&] { words({ 0, 1, sizeof(FileHeader) }); });

				if (hasEdit)
				{
					// AAC の復号には直前の 1 パケットが必要。roll と elst を組み合わせて遅延を明示する。
					box("sgpd", [&]
					{
						words({ 0x01000000 });
						bytes.append("roll", 4);
						words({ 2, 1 });
						const uint8 distance[] = { 0xFF, 0xFF };
						bytes.append(distance, sizeof(distance));
					});
					box("sbgp", [&]
					{
						words({ 0 });
						bytes.append("roll", 4);
						words({ 1, count, 1 });
					});
				}

				box("stsz", [&]
				{
					words({ 0, 0, count });
					trailingBytes = (count * 4);
				});
			}

			void media(const PacketWriter& packets, const uint32 rate, const uint8 frequencyIndex, const bool hasEdit)
			{
				const uint32 encoded = (static_cast<uint32>(packets.packetSizesBE().size()) * FramesPerPacket);
				box("mdia", [&]
				{
					box("mdhd", [&] { words({ 0, 0, 0, rate, encoded, 0x55C40000 }); });
					box("hdlr", [&]
					{
						words({ 0, 0 });
						bytes.append("soun", 4);
						words({ 0, 0, 0 });
						bytes.append("SoundHandler", sizeof("SoundHandler"));
					});
					box("minf", [&]
					{
						box("smhd", [&] { words({ 0, 0 }); });
						box("dinf", [&]
						{
							box("dref", [&]
							{
								words({ 0, 1 });
								box("url ", [&] { words({ 1 }); });
							});
						});
						box("stbl", [&] { samples(packets, rate, frequencyIndex, hasEdit); });
					});
				});
			}

			void build(const PacketWriter& packets, const Wave& wave, const uint8 frequencyIndex, const Optional<uint32> leadingFrames)
			{
				const uint32 rate = wave.sampleRate();
				const uint32 encoded = (static_cast<uint32>(packets.packetSizesBE().size()) * FramesPerPacket);
				const uint32 duration = (leadingFrames ? static_cast<uint32>(wave.size()) : encoded);
				bytes.reserve(768);
				box("moov", [&]
				{
					box("mvhd", [&]
					{
						words({ 0, 0, 0, rate, duration, 0x10000, 0x01000000, 0, 0 });
						matrix();
						words({ 0, 0, 0, 0, 0, 0, 2 });
					});
					box("trak", [&]
					{
						box("tkhd", [&]
						{
							words({ 7, 0, 0, 1, 0, duration, 0, 0, 0, 0x01000000 });
							matrix();
							words({ 0, 0 });
						});
						if (leadingFrames)
						{
							box("edts", [&]
							{
								box("elst", [&] { words({ 0, 1, duration, *leadingFrames, 0x10000 }); });
							});
						}
						media(packets, rate, frequencyIndex, leadingFrames.has_value());
					});
				});
			}
		};

		[[nodiscard]]
		static bool CanEncode(const Wave& wave, const AACQuality quality)
		{
			return (wave && (wave.size() <= (MaxPackets * FramesPerPacket)) && (quality <= AACQuality::High)
				&& (detail::AACSampleRateIndex(wave.sampleRate()) != 0xFF)
				&& SIV3D_ENGINE(MediaTranscoder)->getAvailableAACPacketSampleRates().contains(wave.sampleRate()));
		}

		[[nodiscard]]
		static bool WriteM4A(const Wave& wave, IWriter& writer, const AACQuality quality)
		{
			const int64 start = writer.getPos();
			if ((start < 0) || (start > (INT64_MAX - static_cast<int64>(sizeof(FileHeader)))) || (not writer.setPos(start))
				|| (writer.write(FileHeader, sizeof(FileHeader)) != sizeof(FileHeader)))
			{
				return false;
			}

			PacketWriter packets{ writer, wave.size() };
			Optional<uint32> leadingFrames;
			if ((not SIV3D_ENGINE(MediaTranscoder)->encodeAACPackets(wave, packets, quality, leadingFrames))
				|| ((packets.packetSizesBE().size() * FramesPerPacket) < (wave.size() + leadingFrames.value_or(0))))
			{
				return false;
			}

			const int64 end = writer.getPos();
			const uint32 size = BigEndian(static_cast<uint32>(packets.size() + 8));
			if ((end < start) || ((end - start) != (static_cast<int64>(sizeof(FileHeader)) + packets.size()))
				|| (not writer.setPos(start + static_cast<int64>(sizeof(FileHeader) - 8)))
				|| (writer.write(&size, sizeof(size)) != sizeof(size)) || (not writer.setPos(end)))
			{
				return false;
			}

			Movie movie;
			movie.build(packets, wave, detail::AACSampleRateIndex(wave.sampleRate()), leadingFrames);
			return ((writer.write(movie.bytes.data(), movie.bytes.ssize()) == movie.bytes.ssize())
				&& (writer.write(packets.packetSizesBE().data(), movie.trailingBytes) == movie.trailingBytes));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView M4AEncoder::name() const noexcept
	{
		return U"M4A"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat M4AEncoder::audioFormat() const noexcept
	{
		return AudioFormat::AAC;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> M4AEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"m4a" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool M4AEncoder::save(const Wave& wave, const FilePathView path) const
	{
		return save(wave, path, AACQuality::High);
	}

	bool M4AEncoder::save(const Wave& wave, const FilePathView path, const AACQuality quality) const
	{
		if (not CanEncode(wave, quality))
		{
			return false;
		}

		detail::AtomicFileWriter writer;
		return (writer.open(path, true) && WriteM4A(wave, writer, quality) && writer.commit());
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool M4AEncoder::encode(const Wave& wave, IWriter& writer) const
	{
		return encode(wave, writer, AACQuality::High);
	}

	bool M4AEncoder::encode(const Wave& wave, IWriter& writer, const AACQuality quality) const
	{
		return (writer.isOpen() && CanEncode(wave, quality) && WriteM4A(wave, writer, quality));
	}

	Blob M4AEncoder::encode(const Wave& wave) const
	{
		return encode(wave, AACQuality::High);
	}

	Blob M4AEncoder::encode(const Wave& wave, const AACQuality quality) const
	{
		MemoryWriter writer;

		if (not encode(wave, writer, quality))
		{
			return{};
		}

		return writer.extractBlob();
	}

	////////////////////////////////////////////////////////////////
	//
	//	availableSampleRates
	//
	////////////////////////////////////////////////////////////////

	Array<uint32> M4AEncoder::availableSampleRates() const
	{
		return SIV3D_ENGINE(MediaTranscoder)->getAvailableAACPacketSampleRates();
	}
}
