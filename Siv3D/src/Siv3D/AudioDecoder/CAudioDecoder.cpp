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

# include "CAudioDecoder.hpp"
# include <cstring>
# include <Siv3D/IReader.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/AudioFormat/WAVDecoder.hpp>
# include <Siv3D/AudioFormat/FLACDecoder.hpp>
# include <Siv3D/AudioFormat/OggVorbisDecoder.hpp>
# include <Siv3D/AudioFormat/OpusDecoder.hpp>
# include <Siv3D/AudioFormat/AIFFDecoder.hpp>
# include <Siv3D/AudioFormat/MP3Decoder.hpp>
# include <Siv3D/AudioFormat/AACDecoder.hpp>
# include <Siv3D/AudioFormat/AAC/AACReader.hpp>
# include <Siv3D/AudioFormat/MPEGHeader.hpp>

namespace s3d
{
	namespace
	{
		using Decoders = Array<std::unique_ptr<IAudioDecoder>>;

		[[nodiscard]]
		static Decoders::const_iterator FindDecoderByName(const Decoders& decoders, const StringView decoderName) noexcept
		{
			return std::find_if(decoders.begin(), decoders.end(), [decoderName](const std::unique_ptr<IAudioDecoder>& decoder)
				{
					return (decoder->name() == decoderName);
				});
		}

		// ID3v2 は MP3 と AAC の両方に付く。長いタグでも直後のフレームヘッダだけを先読みする。
		[[nodiscard]]
		static StringView TaggedMPEGDecoder(const IReader& reader, const uint8(&header)[IAudioDecoder::RequiredHeaderBytes], const int64 size)
		{
			if (size < 10)
			{
				return{};
			}

			const auto offset = detail::ID3v2Size(header);
			if ((not offset) || (*offset == 0) || ((size - *offset) < 7))
			{
				return{};
			}

			uint8 frame[7];
			const uint8* first = frame;
			if ((*offset + 7) <= static_cast<int64>(sizeof(header)))
			{
				first = (header + *offset);
			}
			else if (not reader.lookaheadFully(frame, (reader.getPos() + *offset), sizeof(frame)))
			{
				return{};
			}

			if (detail::IsADTS(first, (size - *offset)))
			{
				return U"AAC"_sv;
			}

			return (detail::IsMP3Frame(first) ? U"MP3"_sv : StringView{});
		}

		[[nodiscard]]
		static Decoders::const_iterator FindDecoder(const Decoders& decoders, const StringView decoderName,
			const IReader& reader, const FilePathView pathHint, const bool verifyContainer = false)
		{
			if (decoderName)
			{
				return FindDecoderByName(decoders, decoderName);
			}

			if (not reader)
			{
				return decoders.end();
			}

			uint8 header[IAudioDecoder::RequiredHeaderBytes]{};
			const int64 pos = reader.getPos();
			const int64 size = (reader.size() - pos);
			const int64 available = Min<int64>(size, sizeof(header));
			if ((available < 7) || (not reader.lookaheadFully(header, pos, available)))
			{
				return decoders.end();
			}

			if (const StringView name = TaggedMPEGDecoder(reader, header, size))
			{
				if (const auto it = FindDecoderByName(decoders, name); it != decoders.end())
				{
					return it;
				}
			}

			if (available < static_cast<int64>(sizeof(header)))
			{
				// Keep the full-header guarantee for other decoders.
				if (detail::IsADTS(header, size))
				{
					return FindDecoderByName(decoders, U"AAC"_sv);
				}

				if ((38 <= available) && AIFFDecoder{}.isHeader(header))
				{
					return FindDecoderByName(decoders, U"AIFF"_sv);
				}

				if ((42 <= available) && FLACDecoder{}.isHeader(header))
				{
					return FindDecoderByName(decoders, U"FLAC"_sv);
				}

				if ((44 <= available) && WAVDecoder{}.isHeader(header))
				{
					return FindDecoderByName(decoders, U"WAV"_sv);
				}

				return ((47 <= available) && OpusDecoder{}.isHeader(header)) ? FindDecoderByName(decoders, U"Opus"_sv) : decoders.end();
			}

			for (auto it = decoders.begin(); it != decoders.end(); ++it)
			{
				// isHeader() にはファイル長が渡らないため、先頭の ADTS フレームが収まることも確認する。
				if ((*it)->isHeader(header) && (((*it)->name() != U"AAC"_sv) || detail::IsADTS(header, size)))
				{
					return it;
				}
			}

			// M4A のブランドだけでは AAC と ALAC を区別できない。情報取得・デコードではその処理内で検査する。
			if (detail::IsM4ACandidate(header, size))
			{
				const auto it = FindDecoderByName(decoders, U"AAC"_sv);
				if ((it != decoders.end()) && verifyContainer && (not (*it)->getAudioInfo(reader, pathHint)))
				{
					return decoders.end();
				}

				return it;
			}

			// コンテナの種類や拡張子だけでコーデックを決めない。
			if (pathHint && (std::memcmp(header, "OggS", 4) != 0))
			{
				const String extension = FileSystem::Extension(pathHint);

				for (auto it = decoders.begin(); it != decoders.end(); ++it)
				{
					if (std::ranges::contains((*it)->possibleExtensions(), extension) && ((*it)->name() != U"AAC"_sv))
					{
						return it;
					}
				}
			}

			return decoders.end();
		}

		[[nodiscard]]
		static const IAudioDecoder* FindMetadataDecoder(const Decoders& decoders, const IReader& reader,
			const FilePathView pathHint, const StringView decoderName)
		{
			if ((not reader) || (not reader.supportsLookahead()))
			{
				return nullptr;
			}

			const auto it = FindDecoder(decoders, decoderName, reader, pathHint);
			return ((it != decoders.end()) ? it->get() : nullptr);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CAudioDecoder::~CAudioDecoder()
	{
		LOG_SCOPED_DEBUG("CAudioDecoder::~CAudioDecoder()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CAudioDecoder::init()
	{
		LOG_SCOPED_DEBUG("CAudioDecoder::init()");

		m_decoders.push_back(std::make_unique<WAVDecoder>());
		m_decoders.push_back(std::make_unique<AIFFDecoder>());
		m_decoders.push_back(std::make_unique<FLACDecoder>());
		m_decoders.push_back(std::make_unique<OggVorbisDecoder>());
		m_decoders.push_back(std::make_unique<OpusDecoder>());
		m_decoders.push_back(std::make_unique<MP3Decoder>());
		m_decoders.push_back(std::make_unique<AACDecoder>());
	}

	////////////////////////////////////////////////////////////////
	//
	//	add
	//
	////////////////////////////////////////////////////////////////

	bool CAudioDecoder::add(std::unique_ptr<IAudioDecoder> decoder)
	{
		const StringView name = decoder->name();

		// 同名のデコーダがすでに登録されているか
		const bool exists = (FindDecoderByName(m_decoders, name) != m_decoders.end());

		if (exists) // すでに登録されている場合は失敗
		{
			LOG_FAIL(fmt::format("❌ AudioDecoder: {} is already registered", name.toUTF8()));
			
			return false;
		}
		else // 未登録の場合は登録
		{
			m_decoders.push_back(std::move(decoder));

			LOG_INFO(fmt::format("🆕 AudioDecoder: {} has been registered", name.toUTF8()));

			return true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	remove
	//
	////////////////////////////////////////////////////////////////

	void CAudioDecoder::remove(const StringView decoderName)
	{
		const auto it = FindDecoderByName(m_decoders, decoderName);

		if (it != m_decoders.end())
		{
			m_decoders.erase(it);

			LOG_INFO(fmt::format("🗑️ AudioDecoder: {} has been removed", decoderName.toUTF8()));
		}
		else
		{
			LOG_DEBUG(fmt::format("AudioDecoder: {} not found", decoderName.toUTF8()));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	enumDecoder
	//
	////////////////////////////////////////////////////////////////

	const Array<std::unique_ptr<IAudioDecoder>>& CAudioDecoder::enumDecoder() const noexcept
	{
		return m_decoders;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat CAudioDecoder::getAudioFormat(const IReader& reader, const FilePathView pathHint, const StringView decoderName)
	{
		LOG_SCOPED_DEBUG("CAudioDecoder::getAudioFormat()");

		const auto it = FindDecoder(m_decoders, decoderName, reader, pathHint, true);

		if (it == m_decoders.end())
		{
			return{};
		}

		LOG_TRACE(fmt::format("Audio decoder name: {}", (*it)->name().toUTF8()));

		return (*it)->audioFormat();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAudioInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioInfo> CAudioDecoder::getAudioInfo(const IReader& reader, const FilePathView pathHint, const StringView decoderName)
	{
		if (const auto* decoder = FindMetadataDecoder(m_decoders, reader, pathHint, decoderName))
		{
			return decoder->getAudioInfo(reader, pathHint);
		}

		return none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLoopInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<AudioLoopInfo> CAudioDecoder::getLoopInfo(const IReader& reader, const FilePathView pathHint, const StringView decoderName)
	{
		if (const auto* decoder = FindMetadataDecoder(m_decoders, reader, pathHint, decoderName))
		{
			return decoder->getLoopInfo(reader, pathHint);
		}

		return none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Wave CAudioDecoder::decode(std::unique_ptr<IReader> reader, const FilePathView pathHint, const StringView decoderName)
	{
		LOG_SCOPED_DEBUG("CAudioDecoder::decode()");

		if (not reader)
		{
			return{};
		}

		const auto it = FindDecoder(m_decoders, decoderName, *reader, pathHint);

		if (it == m_decoders.end())
		{
			return{};
		}

		LOG_TRACE(fmt::format("Audio decoder name: {}", (*it)->name().toUTF8()));

		return (*it)->decode(std::move(reader), pathHint);
	}
}
