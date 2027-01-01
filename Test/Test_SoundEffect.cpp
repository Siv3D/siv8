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
# include <barrier>
# include <thread>
# include <Siv3D/Audio/AudioPlaybackSystem.hpp>

namespace
{
	using PlaybackSystem = s3d::detail::AudioPlaybackSystem;
	using Voice = SoundEffect::Voice;

	template <class ArgType>
	concept ShotArgument = requires(const SoundEffect& effect, ArgType arg)
	{
		{ effect.playOneShot(arg) } -> std::same_as<Voice>;
	};

	static_assert(std::same_as<SoundEffect::Options, AudioPlaybackOptions>);
	static_assert(ShotArgument<AudioPlaybackOptions> && ShotArgument<double> && ShotArgument<int32>);
	static_assert(ShotArgument<AudioBus> && (not ShotArgument<decltype(AudioMixer::Master)>));
	static_assert(requires(const SoundEffect& effect) { effect.playOneShot({ 0.5 }); effect.playOneShot({ 1 }); });
	static_assert(not ShotArgument<bool>);

	Wave Signal()
	{
		return Wave{ Array<StereoSampleFloat32>{ { 0.125f, -0.125f }, { 0.25f, -0.25f }, { 0.375f, -0.375f }, { 0.5f, -0.5f } } };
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

		[[nodiscard]]
		SoundEffect bind(SoundEffect effect)
		{
			system.bindSoundEffect(effect);
			return effect;
		}

		void frame(const float left, const float right)
		{
			REQUIRE(backend.currentDevice);
			std::array<float, 2> output{ 9, 9 };
			REQUIRE(ma_device_handle_backend_data_callback(backend.currentDevice, output.data(), nullptr, 1) == MA_SUCCESS);
			CHECK(output == std::array<float, 2>{ left, right });
		}

		void frame(const float value)
		{
			frame(value, -value);
		}
	};

	void CheckInactive(const Voice& voice)
	{
		CHECK_FALSE(voice);
		CHECK_FALSE(voice.isPlaying());
		CHECK_FALSE(voice.stop());
		CHECK_FALSE(voice.setVolume(0.5));
		CHECK_FALSE(voice.setPan(1.0));
		CHECK_FALSE(voice.setSpeed(2.0));
		CHECK_FALSE(voice.setBus(AudioMixer::Music));
		CHECK(voice.getVolume() == 0.0);
		CHECK(voice.getPan() == 0.0);
		CHECK(voice.getSpeed() == 1.0);
		CHECK(voice.getBus() == AudioMixer::Effects);
	}
}

TEST_CASE("SoundEffect.empty_and_failed_loads")
{
	const SoundEffect empty;
	CHECK(empty.isEmpty());
	CHECK_FALSE(empty);
	CHECK(empty.duration() == Duration{});
	CHECK_FALSE(empty.isPlaying());
	CHECK(empty.activeVoiceCount() == 0);
	CHECK_FALSE(empty.stopAll());
	CheckInactive(Voice{});
	CheckInactive(empty.playOneShot());
	CHECK_FALSE(SoundEffect{ Wave{} });
	CHECK_FALSE(SoundEffect{ std::unique_ptr<IReader>{} });
	CHECK_FALSE(SoundEffect{ MemoryReader{} });
	CHECK_FALSE(SoundEffect{ Test::OutputPath(U"missing-sound-effect.wav") });
}

TEST_CASE("SoundEffect.owns_subview_and_decoded_samples")
{
	Output audio;
	Wave wave = Signal();
	const auto view = audio.bind(SoundEffect{ wave.subview(1, 2) });
	const auto bytes = wave.encodeWAV(WAVSaveFormat::Float32Stereo);
	const auto reader = audio.bind(SoundEffect{ MemoryReader{ bytes } });
	const auto owned = audio.bind(SoundEffect{ std::make_unique<MemoryReader>(bytes), AudioFormat::WAV });
	REQUIRE(view);
	REQUIRE(reader);
	REQUIRE(owned);
	CHECK(view.duration() == wave.subview(1, 2).duration());
	CHECK(reader.duration() == wave.duration());
	CHECK(owned.duration() == wave.duration());
	wave.release();
	CHECK(audio.backend.calls == "init");

	REQUIRE(view.playOneShot());
	REQUIRE(reader.playOneShot());
	REQUIRE(owned.playOneShot());
	audio.frame(0.5f);
	audio.frame(0.875f);
	CHECK_FALSE(view.isPlaying());
	audio.frame(0.75f);
}

TEST_CASE("SoundEffect.resamples_for_playback_and_keeps_source_duration")
{
	Output audio;
	Wave wave = Signal();
	wave.setSampleRate(22'050);
	const auto duration = wave.duration();
	const Wave expected = WaveProcessing::Resample(wave, Wave::DefaultSampleRate);
	REQUIRE(expected.duration() != duration);
	const auto effect = audio.bind(SoundEffect{ std::move(wave) });
	CHECK(effect.duration() == duration);
	const Voice voice = effect.playOneShot();
	REQUIRE(voice);
	for (const auto& sample : expected)
	{
		audio.frame(sample.left, sample.right);
	}
	CHECK_FALSE(voice);
	CHECK_FALSE(effect.isPlaying());
}

TEST_CASE("SoundEffect.overlapping_shots_and_ignored_handles")
{
	Output audio;
	Voice voice;
	Voice silent;
	{
		const auto effect = audio.bind(SoundEffect{ Signal() });
		effect.playOneShot({});
		silent = effect.playOneShot(0);
		voice = effect.playOneShot(0.5);
		REQUIRE(voice);
		CHECK(voice.isPlaying());
		CHECK(voice.getVolume() == 0.5);
		CHECK(voice.getPan() == 0.0);
		CHECK(voice.getSpeed() == 1.0);
		CHECK(voice.getBus() == AudioMixer::Effects);
		CHECK(effect.isPlaying());
		CHECK(effect.activeVoiceCount() == 3);
	}

	audio.frame(0.1875f);
	REQUIRE(voice.stop());
	CheckInactive(voice);
	REQUIRE(silent.setVolume(0.5));
	audio.frame(0.375f);
	audio.frame(0.5625f);
	audio.frame(0.75f);
	CHECK_FALSE(silent);
	audio.frame(0.0f);
}

TEST_CASE("SoundEffect.options_and_controls_shared_by_voice_copies")
{
	Output audio;
	const auto effect = audio.bind(SoundEffect{ Signal() });
	AudioPlaybackOptions options{ .volume = 0.5, .pan = -1.0, .speed = 2.0 };
	const auto voice = effect.playOneShot(options);
	options = {};
	const auto copy = voice;
	REQUIRE(copy);
	CHECK(copy.getVolume() == 0.5);
	CHECK(copy.getPan() == -1.0);
	CHECK(copy.getSpeed() == 2.0);
	CHECK(copy.getBus() == AudioMixer::Effects);
	audio.frame(0.0625f, 0.0f);
	REQUIRE(copy.setVolume(1.5));
	REQUIRE(copy.setPan(1.0));
	REQUIRE(copy.setSpeed(1.0));
	CHECK(voice.getVolume() == 1.5);
	CHECK(voice.getPan() == 1.0);
	CHECK(voice.getSpeed() == 1.0);
	audio.frame(0.0f, -0.5625f);
	REQUIRE(voice.stop());
	CheckInactive(copy);
	CHECK(effect.activeVoiceCount() == 0);
	audio.frame(0.0f);
}

TEST_CASE("SoundEffect.routes_each_shot_from_the_first_frame")
{
	Output audio{ { 2, 2 } };
	const auto effect = audio.bind(SoundEffect{ Signal() });
	REQUIRE(audio.system.queueBusMute(AudioMixer::Effects.index(), true));
	REQUIRE(audio.system.queueBusGain(AudioMixer::UI.index(), 0.5f));
	REQUIRE(audio.system.submit() == MA_SUCCESS);
	audio.frame(0.0f);

	// 発音 2 回分のキューだけで、既定の出力先と指定した出力先へ同時に送る。
	const auto first = effect.playOneShot({});
	const auto second = effect.playOneShot(AudioMixer::UI, { .volume = 0.5, .pan = 1.0 });
	REQUIRE(first);
	REQUIRE(second);
	CHECK(first.getBus() == AudioMixer::Effects);
	CHECK(second.getBus() == AudioMixer::UI);
	audio.frame(0.0f, -0.03125f);

	const auto copy = second;
	REQUIRE(copy.setBus(AudioMixer::User3));
	REQUIRE(copy.setPan(-1.0));
	CHECK(second.getBus() == AudioMixer::User3);
	CHECK(second.getVolume() == 0.5);
	CHECK(first.getBus() == AudioMixer::Effects);
	audio.frame(0.125f, 0.0f);

	// ミュートされていた音も 3 フレーム目から聴こえる。
	REQUIRE(first.setBus(AudioMixer::UI));
	REQUIRE(second.setBus(AudioMixer::Effects));
	audio.frame(0.1875f);
	REQUIRE(effect.stopAll());
	audio.frame(0.0f);
	CHECK(audio.system.rejectedCommands() == 0);
}

TEST_CASE("SoundEffect.invalid_options_and_rejected_changes_preserve_values")
{
	Output audio;
	const auto effect = audio.bind(SoundEffect{ Signal() });
	CHECK_FALSE(effect.playOneShot(-1));
	CHECK_FALSE(effect.playOneShot({ .pan = 1.1 }));
	CHECK_FALSE(effect.playOneShot({ .speed = 0.24 }));
	CHECK_FALSE(effect.playOneShot({ .speed = 4.1 }));
	CHECK_FALSE(effect.playOneShot(AudioMixer::Dialogue, { .pan = -1.1 }));
	// float への丸めで範囲内に見える値も、公開 API の精度で判定する。
	CHECK_FALSE(effect.playOneShot({ .pan = 1.000000001 }));
	CHECK_FALSE(effect.playOneShot({ .speed = 0.249999999 }));
	CHECK_FALSE(effect.playOneShot(std::numeric_limits<double>::max()));
	CHECK_FALSE(effect.isPlaying());
	CHECK(audio.backend.calls == "init");

	const auto voice = effect.playOneShot({ .volume = 0.1, .pan = 0.2, .speed = 0.25 });
	REQUIRE(voice);
	CHECK(voice.getVolume() == 0.1);
	CHECK(voice.getPan() == 0.2);
	CHECK(voice.getSpeed() == 0.25);
	REQUIRE(voice.setSpeed(4.0));
	REQUIRE(voice.setVolume(0.7));
	REQUIRE(voice.setPan(-0.3));
	REQUIRE(voice.setSpeed(1.2));
	const auto copy = voice;
	CHECK_FALSE(copy.setVolume(-1.0));
	CHECK_FALSE(copy.setPan(-1.1));
	CHECK_FALSE(copy.setPan(-1.000000001));
	CHECK_FALSE(copy.setSpeed(4.1));
	CHECK_FALSE(copy.setSpeed(4.000000001));
	CHECK(voice.getVolume() == 0.7);
	CHECK(voice.getPan() == -0.3);
	CHECK(voice.getSpeed() == 1.2);
}

TEST_CASE("SoundEffect.stop_all_targets_copies_and_pending_starts_only")
{
	const auto path = Test::OutputPath(U"sound-effect.wav");
	REQUIRE(Signal().saveWAV(path, WAVSaveFormat::Float32Stereo));
	Output audio;
	auto effect = audio.bind(SoundEffect{ path });
	const auto copy = effect;
	const auto other = audio.bind(SoundEffect{ path, AudioFormat::WAV });
	const auto first = effect.playOneShot();
	const auto second = copy.playOneShot();
	const auto independent = other.playOneShot();
	REQUIRE(effect.activeVoiceCount() == 2);
	REQUIRE(other.activeVoiceCount() == 1);
	effect.release();
	CHECK(effect.isEmpty());
	CHECK(effect.duration() == Duration{});
	CHECK_FALSE(effect.isPlaying());
	CHECK(copy.activeVoiceCount() == 2);
	REQUIRE(copy.stopAll());
	CHECK_FALSE(first);
	CHECK_FALSE(second);
	CHECK_FALSE(copy.isPlaying());
	CHECK(independent);
	CHECK(copy.stopAll());
	REQUIRE(copy.playOneShot());
	audio.frame(0.25f);
	CHECK(copy.activeVoiceCount() == 1);
	CHECK(other.activeVoiceCount() == 1);
}

TEST_CASE("SoundEffect.start_failure_and_voice_slot_reuse")
{
	Output audio{ { 1, 4 } };
	const auto effect = audio.bind(SoundEffect{ Signal() });
	audio.backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
	CHECK_FALSE(effect.playOneShot());
	CHECK_FALSE(effect.isPlaying());
	audio.backend.failure = MA_SUCCESS;
	const auto first = effect.playOneShot(AudioMixer::Dialogue, { .speed = 4.0 });
	REQUIRE(first);
	CHECK_FALSE(effect.playOneShot());
	CHECK(effect.activeVoiceCount() == 1);
	audio.frame(0.125f);
	CHECK_FALSE(first);
	CHECK(effect.activeVoiceCount() == 0);

	const auto next = effect.playOneShot(AudioMixer::UI);
	REQUIRE(next);
	CheckInactive(first);
	CHECK(next.getBus() == AudioMixer::UI);
	audio.frame(0.125f);
	CHECK(next.isPlaying());
}

TEST_CASE("SoundEffect.stopping_retires_the_voice_before_the_slot")
{
	Output audio{ { 1, 4 } };
	const Wave wave = Signal();
	const auto effect = audio.bind(SoundEffect{ wave });
	const auto voice = effect.playOneShot();
	REQUIRE(voice);
	REQUIRE(voice.stop());
	CHECK_FALSE(effect.isPlaying());
	// ゲーム側では停止済みだが、開始と停止を合成側が処理するまで枠は空かない。
	CHECK_FALSE(effect.playOneShot());
	audio.frame(0.0f);
	const auto next = effect.playOneShot();
	REQUIRE(next);
	CheckInactive(voice);
	audio.frame(0.125f);
	CHECK(next);
}

TEST_CASE("SoundEffect.stop_all_includes_playing_and_waiting_voices")
{
	Output audio;
	const auto effect = audio.bind(SoundEffect{ Signal() });
	const auto playing = effect.playOneShot();
	audio.frame(0.125f);
	const auto waiting = effect.playOneShot();
	REQUIRE(effect.activeVoiceCount() == 2);
	REQUIRE(effect.stopAll());
	CHECK_FALSE(playing);
	CHECK_FALSE(waiting);
	CHECK_FALSE(effect.isPlaying());
	REQUIRE(effect.playOneShot(0.5));
	audio.frame(0.0625f);
	CHECK(audio.system.rejectedCommands() == 0);
}

TEST_CASE("SoundEffect.queue_pressure_never_partially_stops_a_group")
{
	Output audio{ { 3, 2 } };
	const auto effect = audio.bind(SoundEffect{ Signal() });
	const auto first = effect.playOneShot(AudioMixer::UI);
	const auto second = effect.playOneShot();
	REQUIRE(first);
	REQUIRE(second);
	// 発音枠は空いているが、開始コマンド 2 件でキューが満杯。
	CHECK_FALSE(effect.playOneShot());
	REQUIRE(first.setVolume(0.5));
	REQUIRE(first.setPan(1.0));
	REQUIRE(first.setSpeed(2.0));
	REQUIRE(first.setBus(AudioMixer::Music));
	CHECK_FALSE(first.stop());
	CHECK(first.getVolume() == 0.5);
	CHECK(first.getPan() == 1.0);
	CHECK(first.getSpeed() == 2.0);
	CHECK(first.getBus() == AudioMixer::Music);
	audio.frame(0.125f, -0.1875f);

	// 停止コマンド 1 件だけなら入るが、2 件を同時には受理できない。
	REQUIRE(first.setSpeed(1.0));
	REQUIRE(audio.system.queueBusMute(AudioMixer::UI.index(), true));
	REQUIRE(audio.system.submit() == MA_SUCCESS);
	CHECK_FALSE(effect.stopAll());
	CHECK(effect.activeVoiceCount() == 2);
	CHECK(first);
	CHECK(second);
	audio.frame(0.25f, -0.4375f);
	REQUIRE(effect.stopAll());
	CHECK_FALSE(first);
	CHECK_FALSE(second);
	audio.frame(0.0f);
	CHECK(audio.system.rejectedCommands() == 0);
}

TEST_CASE("SoundEffect.controls_during_output_loss_leave_room_for_stops")
{
	Output audio;
	const auto effect = audio.bind(SoundEffect{ Signal() });
	const auto other = audio.bind(SoundEffect{ Signal() });
	std::array<Voice, 16> voices;
	for (auto& voice : voices)
	{
		voice = effect.playOneShot(0);
		REQUIRE(voice);
	}
	const auto survivor = other.playOneShot();
	REQUIRE(survivor);
	audio.frame(0.125f);

	const PlaybackSystem::Clock::time_point now{};
	audio.backend.notify(ma_device_notification_type_stopped);
	REQUIRE(audio.system.update(now) == MA_SUCCESS);
	CHECK_FALSE(effect.playOneShot());

	// 16 音 × 2 項目 × 64 回は既定のコマンド容量の 2 倍。復帰まで合成側は読み取れない。
	for (int32 i = 0; i < 64; ++i)
	{
		for (const auto& voice : voices)
		{
			REQUIRE(voice.setPan(-i / 64.0));
			REQUIRE(voice.setVolume((i + 1) / 64.0));
		}
	}
	REQUIRE(voices.front().stop());
	CHECK(effect.activeVoiceCount() == 15);
	REQUIRE(effect.stopAll());
	CHECK_FALSE(voices.back());
	REQUIRE(survivor.setSpeed(0.5));
	REQUIRE(survivor.setVolume(0.25));
	REQUIRE(survivor.setBus(AudioMixer::Music));
	REQUIRE(survivor.setPan(1.0));
	REQUIRE(survivor.setSpeed(2.0));
	REQUIRE(survivor.setVolume(0.5));
	REQUIRE(survivor.setBus(AudioMixer::UI));
	REQUIRE(audio.system.setBusVolume(AudioMixer::UI.index(), 0.5));
	REQUIRE(audio.system.update(now + std::chrono::seconds{ 1 }) == MA_SUCCESS);
	REQUIRE(effect.playOneShot(0));
	audio.frame(0.0f, -0.0625f);
	audio.frame(0.0f, -0.125f);
	CHECK_FALSE(survivor);
	CHECK(audio.system.rejectedCommands() == 0);
}

TEST_CASE("SoundEffect.unapplied_controls_expire_with_the_voice")
{
	Output audio{ { 1, 2 } };
	const auto effect = audio.bind(SoundEffect{ Signal() });
	const auto first = effect.playOneShot();
	REQUIRE(first);
	REQUIRE(first.setPan(-1.0));
	REQUIRE(first.setSpeed(4.0));
	REQUIRE(first.stop());
	audio.frame(0.0f);

	const auto next = effect.playOneShot();
	REQUIRE(next);
	CheckInactive(first);
	audio.frame(0.125f);
	audio.frame(0.25f);
	CHECK(next);
}

TEST_CASE("SoundEffect.concurrent_control_updates")
{
	constexpr int32 Rounds = 32, Frames = 64;
	Output audio{ { 1, 1 } };
	Wave wave{ Array<StereoSampleFloat32>((Rounds * Frames + 1), StereoSampleFloat32{ 0.5f, -0.5f }) };
	const auto effect = audio.bind(SoundEffect{ std::move(wave) });
	const auto voice = effect.playOneShot({ .pan = -1.0 });
	REQUIRE(voice);
	auto* const device = audio.backend.currentDevice;
	REQUIRE(device);

	// 途中の設定を飛ばしても片側だけが鳴り、最後に指定した設定を失わない。
	std::barrier phase{ 2 };
	bool valid = true;
	std::jthread consumer{ [&]
	{
		std::array<float, 2> output{};
		for (int32 round = 0; round < Rounds; ++round)
		{
			phase.arrive_and_wait();
			for (int32 i = 0; i < Frames; ++i)
			{
				const auto result = ma_device_handle_backend_data_callback(device, output.data(), nullptr, 1);
				valid &= ((result == MA_SUCCESS) && (((output[0] == 0.5f) && (output[1] == 0))
					|| ((output[0] == 0) && (output[1] == -0.5f))));
			}
			phase.arrive_and_wait();
		}
	} };
	bool accepted = true;
	for (int32 round = 0; round < Rounds; ++round)
	{
		phase.arrive_and_wait();
		for (int32 i = 0; i < Frames; ++i)
		{
			accepted &= voice.setPan((i % 2) ? 1.0 : -1.0);
		}
		phase.arrive_and_wait();
	}
	consumer.join();
	CHECK(accepted);
	CHECK(valid);
	audio.frame(0, -0.5f);
	CHECK_FALSE(voice);
}

TEST_CASE("SoundEffect.preserves_unsubmitted_batch_and_expires_on_shutdown")
{
	SoundEffect effect;
	Voice voice;
	{
		Output audio;
		effect = audio.bind(SoundEffect{ Signal() });
		voice = effect.playOneShot();
		REQUIRE(voice);
		REQUIRE(audio.system.queueBusMute(AudioMixer::Effects.index(), true));
		CHECK_FALSE(effect.playOneShot());
		CHECK_FALSE(voice.setPan(1.0));
		CHECK_FALSE(voice.setBus(AudioMixer::UI));
		CHECK(voice.getBus() == AudioMixer::Effects);
		CHECK_FALSE(voice.stop());
		CHECK_FALSE(effect.stopAll());
		CHECK(effect.activeVoiceCount() == 1);
		audio.frame(0.125f);
		REQUIRE(audio.system.submit() == MA_SUCCESS);
		audio.frame(0.0f);
		CHECK(voice);
	}
	CheckInactive(voice);
	CHECK(effect);
	CHECK_FALSE(effect.isPlaying());
	CHECK_FALSE(effect.playOneShot());
	CHECK(effect.stopAll());
}
