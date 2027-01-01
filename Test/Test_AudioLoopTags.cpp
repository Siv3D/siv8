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

# include "AudioTrackTest.hpp"
# include <Siv3D/AudioFormat/OggReader.hpp>
# include <algorithm>
# include <string>

namespace
{
	using namespace s3d::Test::AudioTrackTest;
	constexpr AudioFormat Formats[] = { AudioFormat::OggVorbis, AudioFormat::Opus, AudioFormat::FLAC };

	Blob Comments(const std::initializer_list<std::string_view> fields)
	{
		// 3 形式ともベンダーとコメントの長さ、個数はリトルエンディアン。
		Blob bytes;
		const auto appendSize = [&](const size_t size)
		{
			const uint32 length = static_cast<uint32>(size);
			bytes.append(&length, sizeof(length));
		};
		appendSize(4);
		bytes.append("test", 4);
		appendSize(fields.size());
		for (const auto field : fields)
		{
			appendSize(field.size());
			bytes.append(field.data(), field.size());
		}
		return bytes;
	}

	// エンコード済みの音声は変更せずに、コメントを差し替える。
	Blob TaggedFLAC(const Blob& source, const Blob& comments)
	{
		size_t offset = 4;
		bool last = false;
		do
		{
			REQUIRE(offset + 4 <= source.size());
			last = ((AsUint8(source[offset]) & 0x80) != 0);
			offset += (4 + (AsUint8(source[offset + 1]) << 16) + (AsUint8(source[offset + 2]) << 8) + AsUint8(source[offset + 3]));
		} while (not last);
		REQUIRE(offset < source.size());

		auto result = source.take(42); // fLaC + STREAMINFO
		result[4] = Byte{ 0 };
		const uint8 header[] = { 0x84, static_cast<uint8>(comments.size() >> 16),
			static_cast<uint8>(comments.size() >> 8), static_cast<uint8>(comments.size()) };
		result.append(header, sizeof(header));
		result.append(comments);
		result.append(source.data() + offset, source.size() - offset);
		return result;
	}

	Blob TaggedOgg(const Blob& source, const Blob& comments, const bool opus)
	{
		const MemoryViewReader input{ source.data(), source.size() };
		s3d::detail::AudioReaderCursor cursor{ input };
		s3d::detail::OggReader ogg{ cursor };
		ogg_packet packet{};
		REQUIRE(ogg.readIdentification(packet, (opus ? 19 : 30)));
		ogg_stream_state stream{};
		REQUIRE(ogg_stream_init(&stream, 1) == 0);
		const ScopeExit cleanup{ [&] { ogg_stream_clear(&stream); } };

		Blob tags = (opus ? Blob{ "OpusTags", 8 } : Blob{ "\x03vorbis", 7 });
		tags.append(comments);
		if (not opus)
		{
			tags.append("\x01", 1); // framing bit
		}

		Blob result;
		for (;;)
		{
			if (packet.packetno == 1)
			{
				packet.packet = reinterpret_cast<uint8*>(tags.data());
				packet.bytes = static_cast<long>(tags.size());
			}
			REQUIRE(ogg_stream_packetin(&stream, &packet) == 0);
			if (ogg.atPageEnd())
			{
				ogg_page page{};
				// 元の音声ページを途中で分割すると、その末尾に必要な granule position が失われる。
				while (ogg_stream_flush_fill(&stream, &page, 255 * 255))
				{
					result.append(page.header, static_cast<size_t>(page.header_len));
					result.append(page.body, static_cast<size_t>(page.body_len));
				}
			}
			if (packet.e_o_s)
			{
				return result;
			}
			REQUIRE(ogg.readPacket(packet));
		}
	}

	Blob Tagged(const AudioFormat format, const Blob& source, const Blob& comments)
	{
		return ((format == AudioFormat::FLAC) ? TaggedFLAC(source, comments) : TaggedOgg(source, comments, format == AudioFormat::Opus));
	}

	Optional<AudioLoopInfo> ReadLoop(const Blob& bytes)
	{
		return AudioDecoder::GetLoopInfo(MemoryViewReader{ bytes.data(), bytes.size() });
	}

	auto RenderLoop(const Blob& bytes, const AudioFormat format, const AudioLoopInfo loop, const bool streaming)
	{
		Output audio;
		const auto track = (streaming
			? audio.system.makeTrack(Stream::Open(std::make_unique<MemoryReader>(bytes), format))
			: audio.system.makeTrack(std::make_shared<const Wave>(AudioDecoder::Decode(MemoryReader{ bytes }))));
		REQUIRE(track);
		REQUIRE_FALSE(track.getLoopFrames());
		REQUIRE(track.setLoopFrames(loop.begin, loop.end, 2));
		REQUIRE(track.prepare());
		REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
		REQUIRE(track.play());
		const auto pcm = audio.render<2'048>();
		CHECK(track.state() == State::Ended);
		return pcm;
	}
}

TEST_CASE("AudioLoopTags.embedded_stream_and_playback")
{
	Wave wave{ 30ms, Arg::sampleRate = 44'100 };
	wave[342].set(0.5f, -0.25f);
	wave[480].set(-0.25f, 0.5f);
	const auto comments = Comments({ "TITLE=LOOPSTART=0", "LoopStart=333", "looplength=147", "LOOPEND=480" });
	for (const auto format : Formats)
	{
		CAPTURE(format);
		const Blob source = wave.encode(format);
		REQUIRE(source);
		CHECK_FALSE(ReadLoop(source));
		const Blob bytes = Tagged(format, source, comments);
		Blob embedded{ 13 };
		embedded.append(bytes);
		Test::ChunkedReader reader{ embedded, embedded.ssize() };
		REQUIRE(reader.setPos(13) == 13);
		const auto loop = AudioDecoder::GetLoopInfo(reader);
		REQUIRE(loop);
		CHECK(*loop == AudioLoopInfo{ 333, 480 });
		CHECK(AudioDecoder::GetLoopInfo(reader, format) == loop);
		CHECK(reader.getPos() == 13);

		// Opus でもタグに pre-skip を加減せず、48 kHz の復号結果の位置として適用する。
		const auto expected = RenderLoop(bytes, format, { 333, 480 }, false);
		CHECK(std::ranges::any_of(expected, [](const float value) { return (value != 0); }));
		CHECK(std::ranges::equal(RenderLoop(bytes, format, *loop, true), expected));
	}
}

TEST_CASE("AudioLoopTags.invalid_and_ambiguous_comments")
{
	const Blob source = Wave{ 32 }.encodeFLAC();
	REQUIRE(source);
	const auto read = [&](std::initializer_list<std::string_view> tags)
	{
		return ReadLoop(TaggedFLAC(source, Comments(tags)));
	};
	CHECK(read({ "LOOPSTART=0", "LOOPEND=1" }) == AudioLoopInfo{ 0, 1 });
	CHECK(read({ "LOOPLENGTH=1", "LOOPSTART=31" }) == AudioLoopInfo{ 31, 32 });
	CHECK_FALSE(read({ "LOOPSTART=31", "LOOPLENGTH=2" }));
	CHECK_FALSE(read({ "LOOPSTART=0" }));
	CHECK_FALSE(read({ "LOOPEND=1" }));
	CHECK_FALSE(read({ "LOOPSTART=3", "LOOPEND=2" }));
	CHECK_FALSE(read({ "LOOPSTART=3", "LOOPEND=3" }));
	CHECK_FALSE(read({ "LOOPSTART=3", "LOOPLENGTH=0" }));
	CHECK_FALSE(read({ "LOOPSTART=3", "LOOPEND=5", "LOOPLENGTH=1" }));
	CHECK_FALSE(read({ "LOOPSTART=3", "loopstart=3", "LOOPEND=5" }));
	CHECK_FALSE(read({ "LOOPSTART=3", "LOOPEND=5", "LOOPEND=6" }));
	CHECK_FALSE(read({ "LOOPSTART=3", "LOOPLENGTH=1", "LOOPLENGTH=1" }));
	CHECK_FALSE(read({ "LOOPSTART=3", "LOOPEND=5", "LOOPLENGTH=" }));
	CHECK_FALSE(read({ "LOOPSTART=3", std::string_view{ "LOOPEND=5\0x", 11 } }));
	for (const auto bad : { "", "+1", "-1", " 1", "1 ", "0.5", "1ms", "18446744073709551616" })
	{
		CAPTURE(bad);
		CHECK_FALSE(read({ std::string{ "LOOPSTART=" } + bad, "LOOPEND=5" }));
	}
}

TEST_CASE("AudioLoopTags.ogg_continued_comments_and_bounds")
{
	const std::string large = ("COMMENT=" + std::string(70'000, 'x'));
	const Wave wave{ 2s, Arg::generator = [](const double t) { return (0.25 * std::sin(880 * Math::TwoPi * t)); } };
	for (const auto format : { AudioFormat::OggVorbis, AudioFormat::Opus })
	{
		CAPTURE(format);
		const Blob source = wave.encode(format);
		REQUIRE(source);
		const Blob bytes = Tagged(format, source, Comments({ large, "LOOPSTART=3", "LOOPLENGTH=10" }));
		CHECK(ReadLoop(bytes) == AudioLoopInfo{ 3, 13 });
		CHECK(AudioTrack::Stream(bytes).frameCount() == wave.size());
		CHECK_FALSE(ReadLoop(bytes.take(65'536)));

		// ヘッダー取得時に末尾へ移動しない。範囲の上限は実際に設定するときに確認する。
		const auto loop = ReadLoop(Tagged(format, source, Comments({ "LOOPSTART=3", "LOOPEND=4294967297" })));
		REQUIRE(loop);
		CHECK(loop->end == 4'294'967'297ULL);
		const auto track = AudioTrack::Stream(source);
		REQUIRE(track);
		CHECK_FALSE(track.setLoopFrames(loop->begin, loop->end));
		CHECK_FALSE(ReadLoop(Tagged(format, source, Comments({ "LOOPSTART=2", "LOOPLENGTH=18446744073709551615" }))));
	}
}

TEST_CASE("AudioLoopTags.malformed_comment_size")
{
	auto comments = Comments({ "LOOPSTART=0", "LOOPEND=1", "TITLE=x" });
	// 認識したループの後続フィールドがブロック外を指す。
	comments[comments.size() - 8] = Byte{ 0xFF };
	for (const auto format : Formats)
	{
		CAPTURE(format);
		const Blob source = Wave{ 480 }.encode(format);
		REQUIRE(source);
		CHECK_FALSE(ReadLoop(Tagged(format, source, comments)));
	}
}

TEST_CASE("AudioLoopTags.ogg_comment_trailer")
{
	auto comments = Comments({ "LOOPSTART=3", "LOOPEND=9" });
	comments.append("\0", 1); // OpusTags のパディングとして有効。Vorbis では framing bit が 0。
	const Wave wave{ 480 };
	CHECK(ReadLoop(TaggedOgg(wave.encodeOpus(), comments, true)) == AudioLoopInfo{ 3, 9 });
	CHECK_FALSE(ReadLoop(TaggedOgg(wave.encodeOggVorbis(), comments, false)));
}

TEST_CASE("AudioLoopTags.invalid_loop_does_not_prevent_decoding")
{
	const auto comments = Comments({ "LOOPSTART=3", "LOOPLENGTH=-1" });
	for (const auto format : Formats)
	{
		CAPTURE(format);
		const Blob bytes = Tagged(format, Wave{ 480 }.encode(format), comments);
		CHECK_FALSE(ReadLoop(bytes));
		CHECK(AudioDecoder::Decode(MemoryReader{ bytes }).size() == 480);
		CHECK(AudioTrack::Stream(bytes).frameCount() == 480);
	}
}

TEST_CASE("AudioLoopTags.flac_skips_picture_and_allows_unknown_length")
{
	class Meter final : public MemoryViewReader
	{
	public:
		using MemoryViewReader::MemoryViewReader;
		using MemoryViewReader::lookahead;

		int64 lookahead(void* dst, const int64 pos, const int64 count) const override
		{
			requested += count;
			return MemoryViewReader::lookahead(dst, pos, count);
		}

		mutable int64 requested = 0;
	};

	const Blob source = Wave{ 32 }.encodeFLAC();
	REQUIRE(source);
	const Blob comments = Comments({ "LOOPSTART=3", "LOOPEND=9" });
	const Blob tagged = TaggedFLAC(source, comments);
	// 最初のコメントが有効でも、後続のメタデータが欠けていたり、コメントが重複したら採用しない。
	auto duplicate = tagged.take(46 + comments.size());
	duplicate[42] = Byte{ 4 };
	CHECK_FALSE(ReadLoop(duplicate));
	duplicate.append(tagged.data() + 42, tagged.size() - 42);
	CHECK_FALSE(ReadLoop(duplicate));

	auto embedded = tagged.take(42);
	embedded[25] = Byte{ 0 }; // STREAMINFO のフレーム数を不明にする。
	constexpr uint8 picture[] = { 6, 1, 0, 0 }; // PICTURE、64 KiB
	embedded.append(picture, sizeof(picture));
	embedded.resize(embedded.size() + 65'536);
	embedded.append(tagged.data() + 42, tagged.size() - 42);
	const Meter reader{ embedded.data(), embedded.size() };
	CHECK(AudioDecoder::GetLoopInfo(reader) == AudioLoopInfo{ 3, 9 });
	CHECK(reader.requested < 1'024);
	CHECK(reader.getPos() == 0);
}
