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

// Linked by run.py only for MP4 recordings.
# import <AVFoundation/AVFoundation.h>
# include <algorithm>
# include <stdexcept>
# include <Siv3D/AppAutomation/IAppAutomation.hpp>
# include <Siv3D/ScopeExit.hpp>

namespace s3d
{
	namespace
	{
		template <class F>
		auto WithAVFoundation(F operation)
		{
			@autoreleasepool
			{
				@try
				{
					return operation();
				}
				@catch (NSException* exception)
				{
					throw std::runtime_error{ exception.description.UTF8String };
				}
			}
		}

		[[noreturn]] void Fail(const char* message, NSError* error)
		{
			throw std::runtime_error{ error ? (std::string{ message } + ": " + error.description.UTF8String) : message };
		}

		void Check(const int32 status, const char* operation)
		{
			if (status != 0)
			{
				throw std::runtime_error{ std::string{ operation } + " failed with status " + std::to_string(status) };
			}
		}

		// Core Video may pad each row. Discard alpha without changing the scene's RGB.
		void CopyBGRA(CVPixelBufferRef buffer, const uint8* __restrict source)
		{
			Check(CVPixelBufferLockBaseAddress(buffer, 0), "CVPixelBufferLockBaseAddress");
			const size_t width = CVPixelBufferGetWidth(buffer);
			const size_t height = CVPixelBufferGetHeight(buffer);
			const size_t stride = CVPixelBufferGetBytesPerRow(buffer);
			auto* __restrict destination = static_cast<uint8*>(CVPixelBufferGetBaseAddress(buffer));
			for (size_t y = 0; y < height; ++y)
			{
				for (size_t x = 0; x < width; ++x)
				{
					destination[x * 4 + 0] = source[x * 4 + 2];
					destination[x * 4 + 1] = source[x * 4 + 1];
					destination[x * 4 + 2] = source[x * 4 + 0];
					destination[x * 4 + 3] = 255;
				}
				source += (width * 4);
				destination += stride;
			}
			Check(CVPixelBufferUnlockBaseAddress(buffer, 0), "CVPixelBufferUnlockBaseAddress");
		}

		void VerifyRecording(NSURL* url, const int32 width, const int32 height, const int32 fps, const int32 count)
		{
			AVURLAsset* asset = [AVURLAsset URLAssetWithURL:url options:@{ AVURLAssetPreferPreciseDurationAndTimingKey: @YES }];
			__block AVAssetTrack* track = nil;
			__block NSError* loadError = nil;
			dispatch_semaphore_t loaded = dispatch_semaphore_create(0);
			[asset loadTracksWithMediaType:AVMediaTypeVideo completionHandler:^(NSArray<AVAssetTrack*>* tracks, NSError* error)
			{
				track = tracks.firstObject;
				loadError = error;
				dispatch_semaphore_signal(loaded);
			}];
			dispatch_semaphore_wait(loaded, DISPATCH_TIME_FOREVER);
			if (not track) { Fail("Could not load MP4 video track", loadError); }

			NSError* error = nil;
			AVAssetReader* reader = [[AVAssetReader alloc] initWithAsset:asset error:&error];
			if (not reader) { Fail("Could not open MP4 for verification", error); }

			// Frame reordering is disabled. Read compressed samples in presentation order.
			auto* output = [[AVAssetReaderTrackOutput alloc] initWithTrack:track outputSettings:nil];
			output.alwaysCopiesSampleData = NO;
			[reader addOutput:output];
			if (not [reader startReading]) { Fail("Could not read MP4", reader.error); }

			int64 index = 0;
			while (true)
			{
				@autoreleasepool
				{
					CMSampleBufferRef sample = [output copyNextSampleBuffer];
					if (not sample) { break; }
					const ScopeExit release{ [sample] { CFRelease(sample); } };
					const auto samples = CMSampleBufferGetNumSamples(sample);
					if (samples == 0) { continue; } // A marker contains no frame.

					const auto format = CMSampleBufferGetFormatDescription(sample);
					if ((not format) || (CMFormatDescriptionGetMediaSubType(format) != kCMVideoCodecType_H264))
					{
						throw std::runtime_error{ "Expected H.264 video in MP4" };
					}
					const auto size = CMVideoFormatDescriptionGetDimensions(format);
					if ((size.width != width) || (size.height != height))
					{
						throw std::runtime_error{ "Incorrect MP4 dimensions at frame " + std::to_string(index) };
					}
					if ((samples != 1) || CMTimeCompare(CMSampleBufferGetPresentationTimeStamp(sample), CMTimeMake(index, fps))
						|| CMTimeCompare(CMSampleBufferGetDuration(sample), CMTimeMake(1, fps)))
					{
						throw std::runtime_error{ "Incorrect MP4 timing at frame " + std::to_string(index) };
					}
					++index;
				}
			}
			if (reader.status != AVAssetReaderStatusCompleted) { Fail("MP4 verification failed", reader.error); }
			if (index != count)
			{
				throw std::runtime_error{ "Expected " + std::to_string(count) + " MP4 frames, found " + std::to_string(index) };
			}
		}

		class VideoWriter final : public IAutomationVideoWriter
		{
		public:

			VideoWriter(const int32 width, const int32 height, const int32 fps)
				: m_width{ width }, m_height{ height }, m_fps{ fps } {}

			~VideoWriter() override
			{
				if (m_writer.status == AVAssetWriterStatusWriting) { [m_writer cancelWriting]; }
				if (m_format) { CFRelease(m_format); }
				if (m_pool) { CVPixelBufferPoolRelease(m_pool); }
			}

			void open(const std::string& path)
			{
				if ((m_width <= 0) || (m_height <= 0) || (m_width % 2) || (m_height % 2))
				{
					throw std::runtime_error{ "H.264 recording requires positive even dimensions, got "
						+ std::to_string(m_width) + "x" + std::to_string(m_height) };
				}
				if (m_fps <= 0) { throw std::runtime_error{ "MP4 recording requires a positive frame rate" }; }

				NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
				NSError* error = nil;
				m_writer = [[AVAssetWriter alloc] initWithURL:url fileType:AVFileTypeMPEG4 error:&error];
				if (not m_writer) { Fail("Could not create MP4", error); }

				// About 28 Mbit/s for 1080p60. Preserve fine lighting and fast motion.
				const auto bitrate = static_cast<int32>(std::clamp(0.225 * m_width * m_height * m_fps, 500'000.0, 120'000'000.0));
				NSDictionary* settings = @{
					AVVideoCodecKey: AVVideoCodecTypeH264,
					AVVideoWidthKey: @(m_width),
					AVVideoHeightKey: @(m_height),
					AVVideoCompressionPropertiesKey: @{
						AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel,
						AVVideoAverageBitRateKey: @(bitrate),
						AVVideoExpectedSourceFrameRateKey: @(m_fps),
						AVVideoMaxKeyFrameIntervalKey: @(std::max(1, m_fps / 2)),
						AVVideoAllowFrameReorderingKey: @NO
					}
				};
				if (not [m_writer canApplyOutputSettings:settings forMediaType:AVMediaTypeVideo])
				{
					Fail("Unsupported H.264 settings", m_writer.error);
				}
				m_input = [[AVAssetWriterInput alloc] initWithMediaType:AVMediaTypeVideo outputSettings:settings];
				m_input.expectsMediaDataInRealTime = NO;
				m_input.mediaTimeScale = m_fps;
				m_writer.movieTimeScale = m_fps;
				if (not [m_writer canAddInput:m_input]) { Fail("Could not add MP4 video input", m_writer.error); }
				[m_writer addInput:m_input];

				// Propagate sRGB scene colors and the same Y'CbCr matrix at every resolution.
				// Untagged small videos may otherwise be decoded with a BT.601 matrix.
				NSDictionary* attributes = @{
					(__bridge NSString*)kCVPixelBufferPixelFormatTypeKey: @(kCVPixelFormatType_32BGRA),
					(__bridge NSString*)kCVPixelBufferWidthKey: @(m_width),
					(__bridge NSString*)kCVPixelBufferHeightKey: @(m_height),
					(__bridge NSString*)kCVPixelBufferIOSurfacePropertiesKey: @{},
					(__bridge NSString*)kCVBufferPropagatedAttachmentsKey: @{
						(__bridge NSString*)kCVImageBufferColorPrimariesKey: (__bridge NSString*)kCVImageBufferColorPrimaries_ITU_R_709_2,
						(__bridge NSString*)kCVImageBufferTransferFunctionKey: (__bridge NSString*)kCVImageBufferTransferFunction_sRGB,
						(__bridge NSString*)kCVImageBufferYCbCrMatrixKey: (__bridge NSString*)kCVImageBufferYCbCrMatrix_ITU_R_709_2
					}
				};
				Check(CVPixelBufferPoolCreate(nullptr, nullptr, (__bridge CFDictionaryRef)attributes, &m_pool), "CVPixelBufferPoolCreate");
				if (not [m_writer startWriting]) { Fail("Could not start MP4 recording", m_writer.error); }
				[m_writer startSessionAtSourceTime:kCMTimeZero];
			}

			void write(const void* rgba, const int32 index) override
			{
				WithAVFoundation([&]
				{
					if (index != m_count) { throw std::runtime_error{ "Nonconsecutive MP4 frame index" }; }
					while (not m_input.readyForMoreMediaData)
					{
						if (m_writer.status != AVAssetWriterStatusWriting) { Fail("MP4 writer stopped", m_writer.error); }
						[NSThread sleepForTimeInterval:0.001];
					}
					CVPixelBufferRef buffer = nullptr;
					Check(CVPixelBufferPoolCreatePixelBuffer(nullptr, m_pool, &buffer), "CVPixelBufferPoolCreatePixelBuffer");
					const ScopeExit releaseBuffer{ [buffer] { CVPixelBufferRelease(buffer); } };
					CopyBGRA(buffer, static_cast<const uint8*>(rgba));

					// Give even a single-frame recording a definite final sample duration.
					if (not m_format)
					{
						Check(CMVideoFormatDescriptionCreateForImageBuffer(nullptr, buffer, &m_format), "CMVideoFormatDescriptionCreateForImageBuffer");
					}
					const CMSampleTimingInfo timing{ CMTimeMake(1, m_fps), CMTimeMake(index, m_fps), kCMTimeInvalid };
					CMSampleBufferRef sample = nullptr;
					Check(CMSampleBufferCreateReadyWithImageBuffer(nullptr, buffer, m_format, &timing, &sample), "CMSampleBufferCreateReadyWithImageBuffer");
					const ScopeExit releaseSample{ [sample] { CFRelease(sample); } };
					if (not [m_input appendSampleBuffer:sample]) { Fail("Could not append MP4 frame", m_writer.error); }
					++m_count;
				});
			}

			void finish() override
			{
				WithAVFoundation([&]
				{
					if (m_writer.status != AVAssetWriterStatusWriting) { Fail("MP4 writer stopped", m_writer.error); }
					[m_writer endSessionAtSourceTime:CMTimeMake(m_count, m_fps)];
					[m_input markAsFinished];
					dispatch_semaphore_t finished = dispatch_semaphore_create(0);
					[m_writer finishWritingWithCompletionHandler:^{ dispatch_semaphore_signal(finished); }];
					dispatch_semaphore_wait(finished, DISPATCH_TIME_FOREVER);
					if (m_writer.status != AVAssetWriterStatusCompleted) { Fail("Could not finish MP4", m_writer.error); }
					VerifyRecording(m_writer.outputURL, m_width, m_height, m_fps, m_count);
				});
			}

		private:

			const int32 m_width, m_height, m_fps;
			int32 m_count = 0;
			AVAssetWriter* m_writer = nil;
			AVAssetWriterInput* m_input = nil;
			CVPixelBufferPoolRef m_pool = nullptr;
			CMVideoFormatDescriptionRef m_format = nullptr;
		};

		std::unique_ptr<IAutomationVideoWriter> CreateWriter(const std::string& path, const int32 width, const int32 height, const int32 fps)
		{
			auto writer = std::make_unique<VideoWriter>(width, height, fps);
			WithAVFoundation([&] { writer->open(path); });
			return writer;
		}

		const bool Registered = (Internal::RegisterAutomationVideoWriter(&CreateWriter), true);
	}
}
