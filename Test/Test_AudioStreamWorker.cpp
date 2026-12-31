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
# include <array>
# include <cmath>
# include <Siv3D/Audio/AudioPlayback.hpp>
# include <Siv3D/Audio/AudioStreamWorker.hpp>

namespace
{
	using Stream = s3d::detail::AudioStream;
	using Worker = s3d::detail::AudioStreamWorker;
	using Readiness = Worker::Readiness;
	using Status = s3d::detail::AudioReadStatus;
	using Loop = s3d::detail::AudioLoop;
}

TEST_CASE("AudioStreamWorker.registration_and_short_end")
{
	const auto stream = Test::OpenAudioStream(Wave{ 5 }, 8);
	const auto other = Test::OpenAudioStream(Wave{ 16 }, 8);
	REQUIRE(stream);
	REQUIRE(other);
	REQUIRE(stream->prefetch(2) == 2);
	Worker worker{ 1, Worker::Mode::Serial, 2 };
	Worker second{ 1 };
	CHECK_FALSE(worker.attach(nullptr));
	CHECK(worker.readiness(*stream, 1) == Readiness::Unregistered);
	REQUIRE(worker.attach(stream));
	CHECK_FALSE(worker.attach(other));
	CHECK_FALSE(second.attach(stream));
	CHECK_FALSE(second.detach(*stream));
	CHECK_FALSE(stream->seekFrame(1));
	REQUIRE(Test::WaitForAudio([&] { return worker.ready(*stream, 8); }));
	CHECK(stream->status() == Status::End);
	REQUIRE(worker.detach(*stream));
	CHECK_FALSE(worker.detach(*stream));
	CHECK_FALSE(worker.ready(*stream, 1));
	CHECK(stream->bufferedFrames() == 5);
	REQUIRE(stream->seekFrame(1));
	REQUIRE(second.attach(stream));
	REQUIRE(Test::WaitForAudio([&] { return second.ready(*stream, 8); }));
	REQUIRE(second.detach(*stream));
	CHECK(stream->bufferedFrames() == 4);

	// 最初の補充が終端でも、末尾の PCM があれば Empty としてはいけない。
	REQUIRE(stream->seekFrame(4));
	REQUIRE(worker.attach(stream));
	REQUIRE(Test::WaitForAudio([&] { return (worker.readiness(*stream, 8) != Readiness::Buffering); }));
	REQUIRE(worker.readiness(*stream, 8) == Readiness::Ready);
	s3d::detail::AudioPlayback playback{ 1, 1 };
	REQUIRE(playback.queueStream(stream));
	playback.submit();
	std::array<float, 2> output{};
	playback.render(output.data(), 1);
	CHECK(worker.readiness(*stream, 0) == Readiness::Empty);
	playback.collect();
	REQUIRE(worker.tryDetach(*stream));
	REQUIRE(worker.attach(stream));
	CHECK(worker.readiness(*stream, 1) == Readiness::Empty);
}

TEST_CASE("AudioStreamWorker.nonblocking_detach")
{
	auto reader = std::make_unique<Test::GatedAudioReader>(Wave{ 20 }.encodeWAV(WAVSaveFormat::Float32Stereo));
	auto* const gate = reader.get();
	auto stream = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
	const auto other = Test::OpenAudioStream(Wave{ 20 }, 8);
	REQUIRE(stream);
	REQUIRE(other);
	Worker worker{ 2, Worker::Mode::Parallel, 2 };
	gate->armed = true;
	auto started = gate->started.get_future();
	REQUIRE(worker.attach(stream));
	REQUIRE(started.wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
	CHECK(worker.readiness(*stream, 0) == Readiness::Buffering);
	CHECK_FALSE(worker.tryDetach(*stream));
	CHECK_FALSE(worker.tryDetach(*stream));
	CHECK(worker.readiness(*stream, 1) == Readiness::Retiring);
	CHECK_FALSE(worker.attach(stream));
	CHECK_FALSE(stream->seekFrame(0));

	// 元の音源の参照はゲーム側が回収するまで保持する。後続の音源を複数巡で補充する。
	const std::weak_ptr<Stream> held = stream;
	REQUIRE(worker.attach(other));
	gate->resume.set_value();
	stream.reset();
	REQUIRE(Test::WaitForAudio([&] { return worker.ready(*other, 8); }));
	stream = held.lock();
	REQUIRE(stream);
	REQUIRE(Test::WaitForAudio([&] { return worker.tryDetach(*stream); }));
	CHECK_FALSE(worker.tryDetach(*stream));
	CHECK(stream->bufferedFrames() == 2);
	REQUIRE(stream->seekFrame(0));
	REQUIRE(worker.attach(stream));
	REQUIRE(Test::WaitForAudio([&] { return worker.ready(*stream, 8); }));
}

TEST_CASE("AudioStreamWorker.last_stream_keeps_refilling_after_parallel_reads")
{
	const Blob bytes = Wave{ 32 }.encodeWAV(WAVSaveFormat::Float32Stereo);
	auto first = std::make_unique<Test::GatedAudioReader>(bytes);
	auto second = std::make_unique<Test::GatedAudioReader>(bytes);
	auto* const a = first.get();
	auto* const b = second.get();
	const auto outgoing = Stream::Open(std::move(first), AudioFormat::WAV, 8);
	const auto remaining = Stream::Open(std::move(second), AudioFormat::WAV, 8);
	REQUIRE(outgoing);
	REQUIRE(remaining);
	a->armed = b->armed = true;
	Worker worker{ 2, Worker::Mode::Parallel, 2 };
	REQUIRE(worker.attach(outgoing));
	auto started = a->started.get_future();
	REQUIRE(started.wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
	REQUIRE(worker.attach(remaining));
	auto alsoStarted = b->started.get_future();
	REQUIRE(alsoStarted.wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
	CHECK(started.get() != alsoStarted.get());
	CHECK_FALSE(worker.tryDetachIdle(*remaining));
	CHECK_FALSE(worker.tryDetach(*outgoing));
	a->resume.set_value();
	REQUIRE(worker.detach(*outgoing));
	CHECK(outgoing->bufferedFrames() == 2);

	// 補助スレッドの 1 回分だけでは満杯にならない。登録が 1 曲に戻っても残りを引き継ぐ。
	CHECK(worker.readiness(*remaining, 1) == Readiness::Buffering);
	b->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return worker.ready(*remaining, 8); }));
	REQUIRE(worker.detach(*remaining));
	REQUIRE(worker.attach(remaining, 30));
	REQUIRE(worker.attach(outgoing));
	REQUIRE(Test::WaitForAudio([&] { return (worker.ready(*remaining, 8) && worker.ready(*outgoing, 8)); }));
	CHECK(remaining->bufferedFrames() == 2);
	CHECK(remaining->status() == Status::End);
}

TEST_CASE("AudioStreamWorker.refill_exit_and_stop")
{
	// 左はイントロ、区間ループ、アウトロ。右は全体ループを指定時刻で停止する。
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 }, { 6, 0 }, { 7, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>{ { 0, -1 }, { 0, -2 } } };
	const auto a = Test::OpenAudioStream(left, 9, Loop{ 2, 5 });
	const auto b = Test::OpenAudioStream(right, 9, Loop{});
	REQUIRE(a);
	REQUIRE(b);
	Worker worker{ 2, Worker::Mode::Parallel, 4 };
	REQUIRE(worker.attach(a));
	REQUIRE(worker.attach(b));
	const auto ready = [&] { return (worker.ready(*a, 9) && worker.ready(*b, 9)); };
	REQUIRE(Test::WaitForAudio(ready));

	s3d::detail::AudioPlayback playback{ 2, 2 };
	const auto first = playback.queueStream(a);
	const auto second = playback.queueStream(b);
	REQUIRE(first);
	REQUIRE(second);
	playback.submit();
	std::array<float, 54> output{};
	playback.render(output.data(), 9);
	REQUIRE(Test::WaitForAudio(ready));

	// 18 フレームまでは先読み済み。左はその次の境界 (20) で解除して 2 フレーム続く。
	REQUIRE(playback.queueExitLoop(*first));
	REQUIRE(playback.queueStop(*second, 21));
	playback.submit();
	playback.render(output.data() + 18, 9);
	REQUIRE(Test::WaitForAudio(ready));
	playback.render(output.data() + 36, 9);
	CHECK_FALSE(playback.contains(*first));
	CHECK_FALSE(playback.contains(*second));
	CHECK(playback.rejectedCommands() == 0);
	CHECK(a->positionFrames() == 22);
	CHECK(b->positionFrames() == 21);
	CHECK(a->underrunFrames() == 0);
	CHECK(b->underrunFrames() == 0);
	for (size_t i = 0; i < 27; ++i)
	{
		CAPTURE(i);
		constexpr float Left[] = { 1, 2, 3, 4, 5, 3, 4, 5, 3, 4, 5, 3, 4, 5, 3, 4, 5, 3, 4, 5, 6, 7 };
		CHECK(output[i * 2] == ((i < std::size(Left)) ? Left[i] : 0.0f));
		CHECK(output[i * 2 + 1] == ((i < 21) ? right[i % 2].right : 0.0f));
	}
	playback.collect();
	REQUIRE(worker.detach(*b));
	CHECK(b->bufferedFrames() >= 6);
	CHECK(b->seekFrame(1));
}

TEST_CASE("AudioStreamWorker.error_does_not_block_other_streams")
{
	const Blob bytes = Wave{ 8 }.encodeWAV(WAVSaveFormat::Float32Stereo);
	const auto broken = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 8);
	const auto good = Test::OpenAudioStream(Wave{ 17 }, 8);
	REQUIRE(broken);
	REQUIRE(good);
	Worker worker{ 2, Worker::Mode::Parallel, 4 };
	REQUIRE(worker.attach(broken));
	REQUIRE(worker.attach(good));
	REQUIRE(Test::WaitForAudio([&] { return ((broken->status() == Status::Error) && worker.ready(*good, 8)); }));
	CHECK(worker.ready(*good, 16));
	CHECK_FALSE(worker.ready(*broken, 1));
	CHECK(worker.readiness(*broken, 1) == Readiness::Error);
	REQUIRE(worker.detach(*broken));
	CHECK(broken->bufferedFrames() == 4);
	CHECK_FALSE(worker.attach(broken));
}

TEST_CASE("AudioStreamWorker.long_seek_yields_to_other_streams")
{
	using Playback = s3d::detail::AudioPlayback;
	bool prepareLoop = false;
	SECTION("Seek during playback") {}
	SECTION("Prepare a loop after passing its start") { prepareLoop = true; }

	for (const auto format : { AudioFormat::OggVorbis, AudioFormat::Opus, AudioFormat::MP3 })
	{
		CAPTURE(format);
		constexpr size_t Frames = (7 * 1'152);
		const Blob bytes = ((format == AudioFormat::MP3) ? Test::MakeMP3Signal(7)
			: Wave{ Array<StereoSampleFloat32>(Frames, StereoSampleFloat32{ 0.25f, -0.5f }) }.encode(format));
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded.size() == Frames);
		const auto music = Stream::Open(std::make_unique<MemoryReader>(bytes), format, 9000);
		REQUIRE(music);
		if (prepareLoop)
		{
			// 目標は 1 フレーム先でも、新しい始点への復帰に必要な履歴は分割して作る。
			REQUIRE(music->seekFrame(7216));
			REQUIRE(music->setLoop(Loop{ 4001, 7218, 1 }));
		}
		else
		{
			REQUIRE(music->prefetch(9000) == decoded.size());
			REQUIRE(music->status() == Status::End);
		}

		// ワーカーの最初の読み取りを止め、長いシークと別の音源の補充を同じ巡回にそろえる。
		const auto makeGate = [] { return std::make_unique<Test::GatedAudioReader>(Wave{ 1 }.encodeWAV()); };
		auto first = makeGate();
		auto second = makeGate();
		auto* const a = first.get();
		auto* const b = second.get();
		const auto before = Stream::Open(std::move(first), AudioFormat::WAV, 1);
		const auto after = Stream::Open(std::move(second), AudioFormat::WAV, 1);
		REQUIRE(before);
		REQUIRE(after);
		a->armed = b->armed = true;
		Worker worker{ 3, Worker::Mode::Serial, 127 };
		REQUIRE(worker.attach(before));
		REQUIRE(a->started.get_future().wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
		REQUIRE(worker.attach(music, (prepareLoop ? Optional<uint64>{ 7217 } : none)));
		REQUIRE(worker.attach(after));
		const auto checkFirstBatch = [&]
		{
			// 1 回の移動で全区間を読み飛ばすと、ここで先に Ready になってしまう。
			a->resume.set_value();
			REQUIRE(b->started.get_future().wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
			CHECK(worker.readiness(*music, 1) == Readiness::Buffering);
		};
		const auto finishSeek = [&]
		{
			b->resume.set_value();
			REQUIRE(Test::WaitForAudio([&] { return worker.ready(*music, 2); }));
		};

		Playback playback{ 1, 3 };
		std::array<float, 4> output{};
		if (prepareLoop)
		{
			checkFirstBatch();
			finishSeek();
			REQUIRE(playback.queueStream(music));
			playback.submit();
			playback.render(output.data(), 2);
			CHECK(output == std::array<float, 4>{ decoded[7217].left, decoded[7217].right, decoded[4001].left, decoded[4001].right });
			CHECK(music->underrunFrames() == 0);
			continue;
		}

		const auto id = playback.queueStream(music);
		REQUIRE(id);
		REQUIRE(playback.queueGain(*id, 0, 0, 4));
		REQUIRE(playback.queueSeek(*id, 7217));
		playback.submit();
		playback.render(output.data(), 2);
		checkFirstBatch();
		playback.render(output.data(), 2);
		CHECK(output == std::array<float, 4>{});
		REQUIRE(playback.snapshot(*id));
		CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Seeking);
		finishSeek();
		playback.render(output.data(), 2);
		CHECK(output == std::array<float, 4>{ decoded[7217].left, decoded[7217].right,
			(decoded[7218].left * 0.75f), (decoded[7218].right * 0.75f) });
		CHECK(playback.snapshot(*id)->elapsedFrames == 2);
		CHECK(playback.snapshot(*id)->sourceFrame == 7219);
		CHECK(music->underrunFrames() == 0);
	}
}

TEST_CASE("AudioStreamWorker.revisit_after_detach")
{
	constexpr size_t Frames = (250 * 1'152), Target = (5 * 48'000 + 73);
	constexpr uint32 Block = 317;
	for (const auto format : { AudioFormat::Opus, AudioFormat::MP3 })
	{
		CAPTURE(format);
		const Blob bytes = ((format == AudioFormat::MP3) ? Test::MakeMP3Signal(250)
			: Wave{ Array<StereoSampleFloat32>(Frames, StereoSampleFloat32{ 0.25f, -0.5f }) }.encodeOpus());
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded.size() == Frames);
		auto reader = std::make_unique<Test::ObservedAudioReader>(bytes.data(), bytes.size());
		auto* const input = reader.get();
		const auto stream = Stream::Open(std::move(reader), format, Block);
		REQUIRE(stream);
		Worker worker{ 1 };
		for (const bool revisit : { false, true })
		{
			// 再登録時に先頭からやり直すと失敗する。最初の先読みを消費せず同じ位置を再指定する。
			if (revisit)
			{
				input->allowedFrom = (bytes.ssize() / 4);
			}
			REQUIRE(worker.attach(stream, Target));
			REQUIRE(Test::WaitForAudio([&] { return (worker.readiness(*stream, Block) != Readiness::Buffering); }));
			REQUIRE(worker.ready(*stream, Block));
			REQUIRE(worker.detach(*stream));
			CHECK(stream->sourcePositionFrames() == Target);
		}

		s3d::detail::AudioPlayback playback{ 1, 1 };
		REQUIRE(playback.queueStream(stream));
		playback.submit();
		std::array<float, 2 * Block> output{};
		playback.render(output.data(), Block);
		for (size_t i = 0; i < Block; ++i)
		{
			REQUIRE(output[i * 2] == decoded[Target + i].left);
			REQUIRE(output[i * 2 + 1] == decoded[Target + i].right);
		}
		CHECK(stream->underrunFrames() == 0);
	}
}

TEST_CASE("AudioStreamWorker.replace_long_vorbis_seek_during_read")
{
	using Playback = s3d::detail::AudioPlayback;
	constexpr size_t Frames = 264'617;
	constexpr size_t Target = (Frames - 147);
	Wave wave{ Frames, Arg::sampleRate = 44'100 };
	for (size_t i = 0; i < Frames; ++i)
	{
		wave[i].set(static_cast<float>(i % 83) / 128, -static_cast<float>(i % 97) / 128);
	}
	Blob bytes = wave.encodeOggVorbis();
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == Frames);
	const Wave expected = WaveProcessing::Resample(decoded.subview(Target), 48'000);
	REQUIRE(expected.size() == 160);
	auto reader = std::make_unique<Test::GatedAudioReader>(std::move(bytes));
	auto* const gate = reader.get();
	const auto music = Stream::Open(std::move(reader), AudioFormat::OggVorbis, 2048);
	REQUIRE(music);
	REQUIRE(music->prefetch(2048) == 2048);
	Worker worker{ 1 };
	CHECK_FALSE(worker.attach(music, Frames + 1));
	CHECK(worker.readiness(*music, 1) == Readiness::Unregistered);
	CHECK(music->bufferedFrames() == 2048);
	Playback playback{ 1, 2 };
	const auto id = playback.queueStream(music);
	REQUIRE(id);
	REQUIRE(playback.queueSeek(*id, Frames - 32'768));
	playback.submit();
	std::array<float, 2 * 160> output{};
	playback.render(output.data(), 1);

	// 最初の要求の読み取り中に移動先を変更する。先読み済みの音も古い要求の結果も再生しない。
	gate->armed = true;
	REQUIRE(worker.attach(music));
	REQUIRE(gate->started.get_future().wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
	REQUIRE(playback.queueSeek(*id, Target));
	playback.submit();
	playback.render(output.data(), 1);
	const auto seeking = playback.snapshot(*id);
	REQUIRE(seeking);
	CHECK(seeking->state == Playback::VoiceState::Seeking);
	CHECK(seeking->sourceFrame == Target);
	CHECK(seeking->elapsedFrames == 0);
	CHECK(worker.readiness(*music, 1) == Readiness::Buffering);
	gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return worker.ready(*music, 2048); }));
	REQUIRE(music->bufferedFrames() == expected.size());
	playback.render(output.data(), 160);
	for (size_t i = 0; i < expected.size(); ++i)
	{
		if ((not (std::abs(output[2 * i] - expected[i].left) < 1e-6f))
			|| (not (std::abs(output[2 * i + 1] - expected[i].right) < 1e-6f)))
		{
			CAPTURE(i, output[2 * i], output[2 * i + 1], expected[i]);
			FAIL("Replaced seek output differs from offline PCM");
		}
	}
	const auto ended = playback.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == Playback::VoiceState::Ended);
	CHECK(ended->sourceFrame == Frames);
	CHECK(ended->elapsedFrames == expected.size());
	CHECK(music->underrunFrames() == 0);
}

TEST_CASE("AudioStreamWorker.registration_during_io_and_shutdown")
{
	const Blob bytes = Wave{ 20 }.encodeWAV(WAVSaveFormat::Float32Stereo);
	auto reader = std::make_unique<Test::GatedAudioReader>(bytes);
	auto* const gate = reader.get();
	const auto blocked = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
	auto secondReader = std::make_unique<Test::GatedAudioReader>(bytes);
	auto* const secondGate = secondReader.get();
	const auto warm = Stream::Open(std::move(secondReader), AudioFormat::WAV, 8);
	auto other = Test::OpenAudioStream(Wave{ 20 }, 8);
	REQUIRE(blocked);
	REQUIRE(warm);
	REQUIRE(warm->prefetch(4) == 4);
	REQUIRE(other);
	const std::weak_ptr<Stream> held = other;
	{
		Worker worker{ 3, Worker::Mode::Serial, 2 };
		gate->armed = true;
		secondGate->armed = true;
		auto started = gate->started.get_future();
		auto secondStarted = secondGate->started.get_future();
		REQUIRE(worker.attach(blocked));
		REQUIRE(started.wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
		CHECK(started.get() != std::this_thread::get_id());
		CHECK(worker.attach(warm));
		CHECK(worker.attach(other));
		CHECK_FALSE(worker.ready(*other, 1));
		gate->resume.set_value();

		// 未補充の other が先行する。残量が 2 < 4 でも同じ巡回内で再び選ばない。
		REQUIRE(secondStarted.wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
		CHECK(worker.ready(*other, 2));
		CHECK_FALSE(worker.ready(*other, 3));
		CHECK(worker.detach(*other));
		CHECK(worker.attach(other));
		other.reset();
		CHECK_FALSE(held.expired());
		CHECK_FALSE(worker.tryDetach(*warm));
		secondGate->resume.set_value();
		REQUIRE(worker.detach(*warm));
		CHECK(warm->bufferedFrames() >= 6);
	}
	CHECK(held.expired());
	CHECK(blocked->seekFrame(0));
}
