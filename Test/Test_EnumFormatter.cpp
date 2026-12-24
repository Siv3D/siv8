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

# include "Siv3DTest.hpp"
# include <array>

namespace
{
	template <class Enum, size_t N>
	void CheckEnumFormatter(const std::array<std::pair<Enum, StringView>, N>& cases)
	{
		for (const auto& [value, expected] : cases)
		{
			CHECK((Format(value)) == (expected));
		}
	}
}

TEST_CASE("EnumFormatter")
{
	SECTION("JoinStyle")
	{
		static constexpr std::array Cases =
		{
			std::pair{ JoinStyle::Bevel, StringView{ U"Bevel" } },
			std::pair{ JoinStyle::Round, StringView{ U"Round" } },
			std::pair{ JoinStyle::Miter, StringView{ U"Miter" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("MSAASampleCount")
	{
		static constexpr std::array Cases =
		{
			std::pair{ MSAASampleCount::NoMSAA, StringView{ U"NoMSAA" } },
			std::pair{ MSAASampleCount::X2MSAA, StringView{ U"X2MSAA" } },
			std::pair{ MSAASampleCount::X4MSAA, StringView{ U"X4MSAA" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("BrowserApp")
	{
		static constexpr std::array Cases =
		{
			std::pair{ BrowserApp::Chrome, StringView{ U"Chrome" } },
			std::pair{ BrowserApp::Firefox, StringView{ U"Firefox" } },
			std::pair{ BrowserApp::Edge, StringView{ U"Edge" } },
			std::pair{ BrowserApp::Safari, StringView{ U"Safari" } },
			std::pair{ BrowserApp::Opera, StringView{ U"Opera" } },
			std::pair{ BrowserApp::Brave, StringView{ U"Brave" } },
			std::pair{ BrowserApp::Vivaldi, StringView{ U"Vivaldi" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("TexturePixelFormat")
	{
		static constexpr std::array Cases =
		{
			std::pair{ TexturePixelFormat::Unknown, StringView{ U"Unknown" } },
			std::pair{ TexturePixelFormat::R8_Unorm, StringView{ U"R8_Unorm" } },
			std::pair{ TexturePixelFormat::R8G8_Unorm, StringView{ U"R8G8_Unorm" } },
			std::pair{ TexturePixelFormat::R16_Float, StringView{ U"R16_Float" } },
			std::pair{ TexturePixelFormat::R8G8B8A8_Unorm, StringView{ U"R8G8B8A8_Unorm" } },
			std::pair{ TexturePixelFormat::R8G8B8A8_Unorm_SRGB, StringView{ U"R8G8B8A8_Unorm_SRGB" } },
			std::pair{ TexturePixelFormat::R16G16_Unorm, StringView{ U"R16G16_Unorm" } },
			std::pair{ TexturePixelFormat::R16G16_Float, StringView{ U"R16G16_Float" } },
			std::pair{ TexturePixelFormat::R32_Float, StringView{ U"R32_Float" } },
			std::pair{ TexturePixelFormat::R10G10B10A2_Unorm, StringView{ U"R10G10B10A2_Unorm" } },
			std::pair{ TexturePixelFormat::R11G11B10_UFloat, StringView{ U"R11G11B10_UFloat" } },
			std::pair{ TexturePixelFormat::R16G16B16A16_Float, StringView{ U"R16G16B16A16_Float" } },
			std::pair{ TexturePixelFormat::R32G32_Float, StringView{ U"R32G32_Float" } },
			std::pair{ TexturePixelFormat::R32G32B32A32_Float, StringView{ U"R32G32B32A32_Float" } },
			std::pair{ TexturePixelFormat::BC1_RGBA_Unorm, StringView{ U"BC1_RGBA_Unorm" } },
			std::pair{ TexturePixelFormat::BC1_RGBA_Unorm_SRGB, StringView{ U"BC1_RGBA_Unorm_SRGB" } },
			std::pair{ TexturePixelFormat::BC3_RGBA_Unorm, StringView{ U"BC3_RGBA_Unorm" } },
			std::pair{ TexturePixelFormat::BC3_RGBA_Unorm_SRGB, StringView{ U"BC3_RGBA_Unorm_SRGB" } },
			std::pair{ TexturePixelFormat::BC4_R_Unorm, StringView{ U"BC4_R_Unorm" } },
			std::pair{ TexturePixelFormat::BC5_RG_Unorm, StringView{ U"BC5_RG_Unorm" } },
			std::pair{ TexturePixelFormat::BC7_RGBA_Unorm, StringView{ U"BC7_RGBA_Unorm" } },
			std::pair{ TexturePixelFormat::BC7_RGBA_Unorm_SRGB, StringView{ U"BC7_RGBA_Unorm_SRGB" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("AnimatedImageDecodeError")
	{
		static constexpr std::array Cases =
		{
			std::pair{ AnimatedImageDecodeError::None, StringView{ U"None" } },
			std::pair{ AnimatedImageDecodeError::InvalidFormat, StringView{ U"InvalidFormat" } },
			std::pair{ AnimatedImageDecodeError::NotAnimated, StringView{ U"NotAnimated" } },
			std::pair{ AnimatedImageDecodeError::InvalidData, StringView{ U"InvalidData" } },
			std::pair{ AnimatedImageDecodeError::TruncatedInput, StringView{ U"TruncatedInput" } },
			std::pair{ AnimatedImageDecodeError::ReadError, StringView{ U"ReadError" } },
			std::pair{ AnimatedImageDecodeError::UnsupportedFeature, StringView{ U"UnsupportedFeature" } },
			std::pair{ AnimatedImageDecodeError::TooManyFrames, StringView{ U"TooManyFrames" } },
			std::pair{ AnimatedImageDecodeError::DecodedBytesLimitExceeded, StringView{ U"DecodedBytesLimitExceeded" } },
			std::pair{ AnimatedImageDecodeError::WorkingMemoryLimitExceeded, StringView{ U"WorkingMemoryLimitExceeded" } },
			std::pair{ AnimatedImageDecodeError::OutOfMemory, StringView{ U"OutOfMemory" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("INIParseErrorCode")
	{
		static constexpr std::array Cases =
		{
			std::pair{ INIParseErrorCode::InvalidReader, StringView{ U"InvalidReader" } },
			std::pair{ INIParseErrorCode::InvalidEncoding, StringView{ U"InvalidEncoding" } },
			std::pair{ INIParseErrorCode::BareCR, StringView{ U"BareCR" } },
			std::pair{ INIParseErrorCode::MissingClosingBracket, StringView{ U"MissingClosingBracket" } },
			std::pair{ INIParseErrorCode::EmptySectionName, StringView{ U"EmptySectionName" } },
			std::pair{ INIParseErrorCode::UnexpectedCharacterAfterSection, StringView{ U"UnexpectedCharacterAfterSection" } },
			std::pair{ INIParseErrorCode::MissingAssignment, StringView{ U"MissingAssignment" } },
			std::pair{ INIParseErrorCode::EmptyKey, StringView{ U"EmptyKey" } },
			std::pair{ INIParseErrorCode::DuplicateSection, StringView{ U"DuplicateSection" } },
			std::pair{ INIParseErrorCode::DuplicateKey, StringView{ U"DuplicateKey" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("CSVParseErrorCode")
	{
		static constexpr std::array Cases =
		{
			std::pair{ CSVParseErrorCode::InvalidReader, StringView{ U"InvalidReader" } },
			std::pair{ CSVParseErrorCode::InvalidEncoding, StringView{ U"InvalidEncoding" } },
			std::pair{ CSVParseErrorCode::UnexpectedQuoteInUnquotedField, StringView{ U"UnexpectedQuoteInUnquotedField" } },
			std::pair{ CSVParseErrorCode::UnexpectedCharacterAfterClosingQuote, StringView{ U"UnexpectedCharacterAfterClosingQuote" } },
			std::pair{ CSVParseErrorCode::UnterminatedQuotedField, StringView{ U"UnterminatedQuotedField" } },
			std::pair{ CSVParseErrorCode::BareCR, StringView{ U"BareCR" } },
			std::pair{ CSVParseErrorCode::BareLF, StringView{ U"BareLF" } },
			std::pair{ CSVParseErrorCode::InconsistentColumns, StringView{ U"InconsistentColumns" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("AnimatedImageReadStatus")
	{
		static constexpr std::array Cases =
		{
			std::pair{ AnimatedImageReadStatus::Frame, StringView{ U"Frame" } },
			std::pair{ AnimatedImageReadStatus::EndOfStream, StringView{ U"EndOfStream" } },
			std::pair{ AnimatedImageReadStatus::Error, StringView{ U"Error" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("MessageBoxResult")
	{
		static constexpr std::array Cases =
		{
			std::pair{ MessageBoxResult::Failed, StringView{ U"Failed" } },
			std::pair{ MessageBoxResult::Ok, StringView{ U"Ok" } },
			std::pair{ MessageBoxResult::Cancel, StringView{ U"Cancel" } },
			std::pair{ MessageBoxResult::Yes, StringView{ U"Yes" } },
			std::pair{ MessageBoxResult::No, StringView{ U"No" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("ChildProcessPipe")
	{
		static constexpr std::array Cases =
		{
			std::pair{ ChildProcessPipe::None, StringView{ U"None" } },
			std::pair{ ChildProcessPipe::ReadStdOut, StringView{ U"ReadStdOut" } },
			std::pair{ ChildProcessPipe::WriteStdIn, StringView{ U"WriteStdIn" } },
			std::pair{ ChildProcessPipe::ReadWrite, StringView{ U"ReadWrite" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("FileChangeAction")
	{
		static constexpr std::array Cases =
		{
			std::pair{ FileChangeAction::Unknown, StringView{ U"Unknown" } },
			std::pair{ FileChangeAction::Added, StringView{ U"Added" } },
			std::pair{ FileChangeAction::Removed, StringView{ U"Removed" } },
			std::pair{ FileChangeAction::Modified, StringView{ U"Modified" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("LinePattern")
	{
		static constexpr std::array Cases =
		{
			std::pair{ LinePattern::Solid, StringView{ U"Solid" } },
			std::pair{ LinePattern::Dotted, StringView{ U"Dotted" } },
			std::pair{ LinePattern::Dashed, StringView{ U"Dashed" } },
			std::pair{ LinePattern::LongDash, StringView{ U"LongDash" } },
			std::pair{ LinePattern::DashDot, StringView{ U"DashDot" } },
			std::pair{ LinePattern::RoundDot, StringView{ U"RoundDot" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("SamplerBorderColor")
	{
		static constexpr std::array Cases =
		{
			std::pair{ SamplerBorderColor::TransparentBlack, StringView{ U"TransparentBlack" } },
			std::pair{ SamplerBorderColor::OpaqueBlack, StringView{ U"OpaqueBlack" } },
			std::pair{ SamplerBorderColor::OpaqueWhite, StringView{ U"OpaqueWhite" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("PolygonFailureType")
	{
		static constexpr std::array Cases =
		{
			std::pair{ PolygonFailureType::Ok, StringView{ U"Ok" } },
			std::pair{ PolygonFailureType::FewPoints, StringView{ U"FewPoints" } },
			std::pair{ PolygonFailureType::WrongTopologicalDimension, StringView{ U"WrongTopologicalDimension" } },
			std::pair{ PolygonFailureType::Spikes, StringView{ U"Spikes" } },
			std::pair{ PolygonFailureType::DuplicatePoints, StringView{ U"DuplicatePoints" } },
			std::pair{ PolygonFailureType::NotClosed, StringView{ U"NotClosed" } },
			std::pair{ PolygonFailureType::SelfIntersections, StringView{ U"SelfIntersections" } },
			std::pair{ PolygonFailureType::WrongOrientation, StringView{ U"WrongOrientation" } },
			std::pair{ PolygonFailureType::InteriorRingsOutside, StringView{ U"InteriorRingsOutside" } },
			std::pair{ PolygonFailureType::NestedInteriorRings, StringView{ U"NestedInteriorRings" } },
			std::pair{ PolygonFailureType::DisconnectedInterior, StringView{ U"DisconnectedInterior" } },
			std::pair{ PolygonFailureType::IntersectingInteriors, StringView{ U"IntersectingInteriors" } },
			std::pair{ PolygonFailureType::WrongCornerOrder, StringView{ U"WrongCornerOrder" } },
			std::pair{ PolygonFailureType::InvalidCoordinate, StringView{ U"InvalidCoordinate" } },
			std::pair{ PolygonFailureType::Unknown, StringView{ U"Unknown" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("NotificationActionCategory")
	{
		static constexpr std::array Cases =
		{
			std::pair{ NotificationActionCategory::Default, StringView{ U"Default" } },
			std::pair{ NotificationActionCategory::Open, StringView{ U"Open" } },
			std::pair{ NotificationActionCategory::OpenDismiss, StringView{ U"OpenDismiss" } },
			std::pair{ NotificationActionCategory::Ok, StringView{ U"Ok" } },
			std::pair{ NotificationActionCategory::OkCancel, StringView{ U"OkCancel" } },
			std::pair{ NotificationActionCategory::YesNo, StringView{ U"YesNo" } },
			std::pair{ NotificationActionCategory::YesNoCancel, StringView{ U"YesNoCancel" } },
			std::pair{ NotificationActionCategory::AcceptDecline, StringView{ U"AcceptDecline" } },
			std::pair{ NotificationActionCategory::AcceptDeclineLater, StringView{ U"AcceptDeclineLater" } },
			std::pair{ NotificationActionCategory::RetryCancel, StringView{ U"RetryCancel" } },
			std::pair{ NotificationActionCategory::ViewDismiss, StringView{ U"ViewDismiss" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("NotificationResponseType")
	{
		static constexpr std::array Cases =
		{
			std::pair{ NotificationResponseType::Unspecified, StringView{ U"Unspecified" } },
			std::pair{ NotificationResponseType::DefaultActivated, StringView{ U"DefaultActivated" } },
			std::pair{ NotificationResponseType::ActionActivated, StringView{ U"ActionActivated" } },
			std::pair{ NotificationResponseType::Dismissed, StringView{ U"Dismissed" } },
			std::pair{ NotificationResponseType::Failed, StringView{ U"Failed" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("AudioFormat")
	{
		static constexpr std::array Cases =
		{
			std::pair{ AudioFormat::Unknown, StringView{ U"Unknown" } },
			std::pair{ AudioFormat::WAV, StringView{ U"WAV" } },
			std::pair{ AudioFormat::MP3, StringView{ U"MP3" } },
			std::pair{ AudioFormat::AAC, StringView{ U"AAC" } },
			std::pair{ AudioFormat::OggVorbis, StringView{ U"OggVorbis" } },
			std::pair{ AudioFormat::Opus, StringView{ U"Opus" } },
			std::pair{ AudioFormat::WMA, StringView{ U"WMA" } },
			std::pair{ AudioFormat::FLAC, StringView{ U"FLAC" } },
			std::pair{ AudioFormat::MIDI, StringView{ U"MIDI" } },
			std::pair{ AudioFormat::AIFF, StringView{ U"AIFF" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("AIFFSaveFormat")
	{
		static constexpr std::array Cases =
		{
			std::pair{ AIFFSaveFormat::PCM8Mono, StringView{ U"PCM8Mono" } },
			std::pair{ AIFFSaveFormat::PCM8Stereo, StringView{ U"PCM8Stereo" } },
			std::pair{ AIFFSaveFormat::PCM16Mono, StringView{ U"PCM16Mono" } },
			std::pair{ AIFFSaveFormat::PCM16Stereo, StringView{ U"PCM16Stereo" } },
			std::pair{ AIFFSaveFormat::PCM24Mono, StringView{ U"PCM24Mono" } },
			std::pair{ AIFFSaveFormat::PCM24Stereo, StringView{ U"PCM24Stereo" } },
			std::pair{ AIFFSaveFormat::PCM32Mono, StringView{ U"PCM32Mono" } },
			std::pair{ AIFFSaveFormat::PCM32Stereo, StringView{ U"PCM32Stereo" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("FLACSaveFormat")
	{
		static constexpr std::array Cases =
		{
			std::pair{ FLACSaveFormat::PCM16Mono, StringView{ U"PCM16Mono" } },
			std::pair{ FLACSaveFormat::PCM16Stereo, StringView{ U"PCM16Stereo" } },
			std::pair{ FLACSaveFormat::PCM24Mono, StringView{ U"PCM24Mono" } },
			std::pair{ FLACSaveFormat::PCM24Stereo, StringView{ U"PCM24Stereo" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("OggVorbisQuality")
	{
		static constexpr std::array Cases =
		{
			std::pair{ OggVorbisQuality::Low, StringView{ U"Low" } },
			std::pair{ OggVorbisQuality::Medium, StringView{ U"Medium" } },
			std::pair{ OggVorbisQuality::High, StringView{ U"High" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("OpusQuality")
	{
		static constexpr std::array Cases =
		{
			std::pair{ OpusQuality::Low, StringView{ U"Low" } },
			std::pair{ OpusQuality::Medium, StringView{ U"Medium" } },
			std::pair{ OpusQuality::High, StringView{ U"High" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("ShaderStage")
	{
		static constexpr std::array Cases =
		{
			std::pair{ ShaderStage::Vertex, StringView{ U"Vertex" } },
			std::pair{ ShaderStage::Pixel, StringView{ U"Pixel" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("LogLevel")
	{
		static constexpr std::array Cases =
		{
			std::pair{ LogLevel::Error, StringView{ U"Error" } },
			std::pair{ LogLevel::Fail, StringView{ U"Fail" } },
			std::pair{ LogLevel::Warning, StringView{ U"Warning" } },
			std::pair{ LogLevel::App, StringView{ U"App" } },
			std::pair{ LogLevel::Info, StringView{ U"Info" } },
			std::pair{ LogLevel::Debug, StringView{ U"Debug" } },
			std::pair{ LogLevel::Trace, StringView{ U"Trace" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("DragDropItemType")
	{
		static constexpr std::array Cases =
		{
			std::pair{ DragDropItemType::FilePaths, StringView{ U"FilePaths" } },
			std::pair{ DragDropItemType::Text, StringView{ U"Text" } },
		};

		CheckEnumFormatter(Cases);
	}

	SECTION("LetterCase")
	{
		static constexpr std::array Cases =
		{
			std::pair{ LetterCase::Lower, StringView{ U"Lower" } },
			std::pair{ LetterCase::Upper, StringView{ U"Upper" } },
		};

		CheckEnumFormatter(Cases);
	}

}
