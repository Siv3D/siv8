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
# include <barrier>
# include <thread>

using namespace s3d::Test::AudioTrackTest;

namespace
{
	using Mixer = s3d::detail::AudioMixer;
	constexpr uint32 Music = AudioMixer::Music.index();
	constexpr uint32 Effects = AudioMixer::Effects.index();
	constexpr uint32 Master = Mixer::MasterBus;

	static_assert(std::is_trivially_copyable_v<AudioBus>);
	static_assert(not std::is_default_constructible_v<AudioBus>);
	static_assert(not std::is_constructible_v<AudioBus, uint32>);
	static_assert(not std::is_convertible_v<AudioMaster, AudioBus>);
	static_assert(AudioMixer::Music != AudioMixer::Effects);
}

TEST_CASE("AudioBus.shared_settings_and_independent_master")
{
	constexpr std::array buses{ AudioMixer::Music, AudioMixer::Effects, AudioMixer::Dialogue, AudioMixer::UI,
		AudioMixer::User0, AudioMixer::User1, AudioMixer::User2, AudioMixer::User3 };
	static_assert(buses.size() == Mixer::BusCount);
	for (size_t i = 0; i < buses.size(); ++i)
	{
		const auto bus = buses[i];
		CHECK(bus.index() == i);
		CHECK(bus.getVolume() == 1.0);
		CHECK_FALSE(bus.isMuted());
		CHECK_FALSE(bus.isFading());
	}

	constexpr auto rain = AudioMixer::User3;
	const auto master = AudioMixer::Master;
	CHECK(master.getVolume() == 1.0);
	CHECK_FALSE(master.isMuted());
	CHECK_FALSE(master.isFading());
	CHECK(rain.setVolume(0.7, 1s));
	CHECK(rain.setMuted(true));
	CHECK(master.setVolume(0.3, 1s));
	CHECK(AudioMixer::User3.getVolume() == 0.7);
	CHECK(AudioMixer::User3.isMuted());
	CHECK(AudioMixer::User3.isFading());
	CHECK(AudioMixer::Master.getVolume() == 0.3);
	CHECK(AudioMixer::Master.isFading());
	CHECK_FALSE(AudioMixer::Master.isMuted());
	CHECK(master.setMuted(true));
	CHECK(rain.setMuted(false));
	CHECK(AudioMixer::Master.isMuted());
	CHECK_FALSE(AudioMixer::Music.isMuted());
	CHECK(AudioMixer::User2.getVolume() == 1.0);

	// 共有出力への要求は初期値に戻す。
	CHECK(rain.setVolume(1.0));
	CHECK(master.setVolume(1.0));
	CHECK(master.setMuted(false));
	CHECK_FALSE(rain.isFading());
	CHECK_FALSE(master.isFading());
}

TEST_CASE("AudioBus.first_frame_and_initial_fade")
{
	Output audio{ { 1, 1 } };
	auto& system = audio.system;
	for (uint32 bus = 0; bus <= Master; ++bus)
	{
		REQUIRE(system.setBusVolume(bus, 0.5));
	}
	REQUIRE(system.setBusVolume(Master, 0));
	REQUIRE(system.setBusVolume(Master, 1, FrameTime(4)));
	CHECK(system.getBusVolume(Master) == 1.0);
	CHECK(system.isBusFading(Master));
	CHECK(audio.backend.calls == "init");

	const auto track = audio.constant(1, 0);
	audio.backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
	CHECK_FALSE(track.play());
	CHECK(system.isBusFading(Master));
	audio.backend.failure = MA_SUCCESS;
	REQUIRE(track.play());
	CHECK(audio.render<3>() == std::array<float, 6>{ 0, 0, 0.125f, 0, 0.25f, 0 });
	CHECK(system.isBusFading(Master));
	audio.frame(0.375f, 0);
	CHECK_FALSE(system.isBusFading(Master));
	audio.frame(0.5f, 0);
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioBus.mute_preserves_fades_and_playback")
{
	Output audio;
	auto& system = audio.system;
	const auto track = audio.constant(1, 0);
	SoundEffect hit{ ConstantWave(0, 1) };
	system.bindSoundEffect(hit);
	REQUIRE(system.setBusMuted(Effects, true));
	REQUIRE(system.setBusVolume(Music, 0, FrameTime(8)));
	REQUIRE(system.setBusVolume(Master, 0.5));
	REQUIRE(track.play());
	REQUIRE(hit.playOneShot(0.5));
	audio.frame(0.5f, 0);
	REQUIRE(system.setBusMuted(Effects, false));
	REQUIRE(system.setBusMuted(Music, true));
	audio.frame(0, 0.25f);
	REQUIRE(system.setBusMuted(Master, true));
	REQUIRE(system.setBusMuted(Music, false));
	CHECK(audio.render<2>() == std::array<float, 4>{});
	CHECK(track.positionFrames() == 4);
	CHECK(system.isBusFading(Music));
	CHECK(system.getBusVolume(Music) == 0);
	REQUIRE(system.setBusMuted(Master, false));
	audio.frame(0.25f, 0.25f);

	// 変更時点の倍率は 3/8。以前のフェード開始時の 1 や目標の 0 から始めない。
	REQUIRE(system.setBusVolume(Music, 0.875, FrameTime(2)));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.1875f, 0.25f, 0.3125f, 0.25f });
	CHECK_FALSE(system.isBusFading(Music));
	audio.frame(0.4375f, 0.25f);
}

TEST_CASE("AudioBus.volume_validation_preserves_pending_settings")
{
	Output audio;
	auto& system = audio.system;
	REQUIRE(system.setBusVolume(Music, 1.25, FrameTime(2)));
	REQUIRE(system.setBusMuted(Music, true));
	constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
	constexpr double Inf = std::numeric_limits<double>::infinity();
	for (const double invalid : { -0.1, NaN, Inf, std::numeric_limits<double>::max() })
	{
		CHECK_FALSE(system.setBusVolume(Music, invalid));
		CHECK_FALSE(system.setBusVolume(Music, 0, Duration{ invalid }));
	}
	CHECK_FALSE(system.setBusVolume(Master + 1, 0));
	CHECK_FALSE(system.setBusMuted(Master + 1, true));
	CHECK(system.getBusVolume(Music) == 1.25);
	CHECK(system.isBusMuted(Music));
	CHECK(system.isBusFading(Music));
	CHECK(audio.backend.calls == "init");
	REQUIRE(system.setBusMuted(Music, false));
	const auto track = audio.constant(0.5f, 0);
	REQUIRE(track.play());
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.5625f, 0, 0.625f, 0 });
}

TEST_CASE("AudioBus.independent_of_full_and_unsubmitted_commands")
{
	Output audio{ { 1, 1 } };
	auto& system = audio.system;
	const auto track = audio.constant(1, 0);
	REQUIRE(track.play());
	// 開始要求が唯一の枠を使っていても、音量は最初の出力に間に合う。
	REQUIRE(system.setBusVolume(Master, 0.5));
	REQUIRE(system.setBusVolume(Music, 0.25));
	audio.frame(0.125f, 0);

	REQUIRE(system.queueBusMute(Master, true));
	REQUIRE(system.setBusVolume(Music, 0.5));
	REQUIRE(system.setBusVolume(Music, 0.75, FrameTime(8)));
	REQUIRE(system.setBusVolume(Music, 1, FrameTime(2)));
	// 最後の即時設定から最後のフェードだけを実行する。別バッチは未送信のまま。
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.25f, 0, 0.375f, 0, 0.5f, 0 });
	REQUIRE(system.submit() == MA_SUCCESS);
	// 同じバスでも、音量変更で送信済みのミュートを解除しない。
	REQUIRE(system.setBusVolume(Master, 0.25));
	audio.frame(0, 0);
	REQUIRE(system.setBusMuted(Master, false));
	audio.frame(0.25f, 0);
	CHECK(system.rejectedCommands() == 0);
}

TEST_CASE("AudioBus.empty_bus_fades_across_blocks_and_reconnect")
{
	Output audio;
	auto& system = audio.system;
	const auto track = audio.constant(0, 1);
	REQUIRE(track.setLoop(true));
	REQUIRE(track.play());
	REQUIRE(system.setBusVolume(Effects, 0, FrameTime(1'024)));
	REQUIRE(system.setBusVolume(Master, 0.5));
	REQUIRE(system.setBusMuted(Master, true));
	CHECK(audio.render<513>() == std::array<float, 1'026>{});
	CHECK(system.isBusFading(Effects));

	const PlaybackSystem::Clock::time_point now{};
	audio.backend.notify(ma_device_notification_type_stopped);
	REQUIRE(system.update(now) == MA_SUCCESS);
	REQUIRE(track.setBus(AudioMixer::Effects));
	REQUIRE(system.update(now + 1s) == MA_SUCCESS);
	CHECK(system.positionFrames() == 513);
	CHECK(system.isBusFading(Effects));
	audio.frame(0, 0);
	REQUIRE(system.setBusMuted(Master, false));
	audio.frame(0, (510.0f / 2'048));
	audio.render<509>();
	CHECK_FALSE(system.isBusFading(Effects));
	audio.frame(0, 0);
	CHECK(track.elapsed() == FrameTime(1'025));
}

TEST_CASE("AudioBus.concurrent_settings_and_fade_acknowledgement")
{
	Output audio;
	auto& system = audio.system;
	const auto track = audio.constant(1, -1);
	REQUIRE(track.setLoop(true));
	REQUIRE(track.play());
	auto* const device = audio.backend.currentDevice;
	REQUIRE(device);

	// 合成と設定変更の頻度が異なっても、左右とも同じゲインを使い、最後の要求を失わない。
	constexpr size_t Rounds = 32;
	std::barrier phase{ 2 };
	bool validOutput = true;
	std::jthread consumer{ [&]
	{
		std::array<float, 2> output{};
		for (size_t i = 0; i < Rounds; ++i)
		{
			phase.arrive_and_wait();
			for (size_t j = 0; j < 64; ++j)
			{
				const auto result = ma_device_handle_backend_data_callback(device, output.data(), nullptr, 1);
				validOutput &= ((result == MA_SUCCESS) && (0 <= output[0]) && (output[0] <= 1) && (output[0] == -output[1]));
			}
			phase.arrive_and_wait();
		}
	} };
	bool accepted = true;
	for (size_t i = 0; i < Rounds; ++i)
	{
		phase.arrive_and_wait();
		for (size_t j = 0; j < 64; ++j)
		{
			accepted &= system.setBusVolume(Music, (j % 2) ? 0.25 : 0.75, FrameTime(4));
			accepted &= system.setBusMuted(Music, ((j % 3) == 0));
			(void)system.isBusFading(Music);
		}
		phase.arrive_and_wait();
	}
	consumer.join();
	CHECK(validOutput);
	CHECK(accepted);
	CHECK(system.isBusMuted(Music));
	REQUIRE(system.setBusMuted(Music, false));
	audio.render<4>();
	CHECK_FALSE(system.isBusFading(Music));
	audio.frame(0.25f, -0.25f);
}
