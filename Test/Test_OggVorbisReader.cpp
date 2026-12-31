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

# include "CodecIOTest.hpp"
# include <Siv3D/AudioFormat/OggVorbis/OggVorbisReader.hpp>
# include <cstring>
# include <string>
# include <vorbis/vorbisenc.h>

namespace
{
	using VorbisReader = s3d::detail::OggVorbisReader;
	using Status = s3d::detail::AudioReadStatus;

	Blob MakeVorbis(const size_t frames)
	{
		// Deterministic uncorrelated samples keep long files larger than the Ogg read-ahead.
		uint32 state = 12345;
		const auto sample = [&]
		{
			state = (state * 1664525u + 1013904223u);
			return (static_cast<float>(state >> 16) / 65536.0f - 0.5f);
		};
		Wave wave{ frames, Arg::sampleRate = 44100 };
		for (auto& frame : wave)
		{
			const float left = sample();
			frame.set(left, sample());
		}

		return wave.encodeOggVorbis();
	}

	// The engine encoder writes stereo. Create mono with a comment packet spanning pages.
	Blob MakeContinuedMono(const bool omitEndFlag = false, const bool continuedAudio = false, const int32 frames = 1234)
	{
		vorbis_info info{};
		vorbis_comment comment{};
		vorbis_dsp_state dsp{};
		vorbis_block block{};
		ogg_stream_state stream{};
		vorbis_info_init(&info);
		vorbis_comment_init(&comment);
		const ScopeExit cleanup{ [&]
		{
			ogg_stream_clear(&stream);
			vorbis_block_clear(&block);
			vorbis_dsp_clear(&dsp);
			vorbis_comment_clear(&comment);
			vorbis_info_clear(&info);
		} };

		REQUIRE(vorbis_encode_init_vbr(&info, 1, 48000, 0.4f) == 0);
		REQUIRE(vorbis_analysis_init(&dsp, &info) == 0);
		REQUIRE(vorbis_block_init(&dsp, &block) == 0);
		REQUIRE(ogg_stream_init(&stream, 1) == 0);
		std::string text = ("COMMENT=" + std::string(70000, 'x'));
		vorbis_comment_add(&comment, text.data());
		ogg_packet id{}, tags{}, setup{};
		REQUIRE(vorbis_analysis_headerout(&dsp, &comment, &id, &tags, &setup) == 0);
		REQUIRE(ogg_stream_packetin(&stream, &id) == 0);
		REQUIRE(ogg_stream_packetin(&stream, &tags) == 0);
		REQUIRE(ogg_stream_packetin(&stream, &setup) == 0);
		Blob bytes;
		const auto flush = [&]
		{
			ogg_page page{};
			while (ogg_stream_flush(&stream, &page))
			{
				if (omitEndFlag && ogg_page_eos(&page))
				{
					page.header[5] &= 0xFB;
					ogg_page_checksum_set(&page);
				}

				bytes.append(page.header, static_cast<size_t>(page.header_len));
				bytes.append(page.body, static_cast<size_t>(page.body_len));
			}
		};
		flush();

		float** const pcm = vorbis_analysis_buffer(&dsp, frames);
		REQUIRE(pcm);
		std::fill_n(pcm[0], frames, 0.0f);
		for (int32 i = 512; i < frames; i += 1024)
		{
			pcm[0][i] = 0.75f;
		}
		REQUIRE(vorbis_analysis_wrote(&dsp, frames) == 0);
		REQUIRE(vorbis_analysis_wrote(&dsp, 0) == 0);
		while (vorbis_analysis_blockout(&dsp, &block) == 1)
		{
			ogg_packet packet{};
			REQUIRE(vorbis_analysis(&block, &packet) == 0);
			// Padding beyond the encoded block forces audio packets across Ogg page boundaries.
			Array<uint8> padded;
			if (continuedAudio)
			{
				// 最後は継続ページも最大長に近づける。パディング内にも同期パターンを入れる。
				if (packet.e_o_s)
				{
					flush();
				}
				padded.resize(packet.e_o_s ? (2 * 255 * 255 - 1) : 70'000);
				REQUIRE(packet.bytes <= (padded.ssize() - 64));
				std::copy_n(packet.packet, packet.bytes, padded.data());
				std::memcpy((padded.data() + padded.size() - 64), "OggS", 4);
				packet.packet = padded.data();
				packet.bytes = static_cast<long>(padded.size());
			}
			REQUIRE(ogg_stream_packetin(&stream, &packet) == 0);
		}
		flush();
		REQUIRE(ogg_stream_eos(&stream));
		return bytes;
	}

	void CheckSeek(VorbisReader& reader, const Wave& expected, const size_t start, Wave& dst)
	{
		CAPTURE(start);
		REQUIRE(reader.seekFrame(start));
		CHECK(reader.positionFrames() == start);
		const auto result = reader.readFrames(dst);
		const size_t count = Min(dst.size(), (expected.size() - start));
		REQUIRE(result.frames == count);
		CHECK(result.status == ((start + count == expected.size()) ? Status::End : Status::Data));
		CHECK(std::ranges::equal(dst.head_span(count), expected.subspan(start, count)));
		CHECK(reader.positionFrames() == (start + count));
	}
}

TEST_CASE("OggVorbisReader.partitioned_decode")
{
	for (const size_t frames : { 1u, 127u, 8195u, 96017u })
	{
		CAPTURE(frames);
		const Blob bytes = MakeVorbis(frames);
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.size() == frames);

		Blob file{ 7 };
		file.append(bytes);
		auto input = std::make_unique<Test::ChunkedReader>(file, file.ssize());
		REQUIRE(input->setPos(7) == 7);
		auto opened = VorbisReader::Open(std::move(input));
		REQUIRE(opened);
		CHECK(opened->info().audioFormat == AudioFormat::OggVorbis);
		CHECK(opened->info().channels == 2);
		CHECK(opened->info().sampleRate == 44100);
		CHECK_FALSE(opened->info().frameCount);
		const auto empty = opened->readFrames({});
		CHECK(empty.frames == 0);
		CHECK(empty.status == Status::Data);
		CHECK(opened->positionFrames() == 0);

		Wave output{ frames };
		const auto first = opened->readFrames(output.head_span(1));
		REQUIRE(first.frames == 1);
		CHECK(first.status == ((frames == 1) ? Status::End : Status::Data));
		auto reader = std::move(*opened);
		constexpr size_t Sizes[] = { 1, 37, 127, 4097, 257, 1024 };
		size_t pos = 1;
		for (size_t i = 0; pos < frames; ++i)
		{
			const size_t count = Min(Sizes[i % std::size(Sizes)], (frames - pos));
			const auto result = reader.readFrames(output.subspan(pos, count));
			REQUIRE(result.frames == count);
			pos += count;
			CHECK(reader.positionFrames() == pos);
			CHECK(result.status == ((pos == frames) ? Status::End : Status::Data));
		}
		CHECK(std::ranges::equal(output, expected));
		const auto end = reader.readFrames(output);
		CHECK(end.status == Status::End);
		CHECK(end.frames == 0);
		CHECK(std::ranges::equal(output, expected));

		REQUIRE(reader.rewind());
		CHECK(reader.positionFrames() == 0);
		const size_t prefix = (frames / 2);
		REQUIRE(reader.readFrames(output.head_span(prefix)).frames == prefix);
		const Wave tail = reader.readRemaining();
		CHECK(tail.sampleRate() == expected.sampleRate());
		CHECK(std::ranges::equal(tail, expected.subspan(prefix)));
		CHECK(reader.positionFrames() == frames);
	}
}

TEST_CASE("OggVorbisReader.mono_continued_header_and_rewind")
{
	auto stream = VorbisReader::Open(std::make_unique<MemoryReader>(MakeContinuedMono()));
	REQUIRE(stream);
	CHECK(stream->info().channels == 1);
	Wave output{ 1240 };
	output.fill(StereoSampleFloat32{ 2.0f, -2.0f });
	REQUIRE(stream->readFrames(output.head_span(17)).frames == 17);
	REQUIRE(stream->rewind());
	const auto result = stream->readFrames(output.subspan(1));
	REQUIRE(result.frames == 1234);
	CHECK(result.status == Status::End);
	CHECK(stream->positionFrames() == 1234);
	CHECK(output[1235] == StereoSampleFloat32{ 2.0f, -2.0f });
	CHECK(output[513].left > 0.1f);
	CHECK(std::ranges::all_of(output.subspan(1, 1234), [](auto s) { return (s.left == s.right); }));
}

TEST_CASE("OggVorbisReader.streaming_length_and_first_pcm")
{
	for (const size_t frames : { 1u, 127u, 128u, 129u, 8195u, 96017u })
	{
		CAPTURE(frames);
		const Blob bytes = MakeVorbis(frames);
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.size() == frames);

		// 短い最終ページの切り詰め、途中から始まる入力、分割読み取りを含めて全復号と比較する。
		Blob file{ 7 };
		file.append(bytes);
		auto input = std::make_unique<Test::ChunkedReader>(file, file.ssize());
		REQUIRE(input->setPos(7) == 7);
		auto reader = VorbisReader::OpenForStreaming(std::move(input));
		REQUIRE(reader);
		CHECK(reader->info().frameCount == frames);
		CHECK(reader->positionFrames() == 0);
		CHECK(std::ranges::equal(reader->readRemaining(), expected));
		REQUIRE(reader->rewind());
		CHECK(reader->info().frameCount == frames);
		Wave dst{ 3 };
		CheckSeek(*reader, expected, frames - 1, dst);
	}
	CHECK_FALSE(VorbisReader::OpenForStreaming(nullptr));
}

TEST_CASE("OggVorbisReader.exact_frame_seek")
{
	const Blob bytes = MakeVorbis(8195);
	const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(expected.size() == 8195);
	auto reader = VorbisReader::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize()));
	REQUIRE(reader);
	Wave dst{ 129 };
	for (const size_t start : { 1001u, 1001u, 8195u, 8194u, 1u, 0u, 4095u })
	{
		CheckSeek(*reader, expected, start, dst);
	}
	CHECK_FALSE(reader->seekFrame(8196));
	CHECK(reader->positionFrames() == expected.size());
	CHECK(reader->readFrames(dst).status == Status::End);
	CHECK(reader->seekFrame(0));
}

TEST_CASE("OggVorbisReader.long_seek_across_audio_pages")
{
	constexpr size_t Frames = 441'017;
	static const Blob bytes = MakeVorbis(Frames);
	REQUIRE(bytes);

	// 実際のページ境界を使う。入力を一度に渡し、各ページの参照を最後まで保つ。
	ogg_sync_state sync{};
	REQUIRE(ogg_sync_init(&sync) == 0);
	const ScopeExit cleanup{ [&] { ogg_sync_clear(&sync); } };
	const auto size = static_cast<long>(bytes.size());
	char* const data = ogg_sync_buffer(&sync, size);
	REQUIRE(data);
	std::memcpy(data, bytes.data(), bytes.size());
	REQUIRE(ogg_sync_wrote(&sync, size) == 0);
	Array<ogg_page> pages;
	ogg_page page{};
	while (ogg_sync_pageout(&sync, &page) == 1)
	{
		if (0 < ogg_page_granulepos(&page))
		{
			pages.push_back(page);
		}
	}
	REQUIRE(pages.size() > 8);
	auto& middle = pages[pages.size() / 2];
	const auto boundary = static_cast<size_t>(ogg_page_granulepos(&middle));
	constexpr size_t Tail = (Frames - 1793);
	REQUIRE((boundary + 4096) < Tail);

	const auto reject = [&]
	{
		// 全長の取得では検査しない中間ページの破損は、実際に読み飛ばすときに検出する。
		auto reader = VorbisReader::OpenForStreaming(std::make_unique<MemoryViewReader>(data, bytes.size()));
		REQUIRE(reader);
		CHECK(reader->info().frameCount == Frames);
		CHECK_FALSE(reader->seekFrame(Tail));
		CHECK(reader->readFrames({}).status == Status::Error);
		CHECK_FALSE(reader->seekFrame(0));
	};
	SECTION("Only read the beginning and the end on open")
	{
		class BoundedReader final : public MemoryViewReader
		{
		public:

			using MemoryViewReader::MemoryViewReader;
			using MemoryViewReader::read;

			int64 read(void* dst, const int64 count) override
			{
				if ((32 * 1024 < (getPos() + count)) && (getPos() < (size() - 65536)))
				{
					return 0;
				}
				total += count;
				return MemoryViewReader::read(dst, count);
			}

			int64 total = 0;
		};

		REQUIRE(bytes.size() > 128 * 1024);
		auto input = std::make_unique<BoundedReader>(data, bytes.size());
		auto* const observed = input.get();
		auto reader = VorbisReader::OpenForStreaming(std::move(input));
		REQUIRE(reader);
		const int64 total = observed->total;
		CHECK(total <= (32 * 1024 + 65536));
		CHECK(reader->info().frameCount == Frames);
		CHECK(observed->total == total);
	}
	SECTION("The tail and the previous read position must both be reachable")
	{
		class FailingReader final : public MemoryViewReader
		{
		public:

			using MemoryViewReader::MemoryViewReader;

			int64 setPos(const int64 pos) override
			{
				return ((failForward == (getPos() < pos)) ? getPos() : MemoryViewReader::setPos(pos));
			}

			bool failForward = true;
		};

		for (const bool forward : { true, false })
		{
			CAPTURE(forward);
			auto input = std::make_unique<FailingReader>(data, bytes.size());
			input->failForward = forward;
			CHECK_FALSE(VorbisReader::OpenForStreaming(std::move(input)));
		}
	}
	SECTION("Invalid first audio packet")
	{
		auto& first = pages.front();
		REQUIRE(first.body_len > 0);
		first.body[0] |= 1;
		ogg_page_checksum_set(&first);
		CHECK_FALSE(VorbisReader::OpenForStreaming(std::make_unique<MemoryViewReader>(data, bytes.size())));
	}
	SECTION("Invalid final page or impossible granule")
	{
		auto& last = pages.back();
		REQUIRE(ogg_page_eos(&last));
		SECTION("Foreign serial number")
		{
			last.header[14] ^= 1;
		}
		SECTION("Missing end flag")
		{
			last.header[5] &= 0xFB;
		}
		SECTION("Final granule before the first audio page")
		{
			std::memset(last.header + 6, 0, 8);
		}
		SECTION("Unknown final granule")
		{
			std::memset(last.header + 6, 0xFF, 8);
		}
		ogg_page_checksum_set(&last);
		CHECK_FALSE(VorbisReader::OpenForStreaming(std::make_unique<MemoryViewReader>(data, bytes.size())));
	}
	SECTION("The actual output must reach the declared end")
	{
		auto& last = pages.back();
		last.header[10] = 1;
		ogg_page_checksum_set(&last);
		auto reader = VorbisReader::OpenForStreaming(std::make_unique<MemoryViewReader>(data, bytes.size()));
		REQUIRE(reader);
		CHECK(reader->info().frameCount == ((uint64{ 1 } << 32) + Frames));
		CHECK(reader->readRemaining().isEmpty());
		CHECK(reader->readFrames({}).status == Status::Error);
	}
	SECTION("CRC error on a skipped page")
	{
		middle.header[22] ^= 1;
		reject();
	}
	SECTION("Discontinuity with a valid CRC")
	{
		middle.header[18] ^= 1;
		ogg_page_checksum_set(&middle);
		reject();
	}
	SECTION("Non-audio packet on a skipped page with a valid CRC")
	{
		const auto it = std::ranges::find_if(pages.begin() + (pages.ssize() / 2), pages.end(), [](ogg_page& p)
		{
			return ((not ogg_page_continued(&p)) && (not ogg_page_eos(&p)) && (0 < p.body_len));
		});
		REQUIRE(it != pages.end());
		it->body[0] |= 1;
		ogg_page_checksum_set(&*it);
		reject();
	}
	SECTION("Read or redirect at a worker batch boundary")
	{
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ data, bytes.size() });
		REQUIRE(expected.size() == Frames);
		auto reader = VorbisReader::Open(std::make_unique<MemoryViewReader>(data, bytes.size()));
		REQUIRE(reader);
		REQUIRE(reader->seekFrame(boundary));
		Wave dst{ 127 };
		for (const size_t budget : { 2048u, 2051u, 4096u, 31u })
		{
			CAPTURE(budget);
			const uint64 before = reader->positionFrames();
			REQUIRE(reader->seekTowards(Tail, budget));
			const uint64 next = reader->positionFrames();
			REQUIRE(before < next);
			REQUIRE(next <= (before + budget));
			REQUIRE(reader->readFrames(dst).frames == dst.size());
			CHECK(std::ranges::equal(dst, expected.subspan(next, dst.size())));
		}
		REQUIRE(reader->seekTowards(Tail, 2048));
		CheckSeek(*reader, expected, boundary - 9, dst);
		REQUIRE(reader->seekTowards(Tail, 2048));
		REQUIRE(reader->rewind());
		CHECK(std::ranges::equal(reader->readRemaining(), expected));
	}
	SECTION("Initial trim")
	{
		for (auto& audio : pages)
		{
			const uint64 granule = static_cast<uint64>(ogg_page_granulepos(&audio) - 1);
			for (size_t i = 0; i < 8; ++i)
			{
				audio.header[6 + i] = static_cast<uint8>(granule >> (8 * i));
			}
			ogg_page_checksum_set(&audio);
		}
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ data, bytes.size() });
		REQUIRE(expected.size() == (Frames - 1));
		auto reader = VorbisReader::OpenForStreaming(std::make_unique<MemoryViewReader>(data, bytes.size()));
		REQUIRE(reader);
		CHECK(reader->info().frameCount == expected.size());
		CHECK(std::ranges::equal(reader->readRemaining(), expected));
	}
	SECTION("Page boundaries and final granule trim")
	{
		for (const bool shifted : { false, true })
		{
			CAPTURE(shifted);
			if (shifted)
			{
				// 各音声ページの granule を 2^32 だけ進め、復号フレーム数とは異なる起点を作る。
				for (auto& audio : pages)
				{
					audio.header[6 + 4] = 1;
					ogg_page_checksum_set(&audio);
				}
			}

			const Wave expected = AudioDecoder::Decode(MemoryViewReader{ data, bytes.size() });
			REQUIRE(expected.size() == Frames);
			Blob file{ 7 };
			file.append(data, bytes.size());
			auto input = std::make_unique<MemoryViewReader>(file.data(), file.size());
			REQUIRE(input->setPos(7) == 7);
			auto reader = VorbisReader::OpenForStreaming(std::move(input));
			REQUIRE(reader);
			CHECK(reader->info().frameCount == Frames);
			reader->setLoopStart(boundary);
			Wave dst{ 2051 };
			for (const size_t start : { Tail, (boundary - 1), boundary, (boundary + 1), Tail, Frames, (Frames - 1) })
			{
				CheckSeek(*reader, expected, start, dst);
			}
			REQUIRE(reader->seekFrame(boundary));
			CHECK(std::ranges::equal(reader->readRemaining(), expected.subspan(boundary)));
			CHECK_FALSE(reader->seekFrame(Frames + 1));
			CHECK(reader->positionFrames() == Frames);
		}
	}
}

TEST_CASE("OggVorbisReader.loop_checkpoint")
{
	class ObservedReader final : public MemoryViewReader
	{
	public:

		using MemoryViewReader::MemoryViewReader;

		int64 setPos(const int64 pos) override
		{
			lastSeek = pos;
			return MemoryViewReader::setPos(pos);
		}

		int64 lastSeek = -1;
	};

	const Blob bytes = MakeVorbis(96017);
	const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(expected.size() == 96017);
	Blob file{ 7 };
	file.append(bytes);
	auto source = std::make_unique<ObservedReader>(file.data(), file.size());
	auto* const input = source.get();
	REQUIRE(input->setPos(7) == 7);
	auto reader = VorbisReader::Open(std::move(source));
	REQUIRE(reader);
	constexpr size_t Start = 80123;
	SECTION("Preserve an explicit loop start across a longer seek")
	{
		reader->setLoopStart(Start);
		REQUIRE(reader->seekFrame(96017));
	}
	SECTION("Reuse a seek position without a loop marker")
	{
		REQUIRE(reader->seekFrame(Start));
		CHECK(input->lastSeek == 7);
		CHECK(std::ranges::equal(reader->readRemaining(), expected.subspan(Start)));
		// 走査済みのパケットから復元する。位置合わせの上限は復元地点から数える。
		REQUIRE(reader->seekTowards(Start, 0));
		CHECK(input->lastSeek > 16384);
		const uint64 restored = reader->positionFrames();
		REQUIRE(restored <= Start);
		REQUIRE(reader->seekTowards(Start, 17));
		const uint64 next = Min<uint64>(Start, (restored + 17));
		CHECK(reader->positionFrames() == next);
		CHECK(std::ranges::equal(reader->readRemaining(), expected.subspan(next)));
	}
	for (int32 pass = 0; pass < 3; ++pass)
	{
		REQUIRE(reader->seekFrame(Start));
		CHECK(input->lastSeek > 16384);
		CHECK(std::ranges::equal(reader->readRemaining(), expected.subspan(Start)));
		CHECK(reader->positionFrames() == expected.size());
	}

	// Re-validate the bookmarked page on every visit, even after a successful pass.
	REQUIRE(input->lastSeek > 16384);
	file.data()[input->lastSeek + 22] ^= Byte{ 1 };
	CHECK_FALSE(reader->seekFrame(Start));
	CHECK(reader->readFrames({}).status == Status::Error);
	CHECK_FALSE(reader->seekFrame(0));
}

TEST_CASE("OggVorbisReader.bounded_seek")
{
	const Blob bytes = MakeVorbis(8195);
	const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(expected.size() == 8195);
	auto reader = VorbisReader::Open(std::make_unique<MemoryReader>(bytes));
	REQUIRE(reader);
	// 通常再生で終端まで進み、シーク用の復元位置がない状態から巻き戻す。
	REQUIRE(reader->readRemaining().size() == expected.size());
	// 巻き戻し後も 1 回の読み飛ばし量を制限する。途中で移動先を変更できる。
	REQUIRE(reader->seekTowards(7801, 1024));
	CHECK(reader->positionFrames() == 1024);
	REQUIRE(reader->seekTowards(7801, 1024));
	CHECK(reader->positionFrames() == 2048);
	REQUIRE(reader->seekTowards(2301, 1024));
	CHECK(reader->positionFrames() == 2301);
	Wave dst{ 129 };
	REQUIRE(reader->readFrames(dst).frames == dst.size());
	CHECK(std::ranges::equal(dst, expected.subspan(2301, dst.size())));
	REQUIRE(reader->seekFrame(8192));
	CHECK_FALSE(reader->seekTowards(8196, 3));
	CHECK(reader->positionFrames() == 8195);
}

TEST_CASE("OggVorbisReader.seek_across_continued_audio_packets")
{
	constexpr int32 Frames = 8195;
	const Blob bytes = MakeContinuedMono(false, true, Frames);
	constexpr size_t LastPageSize = (27 + 255 + 255 * 255 - 1);
	REQUIRE(bytes.size() > LastPageSize);
	REQUIRE(std::memcmp((bytes.data() + bytes.size() - LastPageSize), "OggS", 4) == 0);
	const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(expected.size() == Frames);
	for (const size_t start : { 1u, 511u, 512u, 817u, 1233u, 7679u, 7680u, 8194u })
	{
		CAPTURE(start);
		auto reader = VorbisReader::OpenForStreaming(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()));
		REQUIRE(reader);
		CHECK(reader->info().frameCount == Frames);
		reader->setLoopStart(start);
		REQUIRE(reader->seekFrame(Frames));
		REQUIRE(reader->seekFrame(start));
		CHECK(std::ranges::equal(reader->readRemaining(), expected.subspan(start)));
	}
}

TEST_CASE("OggVorbisReader.bounded_input_and_late_failure")
{
	constexpr size_t Frames = 96017;
	static const Blob valid = MakeVorbis(Frames);
	REQUIRE(valid.size() > 32768);
	Blob bytes = valid;
	int64 stop = bytes.ssize();
	SECTION("Truncated read")
	{
		--stop;
		CHECK_FALSE(VorbisReader::OpenForStreaming(std::make_unique<Test::ChunkedReader>(bytes, stop)));
	}
	SECTION("Invalid final page CRC")
	{
		bytes.data()[bytes.size() - 1] ^= Byte{ 1 };
		CHECK_FALSE(VorbisReader::OpenForStreaming(std::make_unique<Test::ChunkedReader>(bytes, stop)));
	}
	SECTION("Chained streams")
	{
		bytes.append(valid);
		stop = bytes.ssize();
		// 同じシリアル番号の連結は、途中の EOS を読み取った時点で拒否する。
		auto stream = VorbisReader::OpenForStreaming(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()));
		REQUIRE(stream);
		CHECK(stream->readRemaining().isEmpty());
		CHECK(stream->readFrames({}).status == Status::Error);
	}

	auto source = std::make_unique<Test::ChunkedReader>(bytes, stop);
	const auto* const input = source.get();
	auto reader = VorbisReader::Open(std::move(source));
	REQUIRE(reader);
	Wave dst{ Frames };
	REQUIRE(reader->readFrames(dst.head_span(17)).frames == 17);
	CHECK(input->getPos() < valid.ssize());
	CHECK(reader->positionFrames() == 17);

	// Even if the call has already written some PCM, the whole failed call is invalid.
	const auto result = reader->readFrames(dst);
	CHECK(result.status == Status::Error);
	CHECK(result.frames == 0);
	CHECK(reader->positionFrames() == 17);
	CHECK(reader->readFrames(dst).status == Status::Error);
	CHECK_FALSE(reader->rewind());
	CHECK(reader->readRemaining().isEmpty());
	CHECK(OggVorbisDecoder{}.decode(std::make_unique<Test::ChunkedReader>(bytes, stop)).isEmpty());
}

TEST_CASE("OggVorbisReader.missing_end_flag")
{
	auto reader = VorbisReader::Open(std::make_unique<MemoryReader>(MakeContinuedMono(true)));
	REQUIRE(reader);
	Wave dst{ 4096 };
	REQUIRE(reader->readFrames(dst.head_span(1)).frames == 1);
	const auto result = reader->readFrames(dst);
	CHECK(result.status == Status::Error);
	CHECK(result.frames == 0);
	CHECK(reader->positionFrames() == 1);
}

TEST_CASE("OggVorbisReader.failed_rewind")
{
	class ForwardReader final : public MemoryViewReader
	{
	public:

		using MemoryViewReader::MemoryViewReader;

		int64 setPos(int64) override
		{
			return getPos();
		}
	};

	const Blob bytes = MakeVorbis(257);
	auto reader = VorbisReader::Open(std::make_unique<ForwardReader>(bytes.data(), bytes.size()));
	REQUIRE(reader);
	StereoSampleFloat32 dst[1]{};
	REQUIRE(reader->readFrames(dst).frames == 1);
	CHECK_FALSE(reader->rewind());
	CHECK(reader->positionFrames() == 1);
	CHECK(reader->readFrames(dst).status == Status::Error);
}

TEST_CASE("OggVorbisReader.invalid_headers")
{
	CHECK_FALSE(VorbisReader::Open(nullptr));
	CHECK_FALSE(VorbisReader::Open(std::make_unique<MemoryViewReader>()));
	CHECK_FALSE(VorbisReader::Open(std::make_unique<MemoryReader>(Wave{ 128 }.encodeOpus())));

	const Blob bytes = MakeVorbis(1);
	REQUIRE(bytes.size() > 58);
	Test::ChunkedReader input{ bytes, 58 };
	CHECK(OggVorbisDecoder{}.getAudioInfo(input));
	CHECK(input.getPos() == 0);
	CHECK_FALSE(VorbisReader::Open(std::make_unique<Test::ChunkedReader>(bytes, 58)));
}
