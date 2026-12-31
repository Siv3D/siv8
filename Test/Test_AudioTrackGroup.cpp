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
# include <cmath>
# include <random>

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

TEST_CASE("AudioTrackGroup.last_owner_preserves_natural_end")
{
	Output audio;
	const auto shortTrack = audio.system.makeTrack(std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0.5f, 0 } }));
	const auto longTrack = audio.constant(0, 0.5f);
	AudioTrackGroup group{ shortTrack, longTrack };
	auto copy = group;
	group.release();
	SECTION("Selected track ends the group")
	{
		REQUIRE(copy.play(shortTrack));
		audio.frame(0.5f, 0);
		REQUIRE(copy.state() == State::Ended);
		copy.release();
		CHECK(longTrack.state() == State::Ended);
		CHECK(longTrack.positionFrames() == 1);
		CHECK(longTrack.elapsed() == FrameTime(1));
	}
	SECTION("Only the non-selected track has finished")
	{
		REQUIRE(copy.play(longTrack));
		audio.frame(0, 0.5f);
		REQUIRE(copy.isPlaying());
		REQUIRE(shortTrack.state() == State::Ended);
		copy.release();
		CHECK(longTrack.state() == State::Stopped);
		CHECK(longTrack.positionFrames() == 0);
		audio.frame(0, 0);
	}
	CHECK(shortTrack.positionFrames() == 1);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK(shortTrack.state() == State::Ended);
	CHECK(shortTrack.positionFrames() == 1);
	CHECK(shortTrack.elapsed() == FrameTime(1));
}

TEST_CASE("AudioTrackGroup.explicit_controls_after_natural_end")
{
	Output audio;
	const auto a = audio.system.makeTrack(std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0.5f, 0 } }));
	const auto b = audio.constant(0, 0.5f);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play());
	audio.frame(0.5f, 0);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	REQUIRE(group.state() == State::Ended);
	REQUIRE(group.position() == FrameTime(1));
	SECTION("Explicit stop clears the finished playback")
	{
		REQUIRE(group.stop());
		CHECK(a.positionFrames() == 0);
		CHECK(b.positionFrames() == 0);
	}
	SECTION("Preparation reports the next start")
	{
		REQUIRE(group.prepare());
	}
	SECTION("A member is now playing separately")
	{
		REQUIRE(b.play());
		REQUIRE(group.stop());
		audio.frame(0, 0.5f);
		CHECK(b.isPlaying());
	}
	CHECK(group.state() == State::Stopped);
	CHECK(group.position() == Duration{});
	CHECK(group.elapsed() == Duration{});
}

TEST_CASE("AudioTrackGroup.stop_after_failed_seek")
{
	const Wave wave{ Array<StereoSampleFloat32>(12'288, StereoSampleFloat32{ 0.5f, 0 }) };
	const Blob bytes = wave.encodeWAV(WAVSaveFormat::Float32Stereo);
	Output audio;
	const auto stream = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 4096);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(4096) == 4096);
	const auto a = audio.system.makeTrack(std::make_shared<const Wave>(wave));
	const auto b = audio.system.makeTrack(stream);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play());
	audio.frame(0.5f, 0);
	// 無音側の末尾で復号が失敗し、両曲とも終了する。
	REQUIRE(group.seek(FrameTime(8192)));
	audio.frame(0, 0);
	REQUIRE(Test::WaitForAudio([&] { return (stream->status() == s3d::detail::AudioReadStatus::Error); }));
	audio.frame(0, 0);
	REQUIRE(group.state() == State::Failed);
	REQUIRE(group.stop());
	CHECK(group.state() == State::Stopped);
	CHECK(group.position() == Duration{});
	CHECK(group.elapsed() == Duration{});
	CHECK(a.state() == State::Stopped);
	CHECK(b.state() == State::Stopped);
}

TEST_CASE("AudioTrackGroup.selected_end_during_crossfade_is_block_independent")
{
	const Wave source{ Array<StereoSampleFloat32>(3, StereoSampleFloat32{ 0, 0.5f }) };
	const auto check = [&](const bool streaming, const bool split, const double speed)
	{
		CAPTURE(streaming, split, speed);
		Output audio;
		const auto a = audio.constant(0.5f, 0);
		const auto b = (streaming ? audio.system.makeTrack(Test::OpenAudioStream(source, 64))
			: audio.system.makeTrack(std::make_shared<const Wave>(source)));
		const AudioTrackGroup group{ a, b };
		if (speed == 1.5)
		{
			// 中央の 1 フレームを 1 回追加し、計 4 フレームを 1.5 倍速で 3 フレームに収める。
			REQUIRE(b.setLoopFrames(1, 2, 1));
		}
		REQUIRE(group.setSpeed(speed));
		REQUIRE(group.play(a));
		REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
		audio.frame(0.5f, 0);
		REQUIRE(group.crossfadeTo(b, FrameTime(4)));
		if (split)
		{
			CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0.375f, 0.125f });
			CHECK(a.state() == State::Ended);
			CHECK(audio.render<2>() == std::array<float, 4>{});
		}
		else
		{
			CHECK(audio.render<4>() == std::array<float, 8>{ 0.5f, 0, 0.375f, 0.125f, 0, 0, 0, 0 });
		}
		REQUIRE(audio.system.update() == MA_SUCCESS);
		CHECK(group.state() == State::Ended);
		CHECK(group.position() == FrameTime(3));
		CHECK(group.elapsed() == FrameTime(3));
		CHECK(a.state() == State::Ended);
		CHECK(b.state() == State::Ended);
		CHECK(a.positionFrames() == ((speed == 1.5) ? 4u : 3u));
		CHECK(b.positionFrames() == 3);
		CHECK(a.elapsed() == FrameTime(3));
		CHECK(b.elapsed() == FrameTime(3));
	};
	for (const bool streaming : { false, true })
	{
		for (const bool split : { false, true })
		{
			check(streaming, split, 1.0);
			check(streaming, split, 1.5);
		}
	}
}

TEST_CASE("AudioTrackGroup.selected_end_after_rate_conversion")
{
	Output audio;
	// 44.1 kHz の 471 フレームは 48 kHz で 513 フレーム。内部ブロックの 1 フレーム後に終わる。
	const auto a = audio.constant(0.5f, 0);
	REQUIRE(a.setLoop(true));
	const auto b = audio.system.makeTrack(std::make_shared<const Wave>(471, Arg::sampleRate = 44'100));
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play(a));
	REQUIRE(group.crossfadeTo(b, FrameTime(1'024)));
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	const auto output = audio.render<520>();
	CHECK(output[2 * 512] == 0.25f);
	CHECK(output[2 * 513] == 0.0f);
	CHECK(a.state() == State::Ended);
	CHECK(a.elapsed() == FrameTime(513));
	CHECK(b.positionFrames() == 471);
	CHECK(group.elapsed() == FrameTime(513));
}

TEST_CASE("AudioTrackGroup.stream_shortage_before_the_selected_end")
{
	Output audio{ { 2, 4, 2, 2 } };
	BlockedStream input{ 2 };
	const auto silent = audio.system.makeTrack(input.stream);
	SECTION("The silent layer delays the selected end")
	{
		const auto selected = audio.system.makeTrack(std::make_shared<const Wave>(Array<StereoSampleFloat32>(3, StereoSampleFloat32{ 0.5f, 0 })));
		const AudioTrackGroup group{ selected, silent };
		REQUIRE(group.play());
		CHECK(audio.render<4>() == std::array<float, 8>{ 0.5f, 0, 0.5f, 0, 0, 0, 0, 0 });
		CHECK(group.state() == State::Starved);
		CHECK(input.stream->underrunFrames() == 1); // 選択曲の末尾までの不足分だけ
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return (input.stream->bufferedFrames() != 0); }));
		CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0, 0 });
		CHECK(group.state() == State::Ended);
		CHECK(silent.positionFrames() == 3);
	}
	SECTION("Both layers run short")
	{
		BlockedStream other{ 3 };
		const auto selected = audio.system.makeTrack(other.stream);
		const AudioTrackGroup group{ selected, silent };
		REQUIRE(group.play());
		CHECK(audio.render<4>() == std::array<float, 8>{ 0, 0.5f, 0, 0.5f, 0, 0, 0, 0 });
		CHECK(group.state() == State::Starved);
		CHECK(other.stream->underrunFrames() == 1);
		CHECK(input.stream->underrunFrames() == 2);
		input.gate->resume.set_value();
		other.gate->resume.set_value();
	}
}

TEST_CASE("AudioTrackGroup.seek_to_a_layer_end")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(std::make_shared<const Wave>(Array<StereoSampleFloat32>(3, StereoSampleFloat32{ 0, 0.5f })));
	const AudioTrackGroup group{ a, b };
	SECTION("Only the silent layer ends")
	{
		REQUIRE(group.play(a));
		REQUIRE(group.seek(FrameTime(3)));
		audio.frame(0.5f, 0);
		CHECK(b.state() == State::Ended);
		CHECK(group.isPlaying());
		CHECK(a.positionFrames() == 4);
	}
	SECTION("Stop while seeking to the selected end")
	{
		REQUIRE(group.play(b));
		REQUIRE(group.seek(FrameTime(3)));
		REQUIRE(group.stop(FrameTime(4)));
		audio.frame(0, 0);
		CHECK(group.state() == State::Stopped);
		CHECK(a.positionFrames() == 0);
		CHECK(b.positionFrames() == 0);
	}
}

TEST_CASE("AudioTrackGroup.stop_resets_staged_seek_and_preparation")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto stream = Test::OpenAudioStream(ConstantWave(0, 0.5f), 64);
	const auto b = audio.system.makeTrack(stream);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.seek(FrameTime(4)));
	CHECK(group.position() == FrameTime(4));
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Ready); }));
	REQUIRE(group.isReady());
	REQUIRE(group.stop());
	CHECK_FALSE(group.isReady());
	CHECK(group.position() == Duration{});
	CHECK(a.positionFrames() == 0);
	CHECK(b.positionFrames() == 0);
	CHECK(audio.backend.calls == "init");
	REQUIRE(group.play());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	audio.frame(0.5f, 0);
	CHECK(a.positionFrames() == 1);
	CHECK(b.positionFrames() == 1);
}

TEST_CASE("AudioTrackGroup.staged_seek_survives_independent_playback")
{
	Output audio;
	auto left = ConstantWave(0, 0);
	auto right = ConstantWave(0, 0);
	for (size_t i = 0; i < left.size(); ++i)
	{
		left[i].left = right[i].right = static_cast<float>(i) / 32;
	}
	const auto a = audio.system.makeTrack(std::make_shared<const Wave>(std::move(left)));
	const auto b = audio.system.makeTrack(std::make_shared<const Wave>(std::move(right)));
	const AudioTrackGroup group{ a, b };
	const auto copy = group;
	REQUIRE(group.seek(FrameTime(8)));
	const auto playAlone = [&](const AudioTrack& track)
	{
		REQUIRE(track.play());
		(void)audio.render<1>();
		CHECK_FALSE(copy.play());
		CHECK(copy.position() == FrameTime(8));
		REQUIRE(track.stop());
		audio.frame(0, 0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
	};
	SECTION("First layer")
	{
		playAlone(a);
	}
	SECTION("Second layer")
	{
		playAlone(b);
	}
	SECTION("Shared track in a different group")
	{
		const AudioTrackGroup other{ a, audio.constant(0, 0.5f) };
		REQUIRE(other.seek(FrameTime(4)));
		REQUIRE(other.play());
		CHECK_FALSE(group.prepare());
		audio.frame(0.125f, 0);
		REQUIRE(other.stop());
		audio.frame(0, 0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
	}
	CHECK(group.position() == FrameTime(8));
	REQUIRE(copy.play());
	audio.frame(0.25f, 0);
	CHECK(a.positionFrames() == 9);
	CHECK(b.positionFrames() == 9);
	REQUIRE(group.crossfadeTo(b, FrameTime(2)));
	CHECK(audio.render<3>() == std::array<float, 6>{ 9.0f / 32, 0, 10.0f / 64, 10.0f / 64, 0, 11.0f / 32 });
	CHECK(copy.elapsed() == FrameTime(4));

	// 一度開始したあとは、各曲に指定した個別の開始位置も使える。
	REQUIRE(group.stop());
	audio.frame(0, 0);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	REQUIRE(a.seekFrame(4));
	REQUIRE(group.play());
	audio.frame(0.125f, 0);
	CHECK(b.positionFrames() == 1);
}

TEST_CASE("AudioTrackGroup.staged_time_restores_only_displaced_prefetch")
{
	Output audio;
	Wave field{ 441, Arg::sampleRate = 44'100 };
	Wave battle{ 480 };
	battle[160] = { 0, 0.5f };
	const auto a = audio.system.makeTrack(Test::OpenAudioStream(field, 512));
	const auto stream = Test::OpenAudioStream(battle, 512);
	const auto b = audio.system.makeTrack(stream);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.seek(FrameTime(160)));
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	SECTION("Restore a different source rate on preparation")
	{
		REQUIRE(a.seekFrame(0));
		REQUIRE(Test::WaitForAudio([&] { return ((audio.system.update() == MA_SUCCESS) && a.isReady()); }));
		CHECK_FALSE(group.isReady());
		REQUIRE(group.prepare());
		REQUIRE(Test::WaitForAudio([&] { return ((audio.system.update() == MA_SUCCESS) && group.isReady()); }));
	}
	SECTION("A separately prepared end does not prevent playback")
	{
		REQUIRE(b.seekFrame(480));
		REQUIRE(Test::WaitForAudio([&]
		{
			return ((audio.system.update() == MA_SUCCESS) && (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Empty));
		}));
		CHECK(b.isReady());
		CHECK_FALSE(group.isReady());
	}
	REQUIRE(group.play(b));
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	CHECK(a.positionFrames() == 147);
	CHECK(b.positionFrames() == 160);
	const auto output = audio.render<160>();
	CHECK(output[1] == 0.5f);
	CHECK(a.positionFrames() == 294);
	CHECK(b.positionFrames() == 320);
	CHECK(group.elapsed() == FrameTime(160));
}

TEST_CASE("AudioTrackGroup.staged_seek_respects_other_requests")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	auto wave = ConstantWave(0, 0);
	wave[8] = { 0, 0.25f };
	const auto b = audio.system.makeTrack(Test::OpenAudioStream(wave, 64));
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.seek(FrameTime(4)));
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	SECTION("An outstanding batch rejects the entire stopped seek")
	{
		REQUIRE(audio.system.queueBusGain(AudioMixer::Music.index(), 0.5f));
		CHECK_FALSE(group.seek(FrameTime(8)));
		CHECK(group.position() == FrameTime(4));
		CHECK(a.positionFrames() == 4);
		CHECK(b.positionFrames() == 4);
		CHECK(group.isReady());
		REQUIRE(audio.system.submit() == MA_SUCCESS);
		REQUIRE(group.play());
		audio.frame(0.25f, 0);
		REQUIRE(audio.system.queueBusMute(AudioMixer::Music.index(), true));
		CHECK(group.seek(FrameTime(8)));
		audio.system.discard();
	}
	SECTION("Stopping the first group keeps another group's prefetch")
	{
		const AudioTrackGroup other{ b, audio.constant(0.5f, 0) };
		REQUIRE(other.seek(FrameTime(8)));
		REQUIRE(Test::WaitForAudio([&] { return ((audio.system.update() == MA_SUCCESS) && other.isReady()); }));
		REQUIRE(group.stop());
		CHECK(a.positionFrames() == 0);
		CHECK(b.positionFrames() == 8);
		CHECK(other.isReady());
		REQUIRE(other.play());
		audio.frame(0, 0.25f);
	}
}

TEST_CASE("AudioTrackGroup.stopped_seek_after_yielding_a_stream_slot")
{
	Output audio{ { 4, 8, 1 } };
	const auto a = audio.constant(0.5f, 0);
	auto wave = ConstantWave(0, 0);
	wave[4] = { 0, 0.25f };
	wave[8] = { 0, 0.5f };
	const auto stream = Test::OpenAudioStream(wave, 64);
	const auto b = audio.system.makeTrack(stream);
	const auto c = audio.constant(0, 0.25f);
	const AudioTrackGroup group{ a, b, c };
	REQUIRE(group.seek(FrameTime(4)));
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Ready); }));

	const auto otherStream = Test::OpenAudioStream(ConstantWave(0.25f, 0), 64);
	const auto other = audio.system.makeTrack(otherStream);
	REQUIRE(other.play());
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*otherStream) == PlaybackSystem::Readiness::Ready); }));
	audio.frame(0.25f, 0);
	REQUIRE(audio.system.readiness(*stream) == PlaybackSystem::Readiness::Unregistered);
	REQUIRE(group.isReady());

	CHECK_FALSE(group.seek(FrameTime(8)));
	CHECK(group.state() == State::Stopped);
	CHECK(group.position() == FrameTime(4));
	CHECK(group.isReady());
	CHECK(a.positionFrames() == 4);
	CHECK(b.positionFrames() == 4);
	CHECK(c.positionFrames() == 4);
	SECTION("Stop still owns every layer")
	{
		REQUIRE(group.stop());
		CHECK(a.positionFrames() == 0);
		CHECK(b.positionFrames() == 0);
		CHECK(c.positionFrames() == 0);
		CHECK_FALSE(group.isReady());
		audio.frame(0.25f, 0);
	}
	SECTION("Play after the slot is free")
	{
		REQUIRE(other.stop());
		audio.frame(0, 0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
		uint32 start = 4;
		SECTION("Play the original prefetch")
		{
			REQUIRE(group.isReady());
		}
		SECTION("Retry the seek")
		{
			REQUIRE(group.seek(FrameTime(8)));
			start = 8;
		}
		REQUIRE(group.play(b));
		REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
		audio.frame(0, wave[start].right);
		CHECK(a.positionFrames() == (start + 1));
		CHECK(b.positionFrames() == (start + 1));
		CHECK(c.positionFrames() == (start + 1));
	}
}

TEST_CASE("AudioTrackGroup.stopped_seek_only_needs_slots_for_prepared_layers_that_move")
{
	Output audio{ { 4, 8, 1 } };
	const auto stream = Test::OpenAudioStream(ConstantWave(0.5f, 0), 64);
	const auto a = audio.system.makeTrack(stream);
	const auto b = audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0, 0.5f), 64));
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.seek(FrameTime(4)));
	REQUIRE(a.prepare());
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Ready); }));
	REQUIRE(group.seek(FrameTime(8)));
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Ready); }));
	CHECK(a.positionFrames() == 8);
	CHECK(b.positionFrames() == 8);
	CHECK_FALSE(b.isReady());

	const auto other = audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0.25f, 0), 64));
	REQUIRE(other.play());
	REQUIRE(audio.system.readiness(*stream) == PlaybackSystem::Readiness::Unregistered);
	REQUIRE(b.seekFrame(0));
	REQUIRE(group.seek(FrameTime(8)));
	CHECK(a.isReady());
	CHECK(b.positionFrames() == 8);
	CHECK_FALSE(group.prepare());
}

TEST_CASE("AudioTrackGroup.stopped_seek_reserves_all_missing_preloads")
{
	Output audio{ { 4, 8, 2 } };
	const auto a = Test::OpenAudioStream(ConstantWave(0.5f, 0), 64);
	const auto b = Test::OpenAudioStream(ConstantWave(0, 0.5f), 64);
	const AudioTrackGroup group{ audio.system.makeTrack(a), audio.system.makeTrack(b) };
	REQUIRE(group.seek(FrameTime(4)));
	REQUIRE(group.prepare());
	const auto ready = [&](const auto& stream) { return (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Ready); };
	REQUIRE(Test::WaitForAudio([&] { return (ready(a) && ready(b)); }));

	const auto otherStream = Test::OpenAudioStream(ConstantWave(0.25f, 0), 64);
	const auto other = audio.system.makeTrack(otherStream);
	REQUIRE(other.play());
	const auto idle = Test::OpenAudioStream(ConstantWave(0, 0.25f), 64);
	const auto next = audio.system.makeTrack(idle);
	REQUIRE(next.prepare());
	REQUIRE(Test::WaitForAudio([&] { return (ready(idle) && ready(otherStream)); }));
	REQUIRE(audio.system.readiness(*a) == PlaybackSystem::Readiness::Unregistered);
	REQUIRE(audio.system.readiness(*b) == PlaybackSystem::Readiness::Unregistered);
	CHECK_FALSE(group.seek(FrameTime(8)));
	CHECK(group.position() == FrameTime(4));
	CHECK(group.isReady());
	CHECK(ready(idle));
	REQUIRE(other.stop());
	audio.frame(0, 0);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	REQUIRE(group.seek(FrameTime(8)));
	REQUIRE(Test::WaitForAudio([&] { return (ready(a) && ready(b)); }));
	CHECK(next.isReady());
	CHECK(audio.system.readiness(*idle) == PlaybackSystem::Readiness::Unregistered);
	REQUIRE(group.play());
	audio.frame(0.5f, 0);
	CHECK(group.position() == FrameTime(9));
}

TEST_CASE("AudioTrackGroup.stopped_seek_rejects_a_retiring_preload")
{
	Output audio{ { 2, 4, 1, 1 } };
	BlockedStream input{ 1 };
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(input.stream);
	const AudioTrackGroup group{ a, b };
	const auto other = audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0.25f, 0), 64));
	REQUIRE(group.prepare());
	input.wait();
	REQUIRE(group.isReady());
	REQUIRE(other.play());
	REQUIRE(audio.system.readiness(*input.stream) == PlaybackSystem::Readiness::Retiring);
	const bool accepted = group.seek(FrameTime(8));
	input.gate->resume.set_value();
	CHECK_FALSE(accepted);
	CHECK(a.positionFrames() == 0);
	CHECK(b.positionFrames() == 0);
	CHECK(group.isReady());
	REQUIRE(Test::WaitForAudio([&] { return ((audio.system.update() == MA_SUCCESS) && other.isReady()); }));
	audio.frame(0.25f, 0);
}

TEST_CASE("AudioTrackGroup.stopped_seek_replaces_a_pending_preparation")
{
	Output audio{ { 2, 4, 1 } };
	auto wave = ConstantWave(0, 0);
	wave[8] = { 0, 0.5f };
	BlockedStream input{ wave, 0, 64 };
	const auto track = audio.system.makeTrack(input.stream);
	const AudioTrackGroup group{ audio.constant(0.5f, 0), track };
	REQUIRE(track.prepare());
	input.wait();
	// 旧位置の読み取りが進行中でも、登録解除待ちの先読み要求を新しい位置に移せる。
	REQUIRE(track.stop());
	REQUIRE(track.prepare());
	const bool accepted = group.seek(FrameTime(8));
	input.gate->resume.set_value();
	REQUIRE(accepted);
	REQUIRE(Test::WaitForAudio([&] { return ((audio.system.update() == MA_SUCCESS) && group.isReady()); }));
	REQUIRE(group.play(track));
	audio.frame(0, 0.5f);
	CHECK(group.position() == FrameTime(9));
}

TEST_CASE("AudioTrackGroup.stop_preserves_later_start_requests")
{
	Output audio;
	auto wave = ConstantWave(0, 0);
	wave[0] = { 0.5f, 0 };
	wave[8] = { 0, 0.25f };
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(Test::OpenAudioStream(wave, 64));
	const AudioTrackGroup group{ a, b };
	const auto copy = group;
	const AudioTrackGroup other{ b, audio.constant(0, 0.5f) };
	bool playOther = false;
	SECTION("The old group prepared without a common time")
	{
		REQUIRE(a.seekFrame(4));
	}
	SECTION("The track independently requests the same position")
	{
		REQUIRE(group.seek(FrameTime(8)));
	}
	SECTION("Another group prepares the same position")
	{
		REQUIRE(group.seek(FrameTime(8)));
		playOther = true;
	}
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	REQUIRE((playOther ? other.seek(FrameTime(8)) : b.seekFrame(8)));
	REQUIRE(Test::WaitForAudio([&] { return ((audio.system.update() == MA_SUCCESS) && b.isReady()); }));
	REQUIRE(b.positionFrames() == 8);
	REQUIRE(a.setVolume(0.5));
	REQUIRE(copy.stop());
	CHECK(group.position() == Duration{});
	CHECK(a.positionFrames() == 0);
	CHECK(b.positionFrames() == 8);
	CHECK(b.isReady());
	REQUIRE((playOther ? other.play() : b.play()));
	REQUIRE(Test::WaitForAudio([&] { return b.isReady(); }));
	audio.frame(0, 0.25f);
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

TEST_CASE("AudioTrackGroup.layer_selection_during_pause_and_stop")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.constant(0, 0.5f);
	const AudioTrackGroup group{ a, b };
	CHECK_FALSE(group.crossfadeTo(b, 0s));
	REQUIRE(group.play(a));
	audio.frame(0.5f, 0);
	REQUIRE(group.pause(FrameTime(4)));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0.375f, 0 });
	CHECK(group.isPlaying());
	CHECK_FALSE(group.crossfadeTo(b, 0s));

	SECTION("Resume before the pause completes")
	{
		// 一時停止を取り消すと、現在の音量から戻り、再び曲を選べる。
		REQUIRE(group.play(FrameTime(2)));
		CHECK(audio.render<3>() == std::array<float, 6>{ 0.25f, 0, 0.375f, 0, 0.5f, 0 });
		REQUIRE(group.crossfadeTo(b, FrameTime(2)));
		audio.frame(0.5f, 0);
		REQUIRE(group.crossfadeTo(b, 0s)); // 同じ切り替え先の再指定は進行中のフェードを変えない。
		audio.frame(0.25f, 0.25f);
		audio.frame(0, 0.5f);
		REQUIRE(group.stop(FrameTime(2)));
		CHECK_FALSE(group.crossfadeTo(a, 0s));
		CHECK(audio.render<2>() == std::array<float, 4>{ 0, 0.5f, 0, 0.25f });
	}
	SECTION("A paused group stops immediately")
	{
		(void)audio.render<2>();
		REQUIRE(group.isPaused());
		CHECK_FALSE(group.crossfadeTo(b, 0s));
		REQUIRE(group.stop(1s));
	}
	CHECK(group.state() == State::Stopped);
	CHECK(group.position() == Duration{});
}

TEST_CASE("AudioTrackGroup.individual_buses_during_crossfade")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0, 0.5f), 64));
	REQUIRE(b.setBus(AudioMixer::User3));
	REQUIRE(audio.system.queueBusGain(AudioMixer::User3.index(), 0.5f));
	REQUIRE(audio.system.submit() == MA_SUCCESS);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.setVolume(0.5));
	REQUIRE(group.play(a));
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	audio.frame(0.25f, 0);
	REQUIRE(group.crossfadeTo(b, FrameTime(4)));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.25f, 0, 0.1875f, 0.03125f });

	// 同期位置と各曲のフェードを保ち、音量が半分のバスへ送る曲を入れ替える。
	REQUIRE(a.setBus(AudioMixer::User3));
	REQUIRE(b.setBus(AudioMixer::Music));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.0625f, 0.125f, 0.03125f, 0.1875f, 0, 0.25f });
	CHECK_FALSE(group.isFading());
	CHECK(a.positionFrames() == 6);
	CHECK(b.positionFrames() == 6);
}

TEST_CASE("AudioTrackGroup.mixed_rate_loops_music_fade_and_menu_audio")
{
	Output audio;
	// ともに 10 ms でループ。左の基準値は Vorbis を復号してから 2 周分まとめて変換する。
	Wave field{ 441, Arg::sampleRate = 44'100 };
	field.fill({ 0.5f, 0.5f });
	const Blob bytes = field.encodeOggVorbis();
	Wave decoded = AudioDecoder::Decode(MemoryReader{ bytes });
	REQUIRE(decoded.size() == 441);
	decoded.append(decoded);
	const Wave expected = WaveProcessing::Resample(std::move(decoded), 48'000);
	REQUIRE(expected.size() == 960);
	Wave battle{ 480 };
	battle.fill({ 0, 0.5f });
	battle[160] = { 0, 0.25f }; // シーク先の目印
	const auto a = audio.system.makeTrack(Stream::Open(std::make_unique<MemoryReader>(bytes), AudioFormat::OggVorbis, 1'024));
	const auto b = audio.system.makeTrack(Test::OpenAudioStream(battle, 1'024));
	REQUIRE(a.setPan(-1));
	REQUIRE(a.setLoop(true));
	REQUIRE(b.setLoop(true));
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play(a));
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	(void)audio.render<480>();
	CHECK(a.positionFrames() == 0);
	CHECK(b.positionFrames() == 0);

	// 切り替えの中点で Music のフェードを開始。両曲に同じバス音量が掛かる。
	constexpr uint32 Music = AudioMixer::Music.index();
	REQUIRE(group.crossfadeTo(b, FrameTime(4)));
	(void)audio.render<2>();
	REQUIRE(audio.system.setBusVolume(Music, 0.5, FrameTime(4)));
	const auto mix = audio.render<2>();
	CHECK(std::abs(mix[0] - expected[482].left * 0.5f) < 1e-6f);
	CHECK(mix[1] == 0.25f);
	CHECK(std::abs(mix[2] - expected[483].left * 0.25f * 0.875f) < 1e-6f);
	CHECK(mix[3] == 0.375f * 0.875f);
	CHECK_FALSE(group.isFading());
	CHECK(audio.system.isBusFading(Music));

	// メニュー中は曲の位置だけを止め、UI の効果音とバスの時計は進める。
	REQUIRE(group.pause());
	SoundEffect click{ Wave{ Array<StereoSampleFloat32>{ { 0.5f, 0 }, { 0, 0.25f } } } };
	audio.system.bindSoundEffect(click);
	REQUIRE(click.playOneShot(AudioMixer::UI));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0, 0.25f });
	CHECK(group.isPaused());
	CHECK(group.elapsed() == FrameTime(484));
	CHECK_FALSE(audio.system.isBusFading(Music));

	// 一時停止中に両方のシークを処理し、復号の完了順に依存せず同じ位置から再開する。
	REQUIRE(group.seek(FrameTime(160)));
	audio.frame(0, 0);
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	CHECK(a.positionFrames() == 147);
	CHECK(b.positionFrames() == 160);
	REQUIRE(group.play());
	const auto resumed = audio.render<160>();
	CHECK(resumed[0] == 0);
	CHECK(resumed[1] == 0.125f);
	CHECK(resumed[3] == 0.25f);
	CHECK(group.state() == State::Playing);
	CHECK(group.elapsed() == FrameTime(644));
	CHECK(a.positionFrames() == 294);
	CHECK(b.positionFrames() == 320);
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

TEST_CASE("AudioTrackGroup.resident_rate_conversion_shares_stream_slots")
{
	// 発音枠は 3 本分あるが、変換に必要な先読み枠は別の曲が使っている。
	Output audio{ { 3, 4, 1 } };
	const auto stream = Test::OpenAudioStream(ConstantWave(0, 0.5f), 64);
	const auto other = audio.system.makeTrack(stream);
	REQUIRE(other.play());
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Ready); }));
	const auto direct = audio.system.makeTrack(std::make_shared<const Wave>(480));
	const auto converted = audio.system.makeTrack(std::make_shared<const Wave>(441, Arg::sampleRate = 44'100));
	const AudioTrackGroup group{ direct, converted };
	REQUIRE(group.seek(FrameTime(160)));
	CHECK_FALSE(group.prepare());
	CHECK_FALSE(group.play(direct));
	CHECK(group.state() == State::Stopped);
	CHECK(direct.positionFrames() == 160);
	CHECK(converted.positionFrames() == 147);
	audio.frame(0, 0.5f);

	// 48 kHz の曲には先読み枠が不要なので、1 枠空けば両方とも指定位置から開始できる。
	REQUIRE(other.stop());
	audio.frame(0, 0);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	REQUIRE(group.play(direct));
	(void)audio.render<160>();
	CHECK(direct.positionFrames() == 320);
	CHECK(converted.positionFrames() == 294);
}

TEST_CASE("AudioTrackGroup.reclaims_stream_slots_outside_the_group")
{
	Output audio{ { 3, 4, 2 } };
	const auto prepare = [&](const float left, const float right)
	{
		const auto stream = Test::OpenAudioStream(ConstantWave(left, right), 64);
		const auto track = audio.system.makeTrack(stream);
		REQUIRE(track.seekFrame(5));
		REQUIRE(track.prepare());
		REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Ready); }));
		return track;
	};
	const auto a = prepare(0.5f, 0);
	const auto b = prepare(0, 0.5f);
	const AudioTrackGroup group{ a, b };
	// 先読み済みの a が登録を譲り、残る 2 枠を b と c が占めている。
	const auto c = prepare(0.25f, 0);
	REQUIRE(group.isReady());
	SECTION("Keep the registered member")
	{
		REQUIRE(group.play(a));
		CHECK(c.isReady());
	}
	SECTION("Reclaim both registrations")
	{
		const auto d = prepare(0, 0.25f);
		REQUIRE(group.play(a));
		CHECK(c.isReady());
		CHECK(d.isReady());
	}
	SECTION("Retry after an unrelated voice releases its stream")
	{
		REQUIRE(c.play());
		REQUIRE_FALSE(group.play(a));
		CHECK_FALSE(a.isPlaying());
		CHECK_FALSE(b.isPlaying());
		CHECK(group.isReady());
		CHECK(a.positionFrames() == 5);
		CHECK(b.positionFrames() == 5);
		audio.frame(0.25f, 0);
		REQUIRE(c.stop());
		audio.frame(0, 0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
		REQUIRE(group.play(a));
	}
	audio.frame(0.5f, 0);
	REQUIRE(group.crossfadeTo(b, 0s));
	audio.frame(0, 0.5f);
	CHECK(a.positionFrames() == 7);
	CHECK(b.positionFrames() == 7);
}

TEST_CASE("AudioTrackGroup.reclaims_an_idle_stream_while_another_is_reading")
{
	Output audio{ { 2, 2, 2, 1 } };
	BlockedStream busy{ 1 };
	const auto first = audio.system.makeTrack(busy.stream);
	REQUIRE(first.prepare());
	busy.wait();
	REQUIRE(first.isReady());

	// 先に登録した曲の補充を待たず、次の曲の登録だけを譲ってもらう。
	const auto idle = Test::OpenAudioStream(ConstantWave(0.5f, 0), 64);
	const auto second = audio.system.makeTrack(idle);
	REQUIRE(idle->prefetch(32) == 32);
	REQUIRE(second.prepare());
	const auto next = Test::OpenAudioStream(ConstantWave(0, 0.5f), 64);
	REQUIRE(next->prefetch(32) == 32);
	const auto a = audio.system.makeTrack(next);
	const auto b = audio.constant(0.25f, 0);
	const AudioTrackGroup group{ a, b };
	const bool started = group.play(a);
	busy.gate->resume.set_value();
	REQUIRE(started);
	CHECK(audio.system.readiness(*idle) == PlaybackSystem::Readiness::Unregistered);
	CHECK(second.isReady());
	CHECK(audio.system.readiness(*busy.stream) == PlaybackSystem::Readiness::Ready);
	audio.frame(0, 0.5f);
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
	CHECK(group.isFading());
	CHECK(audio.render<4>() == std::array<float, 8>{});
	CHECK(group.isFading());
	CHECK(a.positionFrames() == 0);
	CHECK(b.positionFrames() == 0);
	CHECK(group.elapsed() == Duration{});
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	audio.frame(0.5f, 0);
	CHECK(group.isFading());
	audio.frame(0.25f, 0.25f);
	CHECK_FALSE(group.isFading());
	audio.frame(0, 0.5f);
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
	CHECK_FALSE(group.isFading());
	REQUIRE(group.play());
	CHECK(group.isFading());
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
	REQUIRE(group.crossfadeTo(a, FrameTime(2)));
	audio.frame(0, 0);
	input.wait();
	CHECK(group.isFading());
	CHECK_FALSE(group.isReady());
	CHECK(a.positionFrames() == target);
	CHECK(b.positionFrames() == target);
	REQUIRE(group.crossfadeTo(b, 0s));
	audio.frame(0, 0);
	CHECK_FALSE(group.isFading());
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*input.stream) == PlaybackSystem::Readiness::Ready); }));
	CHECK(group.isReady());
	audio.frame(0, 0.5f);
	CHECK(a.positionFrames() == (target + 1));
	CHECK(b.positionFrames() == (target + 1));
	CHECK(group.elapsed() == FrameTime(target ? 7 : 1));
}

TEST_CASE("AudioTrackGroup.retry_device_start_preserves_staged_seek")
{
	Output audio{ { 2, 2, 1 } };
	const auto a = audio.constant(0.5f, 0);
	auto wave = ConstantWave(0, 0);
	wave[5] = { 0, 0.25f };
	const auto b = audio.system.makeTrack(Test::OpenAudioStream(wave, 64));
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.seek(FrameTime(5)));
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	audio.backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
	REQUIRE_FALSE(group.play(b));
	CHECK(group.state() == State::Stopped);
	CHECK(group.isReady());
	CHECK(group.position() == FrameTime(5));
	CHECK(a.positionFrames() == 5);
	CHECK(b.positionFrames() == 5);

	// 2 音分の再生枠とコマンド、1 つの先読み枠だけで、指定済みの位置から再試行できる。
	REQUIRE(a.seekFrame(0));
	audio.backend.failure = MA_SUCCESS;
	REQUIRE(group.play(b));
	audio.frame(0, 0.25f);
	CHECK(a.positionFrames() == 6);
	CHECK(b.positionFrames() == 6);
	CHECK(group.elapsed() == FrameTime(1));
}

TEST_CASE("AudioTrackGroup.rejected_restart_keeps_staged_pcm")
{
	Output audio{ { 2, 2, 1 } };
	auto wave = ConstantWave(0, 0);
	wave[0] = { 0.5f, 0 };
	wave[8] = { 0, 0.25f };
	const auto stream = Test::OpenAudioStream(wave, 64);
	const auto a = audio.system.makeTrack(stream);
	const auto b = audio.constant(0.5f, 0);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.seek(FrameTime(8)));
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	REQUIRE(stream->bufferedFrames() == 24);
	SECTION("Device start failed")
	{
		audio.backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
		REQUIRE_FALSE(group.restart());
		audio.backend.failure = MA_SUCCESS;
	}
	SECTION("Another track occupies one voice")
	{
		const auto other = audio.constant(0, 0.5f);
		REQUIRE(other.play());
		audio.frame(0, 0.5f);
		REQUIRE_FALSE(group.restart());
		REQUIRE(other.stop());
		audio.frame(0, 0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
	}
	CHECK(group.state() == State::Stopped);
	CHECK(group.position() == FrameTime(8));
	CHECK(a.positionFrames() == 8);
	CHECK(b.positionFrames() == 8);
	CHECK(group.isReady());
	CHECK(stream->bufferedFrames() == 24);
	REQUIRE(group.play());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	audio.frame(0, 0.25f);
	CHECK(a.positionFrames() == 9);
	CHECK(b.positionFrames() == 9);
}

TEST_CASE("AudioTrackGroup.failed_start_releases_only_new_preparations")
{
	Output audio{ { 2, 2, 2 } };
	auto wave = ConstantWave(0, 0);
	wave[0] = { 0.5f, 0 };
	wave[8] = { 0, 0.25f };
	const auto first = Test::OpenAudioStream(wave, 64);
	const auto second = Test::OpenAudioStream(wave, 64);
	const auto a = audio.system.makeTrack(first);
	const auto b = audio.system.makeTrack(second);
	REQUIRE(a.seekFrame(8));
	REQUIRE(a.prepare());
	REQUIRE(Test::WaitForAudio([&] { return a.isReady(); }));
	REQUIRE(b.seekFrame(8));
	const AudioTrackGroup group{ a, b };
	audio.backend.failure = MA_FAILED_TO_START_BACKEND_DEVICE;
	SECTION("Play")
	{
		REQUIRE_FALSE(group.play());
	}
	SECTION("Restart")
	{
		REQUIRE_FALSE(group.restart());
	}
	audio.backend.failure = MA_SUCCESS;
	REQUIRE(group.stop());
	CHECK(a.isReady());
	CHECK(a.positionFrames() == 8);
	CHECK(first->bufferedFrames() == 24);
	CHECK(b.positionFrames() == 8);
	CHECK(b.setLoopFrames(0, 16));
	REQUIRE(Test::WaitForAudio([&]
	{
		return ((audio.system.update() == MA_SUCCESS) && (audio.system.readiness(*second) == PlaybackSystem::Readiness::Unregistered));
	}));
	REQUIRE(group.play(b));
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	audio.frame(0, 0.25f);
	CHECK(a.positionFrames() == 9);
	CHECK(b.positionFrames() == 9);
}

TEST_CASE("AudioTrackGroup.restart_rewinds_prepared_layers")
{
	Output audio{ { 2, 2, 1 } };
	auto wave = ConstantWave(0, 0);
	wave[0] = { 0.5f, 0 };
	wave[1] = { 0, 0.25f };
	const auto a = audio.system.makeTrack(Test::OpenAudioStream(wave, 64));
	const auto b = audio.system.makeTrack(std::make_shared<const Wave>(wave));
	const AudioTrackGroup group{ a, b };
	SECTION("Staged end")
	{
		REQUIRE(group.seek(FrameTime(32)));
	}
	SECTION("Independent starting positions")
	{
		REQUIRE(a.seekFrame(8));
		REQUIRE(b.seekFrame(4));
	}
	REQUIRE(group.prepare());
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	REQUIRE(group.restart());
	CHECK(a.positionFrames() == 0);
	CHECK(b.positionFrames() == 0);
	REQUIRE(Test::WaitForAudio([&] { return group.isReady(); }));
	audio.frame(0.5f, 0);
	REQUIRE(group.crossfadeTo(b, 0s));
	audio.frame(0, 0.25f);
	CHECK(group.elapsed() == FrameTime(2));
}

TEST_CASE("AudioTrackGroup.interrupted_stop_fade_can_finish_or_be_cancelled")
{
	Output audio;
	const auto a = audio.constant(0.5f, 0);
	const auto b = audio.constant(0, 0.5f);
	const AudioTrackGroup group{ a, b };
	REQUIRE(group.play(a));
	audio.frame(0.5f, 0);
	REQUIRE(group.stop(FrameTime(4)));
	audio.frame(0.5f, 0);
	audio.backend.notify(ma_device_notification_type_stopped);
	const PlaybackSystem::Clock::time_point now{};
	REQUIRE(audio.system.update(now) == MA_SUCCESS);
	audio.backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
	REQUIRE(audio.system.update(now + 1s) == MA_FAILED_TO_OPEN_BACKEND_DEVICE);
	CHECK(group.isPlaying());
	CHECK(group.isFading());
	CHECK(group.position() == FrameTime(2));
	audio.backend.failure = MA_SUCCESS;
	SECTION("Continue at the next mix frame")
	{
		REQUIRE(audio.system.update(now + 2s) == MA_SUCCESS);
		CHECK(audio.render<3>() == std::array<float, 6>{ 0.375f, 0, 0.25f, 0, 0.125f, 0 });
	}
	SECTION("An immediate stop during the outage skips the rest of the fade")
	{
		REQUIRE(group.stop());
		CHECK(group.state() == State::Stopped);
		CHECK_FALSE(group.isFading());
		REQUIRE(audio.system.update(now + 2s) == MA_SUCCESS);
	}
	audio.frame(0, 0);
	CHECK(group.state() == State::Stopped);
	REQUIRE(group.play(b));
	audio.frame(0, 0.5f);
}

TEST_CASE("AudioTrackGroup.mixed_requests_release_and_reuse_all_voices")
{
	// Keep decoding and device timing out of the sequence. The seed and step reproduce each mix boundary.
	for (const uint32 seed : { 41u, 0xC0FFEEu })
	{
		CAPTURE(seed);
		std::mt19937 random{ seed };
		Output audio{ { 4, 16 } };
		const auto a = audio.constant(0.25f, 0);
		const auto b = audio.constant(0, 0.25f);
		REQUIRE(a.setLoop(true));
		REQUIRE(b.setLoop(true));
		const AudioTrackGroup group{ a, b };
		const auto left = audio.constant(0.125f, 0);
		const auto right = audio.constant(0, 0.125f);
		SoundEffect effect{ ConstantWave(0.0625f, 0.0625f) };
		audio.system.bindSoundEffect(effect);
		REQUIRE(group.play(a));
		audio.frame(0.25f, 0);

		for (uint32 step = 0; step < 256; ++step)
		{
			CAPTURE(step);
			// A single callback can see several changes, including requests rejected under pressure.
			const uint32 count = (1 + random() % 4);
			for (uint32 i = 0; i < count; ++i)
			{
				const auto operation = (random() % 16);
				const bool first = (random() % 2 == 0);
				const auto& track = (first ? left : right);
				const auto fade = FrameTime(random() % 12);
				switch (operation)
				{
				case 0: group.play(fade); break;
				case 1: group.pause(fade); break;
				case 2: group.stop(fade); break;
				case 3: group.restart(fade); break;
				case 4: group.crossfadeTo((first ? a : b), fade); break;
				case 5: group.seek(FrameTime(random() % 32)); break;
				case 6: group.setSpeed(first ? 0.5 : 2.0); break;
				case 7: track.play(fade); break;
				case 8: track.pause(fade); break;
				case 9: track.stop(fade); break;
				case 10: track.restart(fade); break;
				case 11: track.crossfadeTo((first ? right : left), fade); break;
				case 12: track.seekFrame(random() % 33); break;
				case 13: effect.stopAll(); break;
				default: effect.playOneShot(); break;
				}
			}

			const auto output = audio.render<7>();
			REQUIRE(std::ranges::all_of(output, [](float sample) { return std::isfinite(sample); }));
			REQUIRE(audio.system.update() == MA_SUCCESS);
			for (const auto& track : { a, b, left, right })
			{
				REQUIRE(track.positionFrames() <= track.frameCount());
			}
			if (group.isPlaying() || group.isPaused())
			{
				REQUIRE(a.positionFrames() == b.positionFrames());
			}
		}

		REQUIRE(group.stop());
		REQUIRE(left.stop());
		REQUIRE(right.stop());
		REQUIRE(effect.stopAll());
		audio.frame(0, 0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
		CHECK_FALSE(group.isPlaying());
		CHECK(effect.activeVoiceCount() == 0);
		REQUIRE(group.play(b));
		REQUIRE(left.play());
		REQUIRE(right.play());
		CHECK_FALSE(effect.playOneShot());
		audio.frame(0.125f, 0.375f);
	}
}
