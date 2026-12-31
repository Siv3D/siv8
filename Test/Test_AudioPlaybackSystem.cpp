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
# include <Siv3D/Audio/CAudio.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace
{
	using Backend = Test::AudioDeviceBackend;
	using Mixer = s3d::detail::AudioMixer;
	using PlaybackSystem = s3d::detail::AudioPlaybackSystem;
	using Track = PlaybackSystem::Track;
	using VoiceID = PlaybackSystem::VoiceID;
	using State = s3d::detail::AudioDevice::State;
	using Stream = s3d::detail::AudioStream;
	using Readiness = PlaybackSystem::Readiness;
	using s3d::detail::AudioLoop;
	using namespace std::chrono_literals;

	void Init(PlaybackSystem& system, Backend& backend)
	{
		const auto config = backend.config();
		REQUIRE(system.init(ma_backend_custom, &config) == MA_SUCCESS);
	}

	bool WaitForRelease(PlaybackSystem& system, const Stream& stream)
	{
		return Test::WaitForAudio([&]
		{
			return ((system.update() == MA_SUCCESS) && (system.readiness(stream) == Readiness::Unregistered));
		});
	}

	template <size_t Frames>
	std::array<float, 2 * Frames> Render(Backend& backend)
	{
		std::array<float, 2 * Frames> output;
		output.fill(9);
		REQUIRE(backend.currentDevice);
		REQUIRE(ma_device_handle_backend_data_callback(backend.currentDevice, output.data(), nullptr, Frames) == MA_SUCCESS);
		return output;
	}

	std::shared_ptr<const Wave> Sample(const float value)
	{
		return std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { value, -value } });
	}
}

TEST_CASE("AudioPlaybackSystem.engine_stays_idle_until_first_submit")
{
	// 実機の有無にかかわらず、エンジンの起動だけでは出力を開かない。
	const auto state = SIV3D_ENGINE(Audio)->playback().state();
	CHECK(((state == State::Idle) || (state == State::Unavailable)));

	Backend backend;
	{
		CAudio audio;
		ISiv3DAudio& component = audio;
		auto& system = component.playback();
		Init(system, backend);
		backend.count = 1;
		CHECK(component.enumerateMicrophones().size() == 1);
		CHECK(system.submit() == MA_SUCCESS);
		component.update();
		CHECK(backend.calls == "init");

		auto source = Sample(0.25f);
		const std::weak_ptr<const Wave> held = source;
		const auto id = system.queuePlay(source);
		REQUIRE(id);
		source.reset();
		component.update();
		CHECK(backend.calls == "init");
		REQUIRE(system.submit() == MA_SUCCESS);
		CHECK(system.state() == State::Running);
		CHECK(backend.calls == "init open start");
		CHECK(system.positionFrames() == 0);
		CHECK(Render<2>(backend) == std::array<float, 4>{ 0.25f, -0.25f, 0, 0 });
		CHECK_FALSE(system.contains(*id));
		CHECK_FALSE(held.expired());
		component.update();
		CHECK(held.expired());
	}
	CHECK(backend.calls == "init open start close uninit");
}

// 実機出力を開くため、起動直後の状態を確認する通常テストとは別のプロセスで単独実行する。
TEST_CASE("Playback.default_output_and_silent_voice", "[.audio-device]")
{
	const auto& system = SIV3D_ENGINE(Audio)->playback();
	constexpr auto bus = AudioMixer::Effects;
	const double original = bus.getVolume();
	const ScopeExit restore{ [=] { bus.setVolume(original); } };
	REQUIRE(bus.setVolume(0.75, 100ms));
	REQUIRE(bus.isFading());

	const bool prepared = AudioMixer::PrepareOutput();
	CHECK(bus.getVolume() == 0.75);
	CHECK(bus.isFading());
	CHECK(system.positionFrames() == 0);
	INFO("This test requires a working default output device");
	REQUIRE(prepared);
	REQUIRE(system.state() == State::Prepared);

	// 既定のエンジンに接続されたまま、初回の発音と自然終了を公開 API から観測する。
	const SoundEffect silent{ Wave{ 500ms } };
	const auto voice = silent.playOneShot();
	REQUIRE(voice.isPlaying());
	CHECK(silent.activeVoiceCount() == 1);
	REQUIRE(Test::WaitForAudio([&] { return (not voice.isPlaying()); }));
	CHECK(silent.activeVoiceCount() == 0);
	CHECK_FALSE(bus.isFading());
}

TEST_CASE("AudioPlaybackSystem.unavailable_then_prepare_and_discard")
{
	Backend backend;
	PlaybackSystem system;
	const auto stream = Test::OpenAudioStream(Wave{ 8 }, 8);
	REQUIRE(stream);
	CHECK(system.init(ma_backend_null) == MA_NO_BACKEND);
	CHECK(system.prepareOutput() == MA_NO_BACKEND);
	CHECK_FALSE(system.queuePlay(Sample(1)));
	CHECK_FALSE(system.prepareStream(stream));
	CHECK_FALSE(system.queueStream(stream));
	CHECK_FALSE(system.queueStop({}));
	CHECK_FALSE(system.queueBusGain(0, 1));
	CHECK_FALSE(system.queueBusMute(Mixer::MasterBus, true));
	CHECK(system.positionFrames() == 0);
	CHECK(system.rejectedCommands() == 0);

	Init(system, backend);
	REQUIRE(system.prepareOutput() == MA_SUCCESS);
	CHECK(system.state() == State::Prepared);
	auto source = Sample(1);
	const auto id = system.queuePlay(source);
	REQUIRE(id);
	system.discard();
	CHECK_FALSE(system.contains(*id));
	CHECK(system.submit() == MA_SUCCESS);
	CHECK(backend.calls == "init open");
}

TEST_CASE("AudioPlaybackSystem.start_failure_consumes_no_audio")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	const auto stream = Test::OpenAudioStream(Wave{ Array<StereoSampleFloat32>{ { 0, 0.5f }, { 0, 1 } } }, 8);
	REQUIRE(stream);
	REQUIRE(system.prepareStream(stream));
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*stream) == Readiness::Ready); }));
	const auto id = system.queueStream(stream);
	REQUIRE(id);
	REQUIRE(system.queuePlay(Sample(0.25f)));
	backend.count = 1;
	for (const auto failure : { MA_FAILED_TO_OPEN_BACKEND_DEVICE, MA_FAILED_TO_START_BACKEND_DEVICE })
	{
		backend.failure = failure;
		CHECK(system.submit() == failure);
		CHECK(system.state() == State::Idle);
		CHECK(system.enumerateMicrophones().size() == 1);
		CHECK(system.contains(*id));
	}

	// バックエンドは停止通知を送り、さらに start が戻る前に出力を要求する。
	backend.failure = MA_SUCCESS;
	backend.disconnectOnStart = true;
	backend.output.fill(1);
	CHECK(system.submit() == MA_FAILED_TO_START_BACKEND_DEVICE);
	CHECK(backend.output == std::array<float, 8>{});
	CHECK(system.contains(*id));
	CHECK(stream->positionFrames() == 0);
	CHECK(system.positionFrames() == 0);
	backend.disconnectOnStart = false;
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ 0.25f, 0.25f, 0, 1 });
	CHECK_FALSE(system.contains(*id));
	CHECK(stream->positionFrames() == 2);
	system.discard();
	CHECK(system.readiness(*stream) == Readiness::Unregistered);
	CHECK(stream->seekFrame(0));
}

TEST_CASE("AudioPlaybackSystem.first_play_can_reopen_an_unavailable_prepared_output")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	SECTION("Preparation failed")
	{
		constexpr uint32 bus = AudioMixer::Effects.index();
		REQUIRE(system.setBusVolume(bus, 0.75, 100ms));
		backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
		CHECK(system.prepareOutput() == MA_FAILED_TO_OPEN_BACKEND_DEVICE);
		CHECK(system.state() == State::Idle);
		CHECK(system.getBusVolume(bus) == 0.75);
		CHECK(system.isBusFading(bus));
		backend.failure = MA_SUCCESS;
	}
	SECTION("Prepared device was lost before the first play")
	{
		REQUIRE(system.prepareOutput() == MA_SUCCESS);
		backend.notify(ma_device_notification_type_stopped);
		CHECK(system.state() == State::Disconnected);
	}
	REQUIRE(system.playOneShot(Sample(0.25f)));
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.25f, -0.25f });
}

TEST_CASE("AudioPlaybackSystem.throttle_one_shots_after_repeated_initial_output_failures")
{
	Backend backend;
	PlaybackSystem system{ { 1, 1 } };
	Init(system, backend);
	SoundEffect click{ Wave{ Array<StereoSampleFloat32>{ { 0.5f, 0 } } } };
	system.bindSoundEffect(click);
	const PlaybackSystem::Clock::time_point now{};
	backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
	for (uint32 i = 0; i < 60; ++i)
	{
		REQUIRE_FALSE(click.playOneShot());
	}
	CHECK(backend.calls == "init open open");
	CHECK(click.activeVoiceCount() == 0);
	REQUIRE(system.update(now) == MA_SUCCESS);
	REQUIRE(system.update(now + 999ms) == MA_SUCCESS);
	CHECK_FALSE(system.playOneShot(Sample(1)));

	// 期限が来ただけでは開かない。次の 1 回が失敗したら、再び 1 秒待つ。
	REQUIRE(system.update(now + 1s) == MA_SUCCESS);
	CHECK(backend.calls == "init open open");
	backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
	REQUIRE_FALSE(click.playOneShot());
	CHECK_FALSE(click.playOneShot());
	REQUIRE(system.update(now + 1s) == MA_SUCCESS);
	backend.failure = MA_SUCCESS;
	REQUIRE(system.update(now + 1999ms) == MA_SUCCESS);
	CHECK_FALSE(click.playOneShot());
	CHECK(backend.calls == "init open open open start close");
	CHECK(system.positionFrames() == 0);

	REQUIRE(system.update(now + 2s) == MA_SUCCESS);
	REQUIRE(click.playOneShot(0.5));
	CHECK(backend.calls == "init open open open start close open start");
	CHECK(Render<2>(backend) == std::array<float, 4>{ 0.25f, 0, 0, 0 });
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.explicit_output_retry_during_one_shot_wait")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	const PlaybackSystem::Clock::time_point now{};
	backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
	CHECK_FALSE(system.playOneShot(Sample(1)));
	CHECK_FALSE(system.playOneShot(Sample(1)));
	REQUIRE(system.update(now) == MA_SUCCESS);
	CHECK(system.prepareOutput() == MA_FAILED_TO_OPEN_BACKEND_DEVICE);
	backend.failure = MA_SUCCESS;
	CHECK_FALSE(system.playOneShot(Sample(1)));
	CHECK(backend.calls == "init open open open");

	const auto music = system.makeTrack(Sample(0.25f));
	SECTION("Successful preparation permits the next effect")
	{
		REQUIRE(system.prepareOutput() == MA_SUCCESS);
		CHECK(system.state() == State::Prepared);
		REQUIRE(system.playOneShot(Sample(0.25f)));
	}
	SECTION("Explicit playback can start immediately")
	{
		REQUIRE(music.play());
	}
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.25f, -0.25f });

	// 開始直後に切断しても、初回の待機期限は再接続に使わない。
	backend.notify(ma_device_notification_type_stopped);
	REQUIRE(system.update(now + 500ms) == MA_SUCCESS);
	REQUIRE(system.update(now + 1s) == MA_SUCCESS);
	CHECK(system.state() == State::Disconnected);
	REQUIRE(system.update(now + 1500ms) == MA_SUCCESS);
	CHECK(system.state() == State::Running);
}

TEST_CASE("AudioPlaybackSystem.prepare_output_preserves_the_first_play_and_the_retry_interval")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	REQUIRE(system.prepareOutput() == MA_SUCCESS);
	REQUIRE(system.prepareOutput() == MA_SUCCESS);
	CHECK(system.state() == State::Prepared);
	CHECK(backend.calls == "init open");
	REQUIRE(system.playOneShot(Sample(0.25f)));
	CHECK(system.prepareOutput() == MA_SUCCESS);
	CHECK(backend.calls == "init open start");
	CHECK(system.positionFrames() == 0);
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.25f, -0.25f });

	// 停止直後と再オープン失敗後の両方で、準備要求は自動復帰の待ち時間を短縮しない。
	const PlaybackSystem::Clock::time_point now{};
	backend.notify(ma_device_notification_type_stopped);
	REQUIRE(system.prepareOutput() == MA_DEVICE_NOT_STARTED);
	REQUIRE(system.update(now) == MA_SUCCESS);
	backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
	REQUIRE(system.update(now + 1s) == MA_FAILED_TO_OPEN_BACKEND_DEVICE);
	backend.failure = MA_SUCCESS;
	CHECK(system.state() == State::Idle);
	CHECK(system.prepareOutput() == MA_DEVICE_NOT_STARTED);
	CHECK(system.update(now + 1999ms) == MA_SUCCESS);
	CHECK(backend.calls == "init open start close open");
	REQUIRE(system.update(now + 2s) == MA_SUCCESS);
	CHECK(system.prepareOutput() == MA_SUCCESS);
	CHECK(backend.calls == "init open start close open open start");
}

TEST_CASE("AudioPlaybackSystem.mix_then_clip_and_collect")
{
	Backend backend;
	PlaybackSystem system{ { 3, 3 } };
	Init(system, backend);
	const auto positive = Sample(0.75f);
	REQUIRE(system.queuePlay(positive, { 0, 1, AudioLoop{} }));
	REQUIRE(system.queuePlay(positive, { 0, 1, AudioLoop{} }));
	REQUIRE(system.queuePlay(Sample(-0.75f), { 1 }));
	CHECK_FALSE(system.queuePlay(positive));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<3>(backend) == std::array<float, 6>{ 1, -1, 0.75f, -0.75f, 1, -1 });
	CHECK(system.positionFrames() == 3);
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.reconnect_preserves_stream_and_commands")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	const Wave source{ Array<StereoSampleFloat32>{ { 1, 0 }, { 0.5f, 0 }, { 0.25f, 0 }, { 0, 1 } } };
	auto stream = Test::OpenAudioStream(source, 8, AudioLoop{ 1, 3 });
	REQUIRE(stream);
	REQUIRE(system.prepareStream(stream));
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*stream) == Readiness::Ready); }));
	const auto id = system.queueStream(stream);
	REQUIRE(id);
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ 1, 0, 0.5f, 0 });

	const PlaybackSystem::Clock::time_point now{};
	backend.notify(ma_device_notification_type_stopped);
	REQUIRE(system.update(now) == MA_SUCCESS);
	CHECK(backend.calls == "init open start");
	backend.notify(ma_device_notification_type_rerouted);
	REQUIRE(system.update(now + 2s) == MA_SUCCESS);
	CHECK(backend.calls == "init open start");
	CHECK(system.positionFrames() == 2);

	backend.notify(ma_device_notification_type_stopped);
	REQUIRE(system.update(now + 3s) == MA_SUCCESS);
	backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
	CHECK(system.update(now + 4s) == MA_FAILED_TO_OPEN_BACKEND_DEVICE);
	CHECK(system.update(now + 4100ms) == MA_SUCCESS);
	CHECK(backend.calls == "init open start close open");
	REQUIRE(system.queueGain(*id, 0.5f, 2, 2));
	REQUIRE(system.queueStop(*id, 5));
	REQUIRE(system.submit() == MA_SUCCESS);
	backend.failure = MA_SUCCESS;
	backend.disconnectOnStart = true;
	CHECK(system.update(now + 5s) == MA_FAILED_TO_START_BACKEND_DEVICE);
	CHECK(system.positionFrames() == 2);
	CHECK(stream->positionFrames() == 2);
	backend.disconnectOnStart = false;
	REQUIRE(system.update(now + 6s) == MA_SUCCESS);
	CHECK(system.state() == State::Running);
	CHECK(system.positionFrames() == 2);
	CHECK(Render<4>(backend) == std::array<float, 8>{ 0.125f, 0, 0.25f, 0, 0.125f, 0, 0, 0 });
	CHECK(system.positionFrames() == 6);
	CHECK(stream->positionFrames() == 5);
	CHECK_FALSE(system.contains(*id));
	REQUIRE(WaitForRelease(system, *stream));
}

TEST_CASE("AudioPlaybackSystem.reconnect_preserves_active_sounds_without_replaying_missed_one_shots")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	const auto music = system.makeTrack(std::make_shared<const Wave>(Array<StereoSampleFloat32>{
		{ 0.125f, 0 }, { 0.25f, 0 }, { 0.375f, 0 }, { 0.5f, 0 } }));
	SoundEffect click{ Wave{ Array<StereoSampleFloat32>{ { 0, 0.25f }, { 0, 0.125f } } } };
	system.bindSoundEffect(click);
	REQUIRE(music.play());
	const auto playing = click.playOneShot(AudioMixer::UI);
	const auto cancelled = click.playOneShot(AudioMixer::UI);
	REQUIRE(playing);
	REQUIRE(cancelled);
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.125f, 0.5f });

	const PlaybackSystem::Clock::time_point now{};
	backend.notify(ma_device_notification_type_stopped);
	// ゲーム側の次の update() を待たず、通知を受けた時点で新しい効果音を断る。
	const auto missed = click.playOneShot();
	CHECK_FALSE(missed);
	CHECK_FALSE(missed.stop());
	REQUIRE(system.update(now) == MA_SUCCESS);
	REQUIRE(system.state() == State::Disconnected);
	CHECK_FALSE(click.playOneShot(0.5));
	CHECK(click.activeVoiceCount() == 2);

	backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
	REQUIRE(system.update(now + 1s) == MA_FAILED_TO_OPEN_BACKEND_DEVICE);
	CHECK(system.state() == State::Idle);
	REQUIRE(cancelled.stop());
	REQUIRE(system.setBusVolume(AudioMixer::UI.index(), 0.5));
	for (uint32 i = 0; i < 160; ++i)
	{
		REQUIRE_FALSE(click.playOneShot(AudioMixer::UI));
	}
	CHECK(click.activeVoiceCount() == 1);
	CHECK(playing);
	CHECK_FALSE(cancelled);
	backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
	REQUIRE(system.update(now + 2s) == MA_FAILED_TO_START_BACKEND_DEVICE);
	CHECK_FALSE(click.playOneShot({ .volume = 0.5 }));

	backend.failure = MA_SUCCESS;
	REQUIRE(system.update(now + 3s) == MA_SUCCESS);
	REQUIRE(system.state() == State::Running);
	CHECK(system.positionFrames() == 1);
	CHECK(music.positionFrames() == 1);

	// 生き残った 1 音の続きだけが変更後の音量で鳴る。復帰後の新しい要求はすぐに受け付ける。
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.25f, 0.0625f });
	CHECK_FALSE(playing);
	REQUIRE(click.playOneShot(AudioMixer::UI));
	CHECK(Render<2>(backend) == std::array<float, 4>{ 0.375f, 0.125f, 0.5f, 0.0625f });
	CHECK(click.activeVoiceCount() == 0);
	CHECK(music.positionFrames() == 4);
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.one_shots_follow_automatic_device_restart")
{
	Backend backend;
	backend.notifyOnStop = false;
	PlaybackSystem system{ { 1, 1 } };
	Init(system, backend);
	const auto sound = Sample(0.25f);
	REQUIRE(system.playOneShot(sound));
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.25f, -0.25f });
	REQUIRE(system.update() == MA_SUCCESS);

	// 停止通知が届かない場合や経路変更が先に通知される場合も実際の稼働状態を使う。
	REQUIRE(ma_device_stop(backend.currentDevice) == MA_SUCCESS);
	CHECK_FALSE(system.playOneShot(sound));
	REQUIRE(system.update() == MA_SUCCESS);
	backend.notify(ma_device_notification_type_rerouted);
	CHECK_FALSE(system.playOneShot(sound));
	REQUIRE(ma_device_start(backend.currentDevice) == MA_SUCCESS);
	REQUIRE(system.playOneShot(sound));
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.25f, -0.25f });
	CHECK(backend.calls == "init open start stop start");
}

TEST_CASE("AudioPlaybackSystem.stream_controls_and_bus_routing_survive_reconnect")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	constexpr uint32 Bus = (Mixer::BusCount - 1);
	REQUIRE(system.queueBusGain(Bus, 0.5f));
	REQUIRE(system.queueBusMute(0, true));
	const Wave wave{ Array<StereoSampleFloat32>{ { 0.25f, -0.25f }, { 0.5f, -0.5f }, { 0.75f, -0.75f }, { 1, -1 } } };
	const auto stream = Test::OpenAudioStream(wave, 8);
	REQUIRE(stream);
	REQUIRE(system.prepareStream(stream));
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*stream) == Readiness::Ready); }));
	const auto id = system.queueStream(stream, 0, 1, { .volume = 0.5f, .pan = -1, .speed = 0.5f, .bus = Bus });
	REQUIRE(id);
	const auto pending = system.snapshot(*id);
	REQUIRE(pending);
	CHECK(pending->controls.volume == 0.5f);
	CHECK(pending->controls.pan == -1);
	CHECK(pending->controls.speed == 0.5f);
	CHECK(pending->controls.bus == Bus);
	CHECK(backend.calls == "init");
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.0625f, 0 });

	// 再接続後も原音の端数位置とバスのゲインはそのまま。
	const PlaybackSystem::Clock::time_point now{};
	backend.notify(ma_device_notification_type_stopped);
	REQUIRE(system.update(now) == MA_SUCCESS);
	REQUIRE(system.update(now + 1s) == MA_SUCCESS);
	CHECK(backend.calls == "init open start close open start");
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.09375f, 0 });
	REQUIRE(system.queueVolume(*id, 1));
	REQUIRE(system.queuePan(*id, 1));
	REQUIRE(system.queueSpeed(*id, 2));
	REQUIRE(system.queueBus(*id, 0));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<1>(backend) == std::array<float, 2>{});
	REQUIRE(system.queueBusMute(0, false));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ 0, -1, 0, 0 });
	REQUIRE(WaitForRelease(system, *stream));
	const auto ended = system.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == PlaybackSystem::VoiceState::Ended);
	CHECK(ended->controls.volume == 1);
	CHECK(ended->controls.pan == 1);
	CHECK(ended->controls.speed == 2);
	CHECK(ended->controls.bus == 0);
	CHECK(ended->sourceFrame == wave.size());
	CHECK(stream->underrunFrames() == 0);
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.group_speed_requires_every_stream_to_support_it")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	const Wave wave{ Array<StereoSampleFloat32>{ { 0, 0.25f }, { 0, 0.5f }, { 0, 0.75f } } };
	const auto stream = Test::OpenAudioStream(wave, Mixer::MinSpeedBuffer - 1);
	REQUIRE(stream);
	REQUIRE(system.prepareStream(stream));
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*stream) == Readiness::Ready); }));
	CHECK_FALSE(system.queueStream(stream, 0, 1, { .speed = 2 }));
	std::array tracks{
		Track{ .wave = Sample(0.5f), .loop = AudioLoop{}, .controls = { .pan = -1, .speed = 2 } },
		Track{ .stream = stream, .controls = { .speed = 2 } } };
	std::array<VoiceID, 2> ids{};
	CHECK_FALSE(system.queueSynchronized(tracks, 0, ids));
	CHECK(system.readiness(*stream) == Readiness::Ready);
	tracks[0].controls.speed = tracks[1].controls.speed = 1;
	REQUIRE(system.queueSynchronized(tracks, 0, ids));

	// 直接の指定は予約時に、同期中の他の音源を介した指定は合成時に拒否する。
	CHECK_FALSE(system.queueSpeed(ids[1], 2));
	REQUIRE(system.queueSpeed(ids[0], 2));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ 0.5f, 0.25f, 0.5f, 0.5f });
	CHECK(system.rejectedCommands() == 1);
	for (const auto id : ids)
	{
		const auto state = system.snapshot(id);
		REQUIRE(state);
		CHECK(state->controls.speed == 1);
	}
}

TEST_CASE("AudioPlaybackSystem.preparation_cancel_during_io")
{
	Backend backend;
	PlaybackSystem system{ { 1, 1, 1 } };
	Init(system, backend);
	auto reader = std::make_unique<Test::GatedAudioReader>(Wave{ 10 }.encodeWAV(WAVSaveFormat::Float32Stereo));
	auto* const gate = reader.get();
	const auto stream = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
	REQUIRE(stream);
	CHECK_FALSE(system.queueStream(stream));
	gate->armed = true;
	auto started = gate->started.get_future();
	REQUIRE(system.prepareStream(stream));
	REQUIRE(started.wait_for(5s) == std::future_status::ready);
	CHECK(system.readiness(*stream) == Readiness::Buffering);
	CHECK_FALSE(system.queueStream(stream));
	CHECK_FALSE(system.prepareStream(stream));
	CHECK(system.cancelPreparation(*stream));
	CHECK_FALSE(system.cancelPreparation(*stream));
	CHECK(system.update() == MA_SUCCESS);
	CHECK(system.readiness(*stream) == Readiness::Retiring);
	CHECK_FALSE(stream->seekFrame(0));
	CHECK(backend.calls == "init");
	gate->resume.set_value();

	REQUIRE(WaitForRelease(system, *stream));
	CHECK(stream->seekFrame(0));
	REQUIRE(system.prepareStream(stream));
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*stream) == Readiness::Ready); }));
	REQUIRE(system.queuePlay(Sample(1)));
	CHECK_FALSE(system.queueStream(stream));
	system.discard();
	REQUIRE(system.queueStream(stream));
	CHECK_FALSE(system.cancelPreparation(*stream));
	system.discard();
	CHECK(system.readiness(*stream) == Readiness::Unregistered);
	CHECK(stream->seekFrame(0));
	CHECK(backend.calls == "init");
}

TEST_CASE("AudioPlaybackSystem.blocked_read_allows_other_streams_to_refill")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	auto reader = std::make_unique<Test::GatedAudioReader>(Sample(0.25f)->encodeWAV(WAVSaveFormat::Float32Stereo));
	auto* const gate = reader.get();
	const auto blocked = Stream::Open(std::move(reader), AudioFormat::WAV, 4);
	REQUIRE(blocked);
	gate->armed = true;
	REQUIRE(system.prepareStream(blocked));
	REQUIRE(gate->started.get_future().wait_for(5s) == std::future_status::ready);

	// 先頭の読み込みを止めたまま、残る 2 曲はそれぞれリングを 3 回使い切る。
	const auto left = Test::OpenAudioStream(Wave{ Array<StereoSampleFloat32>(6, StereoSampleFloat32{ 0.5f, 0 }) }, 2);
	const auto right = Test::OpenAudioStream(Wave{ Array<StereoSampleFloat32>(6, StereoSampleFloat32{ 0, -0.25f }) }, 2);
	REQUIRE(system.prepareStream(left));
	REQUIRE(system.prepareStream(right));
	const auto ready = [&]
	{
		return ((system.readiness(*left) == Readiness::Ready) && (system.readiness(*right) == Readiness::Ready));
	};
	REQUIRE(Test::WaitForAudio(ready));
	REQUIRE(system.queueStream(left));
	REQUIRE(system.queueStream(right));
	REQUIRE(system.submit() == MA_SUCCESS);
	for (uint32 i = 0; i < 3; ++i)
	{
		REQUIRE(Test::WaitForAudio(ready));
		CHECK(Render<2>(backend) == std::array<float, 4>{ 0.5f, -0.25f, 0.5f, -0.25f });
	}
	CHECK(left->underrunFrames() == 0);
	CHECK(right->underrunFrames() == 0);

	// 読み込みがタイムアウトして後続が進んだ場合は、解除待ちにも再生可能にもならない。
	REQUIRE(system.cancelPreparation(*blocked));
	CHECK(system.readiness(*blocked) == Readiness::Retiring);
	gate->resume.set_value();
	REQUIRE(WaitForRelease(system, *blocked));
	REQUIRE(system.prepareStream(blocked));
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*blocked) == Readiness::Ready); }));
	REQUIRE(system.queueStream(blocked));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.25f, -0.25f });
}

TEST_CASE("AudioPlaybackSystem.failed_stream_does_not_block_effects")
{
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	const Blob bytes = Wave{ 32 }.encodeWAV(WAVSaveFormat::Float32Stereo);
	const auto broken = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 32);
	REQUIRE(broken);
	REQUIRE(system.prepareStream(broken));
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*broken) == Readiness::Error); }));
	CHECK_FALSE(system.queueStream(broken));
	CHECK(system.cancelPreparation(*broken));
	REQUIRE(system.queuePlay(Sample(0.5f)));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0.5f, -0.5f });
}

TEST_CASE("AudioPlaybackSystem.abandoned_preparation_frees_its_slot")
{
	Backend backend;
	PlaybackSystem system{ { 1, 1, 1 } };
	Init(system, backend);
	auto stream = Test::OpenAudioStream(Wave{ 5 }, 8);
	REQUIRE(stream);
	const std::weak_ptr<Stream> held = stream;
	REQUIRE(system.prepareStream(stream));
	stream.reset();
	REQUIRE(Test::WaitForAudio([&] { return ((system.update() == MA_SUCCESS) && held.expired()); }));
	const auto next = Test::OpenAudioStream(Wave{ 3 }, 8);
	CHECK(system.prepareStream(next));
	CHECK(backend.calls == "init");
}

TEST_CASE("AudioPlaybackSystem.stop_during_refill")
{
	Backend backend;
	PlaybackSystem system{ { 1, 2, 1, 4 } };
	Init(system, backend);
	const Wave wave{ Array<StereoSampleFloat32>(16, StereoSampleFloat32{ 0.25f, -0.5f }) };
	auto reader = std::make_unique<Test::GatedAudioReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo));
	auto* const gate = reader.get();
	const auto stream = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(4) == 4);
	gate->armed = true;
	auto started = gate->started.get_future();
	REQUIRE(system.prepareStream(stream));
	REQUIRE(started.wait_for(5s) == std::future_status::ready);
	const auto id = system.queueStream(stream);
	REQUIRE(id);
	REQUIRE(system.queueStop(*id, 2));
	REQUIRE(system.submit() == MA_SUCCESS);

	// 復号が止まっている間も別スレッドの出力とゲーム側の回収を進められる。
	std::array<float, 8> output{};
	ma_result result = MA_ERROR;
	std::jthread callback{ [&]
	{
		result = ma_device_handle_backend_data_callback(backend.currentDevice, output.data(), nullptr, 4);
	} };
	callback.join();
	CHECK(result == MA_SUCCESS);
	CHECK(output == std::array<float, 8>{ 0.25f, -0.5f, 0.25f, -0.5f, 0, 0, 0, 0 });
	CHECK_FALSE(system.contains(*id));
	CHECK(system.update() == MA_SUCCESS);
	CHECK(system.readiness(*stream) == Readiness::Retiring);
	CHECK_FALSE(stream->seekFrame(0));
	gate->resume.set_value();
	REQUIRE(WaitForRelease(system, *stream));
	CHECK(stream->positionFrames() == 2);
	CHECK(stream->bufferedFrames() == 6);
	CHECK(stream->seekFrame(0));
}

TEST_CASE("AudioPlaybackSystem.reused_voice_retires_the_original_stream")
{
	Backend backend;
	PlaybackSystem system{ { 1, 4, 2 } };
	Init(system, backend);
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, 0 }, { 0, 1 }, { 0, -1 } } };
	auto first = Test::OpenAudioStream(wave, 8);
	const auto next = Test::OpenAudioStream(wave, 4, AudioLoop{ 1, 2 });
	REQUIRE(first);
	REQUIRE(next);
	const std::weak_ptr<Stream> held = first;
	REQUIRE(system.prepareStream(first));
	REQUIRE(system.prepareStream(next));
	REQUIRE(Test::WaitForAudio([&]
	{
		return ((system.readiness(*first) == Readiness::Ready) && (system.readiness(*next) == Readiness::Ready));
	}));
	const auto oldID = system.queueStream(first);
	REQUIRE(oldID);
	first.reset();
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<3>(backend) == std::array<float, 6>{ 1, 0, 0, 1, 0, -1 });
	CHECK_FALSE(system.contains(*oldID));
	CHECK_FALSE(held.expired());

	const auto id = system.queueStream(next);
	REQUIRE(id);
	CHECK_FALSE(system.queueStop(*oldID));
	CHECK_FALSE(system.queueExitLoop(*oldID));
	CHECK(system.update() == MA_SUCCESS);
	CHECK(held.expired());
	REQUIRE(system.queueExitLoop(*id));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<4>(backend) == std::array<float, 8>{ 1, 0, 0, 1, 0, 1, 0, 1 });
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*next) == Readiness::Ready); }));
	CHECK(Render<1>(backend) == std::array<float, 2>{ 0, -1 });
	CHECK_FALSE(system.contains(*id));
	CHECK(system.update() == MA_SUCCESS);
	CHECK(next->seekFrame(0));
}

TEST_CASE("AudioPlaybackSystem.synchronized_group_waits_for_every_stream")
{
	Backend backend;
	PlaybackSystem system{ { 3, 3, 2 } };
	Init(system, backend);
	const auto first = Test::OpenAudioStream(Wave{ Array<StereoSampleFloat32>{ { 1, 0 }, { -1, 0 } } }, 4);
	REQUIRE(first);
	REQUIRE(system.prepareStream(first));
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*first) == Readiness::Ready); }));

	const Wave wave{ Array<StereoSampleFloat32>{ { 0, -1 }, { 0, 1 } } };
	auto reader = std::make_unique<Test::GatedAudioReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo));
	auto* const gate = reader.get();
	auto started = gate->started.get_future();
	const auto second = Stream::Open(std::move(reader), AudioFormat::WAV, 4);
	REQUIRE(second);
	gate->armed = true;
	REQUIRE(system.prepareStream(second));
	REQUIRE(started.wait_for(5s) == std::future_status::ready);
	REQUIRE(system.readiness(*second) == Readiness::Buffering);

	// 不成立のグループは先行する効果音も、準備済みのストリームも消費しない。
	const auto effect = system.queuePlay(Sample(0.25f));
	REQUIRE(effect);
	const std::array tracks{ Track{ .stream = first }, Track{ .stream = second, .gain = 0.5f } };
	const std::array duplicate{ tracks[0], tracks[0] };
	std::array ids{ *effect, *effect };
	CHECK_FALSE(system.queueSynchronized(duplicate, 2, ids));
	CHECK_FALSE(system.queueSynchronized(tracks, 2, ids));
	CHECK(ids == std::array{ *effect, *effect });
	CHECK(system.contains(*effect));
	CHECK(system.readiness(*first) == Readiness::Ready);
	gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*second) == Readiness::Ready); }));
	REQUIRE(system.queueSynchronized(tracks, 2, ids));
	CHECK_FALSE(system.cancelPreparation(*first));
	CHECK_FALSE(system.cancelPreparation(*second));

	// 出力開始の失敗後も同じ予約をまとめて再試行する。
	backend.disconnectOnStart = true;
	CHECK(system.submit() == MA_FAILED_TO_START_BACKEND_DEVICE);
	CHECK(system.contains(ids[0]));
	CHECK(system.contains(ids[1]));
	CHECK(first->positionFrames() == 0);
	CHECK(second->positionFrames() == 0);
	backend.disconnectOnStart = false;
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<3>(backend) == std::array<float, 6>{ 0.25f, -0.25f, 0, 0, 1, -0.5f });
	CHECK(Render<1>(backend) == std::array<float, 2>{ -1, 0.5f });
	REQUIRE(WaitForRelease(system, *first));
	REQUIRE(WaitForRelease(system, *second));
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.synchronized_mixed_group_retries_and_stops_outgoing_stream")
{
	// 先行する効果音により再生枠またはコマンドの空きが 1 つ不足する。
	for (const auto config : { PlaybackSystem::Config{ 2, 3 }, PlaybackSystem::Config{ 3, 2 } })
	{
		CAPTURE(config.maxVoices, config.maxCommands);
		Backend backend;
		PlaybackSystem system{ config };
		Init(system, backend);
		const auto stream = Test::OpenAudioStream(Wave{ Array<StereoSampleFloat32>(7, StereoSampleFloat32{ 0.5f, 0 }) }, 8);
		REQUIRE(stream);
		REQUIRE(system.prepareStream(stream));
		REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*stream) == Readiness::Ready); }));
		const auto wave = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0, 1 } });
		const std::array tracks{ Track{ .stream = stream }, Track{ .wave = wave, .gain = 0, .loop = AudioLoop{} } };
		std::array<VoiceID, 2> ids{};
		REQUIRE(system.queuePlay(Sample(0.25f)));
		CHECK_FALSE(system.queueSynchronized(tracks, 3, ids));
		REQUIRE(system.submit() == MA_SUCCESS);
		CHECK(Render<1>(backend) == std::array<float, 2>{ 0.25f, -0.25f });
		REQUIRE(system.queueSynchronized(tracks, 3, ids));
		REQUIRE(system.submit() == MA_SUCCESS);
		CHECK(Render<1>(backend) == std::array<float, 2>{});

		// ブロック内で切り替わる。元の音源はゲインが 0 になる時刻で読み取りを終える。
		REQUIRE(system.queueCrossfade(ids[0], ids[1], 4, 8, 0.5f, PlaybackSystem::FadeOutAction::Stop));
		REQUIRE(system.submit() == MA_SUCCESS);
		CHECK(Render<7>(backend) == std::array<float, 14>{
			0, 0, 0.5f, 0, 0.5f, 0, 0.375f, 0.125f, 0.25f, 0.25f, 0.125f, 0.375f, 0, 0.5f });
		REQUIRE(WaitForRelease(system, *stream));
		CHECK(stream->positionFrames() == 5);
		const auto stopped = system.snapshot(ids[0]);
		REQUIRE(stopped);
		CHECK(stopped->state == PlaybackSystem::VoiceState::Stopped);
		const auto playing = system.snapshot(ids[1]);
		REQUIRE(playing);
		CHECK(playing->state == PlaybackSystem::VoiceState::Playing);
		CHECK(playing->elapsedFrames == 6);
		CHECK(system.rejectedCommands() == 0);
	}
}

TEST_CASE("AudioPlaybackSystem.synchronized_wav_and_vorbis_crossfade")
{
	// 同じ時間のイントロとループを持つ異なるレートの 2 本。先読みが揃ってから同じバッチで開始する。
	const auto signal = [](const uint32 rate)
	{
		Wave wave{ (rate / 2), Arg::sampleRate = rate };
		for (size_t i = 0; i < wave.size(); ++i)
		{
			wave[i].set(static_cast<float>(i % 59 + 1) / 128, -static_cast<float>(i % 31 + 1) / 64);
		}
		return wave;
	};
	const auto reference = [](const Wave& source)
	{
		const size_t length = (source.sampleRate() / 5);
		Wave joined = source.slice(0, 2 * length);
		for (size_t i = 0; i < 5; ++i)
		{
			joined.append(source.subview(length, length));
		}
		joined.append(source.subview(2 * length));
		return WaveProcessing::Resample(joined, 48'000);
	};
	const Wave wav = signal(48'000);
	const Blob bytes = signal(44'100).encodeOggVorbis();
	const Wave vorbis = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(vorbis.size() == 22'050);
	const Wave a = reference(wav);
	const Wave b = reference(vorbis);
	REQUIRE(a.size() == 72'000);
	REQUIRE(b.size() == a.size());

	const auto first = Test::OpenAudioStream(wav, 8193, AudioLoop{ 9600, 19'200, 5 });
	const auto next = Stream::Open(std::make_unique<MemoryReader>(bytes), AudioFormat::OggVorbis, 8193, AudioLoop{ 8820, 17'640, 5 });
	REQUIRE(first);
	REQUIRE(next);
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	REQUIRE(system.prepareStream(first));
	REQUIRE(system.prepareStream(next));
	const auto ready = [&]
	{
		return ((system.readiness(*first) == Readiness::Ready) && (system.readiness(*next) == Readiness::Ready));
	};
	REQUIRE(Test::WaitForAudio(ready));
	const std::array tracks{ Track{ .stream = first }, Track{ .stream = next, .gain = 0 } };
	std::array<VoiceID, 2> ids{};
	REQUIRE(system.queueSynchronized(tracks, 0, ids));
	constexpr size_t Begin = 36'577, End = 50'023;
	REQUIRE(system.queueCrossfade(ids[0], ids[1], Begin, End));
	REQUIRE(system.submit() == MA_SUCCESS);

	constexpr size_t Block = 509;
	for (size_t pos = 0; pos < a.size(); pos += Block)
	{
		REQUIRE(Test::WaitForAudio(ready));
		const auto output = Render<Block>(backend);
		for (size_t i = 0; i < Block; ++i)
		{
			const size_t frame = (pos + i);
			const double t = Clamp(((static_cast<double>(frame) - Begin) / (End - Begin)), 0.0, 1.0);
			const float left = ((frame < a.size()) ? static_cast<float>(a[frame].left * (1 - t) + b[frame].left * t) : 0.0f);
			const float right = ((frame < a.size()) ? static_cast<float>(a[frame].right * (1 - t) + b[frame].right * t) : 0.0f);
			if ((not (std::abs(output[2 * i] - left) < 1e-6f)) || (not (std::abs(output[2 * i + 1] - right) < 1e-6f)))
			{
				CAPTURE(frame, left, right, output[2 * i], output[2 * i + 1]);
				FAIL("Crossfade differs from the offline mix");
			}
		}
	}
	CHECK_FALSE(system.contains(ids[0]));
	CHECK_FALSE(system.contains(ids[1]));
	CHECK(first->positionFrames() == a.size());
	CHECK(next->positionFrames() == b.size());
	CHECK(first->underrunFrames() == 0);
	CHECK(next->underrunFrames() == 0);
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.shutdown_without_another_update")
{
	Backend backend;
	const auto stream = Test::OpenAudioStream(Wave{ 64 }, 8, AudioLoop{});
	REQUIRE(stream);
	std::weak_ptr<const Wave> pending;
	{
		PlaybackSystem system;
		Init(system, backend);
		REQUIRE(system.prepareStream(stream));
		REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*stream) == Readiness::Ready); }));
		REQUIRE(system.queueStream(stream));
		REQUIRE(system.submit() == MA_SUCCESS);
		(void) Render<8>(backend);
		auto effect = Sample(1);
		pending = effect;
		REQUIRE(system.queuePlay(effect));
		effect.reset();
		backend.notify(ma_device_notification_type_stopped);
		CHECK_FALSE(pending.expired());
		CHECK_FALSE(stream->seekFrame(0));
	}
	CHECK(backend.calls == "init open start close uninit");
	CHECK(pending.expired());
	CHECK(stream->seekFrame(0));
}

TEST_CASE("AudioPlaybackSystem.pause_at_stream_loop_boundary")
{
	using VoiceState = PlaybackSystem::VoiceState;
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, 0 }, { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } } };
	const auto stream = Test::OpenAudioStream(wave, 4, AudioLoop{ 1, 3, 1 });
	REQUIRE(stream);
	REQUIRE(system.prepareStream(stream));
	const auto ready = [&] { return (system.readiness(*stream) == Readiness::Ready); };
	REQUIRE(Test::WaitForAudio(ready));
	const auto id = system.queueStream(stream);
	REQUIRE(id);
	REQUIRE(system.queueGain(*id, 0.5f, 0, 4));
	REQUIRE(system.queuePause(*id, 3));
	REQUIRE(system.submit() == MA_SUCCESS);
	const auto pending = system.snapshot(*id);
	REQUIRE(pending);
	CHECK(pending->state == VoiceState::Pending);
	CHECK(Render<5>(backend) == std::array<float, 10>{ 1, 0, 0, 0.875f, 0.75f, 0, 0, 0, 0, 0 });

	// 先読みが末尾まで進んでも、再開位置は折り返し先、フェードは 3 フレーム目のまま。
	REQUIRE(Test::WaitForAudio(ready));
	CHECK(Render<2>(backend) == std::array<float, 4>{});
	REQUIRE(system.update() == MA_SUCCESS);
	CHECK(system.positionFrames() == 7);
	CHECK(stream->bufferedFrames() == 4);
	const auto paused = system.snapshot(*id);
	REQUIRE(paused);
	CHECK(paused->state == VoiceState::Paused);
	CHECK(paused->elapsedFrames == 3);
	CHECK(paused->sourceFrame == 1);
	CHECK(paused->sourceSampleRate == 48'000);
	REQUIRE(system.queueResume(*id, 8));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<3>(backend) == std::array<float, 6>{ 0, 0, 0, 0.625f, 0.5f, 0 });

	// ミュート中はアウトロの 1 フレーム目を消費する。
	REQUIRE(system.queueMute(*id, true));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<1>(backend) == std::array<float, 2>{});
	const auto muted = system.snapshot(*id);
	REQUIRE(muted);
	CHECK(muted->state == VoiceState::Playing);
	CHECK(muted->muted);
	CHECK(muted->elapsedFrames == 6);
	CHECK(muted->sourceFrame == 4);
	REQUIRE(system.queueMute(*id, false));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ -0.5f, 0, 0, 0 });
	REQUIRE(WaitForRelease(system, *stream));
	CHECK(stream->underrunFrames() == 0);
	REQUIRE(stream->seekFrame(0));
	const auto ended = system.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == VoiceState::Ended);
	CHECK_FALSE(ended->muted);
	CHECK(ended->elapsedFrames == 7);
	CHECK(ended->sourceFrame == wave.size());
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.reconnect_keeps_individual_pause")
{
	using VoiceState = PlaybackSystem::VoiceState;
	Backend backend;
	PlaybackSystem system{ { 1, 4 } };
	Init(system, backend);
	auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 1, 0 }, { 0, 1 }, { -1, 0 } });
	const std::weak_ptr<const Wave> held = source;
	const auto id = system.queuePlay(source);
	REQUIRE(id);
	source.reset();
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<1>(backend) == std::array<float, 2>{ 1, 0 });
	REQUIRE(system.queuePause(*id));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<1>(backend) == std::array<float, 2>{});

	const PlaybackSystem::Clock::time_point now{};
	backend.notify(ma_device_notification_type_stopped);
	REQUIRE(system.update(now) == MA_SUCCESS);
	REQUIRE(system.update(now + 1s) == MA_SUCCESS);
	CHECK(backend.calls == "init open start close open start");
	CHECK(system.positionFrames() == 2);
	CHECK(Render<2>(backend) == std::array<float, 4>{});
	const auto paused = system.snapshot(*id);
	REQUIRE(paused);
	CHECK(paused->state == VoiceState::Paused);
	CHECK(paused->elapsedFrames == 1);
	CHECK(paused->sourceFrame == 1);
	CHECK_FALSE(held.expired());

	REQUIRE(system.queueResume(*id));
	REQUIRE(system.queueStop(*id, 5));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ 0, 1, 0, 0 });
	REQUIRE(system.update() == MA_SUCCESS);
	CHECK(held.expired());
	const auto stopped = system.snapshot(*id);
	REQUIRE(stopped);
	CHECK(stopped->state == VoiceState::Stopped);
	CHECK_FALSE(system.queueResume(*id));
	REQUIRE(system.queuePlay(Sample(1)));
	CHECK_FALSE(system.snapshot(*id));
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.reconnect_keeps_group_pause_and_crossfade")
{
	using VoiceState = PlaybackSystem::VoiceState;
	Backend backend;
	PlaybackSystem system{ { 2, 4, 2 } };
	Init(system, backend);
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, -1 }, { -1, 1 }, { 0.5f, -0.5f }, { -0.5f, 0.5f } } };
	std::array tracks{
		Track{ .stream = Test::OpenAudioStream(wave, 8), .controls = { .pan = -1 } },
		Track{ .stream = Test::OpenAudioStream(wave, 8), .gain = 0, .controls = { .pan = 1 } } };
	std::array<VoiceID, 2> ids{};
	const auto queuePair = [&]
	{
		for (const auto& track : tracks)
		{
			REQUIRE(system.prepareStream(track.stream));
			REQUIRE(Test::WaitForAudio([&] { return (system.readiness(*track.stream) == Readiness::Ready); }));
		}
		REQUIRE(system.queueSynchronized(tracks, system.positionFrames(), ids));
	};
	queuePair();
	REQUIRE(system.queueCrossfade(ids[0], ids[1], 0, 4));
	REQUIRE(system.queuePauseGroup(ids[0], 1));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ 1, 0, 0, 0 });

	// 再接続後に元のフェード終端を越えても両方の再生位置とゲインを保持する。
	const PlaybackSystem::Clock::time_point now{};
	backend.notify(ma_device_notification_type_stopped);
	REQUIRE(system.update(now) == MA_SUCCESS);
	REQUIRE(system.update(now + 1s) == MA_SUCCESS);
	CHECK(backend.calls == "init open start close open start");
	CHECK(Render<4>(backend) == std::array<float, 8>{});
	CHECK(system.positionFrames() == 6);
	for (const auto id : ids)
	{
		const auto paused = system.snapshot(id);
		REQUIRE(paused);
		CHECK(paused->state == VoiceState::Paused);
		CHECK(paused->sourceFrame == 1);
		CHECK(paused->elapsedFrames == 1);
	}

	REQUIRE(system.queueResumeGroup(ids[1]));
	REQUIRE(system.queueStopGroup(ids[0], 8));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<3>(backend) == std::array<float, 6>{ -0.75f, 0.25f, 0.25f, -0.25f, 0, 0 });
	for (const auto& track : tracks)
	{
		REQUIRE(WaitForRelease(system, *track.stream));
		CHECK(track.stream->positionFrames() == 3);
	}

	// 同じ 2 枠を再利用し、停止時に残った最後の 1 フレームだけを鳴らす。
	const auto old = ids;
	tracks[1].gain = 1;
	queuePair();
	CHECK_FALSE(system.queueStopGroup(old[0]));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ -0.5f, 0.5f, 0, 0 });
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.replace_or_stop_in_flight_seek")
{
	using VoiceState = PlaybackSystem::VoiceState;
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 }, { 0.5f, -0.5f } } };
	for (const bool stop : { false, true })
	{
		CAPTURE(stop);
		Backend backend;
		PlaybackSystem system{ { 1, 2, 1 } };
		Init(system, backend);
		auto reader = std::make_unique<Test::GatedAudioReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo));
		auto* const gate = reader.get();
		const auto stream = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
		REQUIRE(stream);
		// 末尾まで先読みした状態からシークし、移動先の最初の読み出しだけを止める。
		REQUIRE(stream->prefetch(8) == wave.size());
		gate->armed = true;
		auto started = gate->started.get_future();
		REQUIRE(system.prepareStream(stream));
		const auto ready = [&] { return (system.readiness(*stream) == Readiness::Ready); };
		REQUIRE(Test::WaitForAudio(ready));
		const auto id = system.queueStream(stream);
		REQUIRE(id);
		REQUIRE(system.submit() == MA_SUCCESS);
		CHECK(Render<1>(backend) == std::array<float, 2>{ 1, 0 });
		REQUIRE(system.queueSeek(*id, 2));
		REQUIRE(system.submit() == MA_SUCCESS);
		CHECK(Render<1>(backend) == std::array<float, 2>{});
		REQUIRE(started.wait_for(5s) == std::future_status::ready);
		CHECK(started.get() != std::this_thread::get_id());

		// 古い先読み分も最初のシーク先も合成しない。待機時間は再生時間に含めない。
		REQUIRE(system.queueSeek(*id, 3));
		REQUIRE(system.submit() == MA_SUCCESS);
		CHECK(Render<2>(backend) == std::array<float, 4>{});
		const auto seeking = system.snapshot(*id);
		REQUIRE(seeking);
		CHECK(seeking->state == VoiceState::Seeking);
		CHECK(seeking->elapsedFrames == 1);
		CHECK(seeking->sourceFrame == 3);
		CHECK(system.readiness(*stream) == Readiness::Buffering);
		if (stop)
		{
			REQUIRE(system.queueStop(*id));
			REQUIRE(system.submit() == MA_SUCCESS);
			CHECK(Render<1>(backend) == std::array<float, 2>{});
			REQUIRE(system.update() == MA_SUCCESS);
			CHECK(system.readiness(*stream) == Readiness::Retiring);
			CHECK_FALSE(system.prepareStream(stream, 0));
		}
		gate->resume.set_value();
		if (not stop)
		{
			REQUIRE(Test::WaitForAudio(ready));
			CHECK(Render<2>(backend) == std::array<float, 4>{ 0, -1, 0.5f, -0.5f });
		}
		REQUIRE(WaitForRelease(system, *stream));
		const auto finished = system.snapshot(*id);
		REQUIRE(finished);
		CHECK(finished->state == (stop ? VoiceState::Stopped : VoiceState::Ended));
		CHECK(finished->elapsedFrames == (stop ? 1u : 3u));

		// 同じストリームを新しい再生として先頭から使う。前の ID は操作に使えない。
		REQUIRE(system.prepareStream(stream, 0));
		REQUIRE(Test::WaitForAudio(ready));
		const auto next = system.queueStream(stream);
		REQUIRE(next);
		CHECK_FALSE(system.snapshot(*id));
		CHECK_FALSE(system.queueSeek(*id, 1));
		CHECK_FALSE(system.queueRestart(*id));
		REQUIRE(system.submit() == MA_SUCCESS);
		CHECK(Render<5>(backend) == std::array<float, 10>{ 1, 0, 0, 1, -1, 0, 0, -1, 0.5f, -0.5f });
		REQUIRE(WaitForRelease(system, *stream));
		const auto replayed = system.snapshot(*next);
		REQUIRE(replayed);
		CHECK(replayed->elapsedFrames == wave.size());
		CHECK(system.rejectedCommands() == 0);
	}
}

TEST_CASE("AudioPlaybackSystem.seek_and_restart_paused_stream")
{
	using VoiceState = PlaybackSystem::VoiceState;
	Backend backend;
	PlaybackSystem system;
	Init(system, backend);
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, 0 }, { 0, 1 }, { -1, 0 } } };
	const auto stream = Test::OpenAudioStream(wave, 4);
	REQUIRE(stream);
	REQUIRE(system.prepareStream(stream));
	const auto ready = [&] { return (system.readiness(*stream) == Readiness::Ready); };
	REQUIRE(Test::WaitForAudio(ready));
	const auto id = system.queueStream(stream);
	REQUIRE(id);
	REQUIRE(system.queuePause(*id, 1));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ 1, 0, 0, 0 });
	REQUIRE(system.queueSeek(*id, 2));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<1>(backend) == std::array<float, 2>{});
	REQUIRE(Test::WaitForAudio(ready));
	CHECK(Render<1>(backend) == std::array<float, 2>{});
	const auto paused = system.snapshot(*id);
	REQUIRE(paused);
	CHECK(paused->state == VoiceState::Paused);
	CHECK(paused->elapsedFrames == 1);
	CHECK(paused->sourceFrame == 2);

	REQUIRE(system.queueRestart(*id));
	REQUIRE(system.submit() == MA_SUCCESS);
	auto first = Render<1>(backend);
	const auto restarted = system.snapshot(*id);
	REQUIRE(restarted);
	if (restarted->state == VoiceState::Seeking)
	{
		CHECK(first == std::array<float, 2>{});
		REQUIRE(Test::WaitForAudio(ready));
		first = Render<1>(backend);
	}
	CHECK(first == std::array<float, 2>{ 1, 0 });
	CHECK(Render<2>(backend) == std::array<float, 4>{ 0, 1, -1, 0 });
	const auto ended = system.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == VoiceState::Ended);
	CHECK(ended->elapsedFrames == 3);
	CHECK(stream->underrunFrames() == 0);
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioPlaybackSystem.prepare_after_stop_keeps_or_replaces_unread_pcm")
{
	Backend backend;
	PlaybackSystem system{ { 1, 2, 1 } };
	Init(system, backend);
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, 0 }, { 0, 1 }, { -1, 0 } } };
	const auto stream = Test::OpenAudioStream(wave, 4);
	REQUIRE(stream);
	const auto ready = [&] { return (system.readiness(*stream) == Readiness::Ready); };
	for (size_t i = 0; i < 2; ++i)
	{
		REQUIRE(system.prepareStream(stream));
		REQUIRE(Test::WaitForAudio(ready));
		const auto id = system.queueStream(stream);
		REQUIRE(id);
		REQUIRE(system.queueStop(*id, system.positionFrames() + 1));
		REQUIRE(system.submit() == MA_SUCCESS);
		const auto output = Render<1>(backend);
		CHECK(output == std::array<float, 2>{ wave[i].left, wave[i].right });
		REQUIRE(WaitForRelease(system, *stream));

		// 範囲外の指定は唯一の登録枠も未再生の PCM も消費しない。
		CHECK_FALSE(system.prepareStream(stream, wave.size() + 1));
		CHECK(system.readiness(*stream) == Readiness::Unregistered);
	}
	REQUIRE(system.prepareStream(stream, 1));
	REQUIRE(Test::WaitForAudio(ready));
	REQUIRE(system.queueStream(stream));
	REQUIRE(system.submit() == MA_SUCCESS);
	CHECK(Render<2>(backend) == std::array<float, 4>{ 0, 1, -1, 0 });
	REQUIRE(WaitForRelease(system, *stream));
	CHECK(system.rejectedCommands() == 0);
}
