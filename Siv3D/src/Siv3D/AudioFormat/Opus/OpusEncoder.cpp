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

# include <Siv3D/AudioFormat/OpusEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include "../ClampSample.hpp"
# include <opusenc.h>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static constexpr opus_int32 GetBitrate(const OpusQuality quality) noexcept
		{
			switch (quality)
			{
			case OpusQuality::Low:
				return 64'000;
			case OpusQuality::Medium:
				return 96'000;
			case OpusQuality::High:
				return 128'000;
			default:
				return 0;
			}
		}

		static int WritePage(void* data, const unsigned char* src, const opus_int32 bytes) noexcept
		{
			try
			{
				auto& writer = *static_cast<IWriter*>(data);
				return ((writer.write(src, bytes) == bytes) ? 0 : 1);
			}
			catch (...)
			{
				// C のコールバックから例外を送出しない。
				return 1;
			}
		}

		static int CloseStream(void*) noexcept
		{
			// libopusenc は破棄時にもこの関数を呼ぶ。Writer は呼び出し側が所有する。
			return 0;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView OpusEncoder::name() const noexcept
	{
		return U"Opus"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat OpusEncoder::audioFormat() const noexcept
	{
		return AudioFormat::Opus;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> OpusEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"opus" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool OpusEncoder::save(const Wave& wave, const FilePathView path) const
	{
		return save(wave, path, OpusQuality::High);
	}

	bool OpusEncoder::save(const Wave& wave, const FilePathView path, const OpusQuality quality) const
	{
		if ((not wave) || (GetBitrate(quality) == 0))
		{
			return false;
		}

		BinaryFileWriter writer{ path };
		if (not writer)
		{
			return false;
		}

		const bool encoded = encode(wave, writer, quality);
		const bool closed = writer.close();
		return (encoded && closed);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool OpusEncoder::encode(const Wave& wave, IWriter& writer) const
	{
		return encode(wave, writer, OpusQuality::High);
	}

	bool OpusEncoder::encode(const Wave& wave, IWriter& writer, const OpusQuality quality) const
	{
		const opus_int32 bitrate = GetBitrate(quality);
		if ((not wave) || (bitrate == 0) || (not writer.isOpen()))
		{
			return false;
		}

		OggOpusComments* const comments = ::ope_comments_create();
		if (not comments)
		{
			return false;
		}

		// 入力の周波数を渡し、必要な場合だけ libopusenc が連続して 48 kHz に変換する。
		static constexpr OpusEncCallbacks Callbacks{ WritePage, CloseStream };
		OggOpusEnc* const encoder = ::ope_encoder_create_callbacks(&Callbacks, &writer, comments,
			static_cast<opus_int32>(wave.sampleRate()), 2, 0, nullptr);
		::ope_comments_destroy(comments);
		if (not encoder)
		{
			return false;
		}
		const ScopeExit cleanup{ [&] { ::ope_encoder_destroy(encoder); } };

		// 単一ストリームの通し番号を明示し、libopusenc による rand() の消費を避ける。
		if ((::ope_encoder_ctl(encoder, OPE_SET_SERIALNO(0)) != OPE_OK)
			|| (::ope_encoder_ctl(encoder, OPE_SET_COMMENT_PADDING(0)) != OPE_OK)
			|| (::ope_encoder_ctl(encoder, OPUS_SET_BITRATE(bitrate)) != OPE_OK)
			|| (::ope_encoder_ctl(encoder, OPUS_SET_VBR(1)) != OPE_OK)
			|| (::ope_encoder_ctl(encoder, OPUS_SET_VBR_CONSTRAINT(0)) != OPE_OK))
		{
			return false;
		}

		constexpr size_t ChunkFrames = 4096;
		auto pcm = std::make_unique_for_overwrite<float[]>(Min(wave.size(), ChunkFrames) * 2);
		for (size_t offset = 0; offset < wave.size();)
		{
			const size_t frames = Min(ChunkFrames, (wave.size() - offset));
			const StereoSampleFloat32* const src = (wave.data() + offset);
			for (size_t i = 0; i < frames; ++i)
			{
				pcm[i * 2] = detail::ClampSample(src[i].left);
				pcm[i * 2 + 1] = detail::ClampSample(src[i].right);
			}

			if (::ope_encoder_write_float(encoder, pcm.get(), static_cast<int32>(frames)) != OPE_OK)
			{
				return false;
			}
			offset += frames;
		}

		return (::ope_encoder_drain(encoder) == OPE_OK);
	}

	Blob OpusEncoder::encode(const Wave& wave) const
	{
		return encode(wave, OpusQuality::High);
	}

	Blob OpusEncoder::encode(const Wave& wave, const OpusQuality quality) const
	{
		MemoryWriter writer;
		if (not encode(wave, writer, quality))
		{
			return{};
		}

		return writer.extractBlob();
	}
}
