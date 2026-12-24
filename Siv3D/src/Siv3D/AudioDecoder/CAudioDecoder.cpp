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

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static Array<std::unique_ptr<IAudioDecoder>>::const_iterator FindDecoderByName(const Array<std::unique_ptr<IAudioDecoder>>& decoders, const StringView decoderName) noexcept
		{
			return std::find_if(decoders.begin(), decoders.end(), [decoderName](const std::unique_ptr<IAudioDecoder>& decoder)
				{
					return (decoder->name() == decoderName);
				});
		}

		[[nodiscard]]
		static Array<std::unique_ptr<IAudioDecoder>>::const_iterator FindDecoderWithReader(const Array<std::unique_ptr<IAudioDecoder>>& decoders, const IReader& reader, const FilePathView pathHint)
		{
			if (not reader)
			{
				return decoders.end();
			}

			uint8 header[IAudioDecoder::RequiredHeaderBytes]{};
			const int64 pos = reader.getPos();
			const int64 available = Min<int64>((reader.size() - pos), sizeof(header));
			if ((available < 38) || (not reader.lookaheadFully(header, pos, available)))
			{
				return decoders.end();
			}

			if (available < static_cast<int64>(sizeof(header)))
			{
				// Empty AIFF and WAV, FLAC STREAMINFO and an Opus identification page
				// can fit in fewer bytes. Keep the full-header guarantee for other decoders.
				if (AIFFDecoder{}.isHeader(header))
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
				if ((*it)->isHeader(header))
				{
					return it;
				}
			}

			// An Ogg container can carry several different codecs. Require a matching identification packet.
			if (pathHint && (std::memcmp(header, "OggS", 4) != 0))
			{
				const String extension = FileSystem::Extension(pathHint);

				for (auto it = decoders.begin(); it != decoders.end(); ++it)
				{
					if (std::ranges::contains((*it)->possibleExtensions(), extension))
					{
						return it;
					}
				}
			}

			return decoders.end();
		}

		[[nodiscard]]
		static Array<std::unique_ptr<IAudioDecoder>>::const_iterator FindDecoder(const Array<std::unique_ptr<IAudioDecoder>>& decoders, const StringView decoderName, const IReader& reader, const FilePathView pathHint)
		{
			if (decoderName)
			{
				return FindDecoderByName(decoders, decoderName);
			}

			return FindDecoderWithReader(decoders, reader, pathHint);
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

		const auto it = FindDecoder(m_decoders, decoderName, reader, pathHint);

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
		if ((not reader) || (not reader.supportsLookahead()))
		{
			return none;
		}

		const auto it = FindDecoder(m_decoders, decoderName, reader, pathHint);
		if (it == m_decoders.end())
		{
			return none;
		}

		return (*it)->getAudioInfo(reader, pathHint);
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
