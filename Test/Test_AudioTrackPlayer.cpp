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

# include "AudioDeviceBackend.hpp"
# include "AudioStreamTest.hpp"
# include <Siv3D/Audio/AudioPlaybackSystem.hpp>
# include <Siv3D/Audio/AudioTrackPlayer.hpp>

namespace
{
	using s3d::detail::AudioLoop;
	using Player = s3d::detail::AudioTrackPlayer;
	using State = Player::State;
	using Stream = s3d::detail::AudioStream;
	using PlaybackSystem = s3d::detail::AudioPlaybackSystem;
	using Readiness = PlaybackSystem::Readiness;

	Wave Signal()
	{
		return Wave{ Array<StereoSampleFloat32>{ { 0.25f, -0.25f }, { 0.5f, -0.5f }, { 0.75f, -0.75f } } };
	}

	struct Output
	{
		Test::AudioDeviceBackend backend;
		PlaybackSystem system;

		explicit Output(const PlaybackSystem::Config config = {})
			: system{ config }
		{
			const auto settings = backend.config();
			REQUIRE(system.init(ma_backend_custom, &settings) == MA_SUCCESS);
		}

		Player makePlayer(const Wave& wave, const bool streaming)
		{
			return (streaming ? Player{ system, Test::OpenAudioStream(wave, 256) }
				: Player{ system, std::make_shared<const Wave>(wave) });
		}

		template <uint32 Frames>
		std::array<float, 2 * Frames> render()
		{
			REQUIRE(backend.currentDevice);
			std::array<float, 2 * Frames> output;
			output.fill(9);
			REQUIRE(ma_device_handle_backend_data_callback(backend.currentDevice, output.data(), nullptr, Frames) == MA_SUCCESS);
			return output;
		}

		void frame(const float value)
		{
			const auto output = render<1>();
			CHECK(output == std::array<float, 2>{ value, -value });
		}

		void waitForReady(const Player& player)
		{
			REQUIRE(Test::WaitForAudio([&] { return ((system.update() == MA_SUCCESS) && player.isReady()); }));
		}

		void waitForRelease(const Stream& stream)
		{
			REQUIRE(Test::WaitForAudio([&]
			{
				return ((system.update() == MA_SUCCESS) && (system.readiness(stream) == Readiness::Unregistered));
			}));
		}
	};

	struct BlockedRead
	{
		std::shared_ptr<Stream> stream;
		Test::GatedAudioReader* gate;

		explicit BlockedRead(const uint32 prefilled = 0)
		{
			auto reader = std::make_unique<Test::GatedAudioReader>(Signal().encodeWAV(WAVSaveFormat::Float32Stereo));
			gate = reader.get();
			stream = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
			REQUIRE(stream);
			REQUIRE(stream->prefetch(prefilled) == prefilled);
			gate->armed = true;
		}

		void wait()
		{
			REQUIRE(gate->started.get_future().wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
		}
	};
}

TEST_CASE("AudioTrackPlayer.explicit_preparation_and_short_stream")
{
	Output audio;
	const auto stream = Test::OpenAudioStream(Signal(), 8);
	REQUIRE(stream);
	const Player player{ audio.system, stream };
	CHECK(audio.system.readiness(*stream) == Readiness::Unregistered);
	CHECK(player.state() == State::Stopped);
	CHECK_FALSE(player.isReady());
	CHECK_FALSE(player.isPlaying());
	REQUIRE(player.prepare());
	REQUIRE(Test::WaitForAudio([&] { return player.isReady(); }));
	CHECK(player.state() == State::Stopped);
	CHECK_FALSE(player.isPlaying());
	CHECK(audio.backend.calls == "init");

	// 先読み目標に届く前に EOF になった短い曲も、先頭から一度だけ再生する。
	REQUIRE(player.play());
	REQUIRE(player.play());
	CHECK(player.state() == State::Starting);
	CHECK(player.isPlaying());
	audio.frame(0.25f);
	CHECK(player.state() == State::Playing);
	REQUIRE(player.play());
	audio.frame(0.5f);
	audio.frame(0.75f);
	CHECK(player.state() == State::Ended);
	CHECK_FALSE(player.isPlaying());
	CHECK(stream->underrunFrames() == 0);
	audio.waitForRelease(*stream);
	REQUIRE(player.play());
	REQUIRE(Test::WaitForAudio([&] { return player.isReady(); }));
	audio.frame(0.25f);
}

TEST_CASE("AudioTrackPlayer.start_without_game_update")
{
	Output audio;
	// 冒頭の 1 フレームだけが既に読めても、開始に必要な補充が終わるまで消費しない。
	BlockedRead input{ 1 };
	const Player player{ audio.system, input.stream };
	REQUIRE(player.play());
	input.wait();
	CHECK(player.isPlaying());
	CHECK_FALSE(player.isReady());
	audio.frame(0);
	CHECK(player.state() == State::Starting);
	CHECK(input.stream->positionFrames() == 0);
	CHECK(input.stream->underrunFrames() == 0);

	SECTION("Start as soon as the decoder finishes")
	{
		REQUIRE(audio.system.playOneShot(std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0.5f, -0.5f } })));
		audio.frame(0.5f);
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return (input.stream->bufferedFrames() == 3); }));
	}
	SECTION("Pause before the first frame")
	{
		REQUIRE(player.pause());
		CHECK(player.isPaused());
		CHECK_FALSE(player.isPlaying());
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return player.isReady(); }));
		audio.frame(0);
		CHECK(player.state() == State::Paused);
		CHECK(input.stream->positionFrames() == 0);
		REQUIRE(player.play());
		CHECK_FALSE(player.isPaused());
		CHECK(player.isPlaying());
	}
	audio.frame(0.25f);
	CHECK(player.state() == State::Playing);
}

TEST_CASE("AudioTrackPlayer.cancel_while_reading")
{
	Output audio;
	BlockedRead input;
	Player player{ audio.system, input.stream };
	REQUIRE(player.prepare());
	input.wait();

	SECTION("Cancel preparation alone")
	{
		REQUIRE(player.stop());
		input.gate->resume.set_value();
		audio.waitForRelease(*input.stream);
		CHECK_FALSE(player.isReady());
		CHECK(audio.backend.calls == "init");
	}
	SECTION("Cancel an accepted play")
	{
		REQUIRE(player.play());
		SECTION("Explicit stop")
		{
			REQUIRE(player.stop());
			CHECK_FALSE(player.isPlaying());
			CHECK(player.state() == State::Stopped);
		}
		SECTION("Last handle released")
		{
			player = Player{};
		}
		audio.frame(0);
		input.gate->resume.set_value();
		audio.waitForRelease(*input.stream);
		audio.frame(0);
		CHECK(input.stream->positionFrames() == 0);
	}
}

TEST_CASE("AudioTrackPlayer.stop_and_play_while_retiring")
{
	Output audio{ { 1, 1, 1 } };
	const auto stream = Test::OpenAudioStream(Signal(), 8);
	REQUIRE(stream);
	Player player{ audio.system, stream };
	REQUIRE(player.play());
	REQUIRE(Test::WaitForAudio([&] { return player.isReady(); }));
	audio.frame(0.25f);
	REQUIRE(player.stop());
	REQUIRE(player.play());
	CHECK(player.isPlaying());
	CHECK(player.state() == State::Starting);
	audio.frame(0);
	SECTION("Replay from the beginning")
	{
		audio.waitForReady(player);
		audio.frame(0.25f);
		audio.frame(0.5f);
	}
	SECTION("Change options before the previous registration retires")
	{
		REQUIRE(player.setOptions({ .volume = 0.5, .pan = -1, .speed = 2 }));
		audio.waitForReady(player);
		CHECK(audio.render<2>() == std::array<float, 4>{ 0.125f, 0, 0.375f, 0 });
		CHECK(player.state() == State::Ended);
	}
	SECTION("Cancel the queued replay")
	{
		REQUIRE(player.stop());
		audio.waitForRelease(*stream);
		audio.frame(0);
		CHECK(player.state() == State::Stopped);
	}
	SECTION("Release the last handle before registration")
	{
		player = Player{};
		audio.waitForRelease(*stream);
		audio.frame(0);
	}
	CHECK(audio.system.rejectedCommands() == 0);
}

TEST_CASE("AudioTrackPlayer.restart_does_not_replay_unread_pcm")
{
	Output audio;
	BlockedRead input{ 3 };
	const Player player{ audio.system, input.stream };
	REQUIRE(player.play());
	audio.frame(0.25f);
	REQUIRE(player.pause());
	REQUIRE(player.restart());
	CHECK(player.isPlaying());
	REQUIRE(player.pause());
	REQUIRE(player.play());
	audio.frame(0);
	input.wait();
	CHECK(player.state() == State::Seeking);
	SECTION("Pause while rewinding")
	{
		REQUIRE(player.pause());
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*input.stream) == Readiness::Ready); }));
		audio.frame(0);
		CHECK(player.isPaused());
		REQUIRE(player.play());
		audio.frame(0.25f);
	}
	SECTION("Stop without waiting for I/O")
	{
		REQUIRE(player.stop());
		audio.frame(0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
		CHECK(audio.system.readiness(*input.stream) == Readiness::Retiring);
		input.gate->resume.set_value();
		audio.waitForRelease(*input.stream);
		audio.frame(0);
	}
	CHECK(input.stream->underrunFrames() == 0);
}

TEST_CASE("AudioTrackPlayer.resampled_replay")
{
	Wave wave{ 1470, Arg::sampleRate = 44'100 };
	for (size_t i = 0; i < wave.size(); ++i)
	{
		const float value = (static_cast<float>(i % 37) / 64);
		wave[i].set(value, -value);
	}
	for (const auto format : { AudioFormat::WAV, AudioFormat::OggVorbis })
	{
		CAPTURE(format);
		Output audio;
		const auto stream = Stream::Open(std::make_unique<MemoryReader>(wave.encode(format)), format, 2048);
		REQUIRE(stream);
		const Player player{ audio.system, stream };
		REQUIRE(player.play());
		REQUIRE(Test::WaitForAudio([&] { return player.isReady(); }));
		const auto first = audio.render<64>();
		CHECK(first != std::array<float, 128>{});
		REQUIRE(player.stop());
		REQUIRE(player.play());
		audio.frame(0);
		audio.waitForReady(player);
		const auto replay = audio.render<64>();
		CHECK(replay == first);
	}
}

TEST_CASE("AudioTrackPlayer.restart_and_hold_at_start")
{
	Output audio;
	BlockedRead input{ 3 };
	const Player player{ audio.system, input.stream };
	REQUIRE(player.play());
	audio.frame(0.25f);
	REQUIRE(player.restart());
	REQUIRE(player.pause());
	audio.frame(0);
	input.wait();
	CHECK(player.isPaused());
	CHECK_FALSE(player.isReady());
	input.gate->resume.set_value();
	audio.waitForReady(player);
	audio.frame(0);
	CHECK(input.stream->positionFrames() == 0);
	REQUIRE(player.play());
	audio.frame(0.25f);
}

TEST_CASE("AudioTrackPlayer.no_implicit_preload_after_rejected_play")
{
	Output audio{ { 1, 2, 1 } }; // コマンド枠を残し、発音枠だけを使い切る。
	const auto stream = Test::OpenAudioStream(Signal(), 8);
	REQUIRE(stream);
	const Player player{ audio.system, stream };
	REQUIRE(audio.system.playOneShot(std::make_shared<const Wave>(Signal())));
	CHECK_FALSE(player.play());
	CHECK(player.state() == State::Stopped);
	CHECK(audio.system.readiness(*stream) == Readiness::Unregistered);
	REQUIRE(player.setLoop(AudioLoop{ 1, 2 }));
	REQUIRE(player.seekFrame(1));
	CHECK_FALSE(player.restart());
	CHECK(player.sourcePositionFrames() == 1);
	audio.frame(0.25f);
	audio.frame(0.5f);
	audio.frame(0.75f);
	REQUIRE(player.play());
	audio.waitForReady(player);
	audio.frame(0.5f);
	audio.frame(0.5f);
}

TEST_CASE("AudioTrackPlayer.rejected_start_preserves_staged_pcm")
{
	Output audio{ { 2, 1, 1 } };
	const auto stream = Test::OpenAudioStream(Signal(), 8);
	REQUIRE(stream);
	const Player player{ audio.system, stream };
	REQUIRE(player.seekFrame(1));
	REQUIRE(player.prepare());
	audio.waitForReady(player);
	REQUIRE(stream->bufferedFrames() == 2);
	const auto reject = [&]
	{
		CHECK_FALSE(player.restart(1s));
		CHECK_FALSE(player.play());
		CHECK(player.state() == State::Stopped);
		CHECK(player.sourcePositionFrames() == 1);
		CHECK(player.isReady());
		CHECK(stream->bufferedFrames() == 2);
	};

	SECTION("The device fails after the voice has been reserved")
	{
		audio.backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
		reject();
		audio.backend.failure = MA_SUCCESS;
	}
	SECTION("Only the command queue is full")
	{
		REQUIRE(audio.system.queueBusMute(0, false));
		REQUIRE(audio.system.submit() == MA_SUCCESS);
		reject();
		audio.frame(0);
	}
	SECTION("Another stream has taken the only worker slot")
	{
		const auto occupied = Test::OpenAudioStream(Signal(), 8);
		REQUIRE(occupied);
		const Player other{ audio.system, occupied };
		REQUIRE(other.play());
		audio.waitForReady(other);
		audio.frame(0.25f);
		REQUIRE(audio.system.readiness(*stream) == Readiness::Unregistered);
		CHECK_FALSE(player.seekFrame(2));
		reject();
		audio.frame(0.5f);
		audio.frame(0.75f);
		audio.waitForRelease(*occupied);
	}

	REQUIRE(player.play());
	REQUIRE(player.isReady());
	audio.frame(0.5f);
	audio.frame(0.75f);
	CHECK(player.state() == State::Ended);
	CHECK(player.elapsedFrames() == 2);
}

TEST_CASE("AudioTrackPlayer.rejected_restart_releases_new_preparation")
{
	Output audio{ { 1, 1, 1 } };
	const auto stream = Test::OpenAudioStream(Signal(), 8);
	REQUIRE(stream);
	const Player player{ audio.system, stream };
	REQUIRE(player.seekFrame(2));
	audio.backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
	REQUIRE_FALSE(player.restart());
	CHECK(player.state() == State::Stopped);
	CHECK(player.sourcePositionFrames() == 2);
	CHECK_FALSE(player.isReady());
	audio.waitForRelease(*stream);
	audio.backend.failure = MA_SUCCESS;
	REQUIRE(player.play());
	audio.waitForReady(player);
	audio.frame(0.75f);
}

TEST_CASE("AudioTrackPlayer.accepted_replay_reports_late_failure")
{
	Output audio{ { 1, 1 } };
	const auto player = audio.makePlayer(Signal(), false);
	REQUIRE(player.play());
	audio.frame(0.25f);
	REQUIRE(player.stop());
	REQUIRE(player.play());
	REQUIRE(player.state() == State::Starting);
	audio.frame(0);
	// 前の再生が終わってから、受理済みの再生を update() が処理するまでに唯一の枠を使う。
	REQUIRE(audio.system.playOneShot(std::make_shared<const Wave>(Signal())));
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK(player.state() == State::Failed);
	CHECK_FALSE(player.isPlaying());
}

TEST_CASE("AudioTrackPlayer.yield_registration_during_read")
{
	Output audio{ { 1, 1, 1, 1 } };
	BlockedRead input{ 1 };
	const Player next{ audio.system, input.stream };
	REQUIRE(next.prepare());
	input.wait();
	REQUIRE(next.isReady());
	const Player now{ audio.system, Test::OpenAudioStream(Signal(), 8) };
	REQUIRE(now.play());
	CHECK(now.state() == State::Starting);
	CHECK_FALSE(now.isReady());
	input.gate->resume.set_value();
	audio.waitForReady(now);
	audio.frame(0.25f);
	CHECK(input.stream->positionFrames() == 0);
	CHECK(next.isReady());
}

TEST_CASE("AudioTrackPlayer.prepared_pcm_does_not_block_another_track")
{
	Output audio{ { 1, 1, 1 } };
	const auto first = Test::OpenAudioStream(Signal(), 8);
	const auto second = Test::OpenAudioStream(Signal(), 8);
	REQUIRE(first);
	REQUIRE(second);
	const Player next{ audio.system, first };
	const Player now{ audio.system, second };
	REQUIRE(next.prepare());
	REQUIRE(Test::WaitForAudio([&] { return next.isReady(); }));
	REQUIRE(now.play());
	REQUIRE(Test::WaitForAudio([&] { return now.isReady(); }));
	audio.frame(0.25f);
	CHECK(first->bufferedFrames() == 3);
	CHECK(next.isReady());
	REQUIRE(now.stop());
	audio.frame(0);
	audio.waitForRelease(*second);
	REQUIRE(next.play());
	audio.frame(0.25f);
}

TEST_CASE("AudioTrackPlayer.shared_controls_and_last_owner")
{
	Output audio;
	Player owner{ audio.system, std::make_shared<const Wave>(Signal()) };
	{
		const Player copy = owner;
		REQUIRE(copy.play());
		REQUIRE(owner.pause());
		CHECK(copy.isPaused());
		audio.frame(0);
		REQUIRE(copy.play());
		CHECK(owner.isPlaying());
		audio.frame(0.25f);
		REQUIRE(owner.pause());
		audio.frame(0);
		REQUIRE(copy.play());
	}
	audio.frame(0.5f);
	REQUIRE(owner.restart());
	audio.frame(0.25f);
	owner = Player{};
	audio.frame(0);
}

TEST_CASE("AudioTrackPlayer.stop_with_full_command_ring")
{
	Output audio{ { 1, 1 } };
	Player player{ audio.system, std::make_shared<const Wave>(Signal()) };
	REQUIRE(player.play());
	SECTION("Stop in the same frame")
	{
		REQUIRE(player.stop());
	}
	SECTION("Destroy in the same frame")
	{
		player = Player{};
	}
	audio.frame(0);
	REQUIRE(audio.system.playOneShot(std::make_shared<const Wave>(Signal())));
	audio.frame(0.25f);
	CHECK(audio.system.rejectedCommands() == 0);
}

TEST_CASE("AudioTrackPlayer.options_and_restart_are_independent_of_command_ring")
{
	Output audio{ { 1, 1 } };
	const Player player{ audio.system, std::make_shared<const Wave>(Signal()) };
	const auto copy = player;
	// 唯一のコマンド枠は開始要求が使用中。最新の 3 項目は最初のブロックから一緒に適用する。
	REQUIRE(player.play());
	REQUIRE(player.setOptions({ .volume = 0.1, .pan = 0.3, .speed = 0.75 }));
	CHECK(copy.getOptions().volume == 0.1);
	CHECK(copy.getOptions().pan == 0.3);
	REQUIRE(copy.setOptions({ .volume = 0.5, .pan = -1, .speed = 2 }));
	CHECK(audio.render<1>() == std::array<float, 2>{ 0.125f, 0 });
	CHECK(player.sourcePositionFrames() == 2);

	// 別バッチのミュートを送信せずに、再スタート・一時停止・設定変更を受理する。
	REQUIRE(audio.system.queueBusMute(0, true));
	REQUIRE(copy.restart());
	REQUIRE(player.pause());
	REQUIRE(player.setOptions({ .volume = 1.5, .pan = 1, .speed = 0.5 }));
	audio.frame(0);
	CHECK(player.isPaused());
	CHECK(copy.elapsedFrames() == 0);
	CHECK(copy.sourcePositionFrames() == 0);
	REQUIRE(copy.play());
	CHECK(audio.render<2>() == std::array<float, 4>{ 0, -0.375f, 0, -0.5625f });
	REQUIRE(audio.system.submit() == MA_SUCCESS);
	audio.frame(0);
	CHECK(audio.system.rejectedCommands() == 0);
}

TEST_CASE("AudioTrackPlayer.small_stream_rejects_whole_speed_change")
{
	Output audio;
	const Player player{ audio.system, Test::OpenAudioStream(Signal(), 3) };
	REQUIRE(player.prepare());
	audio.waitForReady(player);
	REQUIRE(player.setOptions({ .volume = 0.5, .pan = 1 }));
	// float に変換すると 1 になる速度も、原指定では等速ではない。
	CHECK_FALSE(player.setOptions({ .volume = 1, .pan = -1, .speed = 1.000000001 }));
	REQUIRE(player.play());
	CHECK_FALSE(player.setOptions({ .volume = 2, .pan = 0, .speed = 0.5 }));
	const auto options = player.getOptions();
	CHECK(options.volume == 0.5);
	CHECK(options.pan == 1);
	CHECK(options.speed == 1);
	CHECK(audio.render<3>() == std::array<float, 6>{ 0, -0.125f, 0, -0.25f, 0, -0.375f });
	CHECK(player.state() == State::Ended);
}

TEST_CASE("AudioTrackPlayer.terminal_state_survives_slot_reuse")
{
	Output audio{ { 1, 2 } };
	const Player player{ audio.system, std::make_shared<const Wave>(Signal()) };
	REQUIRE(player.play());
	audio.frame(0.25f);
	audio.frame(0.5f);
	audio.frame(0.75f);

	// 終了を問い合わせる前に同じ枠が使われる。効果音は操作ハンドルも音源も残さずに鳴らす。
	REQUIRE(audio.system.playOneShot(std::make_shared<const Wave>(Signal()), { .volume = 0.5f }));
	CHECK_FALSE(player.play());
	CHECK_FALSE(player.restart());
	CHECK(player.state() == State::Ended);
	CHECK_FALSE(player.isPlaying());
	CHECK(player.sourcePositionFrames() == 3);
	CHECK(player.elapsedFrames() == 3);
	audio.frame(0.125f);
	audio.frame(0.25f);
}

TEST_CASE("AudioTrackPlayer.source_loop_before_continuous_conversion")
{
	// 44.1 kHz で秒数を経由すると切り捨てで 1 フレームずれる位置から再生する。
	constexpr size_t Start = 1'001;
	const Wave tail = Signal();
	for (const uint32 rate : { 44'100u, 48'000u })
	{
		Wave source{ Start };
		source.append(tail);
		source.setSampleRate(rate);
		// 1 フレームの区間を 144 回追加。原音 147 フレーム全体を一度だけ変換する。
		Wave joined{ 147, Arg::sampleRate = rate };
		joined.fill(tail[1]);
		joined.front() = tail[0];
		joined.back() = tail[2];
		const Wave expected = WaveProcessing::Resample(std::move(joined), 48'000);
		REQUIRE(expected.size() == ((rate == 44'100) ? 160 : 147));

		for (const bool streaming : { false, true })
		{
			CAPTURE(rate, streaming);
			const bool direct = ((not streaming) && (rate == 48'000));
			Output audio{ { 1, 4, (direct ? 0u : 1u) } };
			const auto player = audio.makePlayer(source, streaming);
			CHECK(player.sourceSampleRate() == rate);
			CHECK(player.sourceFrameCount() == source.size());
			REQUIRE(player.setLoop(AudioLoop{ Start + 1, Start + 2, 144 }));
			CHECK_FALSE(player.setLoop(AudioLoop{ 1, 1 }));
			CHECK_FALSE(player.setLoop(AudioLoop{ 0, source.size() + 1 }));
			REQUIRE(player.seekFrame(Start));
			const auto copy = player;
			REQUIRE(copy.loop());
			CHECK(copy.loop()->repeats == 144);
			CHECK(copy.sourcePositionFrames() == Start);
			REQUIRE(copy.play());
			audio.waitForReady(player);
			CHECK_FALSE(player.setLoop(none));
			const auto first = audio.render<48>();
			REQUIRE(copy.pause());
			audio.frame(0);
			CHECK(player.sourcePositionFrames() == Start + 1);
			CHECK(player.elapsedFrames() == 48);
			REQUIRE(player.play());
			const auto last = audio.render<113>();
			for (size_t i = 0; i < 161; ++i)
			{
				const auto* sample = ((i < 48) ? &first[2 * i] : &last[2 * (i - 48)]);
				const auto target = ((i < expected.size()) ? expected[i] : StereoSampleFloat32::Zero());
				if ((not (std::abs(sample[0] - target.left) < 1e-6f)) || (not (std::abs(sample[1] - target.right) < 1e-6f)))
				{
					CAPTURE(i, sample[0], sample[1], target);
					FAIL("Loop output differs from continuous conversion");
				}
			}
			REQUIRE(audio.system.playOneShot(std::make_shared<const Wave>(Signal())));
			CHECK(copy.state() == State::Ended);
			CHECK(copy.sourcePositionFrames() == source.size());
			CHECK(copy.elapsedFrames() == expected.size());
		}
	}
}

TEST_CASE("AudioTrackPlayer.time_boundaries_use_the_source_rate")
{
	Output audio;
	const Wave wave{ 100ms, Arg::sampleRate = 44'100 };
	const auto player = audio.makePlayer(wave, false);
	REQUIRE(player.duration() == wave.duration());
	REQUIRE(player.setLoop(5ms, 10ms, 2));
	CHECK_FALSE(player.setLoop(-1ms, 5ms));
	CHECK_FALSE(player.setLoop(10ms, 101ms));
	CHECK_FALSE(player.setLoop(5ms, 5ms + 1us));
	REQUIRE(player.loop());
	CHECK(player.loop()->begin == 221);
	CHECK(player.loop()->end == 441);
	CHECK(player.loop()->repeats == 2);
	REQUIRE(player.seek(player.duration()));
	CHECK(player.sourcePositionFrames() == wave.size());
	const Duration start{ 1'001.0 / 44'100 };
	REQUIRE(player.seek(start));
	CHECK_FALSE(player.seek(-1ms));
	CHECK_FALSE(player.seek(101ms));
	CHECK(player.position() == start);
	REQUIRE(player.play());
	audio.waitForReady(player);
	(void)audio.render<160>();
	CHECK(player.sourcePositionFrames() == (1'001 + 147));
	CHECK(player.position() == Duration{ 1'148.0 / 44'100 });
	CHECK(player.elapsed() == Duration{ 160.0 / 48'000 });
}

TEST_CASE("AudioTrackPlayer.coalesces_transport_requests_in_order")
{
	Output audio{ { 1, 1 } };
	const auto player = audio.makePlayer(Signal(), false);
	REQUIRE(player.setLoop(AudioLoop{ 0, 2 }));
	REQUIRE(player.play());
	audio.frame(0.25f);
	REQUIRE(audio.system.queueBusMute(1, true));
	REQUIRE(audio.system.submit() == MA_SUCCESS);
	// 通常のコマンドキューが満杯でも、最新位置・経過時間のリセット・一時停止をまとめて伝える。
	REQUIRE(player.restart());
	REQUIRE(player.seekFrame(1));
	REQUIRE(player.pause());
	REQUIRE(player.exitLoop());
	audio.frame(0);
	CHECK(player.sourcePositionFrames() == 1);
	CHECK(player.elapsedFrames() == 0);
	CHECK(player.isPaused());
	REQUIRE(player.play());
	audio.frame(0.5f);
	audio.frame(0.75f);
	CHECK(player.state() == State::Ended);
	REQUIRE(player.play());
	REQUIRE(player.exitLoop());
	REQUIRE(player.seekFrame(2));
	REQUIRE(player.restart());
	audio.frame(0.25f);
	audio.frame(0.5f);
	audio.frame(0.25f);
	CHECK(player.elapsedFrames() == 3);
}

TEST_CASE("AudioTrackPlayer.rejected_move_preserves_preparation")
{
	Output audio;
	const auto stream = Test::OpenAudioStream(Signal(), 8);
	const Player player{ audio.system, stream };
	REQUIRE(player.seekFrame(1));
	REQUIRE(player.prepare());
	audio.waitForReady(player);
	REQUIRE(audio.system.queueBusMute(0, true));
	CHECK_FALSE(player.seekFrame(2));
	CHECK_FALSE(player.restart());
	CHECK(player.sourcePositionFrames() == 1);
	CHECK(player.isReady());
	CHECK(stream->bufferedFrames() == 2);
	audio.system.discard();
	REQUIRE(player.seekFrame(player.sourceFrameCount()));
	audio.waitForReady(player);
	CHECK(player.sourcePositionFrames() == 3);
	CHECK(stream->bufferedFrames() == 0);
	REQUIRE(player.restart());
	audio.waitForReady(player);
	audio.frame(0.25f);
}

TEST_CASE("AudioTrackPlayer.seek_before_start_and_during_pause")
{
	for (const bool streaming : { false, true })
	{
		CAPTURE(streaming);
		Output audio;
		const auto player = audio.makePlayer(Signal(), streaming);
		REQUIRE(player.seekFrame(1));
		CHECK_FALSE(player.seekFrame(4));
		CHECK(player.state() == State::Stopped);
		CHECK(player.sourcePositionFrames() == 1);
		CHECK(player.elapsedFrames() == 0);
		CHECK(audio.backend.calls == "init");
		REQUIRE(player.play());
		audio.waitForReady(player);
		audio.frame(0.5f);
		CHECK(player.sourcePositionFrames() == 2);
		REQUIRE(player.pause());
		REQUIRE(player.seekFrame(0));
		audio.frame(0);
		audio.waitForReady(player);
		CHECK(player.isPaused());
		CHECK(player.sourcePositionFrames() == 0);
		CHECK(player.elapsedFrames() == 1);
		REQUIRE(player.play());
		CHECK_FALSE(player.seekFrame(4));
		audio.frame(0.25f);
		CHECK(player.elapsedFrames() == 2);
		REQUIRE(player.stop());
		CHECK(player.sourcePositionFrames() == 0);
		CHECK(player.elapsedFrames() == 0);
	}
}

TEST_CASE("AudioTrackPlayer.seek_during_decode_replaces_the_target")
{
	Output audio;
	BlockedRead input{ 3 };
	const Player player{ audio.system, input.stream };
	REQUIRE(player.play());
	audio.frame(0.25f);
	REQUIRE(player.seekFrame(0));
	CHECK_FALSE(player.isReady());
	audio.frame(0);
	input.wait();
	CHECK(player.state() == State::Seeking);
	CHECK(player.sourcePositionFrames() == 0);
	REQUIRE(player.seekFrame(2));
	audio.frame(0);
	CHECK(player.sourcePositionFrames() == 2);
	CHECK(player.elapsedFrames() == 1);
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*input.stream) == Readiness::Ready); }));
	audio.frame(0.75f);
	CHECK(player.state() == State::Ended);
	CHECK(player.sourcePositionFrames() == 3);
	CHECK(player.elapsedFrames() == 2);
}

TEST_CASE("AudioTrackPlayer.seek_to_eof_skips_whole_track_loop")
{
	for (const bool streaming : { false, true })
	{
		for (const bool playing : { false, true })
		{
			CAPTURE(streaming, playing);
			Output audio;
			const auto player = audio.makePlayer(Signal(), streaming);
			REQUIRE(player.setLoop(AudioLoop{}));
			if (playing)
			{
				REQUIRE(player.play());
				audio.waitForReady(player);
				audio.frame(0.25f);
			}
			REQUIRE(player.seekFrame(3));
			if (not playing)
			{
				REQUIRE(player.play());
			}
			const bool ended = Test::WaitForAudio([&]
			{
				if (audio.backend.currentDevice)
				{
					audio.frame(0);
				}
				return (player.state() == State::Ended);
			});
			REQUIRE(ended);
			CHECK(player.sourcePositionFrames() == 3);
			CHECK(player.elapsedFrames() == (playing ? 1 : 0));
			REQUIRE(player.play());
			audio.waitForReady(player);
			audio.frame(0.25f);
			CHECK(player.elapsedFrames() == 1);
		}
	}
}

TEST_CASE("AudioTrackPlayer.change_loop_after_preparation_and_stop")
{
	Output audio;
	const auto stream = Test::OpenAudioStream(Signal(), 8, AudioLoop{ 1, 2 });
	const Player player{ audio.system, stream };
	REQUIRE(player.loop());
	CHECK(player.loop()->begin == 1);
	REQUIRE(player.prepare());
	audio.waitForReady(player);
	CHECK_FALSE(player.setLoop(none));
	// 準備済みの PCM を、ループ区間の終端から始まるアウトロ 1 フレームで置き換える。
	REQUIRE(player.seekFrame(2));
	audio.waitForReady(player);
	CHECK_FALSE(player.seekFrame(4));
	CHECK(player.sourcePositionFrames() == 2);
	CHECK(stream->bufferedFrames() == 1);
	CHECK(audio.backend.calls == "init");
	REQUIRE(player.stop());
	REQUIRE(player.setLoop(AudioLoop{ 1, 2, 1 }));
	REQUIRE(player.play());
	audio.waitForReady(player);
	audio.frame(0.25f);
	audio.frame(0.5f);
	audio.frame(0.5f);
	audio.frame(0.75f);
	CHECK(player.state() == State::Ended);
	REQUIRE(player.stop());
	REQUIRE(player.setLoop(none));
	CHECK_FALSE(player.loop());
	REQUIRE(player.play());
	audio.waitForReady(player);
	audio.frame(0.25f);
	audio.frame(0.5f);
	audio.frame(0.75f);
	CHECK(player.state() == State::Ended);
}

TEST_CASE("AudioTrackPlayer.replace_loop_and_position_while_read_is_retiring")
{
	Output audio{ { 1, 1, 1 } };
	BlockedRead input;
	const Player player{ audio.system, input.stream };
	REQUIRE(player.prepare());
	input.wait();
	CHECK_FALSE(player.setLoop(AudioLoop{}));
	REQUIRE(player.stop());
	REQUIRE(player.setLoop(AudioLoop{ 1, 2, 1 }));
	REQUIRE(player.play());
	REQUIRE(player.seekFrame(1));
	REQUIRE(player.pause());
	CHECK_FALSE(player.isReady());
	CHECK(player.sourcePositionFrames() == 1);
	CHECK(audio.backend.calls == "init");
	input.gate->resume.set_value();
	audio.waitForReady(player);
	audio.frame(0);
	CHECK(player.isPaused());
	CHECK(player.elapsedFrames() == 0);
	REQUIRE(player.play());
	audio.frame(0.5f);
	audio.frame(0.5f);
	audio.frame(0.75f);
	CHECK(player.state() == State::Ended);
}

TEST_CASE("AudioTrackPlayer.exit_loop_keeps_prefetch_and_next_play_policy")
{
	for (const bool streaming : { false, true })
	{
		CAPTURE(streaming);
		Output audio;
		const auto stream = (streaming ? Test::OpenAudioStream(Signal(), 4) : nullptr);
		const auto player = (streaming ? Player{ audio.system, stream } : Player{ audio.system, std::make_shared<const Wave>(Signal()) });
		REQUIRE(player.setLoop(AudioLoop{ 1, 2 }));
		REQUIRE(player.play());
		audio.waitForReady(player);
		REQUIRE(player.exitLoop());
		audio.frame(0.25f);
		if (stream)
		{
			// 先読み済みの 0, 1, 1, 1 の次にアウトロの 2 が入る。
			REQUIRE(Test::WaitForAudio([&] { return (stream->status() == s3d::detail::AudioReadStatus::End); }));
			audio.frame(0.5f);
			audio.frame(0.5f);
		}
		audio.frame(0.5f);
		audio.frame(0.75f);
		CHECK(player.state() == State::Ended);
		REQUIRE(player.loop());
		REQUIRE(player.play());
		audio.waitForReady(player);
		audio.frame(0.25f);
		audio.frame(0.5f);
		audio.frame(0.5f);
	}
}

TEST_CASE("AudioTrackPlayer.preserve_unsubmitted_batch_and_retry_device_start")
{
	Output audio;
	const auto source = std::make_shared<const Wave>(Signal());
	const Player player{ audio.system, source };
	SECTION("Only the original batch is submitted")
	{
		REQUIRE(audio.system.queuePlay(source));
		CHECK_FALSE(player.play());
		CHECK_FALSE(audio.system.playOneShot(source));
		CHECK(audio.backend.calls == "init");
		REQUIRE(audio.system.submit() == MA_SUCCESS);
		audio.frame(0.25f);
	}
	SECTION("A failed start must not leave a second play behind")
	{
		audio.backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
		CHECK_FALSE(player.play());
		CHECK_FALSE(player.isPlaying());
		CHECK_FALSE(audio.system.playOneShot(source));
		audio.backend.failure = MA_SUCCESS;
		REQUIRE(player.play());
		audio.frame(0.25f);
	}
}

TEST_CASE("AudioTrackPlayer.failed_initial_decode")
{
	const Blob bytes = Signal().encodeWAV(WAVSaveFormat::Float32Stereo);
	const auto broken = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 8);
	REQUIRE(broken);
	SECTION("Failure after accepting play")
	{
		Output audio;
		BlockedRead input;
		// 同じワーカーの先行する読み取りを止め、要求を受理した後にだけ復号を失敗させる。
		REQUIRE(audio.system.prepareStream(input.stream));
		input.wait();
		const Player player{ audio.system, broken };
		REQUIRE(player.play());
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*broken) == Readiness::Error); }));
		audio.frame(0);
		CHECK(player.state() == State::Failed);
		CHECK_FALSE(player.isPlaying());
		audio.waitForRelease(*broken);
		CHECK_FALSE(player.play());
		CHECK(player.state() == State::Failed);
	}
	SECTION("Failed preparation leaves the only slot available")
	{
		Output audio{ { 1, 1, 1 } };
		const Player player{ audio.system, broken };
		REQUIRE(player.prepare());
		REQUIRE(Test::WaitForAudio([&] { return (player.state() == State::Failed); }));
		const Player other{ audio.system, Test::OpenAudioStream(Signal(), 8) };
		REQUIRE(other.play());
		audio.waitForReady(other);
		audio.frame(0.25f);
		CHECK(player.state() == State::Failed);
	}
}

TEST_CASE("AudioTrackPlayer.outlives_playback_system")
{
	Player player;
	CHECK_FALSE(player.play());
	{
		Output audio;
		player = Player{ audio.system, Test::OpenAudioStream(Signal(), 8) };
		REQUIRE(player.play());
	}
	CHECK_FALSE(player.isPlaying());
	CHECK_FALSE(player.isReady());
	CHECK_FALSE(player.play());
	CHECK_FALSE(player.prepare());
}
