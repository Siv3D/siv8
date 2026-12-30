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

# pragma once
# include <array>
# include <bit>
# include <cstring>
# include <memory>
# include <span>
# include <Siv3D/AudioInfo.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/IReader.hpp>
# include <Siv3D/Utility.hpp>
# include <Siv3D/Wave.hpp>

namespace s3d::detail
{
	// 検証済みの PCM 範囲をフレーム単位で読む。入力と変換用の作業領域はこのリーダーが所有する。
	class PCMReader
	{
	public:

		enum class Status : uint8
		{
			Data,
			End,
			Error,
		};

		struct ReadResult
		{
			size_t frames;
			Status status;
		};

		[[nodiscard]]
		static Optional<PCMReader> OpenWAV(std::unique_ptr<IReader> reader);

		[[nodiscard]]
		static Optional<PCMReader> OpenAIFF(std::unique_ptr<IReader> reader);

		[[nodiscard]]
		const AudioInfo& info() const noexcept
		{
			return m_info;
		}

		[[nodiscard]]
		uint64 positionFrames() const noexcept
		{
			return m_position;
		}

		[[nodiscard]]
		bool seekFrame(const uint64 frame)
		{
			if (m_failed || (*m_info.frameCount < frame))
			{
				return false;
			}

			// ヘッダの検証時に PCM 全体が収まることを確認済み。末尾の次の位置まで指定できる。
			if (frame != m_position)
			{
				const int64 pos = (m_dataStart + static_cast<int64>(frame * m_bytesPerFrame));
				if (m_reader->setPos(pos) != pos)
				{
					m_failed = true;
					return false;
				}

				m_position = frame;
			}

			return true;
		}

		// End でも出力先の先頭 frames 個は有効。I/O 失敗時は今回の出力全体を破棄し、再オープンが必要。
		[[nodiscard]]
		ReadResult readFrames(const std::span<StereoSampleFloat32> dst)
		{
			if (m_failed)
			{
				return{ 0, Status::Error };
			}

			const size_t count = Min(dst.size(), static_cast<size_t>(*m_info.frameCount - m_position));
			if (count && (not (this->*m_read)(dst.first(count))))
			{
				m_failed = true;
				return{ 0, Status::Error };
			}

			m_position += count;
			return{ count, ((m_position == *m_info.frameCount) ? Status::End : Status::Data) };
		}

		[[nodiscard]]
		Wave readRemaining()
		{
			if (m_failed)
			{
				return{};
			}

			Wave wave{ static_cast<size_t>(*m_info.frameCount - m_position), Arg::sampleRate = m_info.sampleRate };
			if (readFrames(wave).status == Status::Error)
			{
				LOG_FAIL("Incomplete PCM sample data");
				return{};
			}

			return wave;
		}

	private:

		using ReadFunction = bool (PCMReader::*)(std::span<StereoSampleFloat32>);

		static constexpr size_t BufferFrameCount = 4096;

		std::unique_ptr<IReader> m_reader;
		AudioInfo m_info;
		int64 m_dataStart;
		size_t m_bytesPerFrame;
		ReadFunction m_read;
		std::unique_ptr<Byte[]> m_buffer;
		uint64 m_position = 0;
		bool m_failed = false;

		PCMReader(std::unique_ptr<IReader> reader, const AudioInfo& info, const uint16 bits, const ReadFunction read)
			: m_reader{ std::move(reader) }
			, m_info{ info }
			, m_dataStart{ m_reader->getPos() }
			, m_bytesPerFrame{ info.channels * (bits / 8u) }
			, m_read{ read }
		{
			if ((read != &PCMReader::readDirect) && *info.frameCount)
			{
				const size_t frames = Min(static_cast<size_t>(*info.frameCount), BufferFrameCount);
				m_buffer = std::make_unique_for_overwrite<Byte[]>(frames * m_bytesPerFrame);
			}
		}

		bool readDirect(const std::span<StereoSampleFloat32> dst)
		{
			return m_reader->readFully(dst.data(), static_cast<int64>(dst.size_bytes()));
		}

		template <std::endian Order, class Int>
		[[nodiscard]]
		static constexpr Int Native(const Int value) noexcept
		{
			return ((Order == std::endian::native) ? value : std::byteswap(value));
		}

		template <class Sample, auto Convert>
		bool readConverted(const std::span<StereoSampleFloat32> dst)
		{
			for (size_t offset = 0; offset < dst.size();)
			{
				const size_t frames = Min((dst.size() - offset), BufferFrameCount);
				if (not m_reader->readFully(m_buffer.get(), static_cast<int64>(frames * m_bytesPerFrame)))
				{
					return false;
				}

				const auto sample = [src = m_buffer.get()](const size_t i)
				{
					Sample value;
					std::memcpy(&value, (src + i * sizeof(Sample)), sizeof(Sample));
					return Convert(value);
				};

				auto* const out = (dst.data() + offset);
				if (m_info.channels == 1)
				{
					for (size_t i = 0; i < frames; ++i)
					{
						out[i].set(sample(i));
					}
				}
				else
				{
					for (size_t i = 0; i < frames; ++i)
					{
						out[i].set(sample(i * 2), sample(i * 2 + 1));
					}
				}

				offset += frames;
			}

			return true;
		}

		// サンプル形式はオープン時に一度だけ選択する。ビット深度は各ヘッダで検証済み。
		[[nodiscard]]
		static ReadFunction Unsigned8()
		{
			return &PCMReader::readConverted<uint8, [](uint8 x) { return ((static_cast<float>(x) - 128.0f) / 128.0f); }>;
		}

		template <std::endian Order>
		[[nodiscard]]
		static ReadFunction Signed(const uint16 bits)
		{
			switch (bits)
			{
			case 8:
				return &PCMReader::readConverted<int8, [](int8 x) { return (x / ((x < 0) ? 128.0f : 127.0f)); }>;
			case 16:
				return &PCMReader::readConverted<int16, [](int16 x) { return StereoSampleInt16::Int16ToFloat32(Native<Order>(x)); }>;
			case 24:
				return &PCMReader::readConverted<std::array<uint8, 3>, [](const std::array<uint8, 3>& b)
				{
					constexpr size_t High = ((Order == std::endian::big) ? 0 : 2);
					const int32 x = ((static_cast<int8>(b[High]) * 65536) + (b[1] * 256) + b[2 - High]);
					return (static_cast<float>(x) / ((x < 0) ? 8388608.0f : 8388607.0f));
				}>;
			default:
				return &PCMReader::readConverted<int32, [](int32 x) { return (static_cast<float>(Native<Order>(x)) / 2147483648.0f); }>;
			}
		}

		template <std::endian Order>
		[[nodiscard]]
		static ReadFunction Float(const uint16 bits, const uint16 channels)
		{
			if (bits == 32)
			{
				if ((Order == std::endian::native) && (channels == 2))
				{
					return &PCMReader::readDirect;
				}

				return &PCMReader::readConverted<uint32, [](uint32 x) { return std::bit_cast<float>(Native<Order>(x)); }>;
			}

			return &PCMReader::readConverted<uint64, [](uint64 x) { return static_cast<float>(std::bit_cast<double>(Native<Order>(x))); }>;
		}
	};
}
