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

# include <algorithm>
# include <AudioToolbox/AudioToolbox.h>
# include <Siv3D/AudioFormat/AAC/AACReader.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Wave.hpp>

namespace s3d::detail
{
	namespace
	{
		static OSStatus Read(void* context, const SInt64 pos, const UInt32 requested, void* dst, UInt32* actual) noexcept
		{
			auto& input = *static_cast<AACInput*>(context);
			*actual = 0;
			if (pos < 0)
			{
				return kAudio_ParamError;
			}

			if (input.size() <= pos)
			{
				return noErr;
			}

			const int64 count = std::min<int64>(requested, (input.size() - pos));
			if (not input.readAt(pos, dst, count))
			{
				return kAudioFileInvalidFileError;
			}

			*actual = static_cast<UInt32>(count);
			return noErr;
		}

		static SInt64 GetSize(void* context) noexcept
		{
			return static_cast<AACInput*>(context)->size();
		}

		[[nodiscard]]
		static bool ReadFrames(ExtAudioFileRef file, const AudioInfo& info, Wave& wave)
		{
			static_assert(sizeof(StereoSampleFloat32) == (2 * sizeof(float)));
			const UInt32 stride = (sizeof(float) * info.channels);
			const AudioStreamBasicDescription pcm{
				static_cast<Float64>(info.sampleRate), kAudioFormatLinearPCM, kAudioFormatFlagsNativeFloatPacked,
				stride, 1, stride, info.channels, 32, 0
			};

			if (::ExtAudioFileSetProperty(file, kExtAudioFileProperty_ClientDataFormat, sizeof(pcm), &pcm) != noErr)
			{
				return false;
			}

			float mono[AACReadBlock];
			wave.setSampleRate(info.sampleRate);
			if (info.frameCount)
			{
				wave.reserve(AACReserveSize(*info.frameCount));
			}

			for (;;)
			{
				const size_t pos = wave.size();
				wave.resize(pos + AACReadBlock);
				void* dst = ((info.channels == 1) ? static_cast<void*>(mono) : (wave.data() + pos));
				AudioBufferList buffers{ 1, { { info.channels, (AACReadBlock * stride), dst } } };
				UInt32 count = AACReadBlock;
				if (::ExtAudioFileRead(file, &count, &buffers) != noErr)
				{
					return false;
				}

				wave.resize(pos + count);
				if (not count)
				{
					return (not info.frameCount) || (wave.size() == *info.frameCount);
				}

				if (info.channels == 1)
				{
					for (size_t i = 0; i < count; ++i)
					{
						wave[pos + i].set(mono[i]);
					}
				}
			}
		}
	}

	Optional<AudioInfo> ReadNativeAAC(AACInput& input, Wave* dst)
	{
		AudioFileID file = nullptr;
		const AudioFileTypeID hint = (input.isADTS() ? kAudioFileAAC_ADTSType : kAudioFileM4AType);
		if (::AudioFileOpenWithCallbacks(&input, Read, nullptr, GetSize, nullptr, hint, &file) != noErr)
		{
			return none;
		}
		const ScopeExit close{ [&] { ::AudioFileClose(file); } };

		ExtAudioFileRef extended = nullptr;
		if (::ExtAudioFileWrapAudioFileID(file, false, &extended) != noErr)
		{
			return none;
		}
		const ScopeExit dispose{ [&] { ::ExtAudioFileDispose(extended); } };

		// HE-AAC ではコアのレートと実際の出力レートが異なる。拡張デコーダが選択した形式を確認する。
		AudioStreamBasicDescription format{};
		UInt32 size = sizeof(format);
		if ((::ExtAudioFileGetProperty(extended, kExtAudioFileProperty_FileDataFormat, &size, &format) != noErr)
			|| (format.mFormatID != kAudioFormatMPEG4AAC)
			|| ((format.mChannelsPerFrame != 1) && (format.mChannelsPerFrame != 2))
			|| (not ((Wave::MinSampleRate <= format.mSampleRate) && (format.mSampleRate <= Wave::MaxSampleRate))))
		{
			return none;
		}

		AudioInfo info{ AudioFormat::AAC, format.mChannelsPerFrame, static_cast<uint32>(format.mSampleRate), none };
		if (not input.isADTS())
		{
			// ExtAudioFileRead は有効範囲を反映する。エンコーダ遅延を再度引かない。
			AudioFilePacketTableInfo table{};
			size = sizeof(table);
			if ((::AudioFileGetProperty(file, kAudioFilePropertyPacketTableInfo, &size, &table) == noErr)
				&& (0 < table.mNumberValidFrames))
			{
				info.frameCount = static_cast<uint64>(table.mNumberValidFrames);
			}
		}

		if (dst && (not ReadFrames(extended, info, *dst)))
		{
			return none;
		}

		return info;
	}
}
