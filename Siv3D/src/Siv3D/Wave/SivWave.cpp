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

# include <Siv3D/Wave.hpp>
# include <Siv3D/WaveProcessing.hpp>
# include <Siv3D/AudioDecoder.hpp>
# include <Siv3D/AudioEncoder.hpp>
# include <Siv3D/AudioFormat/WAVEncoder.hpp>
# include <Siv3D/AudioFormat/AIFFEncoder.hpp>
# include <Siv3D/AudioFormat/FLACEncoder.hpp>
# include <Siv3D/AudioFormat/OggVorbisEncoder.hpp>
# include <Siv3D/AudioFormat/OpusEncoder.hpp>
# include <Siv3D/AudioFormat/AACEncoder.hpp>
# include <Siv3D/AudioFormat/M4AEncoder.hpp>
# include <Siv3D/AudioFormat/MP3Encoder.hpp>

namespace s3d
{
	namespace
	{
		template <class Iterator>
		void FadeFromSilence(Iterator it, const size_t count) noexcept
		{
			if (not count)
			{
				return;
			}

			it->setZero();
			if (count <= 2)
			{
				return;
			}

			const float step = (1.0f / static_cast<float>(count - 1));
			for (size_t i = 1; i < (count - 1); ++i)
			{
				*(++it) *= (static_cast<float>(i) * step);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	Wave::Wave(const FilePathView path, const AudioFormat format)
	{
		*this = AudioDecoder::Decode(path, format);
	}

	Wave::Wave(std::unique_ptr<IReader> reader, const AudioFormat format)
	{
		*this = AudioDecoder::Decode(std::move(reader), format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	applyGain, swapChannels, fadeIn, fadeOut
	//
	////////////////////////////////////////////////////////////////

	Wave& Wave::applyGain(const float gain) & noexcept
	{
		for (auto& frame : m_container)
		{
			frame *= gain;
		}
		return *this;
	}

	Wave& Wave::swapChannels() & noexcept
	{
		for (auto& frame : m_container)
		{
			frame.swapChannels();
		}
		return *this;
	}

	Wave& Wave::fadeIn(const size_type count) & noexcept
	{
		FadeFromSilence(begin(), Min(count, size()));
		return *this;
	}

	Wave& Wave::fadeOut(const size_type count) & noexcept
	{
		FadeFromSilence(rbegin(), Min(count, size()));
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	removeSilenceFromStart, removeSilenceFromEnd
	//
	////////////////////////////////////////////////////////////////

	Wave& Wave::removeSilenceFromStart(const double threshold) & noexcept
	{
		if (const auto range = WaveProcessing::NonSilentRange(*this, threshold))
		{
			m_container.pop_front_N(range->begin);
		}
		else
		{
			clear();
		}
		return *this;
	}

	Wave& Wave::removeSilenceFromEnd(const double threshold) & noexcept
	{
		const auto range = WaveProcessing::NonSilentRange(*this, threshold);
		resize(range ? range->end : 0);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool Wave::save(const FilePathView path, const AudioFormat format) const
	{
		return AudioEncoder::Save(*this, format, path);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveWAV
	//
	////////////////////////////////////////////////////////////////

	bool Wave::saveWAV(const FilePathView path, const WAVSaveFormat format) const
	{
		return WAVEncoder{}.save(*this, path, format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveAIFF
	//
	////////////////////////////////////////////////////////////////

	bool Wave::saveAIFF(const FilePathView path, const AIFFSaveFormat format) const
	{
		return AIFFEncoder{}.save(*this, path, format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveFLAC
	//
	////////////////////////////////////////////////////////////////

	bool Wave::saveFLAC(const FilePathView path, const FLACSaveFormat format) const
	{
		return FLACEncoder{}.save(*this, path, format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveOggVorbis
	//
	////////////////////////////////////////////////////////////////

	bool Wave::saveOggVorbis(const FilePathView path, const OggVorbisQuality quality) const
	{
		return OggVorbisEncoder{}.save(*this, path, quality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveOpus
	//
	////////////////////////////////////////////////////////////////

	bool Wave::saveOpus(const FilePathView path, const OpusQuality quality) const
	{
		return OpusEncoder{}.save(*this, path, quality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveAAC
	//
	////////////////////////////////////////////////////////////////

	bool Wave::saveAAC(const FilePathView path, const AACQuality quality) const
	{
		return AACEncoder{}.save(*this, path, quality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveM4A
	//
	////////////////////////////////////////////////////////////////

	bool Wave::saveM4A(const FilePathView path, const AACQuality quality) const
	{
		return M4AEncoder{}.save(*this, path, quality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveMP3
	//
	////////////////////////////////////////////////////////////////

# if SIV3D_PLATFORM(WINDOWS)
		
	bool Wave::saveMP3(const FilePathView path, const MP3Quality quality) const
	{
		return MP3Encoder{}.save(*this, path, quality);
	}

# endif


	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	Blob Wave::encode(const AudioFormat format) const
	{
		return AudioEncoder::Encode(*this, format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeWAV
	//
	////////////////////////////////////////////////////////////////

	Blob Wave::encodeWAV(const WAVSaveFormat format) const
	{
		return WAVEncoder{}.encode(*this, format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeAIFF
	//
	////////////////////////////////////////////////////////////////

	Blob Wave::encodeAIFF(const AIFFSaveFormat format) const
	{
		return AIFFEncoder{}.encode(*this, format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeFLAC
	//
	////////////////////////////////////////////////////////////////

	Blob Wave::encodeFLAC(const FLACSaveFormat format) const
	{
		return FLACEncoder{}.encode(*this, format);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeOggVorbis
	//
	////////////////////////////////////////////////////////////////

	Blob Wave::encodeOggVorbis(const OggVorbisQuality quality) const
	{
		return OggVorbisEncoder{}.encode(*this, quality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeOpus
	//
	////////////////////////////////////////////////////////////////

	Blob Wave::encodeOpus(const OpusQuality quality) const
	{
		return OpusEncoder{}.encode(*this, quality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeAAC
	//
	////////////////////////////////////////////////////////////////

	Blob Wave::encodeAAC(const AACQuality quality) const
	{
		return AACEncoder{}.encode(*this, quality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeM4A
	//
	////////////////////////////////////////////////////////////////

	Blob Wave::encodeM4A(const AACQuality quality) const
	{
		return M4AEncoder{}.encode(*this, quality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodeMP3
	//
	////////////////////////////////////////////////////////////////

# if SIV3D_PLATFORM(WINDOWS)
		
	Blob Wave::encodeMP3(const MP3Quality quality) const
	{
		return MP3Encoder{}.encode(*this, quality);
	}

# endif
}
