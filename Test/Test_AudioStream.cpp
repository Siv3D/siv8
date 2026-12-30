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
# include <algorithm>
# include <array>
# include <barrier>
# include <thread>
# include <Siv3D/Audio/AudioPlayback.hpp>
# include <Siv3D/Audio/AudioStream.hpp>

namespace
{
	using Stream = s3d::detail::AudioStream;
	using Playback = s3d::detail::AudioPlayback;
	using Status = s3d::detail::AudioReadStatus;

	Wave Signal(const size_t count, const uint32 rate = 48'000)
	{
		Wave wave{ count, Arg::sampleRate = rate };
		for (size_t i = 0; i < count; ++i)
		{
			wave[i].set(static_cast<float>(i % 59 + 1) / 64, -static_cast<float>(i % 31 + 1) / 32);
		}
		return wave;
	}

	std::shared_ptr<Stream> OpenWAV(const Wave& wave, const uint32 capacity, const bool loop = false)
	{
		return Stream::Open(std::make_unique<MemoryReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo)), AudioFormat::WAV, capacity, loop);
	}

	template <size_t Frames>
	std::array<float, 2 * Frames> Render(Playback& playback)
	{
		std::array<float, 2 * Frames> result;
		result.fill(9.0f);
		playback.render(result.data(), static_cast<uint32>(Frames));
		return result;
	}
}

TEST_CASE("AudioStream.capacity_wrap_and_exact_end")
{
	const Wave wave = Signal(9);
	auto stream = OpenWAV(wave, 5);
	REQUIRE(stream);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();

	CHECK(stream->prefetch(0) == 0);
	CHECK(stream->prefetch(64) == 5);
	CHECK(stream->bufferedFrames() == 5);
	CHECK(stream->prefetch(1) == 0);
	CHECK(stream->positionFrames() == 0);
	const auto first = Render<4>(playback);
	CHECK(first.front() == wave.front().left);
	CHECK(first.back() == wave[3].right);
	CHECK(stream->bufferedFrames() == 1);

	// 残り 4 フレームは末尾の 1 フレームと折り返した 3 フレームに分かれる。
	CHECK(stream->prefetch(4) == 4);
	CHECK(stream->status() == Status::End);
	CHECK(stream->prefetch(4) == 0);
	CHECK(playback.contains(*id));
	const auto last = Render<5>(playback);
	for (size_t i = 0; i < 5; ++i)
	{
		CHECK(last[2 * i] == wave[i + 4].left);
		CHECK(last[2 * i + 1] == wave[i + 4].right);
	}
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->positionFrames() == 9);
	CHECK(stream->underrunFrames() == 0);
	CHECK(stream->bufferedFrames() == 0);
}

TEST_CASE("AudioStream.underrun_preserves_other_voices_and_automation")
{
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, 0 }, { 0.5f, 0 }, { 0.25f, 0 } } };
	auto stream = OpenWAV(wave, 1);
	REQUIRE(stream);
	Playback playback{ 2, 3 };
	REQUIRE(playback.queuePlay(std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0, -1 } }), { 0, 1, true }));
	const auto id = playback.queueStream(stream, 1, 0.0f);
	REQUIRE(id);
	REQUIRE(playback.queueGain(*id, 1, 1, 5));
	playback.submit();

	CHECK(Render<3>(playback) == std::array<float, 6>{ 0, -1, 0, -1, 0, -1 });
	CHECK(stream->underrunFrames() == 2);
	CHECK(stream->positionFrames() == 0);
	REQUIRE(stream->prefetch(8) == 1);
	CHECK(Render<2>(playback) == std::array<float, 4>{ 0.5f, -1, 0, -1 });
	CHECK(stream->underrunFrames() == 3);
	REQUIRE(stream->prefetch(1) == 1);
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, -1 });
	REQUIRE(stream->prefetch(1) == 1);
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0.25f, -1, 0, -1, 0, -1 });
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->positionFrames() == 3);
	CHECK(stream->underrunFrames() == 3);
	CHECK(playback.positionFrames() == 9);
}

TEST_CASE("AudioStream.crossfade_across_wrap_and_resume")
{
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 }, { 1, 0 }, { 0.5f, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>(5, StereoSampleFloat32{ 0, 1 }) };
	auto outgoing = OpenWAV(left, 5, true);
	auto incoming = OpenWAV(right, 5);
	REQUIRE(outgoing);
	REQUIRE(incoming);
	REQUIRE(outgoing->prefetch(5) == 5);
	REQUIRE(incoming->prefetch(5) == 5);
	Playback playback{ 2, 4 };
	const auto a = playback.queueStream(outgoing);
	REQUIRE(a);
	playback.submit();
	(void) Render<4>(playback);

	// 先頭の 2 フレームと折り返した 2 フレームで 1 回のフェードを構成する。
	REQUIRE(outgoing->prefetch(4) == 4);
	const auto b = playback.queueStream(incoming, 4, 0.0f);
	REQUIRE(b);
	REQUIRE(playback.queueGain(*a, 0, 4, 8));
	REQUIRE(playback.queueGain(*b, 1, 4, 8));
	REQUIRE(playback.queueStop(*a, 8));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{ 1, 0, 0.375f, 0.25f, 0.5f, 0.5f, 0.25f, 0.75f, 0, 1 });
	CHECK_FALSE(playback.contains(*a));
	CHECK_FALSE(playback.contains(*b));
	CHECK(outgoing->positionFrames() == 8);
	CHECK(outgoing->bufferedFrames() == 1);
	playback.collect();

	REQUIRE(playback.queueStream(outgoing));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, 0 });
	CHECK(outgoing->positionFrames() == 9);
	CHECK(outgoing->underrunFrames() == 0);
}

TEST_CASE("AudioStream.error_drains_only_published_frames")
{
	const Wave wave = Signal(7);
	const Blob bytes = wave.encodeWAV(WAVSaveFormat::Float32Stereo);
	auto stream = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 7);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(2) == 2);
	CHECK(stream->prefetch(5) == 0);
	CHECK(stream->status() == Status::Error);
	CHECK(stream->bufferedFrames() == 2);
	CHECK_FALSE(stream->seekFrame(0));
	CHECK(stream->prefetch(5) == 0);

	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ wave[0].left, wave[0].right });
	CHECK(playback.contains(*id));
	CHECK(Render<2>(playback) == std::array<float, 4>{ wave[1].left, wave[1].right, 0, 0 });
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->positionFrames() == 2);
	CHECK(stream->underrunFrames() == 0);
}

TEST_CASE("AudioStream.empty_loop_and_invalid_sources")
{
	constexpr uint8 EmptyAIFF[] = {
		'F','O','R','M', 0,0,0,30, 'A','I','F','F',
		'C','O','M','M', 0,0,0,18, 0,1, 0,0,0,0, 0,16, 0x40,0x0E,0xAC,0x44,0,0,0,0,0,0
	};
	CHECK_FALSE(Stream::Open(nullptr, AudioFormat::WAV, 1));
	CHECK_FALSE(Stream::Open(std::make_unique<MemoryReader>(), AudioFormat::MP3, 1));
	CHECK_FALSE(OpenWAV(Signal(3), 0));
	auto stream = Stream::Open(std::make_unique<MemoryViewReader>(EmptyAIFF, sizeof(EmptyAIFF)), AudioFormat::AIFF, 7, true);
	REQUIRE(stream);
	CHECK(stream->prefetch(7) == 0);
	CHECK(stream->status() == Status::End);
	CHECK(stream->prefetch(7) == 0);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->underrunFrames() == 0);
}

TEST_CASE("AudioStream.reservation_discard_stop_and_seek")
{
	const Wave wave = Signal(9);
	auto stream = OpenWAV(wave, 5);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(5) == 5);
	Playback playback{ 2, 2 };
	CHECK_FALSE(playback.queueStream(nullptr));
	REQUIRE(playback.queueStream(stream));
	CHECK_FALSE(playback.queueStream(stream));
	CHECK_FALSE(stream->seekFrame(1));
	playback.discard();

	const auto id = playback.queueStream(stream, 2, 0.5f);
	REQUIRE(id);
	REQUIRE(playback.queueStop(*id, 4));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{
		0, 0, 0, 0, wave[0].left * 0.5f, wave[0].right * 0.5f, wave[1].left * 0.5f, wave[1].right * 0.5f, 0, 0 });
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->positionFrames() == 2);
	CHECK(stream->bufferedFrames() == 3);
	playback.collect();
	CHECK_FALSE(stream->seekFrame(10));
	CHECK(stream->bufferedFrames() == 3);
	REQUIRE(stream->seekFrame(7));
	CHECK(stream->bufferedFrames() == 0);
	CHECK(stream->positionFrames() == 0);
	REQUIRE(stream->prefetch(5) == 2);
	CHECK(stream->status() == Status::End);

	const std::weak_ptr<Stream> weak = stream;
	const auto last = playback.queueStream(stream);
	REQUIRE(last);
	stream.reset();
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ wave[7].left, wave[7].right, wave[8].left, wave[8].right, 0, 0 });
	CHECK_FALSE(playback.contains(*last));
	CHECK_FALSE(weak.expired());
	playback.collect();
	CHECK(weak.expired());
}

TEST_CASE("AudioStream.queue_full_and_teardown_release_reservations")
{
	auto stream = OpenWAV(Signal(1), 3, true);
	REQUIRE(stream);
	auto other = OpenWAV(Signal(3), 3);
	REQUIRE(other);
	{
		Playback playback{ 2, 1 };
		REQUIRE(playback.queueStream(stream));
		CHECK_FALSE(playback.queueStream(other));
		CHECK(other->seekFrame(1));
		playback.submit();
		REQUIRE(stream->prefetch(3) == 3);
		(void) Render<2>(playback);
		REQUIRE(playback.queueStream(other));
		playback.submit();
		CHECK_FALSE(stream->seekFrame(0));
		CHECK_FALSE(other->seekFrame(0));
	}
	CHECK(stream->seekFrame(0));
	CHECK(other->seekFrame(0));
}

namespace
{
	// 先読みの補充量と合成ブロックの境界をずらし、ループ時は指定フレームで再生を止める。
	void CheckAgainstWave(const std::shared_ptr<Stream>& stream, const WaveView expected, const bool loop = false)
	{
		Playback playback{ 1, 2 };
		const auto id = playback.queueStream(stream);
		REQUIRE(id);
		if (loop)
		{
			REQUIRE(playback.queueStop(*id, expected.size()));
		}
		playback.submit();

		constexpr uint32 Chunks[] = { 1, 127, 64, 257, 3, 251 };
		Array<float> output(2 * expected.size());
		size_t pos = 0;
		size_t block = 0;
		while (pos < expected.size())
		{
			const auto n = static_cast<uint32>(Min<size_t>(Chunks[block++ % std::size(Chunks)], (expected.size() - pos)));
			(void) stream->prefetch(317);
			REQUIRE(stream->bufferedFrames() >= n);
			playback.render(output.data() + 2 * pos, n);
			pos += n;
		}
		CHECK(stream->status() == (loop ? Status::Data : Status::End));
		CHECK_FALSE(playback.contains(*id));
		CHECK(stream->positionFrames() == expected.size());
		CHECK(stream->underrunFrames() == 0);
		for (size_t i = 0; i < expected.size(); ++i)
		{
			if ((not (std::abs(output[2 * i] - expected[i].left) < 1e-6f))
				|| (not (std::abs(output[2 * i + 1] - expected[i].right) < 1e-6f)))
			{
				CAPTURE(i, output[2 * i], output[2 * i + 1], expected[i]);
				FAIL("Stream output differs from offline PCM");
			}
		}
	}
}

TEST_CASE("AudioStream.resample_and_seek_discard_history")
{
	const Wave wave = Signal(8193, 44'100);
	auto stream = OpenWAV(wave, 317);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(173) == 173);
	REQUIRE(stream->seekFrame(1234));
	const Wave suffix = WaveProcessing::Resample(wave.subview(1234), 48'000);
	CheckAgainstWave(stream, suffix);
	REQUIRE(stream->seekFrame(0));
	const Wave whole = WaveProcessing::Resample(wave, 48'000);
	CheckAgainstWave(stream, whole);

	const Blob bytes = wave.encodeAIFF();
	auto aiff = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), AudioFormat::AIFF, 317);
	REQUIRE(aiff);
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == wave.size());
	const Wave expected = WaveProcessing::Resample(decoded, 48'000);
	CheckAgainstWave(aiff, expected);
}

TEST_CASE("AudioStream.loop_preserves_fractional_position")
{
	const Wave wave = Signal(1'000, 44'100);
	auto stream = OpenWAV(wave, 317, true);
	REQUIRE(stream);

	// 147 周で 160,000 フレーム。参照波形には変換フィルタ用に後続の周回も含める。
	Wave joined{ Arg::sampleRate = wave.sampleRate() };
	for (size_t i = 0; i < 155; ++i)
	{
		joined.append(wave);
	}
	const Wave reference = WaveProcessing::Resample(joined, 48'000);
	REQUIRE(reference.size() > 160'000);
	CheckAgainstWave(stream, reference.subview(0, 160'000), true);
}

TEST_CASE("AudioStream.vorbis_end_rewind_and_continuous_loop")
{
	const Blob bytes = Signal(8193, 44'100).encodeOggVorbis();
	const auto open = [&](const bool loop)
	{
		return Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), AudioFormat::OggVorbis, 317, loop);
	};
	Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == 8193);
	const Wave expected = WaveProcessing::Resample(decoded, 48'000);
	auto single = open(false);
	REQUIRE(single);
	CheckAgainstWave(single, expected);
	CHECK_FALSE(single->seekFrame(10));
	REQUIRE(single->seekFrame(0));
	CheckAgainstWave(single, expected);

	auto loop = open(true);
	REQUIRE(loop);
	decoded.append(decoded);
	decoded.append(decoded);
	const Wave reference = WaveProcessing::Resample(decoded, 48'000);
	REQUIRE(reference.size() > 26'000);
	CheckAgainstWave(loop, reference.subview(0, 26'000), true);
}

TEST_CASE("AudioStream.physical_seek_failure_is_terminal")
{
	class ThrowingReader final : public MemoryViewReader
	{
	public:

		using MemoryViewReader::MemoryViewReader;

		int64 setPos(const int64 pos) override
		{
			const int64 result = MemoryViewReader::setPos(pos);
			if (fail)
			{
				throw Error{ U"Injected seek failure" };
			}
			return result;
		}

		bool fail = false;
	};

	const Blob bytes = Signal(16).encodeWAV(WAVSaveFormat::Float32Stereo);
	auto input = std::make_unique<ThrowingReader>(bytes.data(), bytes.size());
	auto* const reader = input.get();
	auto stream = Stream::Open(std::move(input), AudioFormat::WAV, 8);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(2) == 2);
	reader->fail = true;
	CHECK_FALSE(stream->seekFrame(7));
	CHECK(stream->status() == Status::Error);
	CHECK(stream->bufferedFrames() == 2);
	reader->fail = false;
	CHECK_FALSE(stream->seekFrame(0));
	CHECK(stream->prefetch(8) == 0);
}

TEST_CASE("AudioStream.failed_vorbis_loop_rewind")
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

	const Blob bytes = Signal(257).encodeOggVorbis();
	auto stream = Stream::Open(std::make_unique<ForwardReader>(bytes.data(), bytes.size()), AudioFormat::OggVorbis, 300, true);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(257) == 257);
	CHECK(stream->status() == Status::Data);
	CHECK(stream->prefetch(43) == 0);
	CHECK(stream->status() == Status::Error);
	CHECK(stream->bufferedFrames() == 257);
}

TEST_CASE("AudioStream.concurrent_decode_and_mix")
{
	// 各回の開始時に 1 ブロックを準備し、空きも 1 ブロック以上にする。実行順に依存しない。
	constexpr size_t Blocks = 512;
	constexpr uint32 Frames = 7;
	const Wave source = Signal((Blocks + 1) * Frames);
	auto stream = OpenWAV(source, 17);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(Frames) == Frames);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();

	Array<float> output(source.size() * 2);
	std::barrier phase{ 2 };
	bool complete = true;
	std::jthread producer{ [&, stream]
	{
		for (size_t i = 0; i < Blocks; ++i)
		{
			phase.arrive_and_wait();
			if (stream->prefetch(Frames) != Frames)
			{
				complete = false;
			}
			phase.arrive_and_wait();
		}
	} };
	for (size_t i = 0; i < Blocks; ++i)
	{
		phase.arrive_and_wait();
		playback.render(output.data() + 2 * i * Frames, Frames);
		phase.arrive_and_wait();
	}
	producer.join();
	REQUIRE(complete);
	CHECK(stream->status() == Status::End);
	CHECK(playback.contains(*id));
	playback.render(output.data() + 2 * Blocks * Frames, Frames);
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->underrunFrames() == 0);
	CHECK(stream->positionFrames() == source.size());
	for (size_t i = 0; i < source.size(); ++i)
	{
		CAPTURE(i);
		REQUIRE(output[2 * i] == source[i].left);
		REQUIRE(output[2 * i + 1] == source[i].right);
	}
}
