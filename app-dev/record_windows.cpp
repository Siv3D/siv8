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
# include <Siv3D/AppAutomation/IAppAutomation.hpp>
# include <Siv3D/Windows/Windows.hpp>
# include <Siv3D/Windows/ComPtr.hpp>
# include <mfapi.h>
# include <mfidl.h>
# include <mfreadwrite.h>
# include <mferror.h>
# include <codecapi.h>
# include <algorithm>
# include <cstdio>
# include <filesystem>
# include <stdexcept>

namespace s3d
{
	namespace
	{
		// Limited-range BT.709 on the scene's nonlinear RGB. NV12 stores one interleaved
		// Cb/Cr pair per 2x2 block. Average before rounding and ignore alpha.
		void CopyNV12(uint8* __restrict destination, const uint8* __restrict rgba, const size_t width, const size_t height) noexcept
		{
			uint8* uv = (destination + width * height);
			for (size_t y = 0; y < height; y += 2)
			{
				for (size_t x = 0; x < width; x += 2)
				{
					int32 sumR = 0, sumG = 0, sumB = 0;
					for (size_t row = y; row < (y + 2); ++row)
					{
						for (size_t i = (row * width + x); i < (row * width + x + 2); ++i)
						{
							const int32 r = rgba[i * 4 + 0];
							const int32 g = rgba[i * 4 + 1];
							const int32 b = rgba[i * 4 + 2];
							sumR += r;
							sumG += g;
							sumB += b;
							destination[i] = static_cast<uint8>(16 + ((11966 * r + 40254 * g + 4064 * b + 32768) >> 16));
						}
					}
					*uv++ = static_cast<uint8>(128 + ((-6596 * sumR - 22188 * sumG + 28784 * sumB + 131072) >> 18));
					*uv++ = static_cast<uint8>(128 + ((28784 * sumR - 26145 * sumG - 2639 * sumB + 131072) >> 18));
				}
			}
		}

		class VideoWriter final : public IAutomationVideoWriter
		{
		public:

			VideoWriter(const std::string& path, const int32 width, const int32 height, const int32 fps)
				: m_path{ std::u8string(path.begin(), path.end()) }
				, m_width{ width }, m_height{ height }, m_fps{ fps }
			{
				if ((width <= 0) || (height <= 0) || (width % 2) || (height % 2))
				{
					fail("H.264 recording requires positive even dimensions");
				}
				const uint64 bytes = (static_cast<uint64>(width) * height * 3 / 2);
				if (bytes > MAXDWORD) { fail("NV12 frame exceeds the Media Foundation buffer size limit"); }
				m_bytes = static_cast<DWORD>(bytes);
				if ((fps <= 0) || (10'000'000 < fps)) { fail("Invalid frame rate for 100 ns timestamps"); }

				// Siv3DMain owns the COM apartment. Balance only our own MF startup.
				check(::MFStartup(MF_VERSION, MFSTARTUP_LITE), "MFStartup");
			}

			VideoWriter(const VideoWriter&) = delete;

			~VideoWriter() override
			{
				if (m_writer && m_count) { m_writer->Flush(m_stream); }
				m_writer.Reset();
				m_file.Reset();
				::MFShutdown();
			}

			void open()
			{
				check(::MFCreateFile(MF_ACCESSMODE_READWRITE, MF_OPENMODE_FAIL_IF_EXIST, MF_FILEFLAGS_NONE,
					m_path.c_str(), &m_file), "MFCreateFile");

				ComPtr<IMFAttributes> attributes;
				check(::MFCreateAttributes(&attributes, 4), "MFCreateAttributes");
				check(attributes->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4), "MP4 container");
				check(attributes->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, FALSE), "Software encoder");
				check(attributes->SetUINT32(MF_LOW_LATENCY, TRUE), "Low latency");
				// A synchronous writer with throttling waits for capacity instead of queuing every frame.
				check(attributes->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, FALSE), "Sink writer throttling");
				check(::MFCreateSinkWriterFromURL(nullptr, m_file.Get(), attributes.Get(), &m_writer), "MFCreateSinkWriterFromURL");

				const auto output = mediaType(MFVideoFormat_H264);
				const auto bitrate = static_cast<UINT32>(std::clamp(0.225 * m_width * m_height * m_fps, 500'000.0, 120'000'000.0));
				check(output->SetUINT32(MF_MT_AVG_BITRATE, bitrate), "H.264 bitrate");
				check(output->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High), "H.264 profile");
				check(m_writer->AddStream(output.Get(), &m_stream), "AddStream (H.264)");

				const auto input = mediaType(MFVideoFormat_NV12);
				check(input->SetUINT32(MF_MT_DEFAULT_STRIDE, m_width), "NV12 stride");
				check(input->SetUINT32(MF_MT_FIXED_SIZE_SAMPLES, TRUE), "Fixed-size samples");
				check(input->SetUINT32(MF_MT_SAMPLE_SIZE, m_bytes), "NV12 sample size");
				check(input->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE), "Independent samples");
				check(m_writer->SetInputMediaType(m_stream, input.Get(), nullptr), "SetInputMediaType (NV12 to H.264)");
				check(m_writer->BeginWriting(), "BeginWriting");
			}

			void write(const void* rgba, const int32 index) override
			{
				if ((index != m_count) || (not m_writer) || (not rgba)) { fail("Invalid MP4 frame or index", S_OK, index); }

				ComPtr<IMFMediaBuffer> buffer;
				check(::MFCreateMemoryBuffer(m_bytes, &buffer), "MFCreateMemoryBuffer", index);
				BYTE* data = nullptr;
				check(buffer->Lock(&data, nullptr, nullptr), "IMFMediaBuffer::Lock", index);
				CopyNV12(data, static_cast<const uint8*>(rgba), m_width, m_height);
				check(buffer->Unlock(), "IMFMediaBuffer::Unlock", index);
				check(buffer->SetCurrentLength(m_bytes), "SetCurrentLength", index);

				ComPtr<IMFSample> sample;
				check(::MFCreateSample(&sample), "MFCreateSample", index);
				check(sample->AddBuffer(buffer.Get()), "AddBuffer", index);
				const int64 start = timestamp(index);
				check(sample->SetSampleTime(start), "SetSampleTime", index);
				check(sample->SetSampleDuration(timestamp(index + 1LL) - start), "SetSampleDuration", index);
				check(m_writer->WriteSample(m_stream, sample.Get()), "WriteSample", index);
				++m_count;
			}

			void finish() override
			{
				if ((not m_writer) || (not m_count)) { fail("No recording to finalize"); }
				check(m_writer->Finalize(), "Finalize");
				m_writer.Reset();
				m_file.Reset();
				verify();
			}

		private:

			const std::filesystem::path m_path;
			const int32 m_width, m_height, m_fps;
			int32 m_count = 0;
			DWORD m_bytes = 0;
			DWORD m_stream = 0;
			ComPtr<IMFByteStream> m_file;
			ComPtr<IMFSinkWriter> m_writer;

			[[noreturn]] void fail(const char* operation, const HRESULT hr = S_OK, const int32 index = -1) const
			{
				// The engine log can go to the debugger. Also preserve the failure in run.log.
				char status[32] = {};
				if (FAILED(hr)) { std::snprintf(status, sizeof(status), " (HRESULT 0x%08lX)", static_cast<DWORD>(hr)); }
				char position[32];
				if ((index < 0) && m_count) { std::snprintf(position, sizeof(position), "after %d frames", m_count); }
				else { std::snprintf(position, sizeof(position), "frame %d", std::max(index, 0)); }
				char message[256];
				std::snprintf(message, sizeof(message), "MP4 %s (%dx%d at %d fps): %s%s",
					position, m_width, m_height, m_fps, operation, status);
				std::fprintf(stderr, "%s\n", message);
				throw std::runtime_error{ message };
			}

			void check(const HRESULT hr, const char* operation, const int32 index = -1) const
			{
				if (FAILED(hr)) { fail(operation, hr, index); }
			}

			int64 timestamp(const int64 index) const noexcept
			{
				// Round each boundary up. The MP4 muxer truncates the final boundary to its timescale.
				return ((index * 10'000'000 + m_fps - 1) / m_fps);
			}

			ComPtr<IMFMediaType> mediaType(const GUID& subtype) const
			{
				ComPtr<IMFMediaType> type;
				check(::MFCreateMediaType(&type), "MFCreateMediaType");
				check(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video), "Video media type");
				check(type->SetGUID(MF_MT_SUBTYPE, subtype), "Video subtype");
				check(::MFSetAttributeSize(type.Get(), MF_MT_FRAME_SIZE, m_width, m_height), "Frame size");
				check(::MFSetAttributeRatio(type.Get(), MF_MT_FRAME_RATE, m_fps, 1), "Frame rate");
				check(::MFSetAttributeRatio(type.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1), "Pixel aspect ratio");
				check(type->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive), "Progressive video");
				check(type->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709), "BT.709 primaries");
				check(type->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_sRGB), "sRGB transfer function");
				check(type->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709), "BT.709 matrix");
				check(type->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235), "Limited range");
				return type;
			}

			void verify() const
			{
				ComPtr<IMFSourceReader> reader;
				check(::MFCreateSourceReaderFromURL(m_path.c_str(), nullptr, &reader), "Reopen MP4");
				ComPtr<IMFMediaType> type;
				check(reader->GetNativeMediaType(0, 0, &type), "GetNativeMediaType");
				GUID major{}, subtype{};
				UINT32 width = 0, height = 0;
				check(type->GetMajorType(&major), "GetMajorType");
				check(type->GetGUID(MF_MT_SUBTYPE, &subtype), "Read video subtype");
				check(::MFGetAttributeSize(type.Get(), MF_MT_FRAME_SIZE, &width, &height), "Read frame size");
				if ((major != MFMediaType_Video) || (subtype != MFVideoFormat_H264)) { fail("Expected H.264 video"); }
				if ((width != static_cast<UINT32>(m_width)) || (height != static_cast<UINT32>(m_height))) { fail("Incorrect MP4 dimensions"); }

				ComPtr<IMFMediaType> extra;
				const HRESULT hr = reader->GetNativeMediaType(1, 0, &extra);
				if (hr != MF_E_INVALIDSTREAMNUMBER) { fail("Expected a single MP4 track", hr); }

				// Read compressed samples in presentation order. Reject gaps, new streams
				// and media type changes even if the final frame count still matches.
				check(reader->SetCurrentMediaType(0, nullptr, type.Get()), "Select compressed H.264");
				int32 index = 0;
				int64 previous = -1;
				for (;;)
				{
					ComPtr<IMFSample> sample;
					DWORD flags = 0;
					LONGLONG time = 0;
					check(reader->ReadSample(0, 0, nullptr, &flags, &time, &sample), "ReadSample", index);
					if (flags & ~MF_SOURCE_READERF_ENDOFSTREAM) { fail("ReadSample reported a stream error, gap or change", S_OK, index); }
					if (sample)
					{
						if (index >= m_count) { fail("Unexpected extra MP4 sample", S_OK, index); }
						DWORD bytes = 0;
						LONGLONG duration = 0;
						check(sample->GetTotalLength(&bytes), "GetTotalLength", index);
						check(sample->GetSampleDuration(&duration), "GetSampleDuration", index);
						if (not bytes) { fail("Empty H.264 sample", S_OK, index); }

						// The source reader rounds timestamps and durations to 100 ns independently.
						const int64 start = timestamp(index);
						const int64 length = (timestamp(index + 1LL) - start);
						if ((time <= previous) || (time < start - 1) || (start + 1 < time)
							|| (duration <= 0) || (duration < length - 1) || (length + 1 < duration))
						{
							fail("Incorrect MP4 sample order, timestamp or duration", S_OK, index);
						}
						previous = time;
						++index;
					}
					if (flags & MF_SOURCE_READERF_ENDOFSTREAM) { break; }
					if (not sample) { fail("Missing H.264 sample", S_OK, index); }
				}
				if (index != m_count) { fail("Incomplete MP4 recording", S_OK, index); }
			}
		};

		std::unique_ptr<IAutomationVideoWriter> CreateWriter(const std::string& path, const int32 width, const int32 height, const int32 fps)
		{
			auto writer = std::make_unique<VideoWriter>(path, width, height, fps);
			writer->open();
			return writer;
		}

		const bool Registered = (Internal::RegisterAutomationVideoWriter(&CreateWriter), true);
	}
}
