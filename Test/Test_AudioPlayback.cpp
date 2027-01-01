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

# include "Siv3DTest.hpp"
# include <array>
# include <barrier>
# include <span>
# include <thread>
# include <Siv3D/Audio/AudioPlayback.hpp>

namespace
{
	using s3d::detail::AudioLoop;
	using Mixer = s3d::detail::AudioMixer;
	using Playback = s3d::detail::AudioPlayback;

	[[nodiscard]]
	std::shared_ptr<const Wave> Sample(const float left = 1, const float right = -1)
	{
		return std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { left, right } });
	}

	template <size_t Frames>
	[[nodiscard]]
	std::array<float, (2 * Frames)> Render(Playback& playback)
	{
		std::array<float, (2 * Frames)> output;
		output.fill(9.0f);
		playback.render(output.data(), static_cast<uint32>(Frames));
		return output;
	}
}

TEST_CASE("AudioPlayback.submission_and_late_commands")
{
	Playback playback{ 1, 2 };
	const auto id = playback.queuePlay(Sample(), { 1, 1.0f, AudioLoop{} });
	REQUIRE(id);
	CHECK(playback.contains(*id));
	CHECK(Render<3>(playback) == std::array<float, 6>{});
	CHECK(playback.positionFrames() == 3);
	REQUIRE(playback.queueGain(*id, 0, 1, 5));
	playback.submit();
	playback.render(nullptr, 0);
	CHECK(playback.positionFrames() == 3);
	CHECK_FALSE(playback.queueStop(*id));

	// 開始は次の合成位置に繰り下げても、フェード終端の予約時刻は保つ。
	CHECK(Render<3>(playback) == std::array<float, 6>{ 1, -1, 0.5f, -0.5f, 0, 0 });
	REQUIRE(playback.queueGain(*id, 0.25f, 3, 4));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.25f, -0.25f });
	REQUIRE(playback.queueStop(*id));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	CHECK_FALSE(playback.contains(*id));
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioPlayback.capacity_and_discard")
{
	const auto source = Sample();
	Playback noVoices{ 0, 1 };
	Playback noCommands{ 1, 0 };
	CHECK_FALSE(noVoices.queuePlay(source));
	CHECK_FALSE(noCommands.queuePlay(source));
	CHECK_FALSE(noVoices.contains({}));
	CHECK_FALSE(noCommands.contains({}));
	REQUIRE(noVoices.queueBusMute(Mixer::MasterBus, true));
	CHECK_FALSE(noVoices.queueBusGain(0, 1));
	noVoices.submit();
	CHECK(Render<1>(noVoices) == std::array<float, 2>{});
	CHECK(noVoices.rejectedCommands() == 0);
	CHECK_FALSE(noCommands.queueBusMute(0, true));

	Playback playback{ 2, 2 };
	CHECK_FALSE(playback.queuePlay(nullptr));
	CHECK_FALSE(playback.queuePlay(std::make_shared<const Wave>()));
	CHECK_FALSE(playback.queuePlay(std::make_shared<const Wave>(1, Arg::sampleRate = 44'100)));
	const auto first = playback.queuePlay(source, { 0, 1.0f, AudioLoop{} });
	REQUIRE(first);
	playback.submit();
	CHECK_FALSE(playback.queueGain(*first, 1, 3, 1));
	REQUIRE(playback.queueStop(*first));
	CHECK_FALSE(playback.queuePlay(source));
	CHECK(source.use_count() == 2);
	playback.discard();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 1, -1 });

	// 未公開の指示だけを取り消す。取り消した再生の ID と所有権はその場で失効する。
	auto temporary = Sample();
	const std::weak_ptr<const Wave> weak = temporary;
	const auto second = playback.queuePlay(temporary);
	REQUIRE(second);
	temporary.reset();
	CHECK_FALSE(weak.expired());
	CHECK_FALSE(playback.queuePlay(source));
	REQUIRE(playback.queueStop(*first));
	CHECK_FALSE(playback.queueGain(*first, 0, 1, 1));
	playback.discard();
	CHECK(weak.expired());
	CHECK_FALSE(playback.contains(*second));
	CHECK(playback.contains(*first));
	const auto replacement = playback.queuePlay(source);
	REQUIRE(replacement);
	CHECK(*replacement != *second);
	CHECK_FALSE(playback.queueStop(*second));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 2, -2 });
}

TEST_CASE("AudioPlayback.shared_owner_survives_until_last_completion")
{
	Playback playback{ 3, 4 };
	auto source = Sample();
	const std::weak_ptr<const Wave> weak = source;
	const auto first = playback.queuePlay(source);
	const auto second = playback.queuePlay(source, { 2, 0.5f, AudioLoop{} });
	const auto cancelled = playback.queuePlay(source, { 50 });
	REQUIRE(first);
	REQUIRE(second);
	REQUIRE(cancelled);
	REQUIRE(playback.queueStop(*cancelled, 49));
	source.reset();
	playback.collect();
	CHECK(weak.use_count() == 3);
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 1, -1, 0, 0 });
	CHECK_FALSE(playback.contains(*first));
	CHECK_FALSE(playback.contains(*cancelled));
	CHECK(playback.contains(*second));
	CHECK(weak.use_count() == 3);
	playback.collect();
	CHECK(weak.use_count() == 1);
	REQUIRE(playback.queueStop(*second, 4));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0.5f, -0.5f, 0.5f, -0.5f, 0, 0 });
	CHECK_FALSE(playback.contains(*second));
	CHECK_FALSE(weak.expired());
	playback.collect();
	CHECK(weak.expired());
}

TEST_CASE("AudioPlayback.stale_commands_precede_reuse")
{
	Playback playback{ 1, 6 };
	auto source = Sample();
	const std::weak_ptr<const Wave> weak = source;
	const auto first = playback.queuePlay(source);
	REQUIRE(first);
	source.reset();
	playback.submit();
	REQUIRE(playback.queueStop(*first));
	REQUIRE(playback.queueGain(*first, 0, 0, 0));
	REQUIRE(playback.queueExitLoop(*first));
	REQUIRE(playback.queueSeek(*first, 1));
	REQUIRE(playback.queueRestart(*first));
	CHECK(Render<1>(playback) == std::array<float, 2>{ 1, -1 });
	CHECK_FALSE(playback.contains(*first));

	// ゲーム側で枠を再利用しても、送信待ちだった古い指示は次の再生に触れない。
	const auto second = playback.queuePlay(Sample(0.25f, 0.75f), { 0, 1, AudioLoop{ 0, 1, 1 } });
	REQUIRE(second);
	CHECK(weak.expired());
	CHECK_FALSE(playback.queueGain(*first, 1, 2, 2));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 0.25f, 0.75f, 0.25f, 0.75f });
	CHECK(playback.rejectedCommands() == 5);
	CHECK_FALSE(playback.contains(*second));
}

TEST_CASE("AudioPlayback.loop_exit_at_submitted_boundary")
{
	const auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 1, -1 }, { 2, -2 }, { 3, -3 }, { 4, -4 } });
	Playback playback{ 1, 1 };
	CHECK_FALSE(playback.queuePlay(source, { 0, 1, AudioLoop{ 1, 1 } }));
	CHECK_FALSE(playback.queuePlay(source, { 0, 1, AudioLoop{ 0, 5 } }));
	const auto id = playback.queuePlay(source, { 0, 1, AudioLoop{ 1, 3 } });
	REQUIRE(id);
	CHECK_FALSE(playback.queueExitLoop(*id));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 1, -1, 2, -2, 3, -3 });

	// 送信まではループを継続し、送信時点でちょうど折り返しならすぐ後続へ進む。
	REQUIRE(playback.queueExitLoop(*id));
	CHECK(Render<2>(playback) == std::array<float, 4>{ 2, -2, 3, -3 });
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 4, -4, 0, 0 });
	CHECK_FALSE(playback.contains(*id));
	CHECK_FALSE(playback.queueExitLoop(*id));
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioPlayback.crossfade_across_queue_wrap")
{
	Playback playback{ 2, 4 };
	const auto a = playback.queuePlay(Sample(1, 0), { 0, 1.0f, AudioLoop{} });
	REQUIRE(a);
	REQUIRE(playback.queueGain(*a, 0.5f, 0, 0));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, 0 });

	const auto b = playback.queuePlay(Sample(0, 1), { 3, 0.0f, AudioLoop{} });
	REQUIRE(b);
	REQUIRE(playback.queueGain(*a, 0, 3, 5));
	REQUIRE(playback.queueGain(*b, 1, 3, 5));
	REQUIRE(playback.queueStop(*a, 5));
	CHECK_FALSE(playback.queueStop(*b));
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, 0 });
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0.5f, 0, 0.5f, 0, 0.25f, 0.5f });
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0, 1 });
	CHECK_FALSE(playback.contains(*a));
	CHECK(playback.contains(*b));
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioPlayback.synchronized_start_and_crossfade_across_queue_wrap")
{
	using Track = Playback::Track;
	Playback playback{ 3, 4 };
	// 次の一括登録がリングの末尾から始まるようにする。
	const auto first = playback.queuePlay(Sample());
	REQUIRE(first);
	REQUIRE(playback.queueMute(*first, true));
	REQUIRE(playback.queueMute(*first, false));
	REQUIRE(playback.queueGain(*first, 0, 0, 0));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});

	const auto left = Sample(1, 0);
	const std::array tracks{
		Track{ .wave = left, .gain = 0.5f, .loop = AudioLoop{} },
		Track{ .wave = Sample(0, 1), .gain = 0.0f, .loop = AudioLoop{} },
		Track{ .wave = left, .gain = 0.25f } };
	std::array<Playback::VoiceID, 3> ids{};
	REQUIRE(playback.queueSynchronized(tracks, 4, ids));
	CHECK_FALSE(playback.queueCrossfade(ids[0], ids[0], 5, 7));
	CHECK_FALSE(playback.queueCrossfade(ids[0], ids[1], 7, 5));
	REQUIRE(playback.queueCrossfade(ids[0], ids[1], 5, 7, 0.5f));
	CHECK_FALSE(playback.queueStop(ids[1]));
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0, 0, 0, 0, 0.75f, 0 });
	CHECK_FALSE(playback.contains(ids[2]));
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0.5f, 0, 0.25f, 0.25f, 0, 0.5f });

	// 無音で同期を維持した音源へ戻す。開始が 1 フレーム遅れても、終了・停止時刻は維持する。
	for (const auto id : { ids[0], ids[1] })
	{
		REQUIRE(playback.snapshot(id));
		CHECK(playback.snapshot(id)->elapsedFrames == 4);
	}
	REQUIRE(playback.queueCrossfade(ids[1], ids[0], 7, 10, 1, Playback::FadeOutAction::Stop));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0, 0.5f, 0.5f, 0.25f, 1, 0 });
	CHECK(playback.contains(ids[0]));
	CHECK_FALSE(playback.contains(ids[1]));
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioPlayback.synchronized_start_is_all_or_nothing")
{
	using Track = Playback::Track;
	const std::array tracks{ Track{ .wave = Sample(1, 0) }, Track{ .wave = Sample(0, 1) } };
	for (const bool voiceLimit : { false, true })
	{
		CAPTURE(voiceLimit);
		Playback playback{ (voiceLimit ? 2u : 3u), (voiceLimit ? 3u : 2u) };
		const auto first = playback.queuePlay(Sample());
		const auto second = playback.queuePlay(Sample());
		REQUIRE(first);
		REQUIRE(second);
		const auto old = (voiceLimit ? *second : *first);
		playback.submit();
		(void) Render<1>(playback);

		// 一括登録に失敗しても、それ以前の予約、終了した再生の世代、出力 ID は維持する。
		const auto pending = playback.queuePlay(Sample(0.5f, -0.5f));
		REQUIRE(pending);
		const std::array previous{ old, *pending };
		auto ids = previous;
		CHECK_FALSE(playback.queueSynchronized(tracks, 0, ids));
		CHECK(ids == previous);
		CHECK(tracks[0].wave.use_count() == 1);
		REQUIRE(playback.snapshot(old));
		CHECK(playback.snapshot(old)->state == Playback::VoiceState::Ended);
		playback.submit();
		CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, -0.5f });

		auto invalid = tracks;
		invalid[1].loop = AudioLoop{ 1, 1 };
		CHECK_FALSE(playback.queueSynchronized({}, 0, {}));
		CHECK_FALSE(playback.queueSynchronized(tracks, 0, std::span{ ids }.first(1)));
		CHECK_FALSE(playback.queueSynchronized(invalid, 0, ids));
		CHECK_FALSE(playback.hasPending());
		CHECK(ids == previous);
		REQUIRE(playback.snapshot(old));
		REQUIRE(playback.queueSynchronized(tracks, 0, ids));
		playback.submit();
		CHECK(Render<1>(playback) == std::array<float, 2>{ 1, 1 });
		CHECK(playback.rejectedCommands() == 0);
	}
}

TEST_CASE("AudioPlayback.crossfade_rejection_preserves_both_voices")
{
	Playback playback{ 2, 4 };
	const auto out = playback.queuePlay(Sample(1, 0), { 0, 1, AudioLoop{} });
	const auto in = playback.queuePlay(Sample(0, 1), { 0, 0.25f, AudioLoop{} });
	REQUIRE(out);
	REQUIRE(in);
	REQUIRE(playback.queueGain(*in, 0.75f, 0, 4));
	REQUIRE(playback.queueCrossfade(*out, *in, 2, 4, 1, Playback::FadeOutAction::Stop));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{ 1, 0.25f, 1, 0.375f, 1, 0.5f, 1, 0.625f, 1, 0.75f });
	CHECK(playback.contains(*out));
	CHECK(playback.contains(*in));
	CHECK(playback.rejectedCommands() == 1);
}

TEST_CASE("AudioPlayback.crossfade_with_retired_voice_before_slot_reuse")
{
	Playback playback{ 2, 4 };
	const auto kept = playback.queuePlay(Sample(1, 0), { 0, 0.5f, AudioLoop{} });
	const auto old = playback.queuePlay(Sample(0, 1));
	REQUIRE(kept);
	REQUIRE(old);
	playback.submit();
	REQUIRE(playback.queueCrossfade(*kept, *old, 1, 3, 1, Playback::FadeOutAction::Stop));
	REQUIRE(playback.queueCrossfade(*old, *kept, 1, 3));
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, 1 });
	const auto next = playback.queuePlay(Sample(0, 1), { 0, 0.25f, AudioLoop{} });
	REQUIRE(next);
	CHECK(next->slot == old->slot);
	CHECK_FALSE(playback.snapshot(*old));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0.5f, 0.25f, 0.5f, 0.25f, 0.5f, 0.25f });
	CHECK_FALSE(playback.queueCrossfade(*old, *kept, 4, 6));
	CHECK_FALSE(playback.queueCrossfade(*next, *old, 4, 6));
	CHECK(playback.rejectedCommands() == 2);

	// 再利用後の正しい ID による切り替えは、終了時刻を過ぎていれば即時に反映する。
	REQUIRE(playback.queueCrossfade(*kept, *next, 1, 3, 1, Playback::FadeOutAction::Stop));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0, 1 });
	CHECK_FALSE(playback.contains(*kept));
	CHECK(playback.rejectedCommands() == 2);
}

TEST_CASE("AudioPlayback.controls_validate_before_reservation_and_reject_stale_commands")
{
	Playback playback{ 1, 5 };
	CHECK_FALSE(playback.queuePlay(Sample(), { .controls = { .pan = 2 } }));
	CHECK_FALSE(playback.queueBusMute(Mixer::MasterBus + 1, true));
	CHECK_FALSE(playback.queueBusGain(Mixer::MasterBus + 1, 1));
	CHECK_FALSE(playback.queueBusGain(0, -1));
	CHECK_FALSE(playback.queueBusGain(0, 0, 2, 1));
	CHECK_FALSE(playback.hasPending());
	const auto old = playback.queuePlay(Sample());
	REQUIRE(old);
	playback.submit();
	CHECK_FALSE(playback.queueVolume(*old, -1));
	CHECK_FALSE(playback.queuePan(*old, -2));
	CHECK_FALSE(playback.queueSpeed(*old, 0));
	CHECK_FALSE(playback.queueBus(*old, Mixer::MasterBus));
	CHECK_FALSE(playback.hasPending());

	// 合成前に受理した操作も、適用までに再生が終われば次の再生には影響しない。
	REQUIRE(playback.queueVolume(*old, 0));
	REQUIRE(playback.queuePan(*old, 1));
	REQUIRE(playback.queueSpeed(*old, 4));
	REQUIRE(playback.queueBus(*old, 1));
	CHECK(Render<1>(playback) == std::array<float, 2>{ 1, -1 });
	const auto id = playback.queuePlay(Sample(), { .loop = AudioLoop{}, .controls = { .volume = 0.5f, .pan = -1 } });
	REQUIRE(id);
	CHECK_FALSE(playback.queueVolume(*old, 1));
	CHECK_FALSE(playback.queuePan(*old, 0));
	CHECK_FALSE(playback.queueSpeed(*old, 1));
	CHECK_FALSE(playback.queueBus(*old, 0));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, 0 });
	CHECK(playback.rejectedCommands() == 4);
	REQUIRE(playback.queueVolume(*id, 0));
	REQUIRE(playback.queueBusMute(Mixer::MasterBus, true));
	REQUIRE(playback.queueBusGain(0, 0));
	playback.discard();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, 0 });
	const auto state = playback.snapshot(*id);
	REQUIRE(state);
	CHECK(state->controls.speed == 1);
	CHECK(state->controls.bus == 0);
}

TEST_CASE("AudioPlayback.synchronized_speed_with_independent_bus_fades")
{
	using Track = Playback::Track;
	const auto wave = std::make_shared<const Wave>(Array<StereoSampleFloat32>{
		{ 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 4 }, { 5, 5 }, { 6, 6 }, { 7, 7 }, { 8, 8 } });
	std::array tracks{
		Track{ .wave = wave, .controls = { .pan = -1, .speed = 0.5f } },
		Track{ .wave = wave, .controls = { .pan = 1, .bus = 1 } } };
	Playback playback{ 2, 3 };
	std::array<Playback::VoiceID, 2> ids{};
	CHECK_FALSE(playback.queueSynchronized(tracks, 0, ids));
	CHECK_FALSE(playback.hasPending());
	tracks[1].controls.speed = 0.5f;
	REQUIRE(playback.queueSynchronized(tracks, 0, ids));
	REQUIRE(playback.queueBusGain(1, 0, 0, 4));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 1, 1, 1.5f, 1.125f });

	// 開始が遅れたマスターのフェードは当初の終端に合わせる。バス 1 の予約競合はそのバスだけで処理する。
	REQUIRE(playback.queueBusGain(Mixer::MasterBus, 0, 0, 4));
	REQUIRE(playback.queueBusGain(1, 1, 3, 4));
	REQUIRE(playback.queueSpeed(ids[1], 2));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 2, 1, 2, 0.5f });
	CHECK(playback.rejectedCommands() == 1);
	for (const auto id : ids)
	{
		const auto state = playback.snapshot(id);
		REQUIRE(state);
		CHECK(state->controls.speed == 2);
		CHECK(state->sourceFrame == 5);
		CHECK(state->elapsedFrames == 4);
	}

	// 個別の一時停止後は、もう一方の速度変更を反映しない。
	REQUIRE(playback.queuePause(ids[0]));
	REQUIRE(playback.queueBusGain(Mixer::MasterBus, 1));
	REQUIRE(playback.queueBus(ids[1], 0));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0, 6 });
	REQUIRE(playback.queueResume(ids[0]));
	REQUIRE(playback.queueSpeed(ids[1], 0.25f));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 6, 8, 8, 8 });
	CHECK(playback.snapshot(ids[0])->controls.speed == 2);
	CHECK(playback.snapshot(ids[1])->controls.speed == 0.25f);
	CHECK(playback.rejectedCommands() == 1);
}

TEST_CASE("AudioPlayback.group_speed_detaches_at_the_pause_boundary")
{
	const std::array tracks{
		Playback::Track{ .wave = Sample(1, 0), .loop = AudioLoop{} },
		Playback::Track{ .wave = Sample(0, 1), .loop = AudioLoop{} } };
	Playback playback{ 2, 3 };
	std::array<Playback::VoiceID, 2> ids{};
	REQUIRE(playback.queueSynchronized(tracks, 0, ids));
	REQUIRE(playback.queuePause(ids[0], 3));
	playback.submit();
	(void) Render<3>(playback);
	REQUIRE(playback.snapshot(ids[0])->state == Playback::VoiceState::Paused);
	REQUIRE(playback.queueSpeed(ids[0], 0.5f));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0, 1 });
	CHECK(playback.snapshot(ids[0])->controls.speed == 0.5f);
	CHECK(playback.snapshot(ids[1])->controls.speed == 1);
}

TEST_CASE("AudioPlayback.group_pause_freezes_music_but_not_effects_or_buses")
{
	using Track = Playback::Track;
	const std::array tracks{
		Track{ .wave = Sample(1, 0), .loop = AudioLoop{} },
		Track{ .wave = Sample(0, 1), .gain = 0, .loop = AudioLoop{}, .controls = { .bus = 1 } } };
	for (const uint32 block : { 1u, 2u, 3u, 5u, 10u })
	{
		CAPTURE(block);
		Playback playback{ 3, 8 };
		std::array<Playback::VoiceID, 2> ids{};
		REQUIRE(playback.queueSynchronized(tracks, 1, ids));
		REQUIRE(playback.queueCrossfade(ids[0], ids[1], 1, 5, 1, Playback::FadeOutAction::Stop));
		REQUIRE(playback.queuePauseGroup(ids[1], 3));
		REQUIRE(playback.queueResumeGroup(ids[0], 7));
		REQUIRE(playback.queueBusGain(1, 0.5f, 3, 7));
		REQUIRE(playback.queueBusGain(Mixer::MasterBus, 0.5f, 3, 7));
		REQUIRE(playback.queuePlay(Sample(), { 5 }));
		CHECK_FALSE(playback.queueStopGroup(ids[0]));
		playback.submit();

		// 曲の切り替えは半分で保留。決定音とバスは進み、復帰後の出力位置 9 で送出側が停止する。
		std::array<float, 20> output{};
		for (uint32 i = 0; i < 10; i += block)
		{
			playback.render(output.data() + 2 * i, Min(block, 10u - i));
		}
		CHECK(output == std::array<float, 20>{ 0, 0, 1, 0, 0.75f, 0.25f, 0, 0, 0, 0,
			0.75f, -0.75f, 0, 0, 0.25f, 0.125f, 0.125f, 0.1875f, 0, 0.25f });
		CHECK(playback.snapshot(ids[0])->state == Playback::VoiceState::Stopped);
		CHECK(playback.snapshot(ids[0])->elapsedFrames == 4);
		CHECK(playback.snapshot(ids[1])->elapsedFrames == 5);
		CHECK(playback.rejectedCommands() == 0);
	}
}

TEST_CASE("AudioPlayback.group_pause_keeps_absolute_stop_even_at_fade_end")
{
	using Track = Playback::Track;
	const std::array tracks{
		Track{ .wave = Sample(1, 0), .loop = AudioLoop{} },
		Track{ .wave = Sample(0, 1), .gain = 0, .loop = AudioLoop{} } };
	for (const bool stopFirst : { false, true })
	{
		CAPTURE(stopFirst);
		Playback playback{ 2, 6 };
		std::array<Playback::VoiceID, 2> ids{};
		REQUIRE(playback.queueSynchronized(tracks, 0, ids));
		if (stopFirst)
		{
			REQUIRE(playback.queueStop(ids[0], 4));
		}
		REQUIRE(playback.queueCrossfade(ids[0], ids[1], 0, 4, 1, Playback::FadeOutAction::Stop));
		if (not stopFirst)
		{
			REQUIRE(playback.queueStop(ids[0], 4));
		}
		REQUIRE(playback.queuePauseGroup(ids[0], 1));
		REQUIRE(playback.queueResumeGroup(ids[1], 6));
		playback.submit();
		CHECK(Render<4>(playback) == std::array<float, 8>{ 1 });
		CHECK(playback.snapshot(ids[0])->state == Playback::VoiceState::Stopped);
		CHECK(playback.snapshot(ids[0])->elapsedFrames == 1);
		CHECK(playback.snapshot(ids[1])->state == Playback::VoiceState::Paused);
		CHECK(Render<4>(playback) == std::array<float, 8>{ 0, 0, 0, 0, 0, 0.25f, 0, 0.5f });
		CHECK(playback.rejectedCommands() == 0);
	}
}

TEST_CASE("AudioPlayback.group_pause_before_fade_and_replacement")
{
	const std::array tracks{
		Playback::Track{ .wave = Sample(1, 0), .loop = AudioLoop{} },
		Playback::Track{ .wave = Sample(0, 1), .gain = 0, .loop = AudioLoop{} } };
	for (const bool replace : { false, true })
	{
		CAPTURE(replace);
		Playback playback{ 2, 4 };
		std::array<Playback::VoiceID, 2> ids{};
		REQUIRE(playback.queueSynchronized(tracks, 0, ids));
		REQUIRE(playback.queueCrossfade(ids[0], ids[1], 3, 5, 1, Playback::FadeOutAction::Stop));
		REQUIRE(playback.queuePauseGroup(ids[1], 1));
		playback.submit();
		CHECK(Render<6>(playback) == std::array<float, 12>{ 1 });
		// 予約開始位置 3 から保留したので、現時点のフェード終端は 8。
		if (replace)
		{
			REQUIRE(playback.queueGain(ids[0], 0.5f, 6, 6));
		}
		else
		{
			// 個別シークでも離脱時点の停止時刻を残し、一時停止は維持する。
			REQUIRE(playback.queueSeek(ids[0], 0));
		}
		REQUIRE(playback.queueResumeGroup(ids[1], 7));
		playback.submit();
		CHECK(Render<3>(playback) == std::array<float, 6>{ 0, 0, (replace ? 0.5f : 0.0f), 0, 0, 0.5f });
		CHECK(playback.snapshot(ids[0])->state == Playback::VoiceState::Stopped);
		CHECK(playback.snapshot(ids[0])->elapsedFrames == (replace ? 2 : 1));
		CHECK(playback.rejectedCommands() == 0);
	}
}

TEST_CASE("AudioPlayback.group_pause_conflict_and_individual_detachment")
{
	using Track = Playback::Track;
	const std::array tracks{
		Track{ .wave = Sample(1, 0), .loop = AudioLoop{} },
		Track{ .wave = Sample(0, 1), .loop = AudioLoop{} },
		Track{ .wave = Sample(0, 0.5f), .loop = AudioLoop{} } };
	Playback playback{ 3, 5 };
	std::array<Playback::VoiceID, 3> ids{};
	REQUIRE(playback.queueSynchronized(tracks, 0, ids));
	REQUIRE(playback.queuePause(ids[2], 2));
	REQUIRE(playback.queuePauseGroup(ids[0], 1));
	playback.submit();
	// 最後の 1 声に個別の予約があるため、一括操作だけを拒否。位置 2 でその声が離脱する。
	CHECK(Render<2>(playback) == std::array<float, 4>{ 1, 1.5f, 1, 1.5f });
	CHECK(playback.rejectedCommands() == 1);
	REQUIRE(playback.queuePauseGroup(ids[1]));
	REQUIRE(playback.queueResume(ids[0]));
	REQUIRE(playback.queueSpeed(ids[0], 0.5f));
	REQUIRE(playback.queueStopGroup(ids[2]));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{});
	CHECK(playback.rejectedCommands() == 3);
	CHECK(playback.snapshot(ids[1])->controls.speed == 0.5f);
	CHECK(playback.snapshot(ids[2])->controls.speed == 1);

	// 一括再開で離脱済みの声は再開しない。個別再開後も一括停止の対象には戻らない。
	REQUIRE(playback.queueResumeGroup(ids[0]));
	REQUIRE(playback.queueResume(ids[2], 5));
	REQUIRE(playback.queueStopGroup(ids[1], 6));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 1, 1, 1, 1.5f, 0, 0.5f });
	CHECK(playback.snapshot(ids[0])->elapsedFrames == 4);
	CHECK(playback.snapshot(ids[1])->elapsedFrames == 4);
	CHECK(playback.snapshot(ids[2])->elapsedFrames == 4);
	CHECK(playback.rejectedCommands() == 3);
}

TEST_CASE("AudioPlayback.group_commands_across_start_discard_and_slot_reuse")
{
	using Track = Playback::Track;
	const std::array tracks{ Track{ .wave = Sample(1, 0) }, Track{ .wave = Sample(0, 1), .loop = AudioLoop{} } };
	Playback playback{ 2, 4 };
	std::array<Playback::VoiceID, 2> ids{};
	REQUIRE(playback.queueSynchronized(tracks, 2, ids));
	REQUIRE(playback.queuePauseGroup(ids[1]));
	playback.submit();
	REQUIRE(playback.queueStopGroup(ids[0]));
	playback.discard();
	CHECK(Render<3>(playback) == std::array<float, 6>{});
	CHECK(playback.snapshot(ids[0])->state == Playback::VoiceState::Paused);
	REQUIRE(playback.queueResumeGroup(ids[0]));
	playback.submit();
	REQUIRE(playback.queueStopGroup(ids[0]));
	CHECK(Render<1>(playback) == std::array<float, 2>{ 1, 1 });
	CHECK(playback.snapshot(ids[0])->state == Playback::VoiceState::Ended);

	// 送信前に参照した声が自然終了し、同じ枠が別の再生に使われた。
	const auto other = playback.queuePlay(Sample(), { .loop = AudioLoop{} });
	REQUIRE(other);
	CHECK(other->slot == ids[0].slot);
	CHECK_FALSE(playback.queueResumeGroup(ids[0]));
	CHECK_FALSE(playback.queuePauseGroup(*other));
	REQUIRE(playback.queuePauseGroup(ids[1]));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 1, -1 });
	CHECK(playback.rejectedCommands() == 1);
	REQUIRE(playback.queueStopGroup(ids[1]));
	REQUIRE(playback.queueStop(*other));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	CHECK_FALSE(playback.contains(ids[1]));

	// 開始前の取り消しは登録した全員に適用する。
	REQUIRE(playback.queueSynchronized(tracks, 20, ids));
	REQUIRE(playback.queueStopGroup(ids[1], 20));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	for (const auto id : ids)
	{
		CHECK(playback.snapshot(id)->state == Playback::VoiceState::Stopped);
	}
	// 1 声だけの一括予約も同じ操作を利用できる。開始までに一時停止を取り消す。
	REQUIRE(playback.queueSynchronized(std::span{ tracks }.first(1), 8, std::span{ ids }.first(1)));
	REQUIRE(playback.queuePauseGroup(ids[0], 8));
	REQUIRE(playback.queueResumeGroup(ids[0]));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 0, 0, 1, 0 });
	CHECK(playback.rejectedCommands() == 1);
}

TEST_CASE("AudioPlayback.gain_conflict_keeps_the_original_fade")
{
	Playback playback{ 1, 3 };
	const auto id = playback.queuePlay(Sample(), { 0, 1.0f, AudioLoop{} });
	REQUIRE(id);
	REQUIRE(playback.queueGain(*id, 0, 0, 4));
	playback.submit();
	REQUIRE(playback.queueGain(*id, 1, 2, 3));
	playback.submit();
	CHECK(playback.rejectedCommands() == 0);
	CHECK(Render<2>(playback) == std::array<float, 4>{ 1, -1, 0.75f, -0.75f });
	CHECK(playback.rejectedCommands() == 1);

	// 現在位置からの変更は進行中のフェードを引き継げる。
	REQUIRE(playback.queueGain(*id, 1, 2, 4));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0.5f, -0.5f, 0.75f, -0.75f, 1, -1 });
	CHECK(playback.rejectedCommands() == 1);
}

TEST_CASE("AudioPlayback.teardown_with_unconsumed_commands")
{
	const auto source = Sample();
	{
		Playback playback{ 4, 2 };
		REQUIRE(playback.queuePlay(source, { 0, 1.0f, AudioLoop{} }));
		REQUIRE(playback.queuePlay(source));
		playback.submit();
		(void) Render<1>(playback);
		REQUIRE(playback.queuePlay(source));
		playback.submit();
		REQUIRE(playback.queuePlay(source));
		CHECK(source.use_count() == 5);
	}
	CHECK(source.use_count() == 1);
}

TEST_CASE("AudioPlayback.final_release_runs_on_game_thread")
{
	std::thread::id destroyedOn;
	Playback playback{ 1, 1 };
	{
		const std::shared_ptr<const Wave> source{ new Wave{ 1 }, [&](const Wave* wave)
		{
			destroyedOn = std::this_thread::get_id();
			delete wave;
		} };
		REQUIRE(playback.queuePlay(source));
	}
	playback.submit();
	std::jthread consumer{ [&] { (void) Render<1>(playback); } };
	consumer.join();
	CHECK(destroyedOn == std::thread::id{});
	playback.collect();
	CHECK(destroyedOn == std::this_thread::get_id());
}

TEST_CASE("AudioPlayback.concurrent_batch_publication")
{
	// 送信と最初のブロックはどちらが先でもよい。2 番目のブロックの前には必ず送信が済む。
	constexpr size_t Iterations = 512;
	const auto source = Sample();
	Playback playback{ 1, 2 };
	std::barrier phase{ 2 };
	std::array<std::array<float, 4>, Iterations> output{};
	std::jthread consumer{ [&]
	{
		for (auto& row : output)
		{
			phase.arrive_and_wait();
			playback.render(row.data(), 1);
			phase.arrive_and_wait();
			playback.render(row.data() + 2, 1);
			phase.arrive_and_wait();
		}
	} };

	bool accepted = true;
	for (size_t i = 0; i < Iterations; ++i)
	{
		phase.arrive_and_wait();
		const auto id = playback.queuePlay(source, { 0, 0.0f });
		const float gain = (static_cast<float>(i + 1) / Iterations);
		if ((not id) || (not playback.queueGain(*id, gain, 0, 0)))
		{
			accepted = false;
		}
		playback.submit();
		phase.arrive_and_wait();
		playback.collect();
		phase.arrive_and_wait();
	}
	consumer.join();

	REQUIRE(accepted);
	CHECK(playback.positionFrames() == (2 * Iterations));
	CHECK(playback.rejectedCommands() == 0);
	playback.collect();
	CHECK(source.use_count() == 1);
	for (size_t i = 0; i < Iterations; ++i)
	{
		CAPTURE(i);
		const float gain = (static_cast<float>(i + 1) / Iterations);
		const std::array<float, 4> first{ gain, -gain, 0, 0 };
		const std::array<float, 4> second{ 0, 0, gain, -gain };
		REQUIRE(((output[i] == first) || (output[i] == second)));
	}
}

TEST_CASE("AudioPlayback.voice_state_and_generation")
{
	using State = Playback::VoiceState;
	Playback playback{ 1, 2 };
	CHECK_FALSE(playback.snapshot({}));
	CHECK_FALSE(playback.snapshot({ 1, 1 }));
	const auto id = playback.queuePlay(Sample(), { 5, 1, AudioLoop{} });
	REQUIRE(id);
	REQUIRE(playback.snapshot(*id));
	CHECK(playback.snapshot(*id)->state == State::Pending);
	REQUIRE(playback.queuePause(*id, 7));
	CHECK_FALSE(playback.queueResume(*id, 8));
	playback.submit();
	(void) Render<2>(playback);
	CHECK(playback.snapshot(*id)->state == State::Scheduled);
	CHECK(playback.snapshot(*id)->elapsedFrames == 0);
	REQUIRE(playback.queueMute(*id, true));
	playback.discard();
	CHECK(Render<5>(playback) == std::array<float, 10>{ 0, 0, 0, 0, 0, 0, 1, -1, 1, -1 });
	const auto paused = playback.snapshot(*id);
	REQUIRE(paused);
	CHECK(paused->state == State::Paused);
	CHECK_FALSE(paused->muted);
	CHECK(paused->elapsedFrames == 2);
	CHECK(paused->sourceFrame == 0);

	// 一時停止したままでも、絶対時刻での停止は有効。
	REQUIRE(playback.queueStop(*id, 9));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{});
	CHECK_FALSE(playback.contains(*id));
	playback.collect();
	const auto stopped = playback.snapshot(*id);
	REQUIRE(stopped);
	CHECK(stopped->state == State::Stopped);
	CHECK(stopped->elapsedFrames == 2);
	const auto next = playback.queuePlay(Sample());
	REQUIRE(next);
	CHECK_FALSE(playback.snapshot(*id));
	CHECK_FALSE(playback.queuePause(*id));
	CHECK_FALSE(playback.queueResume(*id));
	CHECK_FALSE(playback.queueMute(*id, true));
	CHECK(playback.snapshot(*next)->elapsedFrames == 0);
	playback.discard();
	CHECK(playback.snapshot(*next)->state == State::Stopped);
}

TEST_CASE("AudioPlayback.mute_and_zero_gain_keep_time")
{
	using State = Playback::VoiceState;
	Playback playback{ 1, 4 };
	const auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 1, 0 }, { 0, 1 }, { 1, 1 } });
	const auto id = playback.queuePlay(source, { 0, 0, AudioLoop{} });
	REQUIRE(id);
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	const auto silent = playback.snapshot(*id);
	REQUIRE(silent);
	CHECK(silent->state == State::Playing);
	CHECK_FALSE(silent->muted);
	CHECK(silent->sourceFrame == 1);
	REQUIRE(playback.queueGain(*id, 1, 1, 3));
	REQUIRE(playback.queueMute(*id, true));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{});
	CHECK(playback.snapshot(*id)->muted);
	CHECK(playback.snapshot(*id)->elapsedFrames == 4);
	CHECK(playback.snapshot(*id)->sourceFrame == 1);
	REQUIRE(playback.queueMute(*id, false));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 0, 1, 1, 1 });
	CHECK(playback.snapshot(*id)->sourceFrame == 0);
	REQUIRE(playback.queueExitLoop(*id));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	const auto ended = playback.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == State::Ended);
	CHECK(ended->sourceFrame == 3);
	CHECK(ended->elapsedFrames == 6);
}

TEST_CASE("AudioPlayback.concurrent_voice_snapshots")
{
	Playback playback{ 1, 4 };
	const auto source = std::make_shared<const Wave>(17);
	const auto id = playback.queuePlay(source, { 0, 1, AudioLoop{} });
	REQUIRE(id);
	constexpr uint64 Frames = 8192;
	REQUIRE(playback.queuePause(*id, 1024));
	REQUIRE(playback.queueResume(*id, 2048));
	REQUIRE(playback.queueStop(*id, Frames));
	playback.submit();

	// ゲーム側の読み取り頻度にかかわらず、状態・累積位置・原音位置は同じブロックのもの。
	std::barrier phase{ 2 };
	std::jthread consumer{ [&]
	{
		std::array<float, 2> output{};
		for (size_t i = 0; i < Frames / 64; ++i)
		{
			phase.arrive_and_wait();
			for (size_t j = 0; j < 64; ++j)
			{
				playback.render(output.data(), 1);
			}
			phase.arrive_and_wait();
		}
	} };
	bool valid = true;
	uint64 last = 0;
	for (size_t i = 0; i < Frames / 64; ++i)
	{
		phase.arrive_and_wait();
		for (size_t j = 0; j < 64; ++j)
		{
			const auto view = playback.snapshot(*id);
			if ((not view) || (view->elapsedFrames < last) || (view->sourceFrame != (view->elapsedFrames % 17))
				|| ((view->state == Playback::VoiceState::Paused) && (view->elapsedFrames != 1024)))
			{
				valid = false;
				break;
			}
			last = view->elapsedFrames;
		}
		phase.arrive_and_wait();
	}
	consumer.join();
	CHECK(valid);
	const auto final = playback.snapshot(*id);
	REQUIRE(final);
	CHECK(final->state == Playback::VoiceState::Stopped);
	CHECK(final->elapsedFrames == (Frames - 1024));
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioPlayback.resume_and_schedule_next_pause")
{
	Playback playback{ 1, 2 };
	const auto id = playback.queuePlay(Sample(), { 0, 1, AudioLoop{} });
	REQUIRE(id);
	REQUIRE(playback.queuePause(*id, 1));
	playback.submit();
	CHECK(Render<4>(playback) == std::array<float, 8>{ 1, -1, 0, 0, 0, 0, 0, 0 });
	REQUIRE(playback.queueResume(*id));
	REQUIRE(playback.queuePause(*id, 6));
	playback.submit();
	CHECK(Render<4>(playback) == std::array<float, 8>{ 1, -1, 1, -1, 0, 0, 0, 0 });
	REQUIRE(playback.snapshot(*id));
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Paused);
	CHECK(playback.snapshot(*id)->elapsedFrames == 3);
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioPlayback.seek_restores_finite_loop_and_skips_to_outro")
{
	Playback playback{ 1, 2 };
	const auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 } });
	const auto id = playback.queuePlay(source, { 2, 1, AudioLoop{ 1, 3, 1 } });
	REQUIRE(id);
	REQUIRE(playback.queueSeek(*id, 2));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{ 0, 0, 0, 0, 3, 0, 2, 0, 3, 0 });

	// 反復を使い切った後も、区間内へ戻ると再び 1 回折り返す。
	REQUIRE(playback.queueSeek(*id, 2));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 3, 0, 2, 0 });
	REQUIRE(playback.queueSeek(*id, 3));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 4, 0, 5, 0, 0, 0 });
	const auto ended = playback.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == Playback::VoiceState::Ended);
	CHECK(ended->elapsedFrames == 7);
	CHECK(ended->sourceFrame == source->size());
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioPlayback.seek_while_paused_then_restart_and_replay")
{
	using State = Playback::VoiceState;
	Playback playback{ 1, 4 };
	const auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 1, -1 }, { 2, -2 }, { 3, -3 } });
	const auto id = playback.queuePlay(source, { 0, 1, AudioLoop{ 1, 2 } });
	REQUIRE(id);
	REQUIRE(playback.queueGain(*id, 0.5f, 0, 4));
	REQUIRE(playback.queuePause(*id, 2));
	REQUIRE(playback.queueStop(*id, 9));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 1, -1, 1.75f, -1.75f });
	REQUIRE(playback.queueMute(*id, true));
	REQUIRE(playback.queueSeek(*id, 2));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{});
	const auto paused = playback.snapshot(*id);
	REQUIRE(paused);
	CHECK(paused->state == State::Paused);
	CHECK(paused->muted);
	CHECK(paused->sourceFrame == 2);
	CHECK(paused->elapsedFrames == 2);

	// 先頭から再生すると一時停止が解ける。ミュート、途中のフェード、停止予約は維持する。
	REQUIRE(playback.queueRestart(*id));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	const auto restarted = playback.snapshot(*id);
	REQUIRE(restarted);
	CHECK(restarted->state == State::Playing);
	CHECK(restarted->muted);
	CHECK(restarted->sourceFrame == 1);
	CHECK(restarted->elapsedFrames == 1);
	REQUIRE(playback.queueMute(*id, false));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{ 1.25f, -1.25f, 1, -1, 1, -1, 1, -1, 0, 0 });
	const auto stopped = playback.snapshot(*id);
	REQUIRE(stopped);
	CHECK(stopped->state == State::Stopped);
	CHECK(stopped->elapsedFrames == 5);
	playback.collect();
	const auto next = playback.queuePlay(source);
	REQUIRE(next);
	CHECK(*next != *id);
	CHECK_FALSE(playback.queueRestart(*id));
	CHECK_FALSE(playback.queueSeek(*id, 0));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 1, -1, 2, -2, 3, -3 });
	CHECK_FALSE(playback.contains(*next));
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioPlayback.seek_bounds_and_discard")
{
	Playback playback{ 1, 1 };
	const auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 1, 0 }, { 0, 1 }, { 1, 1 } });
	const auto id = playback.queuePlay(source, { 0, 1, AudioLoop{} });
	REQUIRE(id);
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 1, 0 });
	CHECK_FALSE(playback.queueSeek(*id, (source->size() + 1)));
	REQUIRE(playback.queueSeek(*id, 0));
	CHECK_FALSE(playback.queueRestart(*id));
	playback.discard();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0, 1 });
	REQUIRE(playback.queueSeek(*id, source->size()));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	const auto ended = playback.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == Playback::VoiceState::Ended);
	CHECK(ended->elapsedFrames == 2);
	CHECK(ended->sourceFrame == source->size());
	CHECK_FALSE(playback.contains(*id));
	CHECK(playback.rejectedCommands() == 0);
}
