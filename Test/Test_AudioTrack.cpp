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

namespace
{
	using State = AudioTrack::State;
	using PlaybackSystem = s3d::detail::AudioPlaybackSystem;
	using Stream = s3d::detail::AudioStream;

	template <class T>
	concept CanPlay = requires(T&& track) { std::forward<T>(track).play(); };

	template <class T>
	concept CanPrepare = requires(T&& track) { std::forward<T>(track).prepare(); };

	template <class T>
	concept CanRestart = requires(T&& track) { std::forward<T>(track).restart(); };

	template <class T>
	concept LoopArgument = requires(const AudioTrack& track, T arg) { track.setLoop(arg); };

	static_assert(CanPlay<const AudioTrack&> && CanPrepare<const AudioTrack&> && CanRestart<const AudioTrack&>);
	static_assert(not (CanPlay<AudioTrack> || CanPrepare<AudioTrack> || CanRestart<AudioTrack>));
	static_assert(not (CanPlay<const AudioTrack> || CanPrepare<const AudioTrack> || CanRestart<const AudioTrack>));
	static_assert(LoopArgument<bool> && LoopArgument<Duration> && (not LoopArgument<int32>));
	static_assert(std::same_as<AudioTrack::Options, AudioPlaybackOptions>);
	static_assert(not std::constructible_from<AudioTrack, MemoryReader&>);

	Wave Signal()
	{
		return Wave{ Array<StereoSampleFloat32>{ { 0.125f, -0.125f }, { 0.25f, -0.25f }, { 0.375f, -0.375f }, { 0.5f, -0.5f } } };
	}

	struct Output
	{
		Test::AudioDeviceBackend backend;
		PlaybackSystem system;

		Output()
		{
			const auto settings = backend.config();
			REQUIRE(system.init(ma_backend_custom, &settings) == MA_SUCCESS);
		}

		void frame(const float left, const float right)
		{
			REQUIRE(backend.currentDevice);
			std::array<float, 2> output{ 9, 9 };
			REQUIRE(ma_device_handle_backend_data_callback(backend.currentDevice, output.data(), nullptr, 1) == MA_SUCCESS);
			CHECK(output == std::array<float, 2>{ left, right });
		}
	};
}

TEST_CASE("AudioTrack.empty_and_failed_loads")
{
	const AudioTrack empty;
	CHECK(empty.isEmpty());
	CHECK_FALSE(empty);
	CHECK_FALSE(empty.isStreaming());
	CHECK(empty.sampleRate() == 0);
	CHECK(empty.frameCount() == 0);
	CHECK(empty.duration() == Duration{});
	CHECK(empty.positionFrames() == 0);
	CHECK(empty.position() == Duration{});
	CHECK(empty.elapsed() == Duration{});
	CHECK(empty.state() == State::Stopped);
	CHECK_FALSE(empty.isReady());
	CHECK_FALSE(empty.isPlaying());
	CHECK_FALSE(empty.isPaused());
	CHECK_FALSE(empty.prepare());
	CHECK_FALSE(empty.play());
	CHECK_FALSE(empty.pause());
	CHECK_FALSE(empty.stop());
	CHECK_FALSE(empty.restart());
	CHECK_FALSE(empty.seek(0s));
	CHECK_FALSE(empty.seekFrame(0));
	CHECK_FALSE(empty.setLoop(true));
	CHECK_FALSE(empty.getLoopFrames());
	CHECK_FALSE(empty.exitLoop());
	CHECK_FALSE(empty.setOptions({}));
	CHECK(empty.getVolume() == 0);
	CHECK(empty.getPan() == 0);
	CHECK(empty.getSpeed() == 1);

	const auto missing = Test::OutputPath(U"missing-track.wav");
	CHECK_FALSE(AudioTrack{ missing });
	CHECK_FALSE(AudioTrack{ Wave{} });
	CHECK_FALSE(AudioTrack{ std::unique_ptr<IReader>{} });
	CHECK_FALSE(AudioTrack{ MemoryReader{} });
	CHECK_FALSE(AudioTrack::Stream(missing));
	CHECK_FALSE(AudioTrack::Stream(Blob{}));
	CHECK_FALSE(AudioTrack::Stream(Signal().encodeWAV(), AudioFormat::AIFF));
}

TEST_CASE("AudioTrack.resident_inputs_own_their_samples")
{
	Wave source = Signal();
	const Blob bytes = source.encodeWAV(WAVSaveFormat::Float32Stereo);
	const AudioTrack view{ source.subview(1, 2) };
	const AudioTrack reader{ MemoryReader{ bytes } };
	const AudioTrack owned{ std::make_unique<MemoryReader>(bytes), AudioFormat::WAV };
	const AudioTrack moved{ std::move(source) };
	CHECK(view.frameCount() == 2);
	REQUIRE(view.setOptions({ .volume = 0.7, .pan = -0.3, .speed = 1.2 }));
	CHECK_FALSE(view.setVolume(-1));
	CHECK_FALSE(view.setPan(1.000000001));
	CHECK_FALSE(view.setSpeed(0.249999999));
	CHECK(view.getVolume() == 0.7);
	CHECK(view.getPan() == -0.3);
	CHECK(view.getSpeed() == 1.2);
	for (const auto& track : { reader, owned, moved })
	{
		REQUIRE(track);
		CHECK_FALSE(track.isStreaming());
		CHECK(track.frameCount() == 4);
		CHECK(track.sampleRate() == 48'000);
		REQUIRE(track.prepare());
		CHECK(track.isReady());
		CHECK(track.state() == State::Stopped);
	}
}

TEST_CASE("AudioTrack.stream_has_length_before_preparation")
{
	const Wave wave{ 100ms, Arg::sampleRate = 44'100 };
	const auto path = Test::OutputPath(U"track.wav");
	REQUIRE(wave.saveWAV(path));
	const AudioTrack resident{ path, AudioFormat::WAV };
	REQUIRE(resident);
	CHECK_FALSE(resident.isStreaming());
	CHECK(resident.frameCount() == 4'410);
	CHECK(resident.duration() == wave.duration());

	for (const auto& track : { AudioTrack::Stream(path), AudioTrack::Stream(wave.encodeWAV(), AudioFormat::WAV),
		AudioTrack::Stream(wave.encodeAIFF()), AudioTrack::Stream(wave.encodeOggVorbis()) })
	{
		REQUIRE(track);
		CHECK(track.isStreaming());
		CHECK(track.sampleRate() == resident.sampleRate());
		CHECK(track.frameCount() == resident.frameCount());
		CHECK(track.duration() == resident.duration());
		CHECK(track.state() == State::Stopped);
		CHECK_FALSE(track.isReady());
	}
	// 通常読み込みに対応していても Stream で全体を暗黙に展開しない。
	const auto flac = wave.encodeFLAC();
	REQUIRE(AudioTrack{ MemoryReader{ flac } });
	CHECK_FALSE(AudioTrack::Stream(flac));
}

TEST_CASE("AudioTrack.loop_and_seek_use_source_frames")
{
	const Wave wave{ 100ms, Arg::sampleRate = 44'100 };
	for (const auto& track : { AudioTrack{ wave }, AudioTrack::Stream(wave.encodeWAV()) })
	{
		REQUIRE(track);
		CHECK_FALSE(track.getLoopFrames());
		REQUIRE(track.setLoop(true));
		const auto whole = track.getLoopFrames();
		REQUIRE(whole);
		CHECK(whole->begin == 0);
		CHECK(whole->end == track.frameCount());
		CHECK_FALSE(whole->repeats);
		REQUIRE(track.setLoop(5ms, 10ms, 2));
		CHECK_FALSE(track.setLoopFrames(100, 100));
		CHECK_FALSE(track.setLoop(-1ms, 50ms));
		const auto range = track.getLoopFrames();
		REQUIRE(range);
		CHECK(range->begin == 221);
		CHECK(range->end == 441);
		CHECK(range->repeats == 2);
		REQUIRE(track.setLoopFrames(1'001));
		const auto tail = track.getLoopFrames();
		REQUIRE(tail);
		CHECK(tail->begin == 1'001);
		CHECK(tail->end == track.frameCount());
		REQUIRE(track.setLoop(false));
		CHECK_FALSE(track.getLoopFrames());
		REQUIRE(track.seekFrame(1'001));
		CHECK(track.position() == Duration{ 1'001.0 / 44'100 });
		REQUIRE(track.seek(track.duration()));
		CHECK_FALSE(track.seekFrame(track.frameCount() + 1));
		CHECK(track.positionFrames() == track.frameCount());
		CHECK(track.elapsed() == Duration{});
		CHECK(track.state() == State::Stopped);
	}
}

TEST_CASE("AudioTrack.shared_cursor_and_last_owner")
{
	Output audio;
	auto owner = audio.system.makeTrack(std::make_shared<const Wave>(Signal()));
	{
		const AudioTrack copy = owner;
		REQUIRE(owner.setLoopFrames(1, 2));
		REQUIRE(copy.play());
		CHECK(owner.isPlaying());
		CHECK(owner.state() == State::Starting);
		audio.frame(0.125f, -0.125f);
		CHECK(copy.state() == State::Playing);
		REQUIRE(owner.play());
		audio.frame(0.25f, -0.25f);
		CHECK(copy.positionFrames() == 1);
		CHECK(copy.elapsed() == Duration{ 2.0 / 48'000 });
		REQUIRE(copy.pause());
		CHECK(owner.isPaused());
		CHECK_FALSE(owner.isPlaying());
		audio.frame(0, 0);
		REQUIRE(owner.play());
		audio.frame(0.25f, -0.25f);
		REQUIRE(copy.restart());
		audio.frame(0.125f, -0.125f);
		CHECK(owner.elapsed() == Duration{ 1.0 / 48'000 });
		owner.release();
		CHECK_FALSE(owner);
		REQUIRE(copy.exitLoop());
		audio.frame(0.25f, -0.25f);
		audio.frame(0.375f, -0.375f);
	}
	audio.frame(0, 0);
}

TEST_CASE("AudioTrack.options_are_shared_replaced_and_retained")
{
	Output audio;
	const auto track = audio.system.makeTrack(std::make_shared<const Wave>(Signal()));
	const auto copy = track;
	REQUIRE(track.setOptions({ .volume = 0.5, .pan = -1, .speed = 2 }));
	REQUIRE(track.play());
	// 速度だけが範囲外。先行する 2 項目の変更も反映しない。
	CHECK_FALSE(copy.setOptions({ .volume = 1.5, .pan = 1, .speed = 4.000000001 }));
	const auto accepted = track.getOptions();
	CHECK(accepted.volume == 0.5);
	CHECK(accepted.pan == -1);
	CHECK(accepted.speed == 2);
	audio.frame(0.0625f, 0);
	CHECK(copy.positionFrames() == 2);
	REQUIRE(copy.setOptions({ .pan = 1 }));
	CHECK(track.getVolume() == 1);
	CHECK(track.getPan() == 1);
	CHECK(track.getSpeed() == 1);
	audio.frame(0, -0.375f);
	REQUIRE(copy.setVolume(0.5));
	REQUIRE(copy.setPan(0.5));
	REQUIRE(copy.setSpeed(2));
	audio.frame(0.125f, -0.25f);
	CHECK(track.state() == State::Ended);
	CHECK(track.position() == track.duration());
	CHECK(track.elapsed() == Duration{ 3.0 / 48'000 });
	REQUIRE(track.play());
	audio.frame(0.03125f, -0.0625f);
	REQUIRE(copy.stop());
	CHECK(track.state() == State::Stopped);
	CHECK(track.positionFrames() == 0);
	CHECK(track.elapsed() == Duration{});
	audio.frame(0, 0);
	REQUIRE(track.play());
	audio.frame(0.03125f, -0.0625f);
}

TEST_CASE("AudioTrack.prepare_stream_without_starting_output")
{
	Output audio;
	const auto stream = Test::OpenAudioStream(Signal(), 8);
	const auto track = audio.system.makeTrack(stream);
	REQUIRE(track.isStreaming());
	REQUIRE(track.seekFrame(1));
	REQUIRE(track.prepare());
	REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
	CHECK(track.state() == State::Stopped);
	CHECK(audio.backend.calls == "init");
	CHECK_FALSE(track.setLoop(true));
	REQUIRE(track.setOptions({ .pan = -1, .speed = 2 }));
	REQUIRE(track.play());
	audio.frame(0.25f, 0);
	CHECK(track.positionFrames() == 3);
	audio.frame(0.5f, 0);
	CHECK(track.state() == State::Ended);
}

TEST_CASE("AudioTrack.last_copy_cancels_pending_preparation")
{
	Output audio;
	auto reader = std::make_unique<Test::GatedAudioReader>(Signal().encodeWAV(WAVSaveFormat::Float32Stereo));
	auto* const gate = reader.get();
	const auto stream = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
	REQUIRE(stream);
	gate->armed = true;
	auto track = audio.system.makeTrack(stream);
	auto copy = track;
	REQUIRE(track.prepare());
	REQUIRE(gate->started.get_future().wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
	track.release();
	CHECK_FALSE(track);
	CHECK(copy);
	CHECK(audio.system.readiness(*stream) == PlaybackSystem::Readiness::Buffering);
	copy.release();
	CHECK(audio.system.readiness(*stream) == PlaybackSystem::Readiness::Retiring);
	gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&]
	{
		return ((audio.system.update() == MA_SUCCESS) && (audio.system.readiness(*stream) == PlaybackSystem::Readiness::Unregistered));
	}));
	CHECK(audio.backend.calls == "init");
}

TEST_CASE("AudioTrack.late_stream_failure_is_observable")
{
	const Blob bytes = Signal().encodeWAV(WAVSaveFormat::Float32Stereo);
	Output audio;
	// PCM の末尾だけ読めない。オープン時に全長を取得しても先読み中に失敗し得る。
	const auto stream = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 8);
	REQUIRE(stream);
	const auto track = audio.system.makeTrack(stream);
	REQUIRE(track);
	CHECK(track.frameCount() == 4);
	REQUIRE(track.prepare());
	REQUIRE(Test::WaitForAudio([&] { return (track.state() == State::Failed); }));
	CHECK_FALSE(track.isPlaying());
	CHECK_FALSE(track.isReady());
	CHECK_FALSE(track.play());
	CHECK(audio.backend.calls == "init");
}
