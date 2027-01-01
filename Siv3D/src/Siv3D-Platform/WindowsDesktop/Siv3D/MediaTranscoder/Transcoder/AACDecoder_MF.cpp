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

# include <Siv3D/AudioFormat/AAC/AACReader.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Wave.hpp>
# include "MFCommon.hpp"
# include <Siv3D/Windows/ComPtr.hpp>
# include <mfidl.h>
# include <mfreadwrite.h>
# include <mmreg.h>
# include <wrl/implements.h>
# include <wrl/wrappers/corewrappers.h>
# include <algorithm>
# include <cstring>
# include <limits>

namespace s3d::detail
{
	namespace
	{
		namespace WRL = Microsoft::WRL;
		static constexpr DWORD AllStreams = static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS);
		static constexpr DWORD AudioStream = static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM);

		// 同期 Source Reader でも、バイトストリームは別スレッドから読まれる。
		class AACStream : public WRL::RuntimeClass<WRL::RuntimeClassFlags<WRL::ClassicCom>,
			WRL::ChainInterfaces<IStream, ISequentialStream>>
		{
		public:

			explicit AACStream(AACInput& input) noexcept
				: m_input{ &input }
				, m_size{ input.size() } {}

			// 実行中の読み込みを待ち、後続のコールバックから借用中の Reader を切り離す。
			void disconnect() noexcept
			{
				const auto lock = m_lock.LockExclusive();
				m_input = nullptr;
			}

			STDMETHODIMP Read(void* dst, ULONG bytes, ULONG* read) noexcept override
			{
				if (read)
				{
					*read = 0;
				}

				if (bytes && (not dst))
				{
					return STG_E_INVALIDPOINTER;
				}

				const auto lock = m_lock.LockExclusive();
				const ULONG count = static_cast<ULONG>(std::clamp<int64>((m_size - m_pos), 0, bytes));
				if ((not m_input) || (count && (not m_input->readAt(m_pos, dst, count))))
				{
					return STG_E_READFAULT;
				}

				m_pos += count;
				if (read)
				{
					*read = count;
				}
				return ((count == bytes) ? S_OK : S_FALSE);
			}

			STDMETHODIMP Seek(LARGE_INTEGER delta, DWORD origin, ULARGE_INTEGER* pos) noexcept override
			{
				const auto lock = m_lock.LockExclusive();
				int64 base = 0;
				switch (origin)
				{
				case STREAM_SEEK_SET: break;
				case STREAM_SEEK_CUR: base = m_pos; break;
				case STREAM_SEEK_END: base = m_size; break;
				default: return STG_E_INVALIDFUNCTION;
				}
				if ((delta.QuadPart < -base) || ((std::numeric_limits<int64>::max() - base) < delta.QuadPart))
				{
					return STG_E_INVALIDFUNCTION;
				}
				m_pos = (base + delta.QuadPart);
				if (pos)
				{
					pos->QuadPart = static_cast<ULONGLONG>(m_pos);
				}
				return S_OK;
			}

			STDMETHODIMP Stat(STATSTG* stat, DWORD) noexcept override
			{
				if (not stat)
				{
					return STG_E_INVALIDPOINTER;
				}
				*stat = {};
				stat->type = STGTY_STREAM;
				stat->cbSize.QuadPart = static_cast<ULONGLONG>(m_size);
				stat->grfMode = STGM_READ;
				return S_OK;
			}

			STDMETHODIMP Write(const void*, ULONG, ULONG*) override { return STG_E_ACCESSDENIED; }
			STDMETHODIMP SetSize(ULARGE_INTEGER) override { return STG_E_ACCESSDENIED; }
			STDMETHODIMP CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return E_NOTIMPL; }
			STDMETHODIMP Commit(DWORD) override { return E_NOTIMPL; }
			STDMETHODIMP Revert() override { return E_NOTIMPL; }
			STDMETHODIMP LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
			STDMETHODIMP UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
			STDMETHODIMP Clone(IStream**) override { return E_NOTIMPL; }

		private:

			WRL::Wrappers::SRWLock m_lock;
			AACInput* m_input;
			const int64 m_size;
			int64 m_pos = 0;
		};

		[[nodiscard]]
		static ComPtr<IMFSourceReader> OpenReader(IStream* stream, const bool adts)
		{
			// メモリ上のデータにも拡張子で適切なバイトストリームハンドラーを指定する。
			ComPtr<IMFByteStream> bytes;
			ComPtr<IMFSourceResolver> resolver;
			ComPtr<IUnknown> object;
			ComPtr<IMFMediaSource> source;
			MF_OBJECT_TYPE type{};
			if (FAILED(::MFCreateMFByteStreamOnStream(stream, bytes.GetAddressOf()))
				|| FAILED(::MFCreateSourceResolver(resolver.GetAddressOf()))
				|| FAILED(resolver->CreateObjectFromByteStream(bytes.Get(), (adts ? L"audio.aac" : L"audio.m4a"),
					MF_RESOLUTION_MEDIASOURCE, nullptr, &type, object.GetAddressOf()))
				|| (type != MF_OBJECT_MEDIASOURCE) || FAILED(object.As(&source)))
			{
				return{};
			}

			ComPtr<IMFSourceReader> reader;
			if (FAILED(::MFCreateSourceReaderFromMediaSource(source.Get(), nullptr, reader.GetAddressOf())))
			{
				source->Shutdown();
				return{};
			}
			return reader;
		}

		[[nodiscard]]
		static bool IsAACLC(IMFMediaType* type)
		{
			// MFAudioFormat_AAC の MF_MT_USER_DATA は HEAACWAVEINFO の wfx より後の
			// 部分に続いて AudioSpecificConfig が入る。先頭 5 bit が audioObjectType。
			BYTE* data = nullptr;
			UINT32 size = 0;
			if (FAILED(type->GetAllocatedBlob(MF_MT_USER_DATA, &data, &size)))
			{
				return false;
			}
			const ScopeExit freeData{ [data] { ::CoTaskMemFree(data); } };
			constexpr size_t Offset = (sizeof(HEAACWAVEINFO) - sizeof(WAVEFORMATEX));
			return (((Offset + 2) <= size) && ((data[Offset] >> 3) == 2));
		}

		[[nodiscard]]
		static bool MatchesOutput(IMFSourceReader* reader, const AudioInfo& info)
		{
			ComPtr<IMFMediaType> output;
			GUID subtype{};
			return (SUCCEEDED(reader->GetCurrentMediaType(AudioStream, output.GetAddressOf()))
				&& SUCCEEDED(output->GetGUID(MF_MT_SUBTYPE, &subtype)) && (subtype == MFAudioFormat_Float)
				&& (::MFGetAttributeUINT32(output.Get(), MF_MT_AUDIO_BITS_PER_SAMPLE, 0) == 32)
				&& (::MFGetAttributeUINT32(output.Get(), MF_MT_AUDIO_NUM_CHANNELS, 0) == info.channels)
				&& (::MFGetAttributeUINT32(output.Get(), MF_MT_AUDIO_SAMPLES_PER_SECOND, 0) == info.sampleRate));
		}

		[[nodiscard]]
		static bool ConfigureReader(IMFSourceReader* reader, const bool adts, AudioInfo& info)
		{
			ComPtr<IMFMediaType> native;
			GUID subtype{};
			if (FAILED(reader->SetStreamSelection(AllStreams, FALSE))
				|| FAILED(reader->SetStreamSelection(AudioStream, TRUE))
				|| FAILED(reader->GetNativeMediaType(AudioStream, 0, native.GetAddressOf()))
				|| FAILED(native->GetGUID(MF_MT_SUBTYPE, &subtype)) || (subtype != MFAudioFormat_AAC)
				|| ((not adts) && (not IsAACLC(native.Get()))))
			{
				return false;
			}

			info.audioFormat = AudioFormat::AAC;
			info.channels = ::MFGetAttributeUINT32(native.Get(), MF_MT_AUDIO_NUM_CHANNELS, 0);
			info.sampleRate = ::MFGetAttributeUINT32(native.Get(), MF_MT_AUDIO_SAMPLES_PER_SECOND, 0);
			if (((info.channels != 1) && (info.channels != 2))
				|| (info.sampleRate < Wave::MinSampleRate) || (Wave::MaxSampleRate < info.sampleRate))
			{
				return false;
			}

			// レートを省略すると、低レートの AAC-LC でも倍のレートの PCM が選ばれることがある。
			ComPtr<IMFMediaType> output;
			return (SUCCEEDED(::MFCreateMediaType(output.GetAddressOf()))
				&& SUCCEEDED(output->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio))
				&& SUCCEEDED(output->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_Float))
				&& SUCCEEDED(output->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, info.sampleRate))
				&& SUCCEEDED(reader->SetCurrentMediaType(AudioStream, nullptr, output.Get()))
				&& MatchesOutput(reader, info));
		}

		[[nodiscard]]
		static bool AppendSample(IMFSample* sample, const uint32 channels, Wave& wave)
		{
			ComPtr<IMFMediaBuffer> buffer;
			BYTE* data = nullptr;
			DWORD bytes = 0;
			if (FAILED(sample->ConvertToContiguousBuffer(buffer.GetAddressOf()))
				|| FAILED(buffer->Lock(&data, nullptr, &bytes)))
			{
				return false;
			}
			ScopeExit unlock{ [&] { buffer->Unlock(); } };
			const size_t frameBytes = (sizeof(float) * channels);
			if ((bytes % frameBytes) != 0)
			{
				return false;
			}

			const size_t frames = (bytes / frameBytes);
			const size_t offset = wave.size();
			wave.resize(offset + frames);
			if (channels == 1)
			{
				for (size_t i = 0; i < frames; ++i)
				{
					float mono;
					std::memcpy(&mono, (data + i * sizeof(float)), sizeof(float));
					wave[offset + i].set(mono);
				}
			}
			else if (frames)
			{
				static_assert(sizeof(StereoSampleFloat32) == (2 * sizeof(float)));
				std::memcpy((wave.data() + offset), data, bytes);
			}
			unlock.release();
			return SUCCEEDED(buffer->Unlock());
		}

		[[nodiscard]]
		static bool Decode(IMFSourceReader* reader, const AudioInfo& info, Wave& wave)
		{
			wave.setSampleRate(info.sampleRate);
			for (;;)
			{
				DWORD flags = 0;
				ComPtr<IMFSample> sample;
				if (FAILED(reader->ReadSample(AudioStream, 0, nullptr, &flags, nullptr, sample.GetAddressOf()))
					|| ((not sample) && (flags == 0))
					|| (flags & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_NATIVEMEDIATYPECHANGED))
					|| ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) && (not MatchesOutput(reader, info)))
					|| (sample && (not AppendSample(sample.Get(), info.channels, wave))))
				{
					return false;
				}

				if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
				{
					return (not wave.isEmpty());
				}
			}
		}
	}

	Optional<AudioInfo> ReadNativeAAC(AACInput& input, Wave* dst)
	{
		try
		{
			const AutoComMtaScope com;
			const auto stream = WRL::Make<AACStream>(input);
			if (not stream)
			{
				return none;
			}

			const ScopeExit detach{ [&] { stream->disconnect(); } };
			const auto reader = OpenReader(stream.Get(), input.isADTS());
			AudioInfo info;
			if ((not reader) || (not ConfigureReader(reader.Get(), input.isADTS(), info)))
			{
				return none;
			}
			if (dst && (not Decode(reader.Get(), info, *dst)))
			{
				return none;
			}
			return info;
		}
		catch (...)
		{
			return none;
		}
	}
}
