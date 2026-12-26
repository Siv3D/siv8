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

# include <Siv3D/AudioFormat/OggVorbisEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include "../ClampSample.hpp"
# include <ogg/ogg.h>
# include <vorbis/codec.h>
# include <vorbis/vorbisenc.h>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static constexpr float GetQuality(const OggVorbisQuality quality) noexcept
		{
			switch (quality)
			{
			case OggVorbisQuality::Low:
				return 0.1f;
			case OggVorbisQuality::Medium:
				return 0.4f;
			case OggVorbisQuality::High:
				return 0.6f;
			default:
				return -1.0f;
			}
		}

		[[nodiscard]]
		static bool CanEncode(const Wave& wave, const OggVorbisQuality quality) noexcept
		{
			return (wave && (wave.sampleRate() <= 200'000) && (0.0f <= GetQuality(quality)));
		}

		[[nodiscard]]
		static bool WritePages(ogg_stream_state& stream, IWriter& writer, const bool flush)
		{
			ogg_page page{};
			while (flush ? ogg_stream_flush(&stream, &page) : ogg_stream_pageout(&stream, &page))
			{
				if ((writer.write(page.header, page.header_len) != page.header_len)
					|| (writer.write(page.body, page.body_len) != page.body_len))
				{
					return false;
				}
			}

			return true;
		}

		[[nodiscard]]
		static bool WriteHeaders(vorbis_dsp_state& dsp, ogg_stream_state& stream, IWriter& writer)
		{
			vorbis_comment comment{};
			vorbis_comment_init(&comment);
			const ScopeExit cleanup{ [&] { vorbis_comment_clear(&comment); } };
			ogg_packet identification{}, comments{}, setup{};
			// 先頭の識別パケットは単独ページになり、音声パケットはヘッダと別のページから始まる。
			return ((vorbis_analysis_headerout(&dsp, &comment, &identification, &comments, &setup) == 0)
				&& (ogg_stream_packetin(&stream, &identification) == 0)
				&& (ogg_stream_packetin(&stream, &comments) == 0)
				&& (ogg_stream_packetin(&stream, &setup) == 0)
				&& WritePages(stream, writer, true));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView OggVorbisEncoder::name() const noexcept
	{
		return U"OggVorbis"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	audioFormat
	//
	////////////////////////////////////////////////////////////////

	AudioFormat OggVorbisEncoder::audioFormat() const noexcept
	{
		return AudioFormat::OggVorbis;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> OggVorbisEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 1> Extensions = { U"ogg" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool OggVorbisEncoder::save(const Wave& wave, const FilePathView path) const
	{
		return save(wave, path, OggVorbisQuality::High);
	}

	bool OggVorbisEncoder::save(const Wave& wave, const FilePathView path, const OggVorbisQuality quality) const
	{
		if (not CanEncode(wave, quality))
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

	bool OggVorbisEncoder::encode(const Wave& wave, IWriter& writer) const
	{
		return encode(wave, writer, OggVorbisQuality::High);
	}

	bool OggVorbisEncoder::encode(const Wave& wave, IWriter& writer, const OggVorbisQuality quality) const
	{
		if ((not CanEncode(wave, quality)) || (not writer.isOpen()))
		{
			return false;
		}

		vorbis_info info{};
		vorbis_dsp_state dsp{};
		vorbis_block block{};
		ogg_stream_state stream{};
		vorbis_info_init(&info);
		const ScopeExit cleanup{ [&]
		{
			ogg_stream_clear(&stream);
			vorbis_block_clear(&block);
			vorbis_dsp_clear(&dsp);
			vorbis_info_clear(&info);
		} };

		if ((vorbis_encode_init_vbr(&info, 2, static_cast<long>(wave.sampleRate()), GetQuality(quality)) != 0)
			|| (vorbis_analysis_init(&dsp, &info) != 0) || (vorbis_block_init(&dsp, &block) != 0)
			|| (ogg_stream_init(&stream, 0) != 0) || (not WriteHeaders(dsp, stream, writer)))
		{
			return false;
		}

		constexpr size_t ChunkFrames = 4096;
		for (size_t offset = 0;;)
		{
			const int32 frames = static_cast<int32>(Min(ChunkFrames, (wave.size() - offset)));
			if (frames > 0)
			{
				float** const pcm = vorbis_analysis_buffer(&dsp, frames);
				if (not pcm)
				{
					return false;
				}

				const StereoSampleFloat32* const src = (wave.data() + offset);
				for (int32 i = 0; i < frames; ++i)
				{
					pcm[0][i] = detail::ClampSample(src[i].left);
					pcm[1][i] = detail::ClampSample(src[i].right);
				}
				offset += static_cast<size_t>(frames);
			}

			// 0 フレームで入力の終端を通知し、最後のページまで書き出す。
			if (vorbis_analysis_wrote(&dsp, frames) != 0)
			{
				return false;
			}

			int32 result;
			while ((result = vorbis_analysis_blockout(&dsp, &block)) == 1)
			{
				ogg_packet packet{};
				if ((vorbis_analysis(&block, &packet) != 0) || (ogg_stream_packetin(&stream, &packet) != 0)
					|| (not WritePages(stream, writer, false)))
				{
					return false;
				}
			}

			if ((result < 0) || (frames == 0))
			{
				return ((result == 0) && ogg_stream_eos(&stream));
			}
		}
	}

	Blob OggVorbisEncoder::encode(const Wave& wave) const
	{
		return encode(wave, OggVorbisQuality::High);
	}

	Blob OggVorbisEncoder::encode(const Wave& wave, const OggVorbisQuality quality) const
	{
		MemoryWriter writer;
		if (not encode(wave, writer, quality))
		{
			return{};
		}

		return writer.extractBlob();
	}
}
