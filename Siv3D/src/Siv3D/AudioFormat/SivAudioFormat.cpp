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

# include <array>
# include <Siv3D/AudioFormat.hpp>
# include <Siv3D/AIFFSaveFormat.hpp>
# include <Siv3D/FLACSaveFormat.hpp>
# include <Siv3D/OggVorbisQuality.hpp>
# include <Siv3D/OpusQuality.hpp>
# include <Siv3D/StringView.hpp>
# include <Siv3D/FormatData.hpp>

namespace s3d
{
	namespace
	{
		static constexpr std::array AudioFormatStrings =
		{
			U"Unknown"_sv,
			U"WAV"_sv,
			U"MP3"_sv,
			U"AAC"_sv,
			U"OggVorbis"_sv,
			U"Opus"_sv,
			U"WMA"_sv,
			U"FLAC"_sv,
			U"MIDI"_sv,
			U"AIFF"_sv,
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const AudioFormat value)
	{
		formatData.string.append(AudioFormatStrings[FromEnum(value)]);
	}

	void Formatter(FormatData& formatData, const AIFFSaveFormat value)
	{
		static constexpr std::array Names =
		{
			U"PCM8Mono"_sv,
			U"PCM8Stereo"_sv,
			U"PCM16Mono"_sv,
			U"PCM16Stereo"_sv,
			U"PCM24Mono"_sv,
			U"PCM24Stereo"_sv,
			U"PCM32Mono"_sv,
			U"PCM32Stereo"_sv,
		};

		formatData.string.append(Names[FromEnum(value)]);
	}

	void Formatter(FormatData& formatData, const FLACSaveFormat value)
	{
		static constexpr std::array Names =
		{
			U"PCM16Mono"_sv,
			U"PCM16Stereo"_sv,
			U"PCM24Mono"_sv,
			U"PCM24Stereo"_sv,
		};

		formatData.string.append(Names[FromEnum(value)]);
	}

	void Formatter(FormatData& formatData, const OggVorbisQuality value)
	{
		static constexpr std::array Names =
		{
			U"Low"_sv,
			U"Medium"_sv,
			U"High"_sv,
		};

		formatData.string.append(Names[FromEnum(value)]);
	}

	void Formatter(FormatData& formatData, const OpusQuality value)
	{
		static constexpr std::array Names =
		{
			U"Low"_sv,
			U"Medium"_sv,
			U"High"_sv,
		};

		formatData.string.append(Names[FromEnum(value)]);
	}
}
