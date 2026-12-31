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

# include "AudioStreamTest.hpp"
# include <Siv3D/AudioFormat/MP3/MP3Reader.hpp>
# include <cstring>

namespace
{
	using Reader = s3d::detail::MP3Reader;
	using Status = s3d::detail::AudioReadStatus;

	constexpr size_t PacketBytes = 96;
	constexpr size_t PacketFrames = 1'152;
	constexpr size_t StereoTag = (4 + 32);

	Blob MakeMonoMP3(const size_t packets, const uint8 version, const uint8 bitrateAndRate)
	{
		Blob bytes = Test::MakeSilentMP3(packets, false);
		for (size_t i = 0; i < bytes.size(); i += PacketBytes)
		{
			bytes.data()[i + 1] = Byte{ version };
			bytes.data()[i + 2] = Byte{ bitrateAndRate };
		}
		return bytes;
	}

	void UseBitReservoir(Byte* const packet)
	{
		std::memcpy((packet - 4), (packet + StereoTag), 4);
		std::memset((packet + StereoTag), 0, 4);
		packet[4] = Byte{ 2 }; // main_data_begin = 4
	}

	// 32 kbps と 40 kbps を交互に使用する。音声データの後ろに空きを増やして PCM は保つ。
	Blob MakeVBR(const size_t packets, const bool known, const bool reservoir = false)
	{
		const Blob source = Test::MakeMP3Signal(packets, known);
		Blob bytes;
		if (known)
		{
			bytes.append(source.data(), PacketBytes);
			std::memcpy((bytes.data() + StereoTag), "Xing", 4);
		}
		for (size_t i = 0; i < packets; ++i)
		{
			const size_t pos = bytes.size();
			bytes.append((source.data() + (i + known) * PacketBytes), PacketBytes);
			if (i % 2)
			{
				bytes.data()[pos + 2] = Byte{ 0x24 };
				bytes.resize(pos + 120);
			}
			if ((i % 3) == 1)
			{
				bytes.data()[pos + 2] |= Byte{ 2 }; // 1 バイトのパディング
				bytes.resize(bytes.size() + 1);
			}
			if (reservoir && i)
			{
				UseBitReservoir(bytes.data() + pos);
			}
		}
		return bytes;
	}

	void AppendAPEv2(Blob& bytes, const bool withHeader)
	{
		// Title 1 件。サイズの下位バイトが 0x80 以上になる長さを使う。
		constexpr uint8 TitleSize = 128;
		constexpr uint8 Item[] = { TitleSize, 0, 0, 0, 0, 0, 0, 0, 'T', 'i', 't', 'l', 'e', 0 };
		constexpr uint8 TagSize = (sizeof(Item) + TitleSize + 32);
		uint8 block[32] = { 'A', 'P', 'E', 'T', 'A', 'G', 'E', 'X', 0xD0, 7, 0, 0, TagSize, 0, 0, 0, 1 };
		if (withHeader)
		{
			block[23] = 0xA0;
			bytes.append(block, sizeof(block));
			block[23] = 0x80;
		}
		bytes.append(Item, sizeof(Item));
		char title[TitleSize];
		std::memset(title, 'A', sizeof(title));
		bytes.append(title, sizeof(title));
		bytes.append(block, sizeof(block));
	}
}

TEST_CASE("MP3Reader.partitioned_vbr_and_rewind")
{
	constexpr size_t Packets = 23;
	for (const bool known : { false, true })
	{
		CAPTURE(known);
		const Blob bytes = MakeVBR(Packets, known);
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.size() == (Packets * PacketFrames));
		REQUIRE(std::ranges::any_of(expected, [](const auto& s) { return (s.left != s.right); }));

		// 途中から始まる音声に ID3v2 と ID3v1 を追加し、3 バイトずつしか読めない入力で確認する。
		Blob file{ 7 };
		constexpr uint8 id3v2[15] = { 'I', 'D', '3', 4, 0, 0, 0, 0, 0, 5 };
		constexpr uint8 id3v1[128] = { 'T', 'A', 'G' };
		file.append(id3v2, sizeof(id3v2));
		file.append(bytes);
		file.append(id3v1, sizeof(id3v1));
		auto input = std::make_unique<Test::ChunkedReader>(file, file.ssize());
		REQUIRE(input->setPos(7) == 7);
		auto opened = Reader::Open(std::move(input));
		REQUIRE(opened);
		CHECK(opened->info().audioFormat == AudioFormat::MP3);
		CHECK(opened->info().channels == 2);
		CHECK(opened->info().sampleRate == 48'000);
		CHECK(opened->info().frameCount == expected.size());
		CHECK(opened->readFrames({}).status == Status::Data);
		CHECK(opened->positionFrames() == 0);

		Wave output{ expected.size() };
		REQUIRE(opened->readFrames(output.head_span(1)).frames == 1);
		auto reader = std::move(*opened);
		constexpr size_t Sizes[] = { 1'150, 1, 13, 1'153, 4'097 };
		size_t pos = 1;
		for (size_t i = 0; pos < output.size(); ++i)
		{
			const size_t count = Min(Sizes[i % std::size(Sizes)], (output.size() - pos));
			const auto part = reader.readFrames(output.subspan(pos, count));
			REQUIRE(part.frames == count);
			pos += count;
			CHECK(reader.positionFrames() == pos);
			CHECK(part.status == ((pos == output.size()) ? Status::End : Status::Data));
		}
		CHECK(std::ranges::equal(output, expected));
		CHECK(reader.readFrames(output).frames == 0);
		CHECK_FALSE(reader.seekFrame(output.size() + 1));
		CHECK(reader.positionFrames() == output.size());
		REQUIRE(reader.seekFrame(0));
		REQUIRE(reader.readFrames(output).frames == output.size());
		CHECK(std::ranges::equal(output, expected));
	}
}

TEST_CASE("MP3Reader.trailing_apev2_preserves_audio")
{
	constexpr size_t Packets = 11;
	for (const bool known : { false, true })
	{
		for (const bool vbr : { false, true })
		{
			CAPTURE(known, vbr);
			const Blob audio = (vbr ? MakeVBR(Packets, known) : Test::MakeMP3Signal(Packets, known));
			const Wave expected = AudioDecoder::Decode(MemoryViewReader{ audio.data(), audio.size() });
			REQUIRE(expected.size() == (Packets * PacketFrames));

			for (const bool header : { false, true })
			{
				for (const bool id3 : { false, true })
				{
					CAPTURE(header, id3);
					Blob file = audio;
					AppendAPEv2(file, header);
					if (id3)
					{
						constexpr uint8 ID3v1[128] = { 'T', 'A', 'G' };
						file.append(ID3v1, sizeof(ID3v1));
					}

					const Wave decoded = AudioDecoder::Decode(Test::ChunkedReader{ file, file.ssize() });
					CHECK(std::ranges::equal(decoded, expected));
					auto reader = Reader::Open(std::make_unique<Test::ChunkedReader>(file, file.ssize()));
					REQUIRE(reader);
					CHECK(reader->info().frameCount == expected.size());
					Wave output{ expected.size() };
					const auto result = reader->readFrames(output);
					REQUIRE(result.frames == expected.size());
					CHECK(result.status == Status::End);
					CHECK(std::ranges::equal(output, expected));
				}
			}
		}
	}
}

TEST_CASE("MP3Reader.trailing_zero_padding")
{
	// 短い VBR は初期化中に末尾まで読む。最終パケット自体も 0 で終わる。
	constexpr size_t Packets = 5;
	for (const bool known : { false, true })
	{
		Blob bytes = MakeVBR(Packets, known, true);
		if (known)
		{
			Test::SetStereoMP3Trim(bytes, true, 576, 756);
		}
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.size() == (Packets * PacketFrames - (known ? (576 + 756) : 0)));
		for (const size_t zeros : { 1, 4, 2'048, 8'192 })
		{
			CAPTURE(known, zeros);
			Blob file = bytes;
			file.resize(file.size() + zeros);
			if (zeros == 2'048)
			{
				AppendAPEv2(file, true);
				constexpr uint8 ID3v1[128] = { 'T', 'A', 'G' };
				file.append(ID3v1, sizeof(ID3v1));
			}

			Test::ChunkedReader input{ file, file.ssize() };
			const auto info = AudioDecoder::GetAudioInfo(input);
			REQUIRE(info);
			CHECK(input.getPos() == 0);
			CHECK(info->frameCount == (known ? Optional<uint64>{ expected.size() } : none));
			const Wave decoded = AudioDecoder::Decode(std::move(input));
			CHECK(std::ranges::equal(decoded, expected));

			auto reader = Reader::Open(std::make_unique<Test::ChunkedReader>(file, file.ssize()));
			REQUIRE(reader);
			REQUIRE(reader->info().frameCount == expected.size());
			Wave output{ expected.size() };
			const auto result = reader->readFrames(output);
			CHECK(result.status == Status::End);
			REQUIRE(result.frames == expected.size());
			CHECK(std::ranges::equal(output, expected));
			REQUIRE(reader->seekFrame(expected.size()));
			REQUIRE(reader->seekFrame(expected.size() - 1));
			const auto tail = reader->readFrames(output);
			CHECK(tail.status == Status::End);
			REQUIRE(tail.frames == 1);
			CHECK(output.front() == expected.back());
		}
	}
}

TEST_CASE("MP3Reader.trailing_zero_padding_across_read_buffers")
{
	// 64 KiB 境界の前後にゼロ埋めを置き、最後の補充では 1 バイトだけ読む。
	constexpr size_t Packets = 681;
	Blob bytes = Test::MakeMP3Signal(Packets);
	REQUIRE(bytes.size() == (65'536 - 64));
	bytes.resize(65'537);
	constexpr uint8 ID3v1[128] = { 'T', 'A', 'G' };
	bytes.append(ID3v1, sizeof(ID3v1));
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == (Packets * PacketFrames));
	auto reader = Reader::Open(std::make_unique<MemoryReader>(std::move(bytes)));
	REQUIRE(reader);
	REQUIRE(reader->seekFrame(decoded.size() - 17));
	Wave tail{ 17 };
	REQUIRE(reader->readFrames(tail).status == Status::End);
	CHECK(std::ranges::equal(tail, decoded.subspan(decoded.size() - 17)));
}

TEST_CASE("MP3Reader.reject_invalid_trailing_padding")
{
	for (const bool known : { false, true })
	{
		for (const size_t count : { 2'048, 8'193 })
		{
			CAPTURE(known, count);
			Blob bytes = Test::MakeMP3Signal(23, known);
			bytes.resize(bytes.size() + count);
			if (count == 2'048)
			{
				bytes.data()[bytes.size() - 2] = Byte{ 1 };
			}
			auto reader = Reader::Open(std::make_unique<MemoryReader>(std::move(bytes)));
			if (known)
			{
				REQUIRE(reader);
				CHECK_FALSE(reader->seekFrame(23 * PacketFrames));
				CHECK(reader->readFrames({}).status == Status::Error);
			}
			else
			{
				CHECK_FALSE(reader);
			}
		}
	}
}

TEST_CASE("MP3Reader.mono_mpeg_versions")
{
	// いずれも 96 バイトのパケット。MPEG-2 と 2.5 はパケットあたりの PCM が半分になる。
	struct Format
	{
		uint8 version;
		uint8 bitrateAndRate;
		uint32 rate;
		size_t frames;
	};
	constexpr Format formats[] = { { 0xFB, 0x14, 48'000, 1'152 }, { 0xF3, 0x44, 24'000, 576 }, { 0xE3, 0x24, 12'000, 576 } };
	for (const auto& format : formats)
	{
		CAPTURE(format.rate);
		auto reader = Reader::Open(std::make_unique<MemoryReader>(MakeMonoMP3(7, format.version, format.bitrateAndRate)));
		REQUIRE(reader);
		CHECK(reader->info().channels == 1);
		CHECK(reader->info().sampleRate == format.rate);
		REQUIRE(reader->info().frameCount == (7 * format.frames));
		REQUIRE(reader->seekFrame(format.frames - 1));
		Wave output{ 6 * format.frames + 1 };
		output.fill(StereoSampleFloat32{ 1.0f, -1.0f });
		const auto result = reader->readFrames(output);
		REQUIRE(result.frames == output.size());
		CHECK(result.status == Status::End);
		CHECK(std::ranges::all_of(output, [](const auto& s) { return (s == StereoSampleFloat32::Zero()); }));
	}
}

TEST_CASE("MP3Reader.gapless_seek_and_redirection")
{
	for (const bool known : { false, true })
	{
		CAPTURE(known);
		Blob bytes = MakeVBR(23, true);
		const Wave raw = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(raw.size() == (23 * PacketFrames));

		// 復号遅延 529 を含め、両端でパケットをまたぐ。
		Test::SetStereoMP3Trim(bytes, known, 0x300, 0x780);
		const auto expected = raw.subspan((0x300 + 529), (raw.size() - 0x300 - 0x780));
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		CHECK(std::ranges::equal(decoded, expected));

		auto reader = Reader::Open(std::make_unique<MemoryReader>(std::move(bytes)));
		REQUIRE(reader);
		REQUIRE(reader->info().frameCount == expected.size());
		Wave output{ expected.size() + 1 };
		reader->setLoopStart(2'317);
		for (const uint64 budget : { 1u, 127u, 2'048u, 257u })
		{
			const uint64 before = reader->positionFrames();
			REQUIRE(reader->seekTowards(20'000, budget));
			const uint64 next = reader->positionFrames();
			REQUIRE(before < next);
			REQUIRE(next <= (before + budget));
			REQUIRE(reader->readFrames(output.head_span(91)).frames == 91);
			CHECK(std::ranges::equal(output.head_span(91), expected.subspan(next, 91)));
		}

		// 目標を変更した後も、ループ復帰、先頭、末尾の位置を余白除去後の PCM で比較する。
		const size_t targets[] = { 137, 2'317, 0, expected.size(), (expected.size() - 1) };
		for (const auto start : targets)
		{
			CAPTURE(start);
			REQUIRE(reader->seekFrame(start));
			CHECK(reader->positionFrames() == start);
			const auto result = reader->readFrames(output);
			REQUIRE(result.frames == (expected.size() - start));
			CHECK(result.status == Status::End);
			CHECK(std::ranges::equal(output.head_span(result.frames), expected.subspan(start)));
		}
	}
}

TEST_CASE("MP3Reader.gapless_length_boundaries")
{
	// 2 パケットから先頭の 576 と末尾の 1,727 を除くと 1 フレームだけ残る。
	// dr_mp3 は復号遅延の 529 を末尾から先頭に振り替える。
	for (const bool known : { false, true })
	{
		for (const uint32 padding : { 1'727u, 1'728u, 1'729u, 2'929u })
		{
			CAPTURE(known, padding);
			Blob bytes = Test::MakeMP3Signal(2);
			Test::SetStereoMP3Trim(bytes, known, 576, padding);
			const bool hasAudio = (padding == 1'727);
			MemoryViewReader input{ bytes.data(), bytes.size() };
			const auto info = AudioDecoder::GetAudioInfo(input);
			CHECK(input.getPos() == 0);
			if (known && (not hasAudio))
			{
				CHECK_FALSE(info);
			}
			else
			{
				REQUIRE(info);
				CHECK(info->frameCount == (known ? Optional<uint64>{ 1 } : none));
			}

			const Wave wave = AudioDecoder::Decode(std::move(input));
			auto reader = Reader::Open(std::make_unique<MemoryReader>(std::move(bytes)));
			if (not hasAudio)
			{
				CHECK(wave.isEmpty());
				CHECK_FALSE(reader);
				continue;
			}

			REQUIRE(wave.size() == 1);
			REQUIRE(reader);
			CHECK(reader->info().frameCount == 1);
			Wave output{ 1 };
			const auto result = reader->readFrames(output);
			CHECK(result.status == Status::End);
			REQUIRE(result.frames == 1);
			CHECK(output.front() == wave.front());
		}
	}
}

TEST_CASE("MP3Reader.long_seek_checkpoint")
{
	Blob bytes = MakeVBR(512, true, true);
	Test::SetStereoMP3Trim(bytes, true, 0x300, 0x780);
	AppendAPEv2(bytes, true);
	Test::CheckLongSeekCheckpoint<Reader>(std::move(bytes));
}

TEST_CASE("MP3Reader.seek_checkpoint_uses_source_rate")
{
	// MPEG-2 の 24 kHz では、1 秒手前を含むパケットを原音の 576 フレーム単位で選ぶ。
	constexpr uint64 Rate = 24'000, Target = (5 * Rate + 71);
	auto reader = Reader::Open(std::make_unique<MemoryReader>(MakeMonoMP3(256, 0xF3, 0x44)));
	REQUIRE(reader);
	REQUIRE(reader->info().sampleRate == Rate);
	REQUIRE(reader->seekFrame(Target));
	REQUIRE(reader->seekTowards((Target - Rate), 0));
	CHECK(reader->positionFrames() == ((Target - Rate) / 576 * 576));
	REQUIRE(reader->seekTowards((Target - Rate), 576));
	CHECK(reader->positionFrames() == (Target - Rate));
}

TEST_CASE("MP3Reader.bounded_open_and_loop_checkpoint")
{
	constexpr size_t Packets = 1'536;
	constexpr size_t Start = (1'157 * PacketFrames + 713);
	Blob bytes = Test::MakeMP3Signal(Packets);
	// 2 番目以降の音声パケットは直前のパケット末尾から 4 バイトを参照する。
	for (size_t pos = (2 * PacketBytes); pos < bytes.size(); pos += PacketBytes)
	{
		UseBitReservoir(bytes.data() + pos);
	}
	constexpr uint8 id3v1[128] = { 'T', 'A', 'G' };
	bytes.append(id3v1, sizeof(id3v1));
	auto input = std::make_unique<Test::ObservedAudioReader>(bytes.data(), bytes.size());
	auto* const source = input.get();
	auto reader = Reader::Open(std::move(input));
	REQUIRE(reader);
	REQUIRE(reader->info().frameCount == (Packets * PacketFrames));
	CHECK(source->requested < (bytes.ssize() / 2));

	SECTION("Restore without rereading the intro")
	{
		const Wave expected = AudioDecoder::Decode(MemoryReader{ Test::MakeMP3Signal(Packets) });
		REQUIRE(expected.size() == (Packets * PacketFrames));
		const Wave tagged = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		CHECK(std::ranges::equal(tagged, expected));
		reader->setLoopStart(Start);
		Wave output{ expected.size() - Start };
		// 事前に末尾タグを読んだ後でも、初回と巻き戻し後で終端位置が変わらない。
		for (int32 i = 0; i < 2; ++i)
		{
			REQUIRE(reader->seekFrame(0));
			REQUIRE(reader->seekFrame(expected.size() - 33));
			const auto tail = reader->readFrames(output);
			REQUIRE(tail.frames == 33);
			CHECK(tail.status == Status::End);
			CHECK(std::ranges::equal(output.head_span(33), expected.subspan(expected.size() - 33)));
		}
		source->allowedFrom = (bytes.ssize() / 2);
		for (int32 i = 0; i < 2; ++i)
		{
			REQUIRE(reader->seekFrame(Start));
			REQUIRE(reader->readFrames(output).frames == output.size());
			CHECK(std::ranges::equal(output, expected.subspan(Start)));
		}
		CHECK_FALSE(reader->seekFrame(0));
	}
	SECTION("Read failure after opening")
	{
		source->failReads = true;
		CHECK_FALSE(reader->seekFrame(Start));
	}
	CHECK(reader->readFrames({}).status == Status::Error);
	CHECK_FALSE(reader->seekFrame(0));
}

TEST_CASE("MP3Reader.invalid_input_and_frame_count")
{
	CHECK_FALSE(Reader::Open(nullptr));
	CHECK_FALSE(Reader::Open(std::make_unique<MemoryReader>(Wave{ 64 }.encodeWAV())));

	Blob bytes = Test::MakeSilentMP3(7, true);
	bool rejectAtOpen = false;
	SECTION("Zero count")
	{
		bytes.data()[32] = Byte{ 0 };
		CHECK_FALSE(AudioDecoder::GetAudioInfo(MemoryViewReader{ bytes.data(), bytes.size() }));
		CHECK(AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() }).isEmpty());
		rejectAtOpen = true;
	}
	SECTION("Short count") { bytes.data()[32] = Byte{ 6 }; }
	SECTION("Long count") { bytes.data()[32] = Byte{ 8 }; }
	SECTION("Truncated packet") { bytes.resize(bytes.size() - 1); }
	SECTION("Truncated packet before an APEv2 tag")
	{
		bytes.resize(bytes.size() - 1);
		AppendAPEv2(bytes, true);
	}
	SECTION("APEv2 tag smaller than its footer")
	{
		AppendAPEv2(bytes, false);
		bytes.data()[bytes.size() - 20] = Byte{ 31 };
	}
	SECTION("APEv2 tag larger than the file")
	{
		AppendAPEv2(bytes, true);
		std::memset((bytes.data() + bytes.size() - 20), 0xFF, 4);
	}
	SECTION("Truncated packet without a count")
	{
		bytes = Test::MakeSilentMP3(7, false);
		bytes.resize(bytes.size() - 1);
	}
	SECTION("Channel count changes within the stream") { bytes.data()[5 * PacketBytes + 3] = Byte{ 0 }; }

	// SECTION 内で return すると、Catch2 が後続の SECTION を検出できない。
	auto reader = Reader::Open(std::make_unique<MemoryReader>(std::move(bytes)));
	if (rejectAtOpen)
	{
		CHECK_FALSE(reader);
	}
	else if (reader)
	{
		// 構築時に判別できない不整合も、読み取りが終端に到達した時点で失敗する。
		Wave output{ 9 * PacketFrames };
		const auto result = reader->readFrames(output);
		CHECK(result.frames == 0);
		CHECK(result.status == Status::Error);
		CHECK_FALSE(reader->seekFrame(0));
	}
}
