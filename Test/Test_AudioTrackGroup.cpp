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

using namespace s3d::Test::AudioTrackTest;

static_assert(not (CanPlay<AudioTrackGroup> || CanPrepare<AudioTrackGroup> || CanRestart<AudioTrackGroup>));

TEST_CASE("AudioTrackGroup.invalid_members_and_insufficient_voices")
{
	Output audio{ { 1, 4 } };
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.constant(0, 0.5f);
	const auto alias = a;
	const AudioTrackGroup empty;
	CHECK(empty.isEmpty());
	CHECK_FALSE(empty.play());
	CHECK_FALSE(empty.prepare());
	CHECK_FALSE(empty.crossfadeTo(a, 0s));
	CHECK_FALSE(AudioTrackGroup{ a, AudioTrack{} });
	CHECK_FALSE(AudioTrackGroup{ a, alias });
	const AudioTrackGroup group{ a, b };
	REQUIRE(group);
	CHECK_FALSE(group.play(a));
	CHECK_FALSE(a.isPlaying());
	CHECK_FALSE(b.isPlaying());
	REQUIRE(b.play());
	audio.frame(0, 0.5f);
}

TEST_CASE("AudioTrackGroup.ended_layer_cannot_rejoin_via_independent_playback")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0, 0.25f } }));
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play(a));
	audio.frame(0.5f, 0);
	CHECK(b.state() == State::Ended);
	CHECK_FALSE(group.restart());
	CHECK_FALSE(group.seek(0s));
	REQUIRE(b.play());
	CHECK_FALSE(group.crossfadeTo(b, 0s));
	audio.frame(0.5f, 0.25f);
	CHECK(group.isPlaying());
}

TEST_CASE("AudioTrackGroup.stop_resets_staged_seek_and_preparation")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0, 0.5f), 64));
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.seek(FrameTime(4)));
	CHECK(group.position() == FrameTime(4));
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	REQUIRE(group.stop());
	CHECK_FALSE(group.isReady());
	CHECK(group.position() == Duration{});
	CHECK(a.positionFrames() == 0);
	CHECK(b.positionFrames() == 0);
	CHECK(audio.backend.calls == "init");
}

TEST_CASE("AudioTrackGroup.switching_to_a_third_layer_keeps_all_cursors")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.constant(0, 0.5f);
	const auto c = audio.constant(-0.5f, 0);
	const auto outside = audio.constant(0, -0.5f);
	const auto alias = a;
	const AudioTrackGroup group{ b, a, c };
	CHECK_FALSE(group.play(outside));
	REQUIRE(group.play(alias));
	audio.frame(0.5f, 0);
	CHECK_FALSE(group.crossfadeTo(outside, FrameTime(2)));
	CHECK_FALSE(group.crossfadeTo(c, -1ms));
	REQUIRE(group.crossfadeTo(b, FrameTime(4)));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0.375f, 0.125f });
	CHECK(group.isFading());
	// a と b が半分ずつ聞こえる位置から c に切り替える。両方が同時に消える。
	REQUIRE(group.crossfadeTo(c, FrameTime(2)));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.25f, 0.25f, -0.125f, 0.125f, -0.5f, 0 });
	CHECK_FALSE(group.isFading());
	REQUIRE(group.crossfadeTo(a, 0s));
	audio.frame(0.5f, 0);
	for (const auto& layer : { a, b, c })
	{
		CHECK(layer.isPlaying());
		CHECK(layer.positionFrames() == 7);
		CHECK(layer.elapsed() == FrameTime(7));
	}
}

TEST_CASE("AudioTrackGroup.shared_transport_and_individual_levels")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0.5f);
	const auto b = audio.constant(0, 0.5f);
	AudioTrackGroup group{ a, b };
	const auto copy = group;
	REQUIRE(group.play());
	group.release();
	CHECK_FALSE(group);
	CHECK(copy.isPlaying());
	audio.frame(0.5f, 0.5f);
	CHECK_FALSE(a.pause());
	CHECK_FALSE(b.seekFrame(3));
	CHECK_FALSE(a.setSpeed(2));
	CHECK_FALSE(b.restart());
	CHECK_FALSE(a.stop());
	CHECK_FALSE(a.crossfadeTo(b, FrameTime(2)));
	REQUIRE(a.setPan(-1));
	REQUIRE(a.setVolume(0.5));
	REQUIRE(copy.setVolume(0.5));
	CHECK_FALSE(copy.setVolume(-1));
	CHECK(copy.getVolume() == 0.5);
	CHECK(a.getVolume() == 0.5);
	audio.frame(0.125f, 0);

	REQUIRE(copy.pause(FrameTime(2)));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.125f, 0, 0.0625f, 0, 0, 0 });
	CHECK(copy.isPaused());
	CHECK(copy.position() == FrameTime(4));
	CHECK(copy.elapsed() == FrameTime(4));
	REQUIRE(copy.play(FrameTime(2)));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0, 0, 0.0625f, 0 });
	REQUIRE(copy.setSpeed(2));
	CHECK_FALSE(copy.setSpeed(5));
	CHECK(copy.getSpeed() == 2);
	CHECK_FALSE(copy.seek(FrameTime(33)));
	REQUIRE(copy.seek(FrameTime(10)));
	audio.frame(0.125f, 0);
	CHECK(a.positionFrames() == 12);
	CHECK(b.positionFrames() == 12);
	CHECK(copy.elapsed() == FrameTime(7));
	REQUIRE(copy.restart(FrameTime(2)));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0, 0, 0.0625f, 0 });
	CHECK(copy.position() == FrameTime(4));
	CHECK(copy.elapsed() == FrameTime(2));
	REQUIRE(copy.stop());
	audio.frame(0, 0);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK(copy.state() == State::Stopped);
	REQUIRE(b.play());
	audio.frame(0, 0.5f);
}

TEST_CASE("AudioTrackGroup.equal_power_reversal_across_mixer_blocks")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.constant(0, 0.5f);
	REQUIRE(a.setLoop(true));
	REQUIRE(b.setLoop(true));
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play(a));
	REQUIRE(group.crossfadeTo(b, FrameTime(1'200), AudioFadeCurve::EqualPower));
	const auto first = audio.render<600>();
	CHECK(first.front() == 0.5f);
	REQUIRE(group.crossfadeTo(a, FrameTime(1'001), AudioFadeCurve::EqualPower));
	const auto reversed = audio.render<1'002>();
	CHECK(std::abs(reversed[0] - 0.35355339f) < 1e-6f);
	CHECK(std::abs(reversed[1] - 0.35355339f) < 1e-6f);
	for (size_t i = 0; i < reversed.size(); i += 2)
	{
		const float power = (reversed[i] * reversed[i] + reversed[i + 1] * reversed[i + 1]);
		if (not (std::abs(power - 0.25f) < 1e-6f))
		{
			CAPTURE(i, power);
			FAIL("Unexpected power during the reversed transition");
		}
	}
	CHECK(reversed[2'002] == 0.5f);
	CHECK(reversed[2'003] == 0);
	CHECK_FALSE(group.isFading());
}

TEST_CASE("AudioTrackGroup.prepared_stream_and_resident_layer")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0, 0.5f), 64));
	{
		const AudioTrackGroup group{ a, b };
		REQUIRE(group.prepare());
		REQUIRE(Test::WaitForAudio([&] { return ((audio.system.update() == MA_SUCCESS) && group.isReady()); }));
		CHECK(audio.backend.calls == "init");
		REQUIRE(group.play(a));
		audio.frame(0.5f, 0);
		REQUIRE(group.crossfadeTo(b, FrameTime(2), AudioFadeCurve::EqualPower));
		audio.frame(0.5f, 0);
		const auto middle = audio.render<1>();
		CHECK(std::abs(middle[0] - 0.35355339f) < 1e-6f);
		CHECK(std::abs(middle[1] - 0.35355339f) < 1e-6f);
		audio.frame(0, 0.5f);
		CHECK(a.positionFrames() == 4);
		CHECK(b.positionFrames() == 4);
		REQUIRE(group.stop(FrameTime(2)));
	}
	CHECK(audio.render<3>() == std::array<float, 6>{ 0, 0.5f, 0, 0.25f, 0, 0 });
	CHECK_FALSE(a.isPlaying());
	CHECK_FALSE(b.isPlaying());
}

TEST_CASE("AudioTrackGroup.waits_for_every_layer_before_fading")
{
	Output audio;
	BlockedStream input;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(input.stream);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play(a));
	input.wait();
	REQUIRE(group.crossfadeTo(b, FrameTime(2)));
	CHECK(audio.render<4>() == std::array<float, 8>{});
	CHECK(a.positionFrames() == 0);
	CHECK(b.positionFrames() == 0);
	CHECK(group.elapsed() == Duration{});
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.25f, 0.25f, 0, 0.5f });
	CHECK(a.positionFrames() == 3);
	CHECK(b.positionFrames() == 3);
	CHECK(input.stream->underrunFrames() == 0);
}

TEST_CASE("AudioTrackGroup.pause_and_stream_seek_keep_layers_synchronized")
{
	Output audio;
	BlockedStream input{ 32 }; // 最初の再生分だけ読み込み、シーク後の復号を待たせる
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(input.stream);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play(a));
	audio.frame(0.5f, 0);
	REQUIRE(group.crossfadeTo(b, FrameTime(4)));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0.375f, 0.125f });
	REQUIRE(group.pause());
	CHECK(audio.render<4>() == std::array<float, 8>{});
	CHECK(group.elapsed() == FrameTime(3));
	REQUIRE(group.play());
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.25f, 0.25f, 0.125f, 0.375f, 0, 0.5f });

	uint32 target = 0;
	SECTION("Seek")
	{
		target = 10;
		REQUIRE(group.seek(FrameTime(target)));
	}
	SECTION("Restart")
	{
		REQUIRE(group.restart());
	}
	audio.frame(0, 0);
	input.wait();
	CHECK_FALSE(group.isReady());
	CHECK(a.positionFrames() == target);
	CHECK(b.positionFrames() == target);
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*input.stream) == PlaybackSystem::Readiness::Ready); }));
	CHECK(group.isReady());
	audio.frame(0, 0.5f);
	CHECK(a.positionFrames() == (target + 1));
	CHECK(b.positionFrames() == (target + 1));
	CHECK(group.elapsed() == FrameTime(target ? 7 : 1));
}
