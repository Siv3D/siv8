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
	Output audio{ { 1, 1, 1 } };
	const auto stream = Test::OpenAudioStream(Signal(), 8);
	REQUIRE(stream);
	const Player player{ audio.system, stream };
	REQUIRE(audio.system.playOneShot(std::make_shared<const Wave>(Signal())));
	CHECK_FALSE(player.play());
	CHECK_FALSE(player.isPlaying());
	CHECK(audio.system.readiness(*stream) == Readiness::Unregistered);
	audio.frame(0.25f);
	audio.frame(0.5f);
	audio.frame(0.75f);
	REQUIRE(player.play());
	audio.waitForReady(player);
	audio.frame(0.25f);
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

TEST_CASE("AudioTrackPlayer.terminal_state_survives_slot_reuse")
{
	Output audio{ { 1, 1 } };
	const Player player{ audio.system, std::make_shared<const Wave>(Signal()) };
	REQUIRE(player.play());
	audio.frame(0.25f);
	audio.frame(0.5f);
	audio.frame(0.75f);

	// 終了を問い合わせる前に同じ枠が使われる。効果音は操作ハンドルも音源も残さずに鳴らす。
	REQUIRE(audio.system.playOneShot(std::make_shared<const Wave>(Signal()), { .volume = 0.5f }));
	CHECK(player.state() == State::Ended);
	CHECK_FALSE(player.isPlaying());
	audio.frame(0.125f);
	audio.frame(0.25f);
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
