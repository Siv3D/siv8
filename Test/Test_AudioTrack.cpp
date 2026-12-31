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
# include <algorithm>

using namespace s3d::Test::AudioTrackTest;

namespace
{
	template <class From, class To>
	concept CanCrossfade = requires(From&& from, To&& to) { std::forward<From>(from).crossfadeTo(std::forward<To>(to), 1s); };

	template <class T>
	concept LoopArgument = requires(const AudioTrack& track, T arg) { track.setLoop(arg); };

	template <class T>
	concept BusArgument = requires(const AudioTrack& track, T arg) { track.setBus(arg); };

	static_assert(CanPlay<const AudioTrack&> && CanPrepare<const AudioTrack&> && CanRestart<const AudioTrack&>);
	static_assert(not (CanPlay<AudioTrack> || CanPrepare<AudioTrack> || CanRestart<AudioTrack>));
	static_assert(not (CanPlay<const AudioTrack> || CanPrepare<const AudioTrack> || CanRestart<const AudioTrack>));
	static_assert(CanCrossfade<const AudioTrack&, const AudioTrack&>);
	static_assert(not CanCrossfade<AudioTrack, const AudioTrack&>);
	static_assert(not CanCrossfade<const AudioTrack&, AudioTrack>);
	static_assert(LoopArgument<bool> && LoopArgument<Duration> && (not LoopArgument<int32>));
	static_assert(BusArgument<AudioBus> && (not BusArgument<uint32>) && (not BusArgument<decltype(AudioMixer::Master)>));
	static_assert(std::same_as<AudioTrack::Options, AudioPlaybackOptions>);
	static_assert(not std::constructible_from<AudioTrack, MemoryReader&>);

	Wave Signal()
	{
		return Wave{ Array<StereoSampleFloat32>{ { 0.125f, -0.125f }, { 0.25f, -0.25f }, { 0.375f, -0.375f }, { 0.5f, -0.5f } } };
	}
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
	CHECK_FALSE(empty.setBus(AudioMixer::Dialogue));
	CHECK(empty.getBus() == AudioMixer::Music);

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
	const auto flac = Test::OutputPath(U"track.flac");
	const auto opus = Test::OutputPath(U"track.opus");
	const Blob bytes = wave.encodeOpus();
	REQUIRE(wave.saveWAV(path));
	REQUIRE(wave.saveFLAC(flac));
	REQUIRE(bytes.save(opus));
	const AudioTrack resident{ path, AudioFormat::WAV };
	REQUIRE(resident);
	CHECK_FALSE(resident.isStreaming());
	CHECK(resident.frameCount() == 4'410);
	CHECK(resident.duration() == wave.duration());

	const auto check = [&](const AudioTrack& track, const uint32 rate, const uint64 frames)
	{
		REQUIRE(track);
		CHECK(track.isStreaming());
		CHECK(track.sampleRate() == rate);
		CHECK(track.frameCount() == frames);
		CHECK(track.duration() == resident.duration());
		CHECK(track.state() == State::Stopped);
		CHECK_FALSE(track.isReady());
	};
	for (const auto& track : { AudioTrack::Stream(path), AudioTrack::Stream(wave.encodeWAV(), AudioFormat::WAV),
		AudioTrack::Stream(wave.encodeAIFF()), AudioTrack::Stream(wave.encodeOggVorbis()),
		AudioTrack::Stream(flac), AudioTrack::Stream(wave.encodeFLAC(), AudioFormat::FLAC) })
	{
		check(track, resident.sampleRate(), resident.frameCount());
	}

	// Opus は入力が 44.1 kHz でも、再生位置と長さを復号後の 48 kHz で扱う。
	check(AudioTrack::Stream(opus), 48'000, 4'800);
	check(AudioTrack::Stream(opus, AudioFormat::Opus), 48'000, 4'800);
	check(AudioTrack::Stream(bytes), 48'000, 4'800);
	check(AudioTrack::Stream(bytes, AudioFormat::Opus), 48'000, 4'800);
	CHECK_FALSE(AudioTrack::Stream(bytes, AudioFormat::OggVorbis));

	// Info と LAME の遅延・余白から、再生開始前に 6 × 1,152 − 576 − 1,536 フレームと分かる。
	Blob tagged = Test::MakeMP3Signal(6);
	Test::SetStereoMP3Trim(tagged, true, 576, 1'536);
	const auto mp3 = Test::OutputPath(U"track.mp3");
	REQUIRE(tagged.save(mp3));
	check(AudioTrack::Stream(mp3), 48'000, 4'800);
	check(AudioTrack::Stream(std::move(tagged), AudioFormat::MP3), 48'000, 4'800);
	const auto untagged = AudioTrack::Stream(Test::MakeMP3Signal(6, false));
	REQUIRE(untagged);
	CHECK(untagged.isStreaming());
	CHECK(untagged.frameCount() == (6 * 1'152));
	CHECK_FALSE(untagged.isReady());
}

TEST_CASE("AudioTrack.stream_uses_file_extension_only_as_a_hint")
{
	// 予約値の ID3 リビジョンでヘッダ判定だけを外し、拡張子による判定と形式指定の結果を比べる。
	constexpr uint8 tag[] = { 'I', 'D', '3', 4, 0xFF, 0, 0, 0, 0, 0 };
	Blob bytes{ tag, sizeof(tag) };
	bytes.append(Test::MakeSilentMP3(7, true));
	const auto path = Test::OutputPath(U"track-fallback.mp3");
	REQUIRE(bytes.save(path));
	REQUIRE(AudioDecoder::GetAudioFormat(path) == AudioFormat::MP3);
	CHECK_FALSE(AudioTrack::Stream(bytes));
	const uint64 frames = AudioTrack::Stream(path, AudioFormat::MP3).frameCount();
	REQUIRE(frames == (7 * 1'152));
	CHECK(AudioTrack::Stream(path).frameCount() == frames);

	// 拡張子が一致しても音声パケットがなければ開けない。
	REQUIRE(Blob{ 96 }.save(path));
	CHECK_FALSE(AudioTrack::Stream(path));

	// 形式を指定しなければ、拡張子よりもヘッダを優先する。
	const auto renamed = Test::OutputPath(U"track-opus.mp3");
	const Wave wave{ 100ms };
	REQUIRE(wave.encodeOpus().save(renamed));
	CHECK(AudioTrack::Stream(renamed).frameCount() == wave.size());
	CHECK_FALSE(AudioTrack::Stream(renamed, AudioFormat::MP3));
}

TEST_CASE("AudioTrack.stream_does_not_fall_back_to_full_decode")
{
	// STREAMINFO に全長の記録がない FLAC は通常読み込みのみ可能。
	Blob bytes = Signal().encodeFLAC();
	REQUIRE(bytes.size() > 42);
	bytes.data()[25] = Byte{ 0 };
	REQUIRE(AudioTrack{ MemoryReader{ bytes } });
	CHECK_FALSE(AudioTrack::Stream(bytes));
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

TEST_CASE("AudioTrack.bus_survives_options_fade_and_replay")
{
	Output audio{ { 1, 1 } };
	const auto track = audio.constant(0.5f, 0.5f);
	const auto copy = track;
	CHECK(track.getBus() == AudioMixer::Music);
	REQUIRE(copy.setBus(AudioMixer::Dialogue));
	CHECK(track.getBus() == AudioMixer::Dialogue);
	CHECK(audio.backend.calls == "init");

	REQUIRE(audio.system.queueBusGain(AudioMixer::Dialogue.index(), 0.5f));
	REQUIRE(audio.system.submit() == MA_SUCCESS);
	audio.frame(0, 0);
	REQUIRE(track.play());
	REQUIRE(copy.setOptions({ .pan = -1 }));
	audio.frame(0.25f, 0);
	REQUIRE(track.setVolume(0, FrameTime(4)));
	audio.frame(0.25f, 0);

	// 唯一のコマンド枠に別の操作を保留したまま、フェード中の出力先だけを変更する。
	REQUIRE(audio.system.queueBusMute(AudioMixer::Music.index(), true));
	REQUIRE(copy.setBus(AudioMixer::Music));
	CHECK(track.isFading());
	audio.frame(0.375f, 0);
	REQUIRE(audio.system.submit() == MA_SUCCESS);
	audio.frame(0, 0);
	REQUIRE(track.setBus(AudioMixer::Dialogue));
	audio.frame(0.0625f, 0);
	CHECK_FALSE(copy.isFading());
	CHECK(track.positionFrames() == 5);

	REQUIRE(copy.setOptions({}));
	audio.frame(0.25f, 0.25f);
	REQUIRE(track.stop());
	audio.frame(0, 0);
	CHECK(copy.getBus() == AudioMixer::Dialogue);
	REQUIRE(copy.play());
	audio.frame(0.25f, 0.25f);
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

TEST_CASE("AudioTrack.flac_first_seek_then_loop_and_outro")
{
	// 復号前のシークでループの途中から入り、折り返してから後奏に進む。
	Wave wave{ 8'201, Arg::sampleRate = 48'000 };
	wave[4'095].set(1, 0);
	wave[4'096].set(0, -1);
	wave[4'097].set(-1, 1);
	const auto stream = Stream::Open(std::make_unique<MemoryReader>(wave.encodeFLAC()), AudioFormat::FLAC, 8);
	REQUIRE(stream);
	Output audio;
	const auto track = audio.system.makeTrack(stream);
	REQUIRE(track.setLoopFrames(4'095, 4'097, 1));
	REQUIRE(track.seekFrame(4'096));
	REQUIRE(track.prepare());
	REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
	REQUIRE(track.play());
	CHECK(audio.render<4>() == std::array<float, 8>{ 0, -1, 1, 0, 0, -1, -1, 1 });
	CHECK(track.positionFrames() == 4'098);
	CHECK(track.elapsed() == FrameTime(4));
	CHECK(stream->underrunFrames() == 0);
}

TEST_CASE("AudioTrack.default_startup_does_not_wait_for_a_full_ring")
{
	const Wave wave{ Array<StereoSampleFloat32>(8192, StereoSampleFloat32{ 0.25f, 0 }) };
	for (const uint32 prefilled : { 4095u, 4096u })
	{
		CAPTURE(prefilled);
		Output audio;
		BlockedStream input{ wave, prefilled };
		const auto track = audio.system.makeTrack(input.stream);
		REQUIRE(track.prepare());
		input.wait();
		const bool ready = (prefilled == 4096);
		CHECK(track.isReady() == ready);
		REQUIRE(track.play());
		audio.frame((ready ? 0.25f : 0.0f), 0);
		CHECK(track.positionFrames() == (ready ? 1 : 0));
		CHECK(input.stream->underrunFrames() == 0);
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
		audio.frame(0.25f, 0);
	}
}

TEST_CASE("AudioTrack.live_seek_waits_for_the_startup_buffer")
{
	constexpr uint32 Target = 48'000;
	constexpr uint32 Tail = 8192;
	constexpr uint32 Batch = 2048;
	Output audio;
	Wave wave{ Array<StereoSampleFloat32>(Target + Tail, StereoSampleFloat32{ 0, 0.5f }) };
	std::fill_n(wave.begin(), Target, StereoSampleFloat32{ 0.25f, 0 });
	wave.back().set(0, 0.75f);
	BlockedStream input{ wave, Stream::DefaultCapacity };
	// 移動先を 1 回だけ補充し、2 回目の読み込みで待機させる。
	input.gate->blockFrom = (input.gate->size() - static_cast<int64>((Tail - Batch) * sizeof(StereoSampleFloat32)));
	auto track = audio.system.makeTrack(input.stream);
	REQUIRE(track.setSpeed(4));
	REQUIRE(track.play());
	audio.frame(0.25f, 0);
	REQUIRE(track.seekFrame(Target));
	audio.frame(0, 0);
	input.wait();
	CHECK(input.stream->bufferedFrames() == Batch);

	SECTION("Hold the cursor and fades until ready")
	{
		bool pausing = false;
		SECTION("Volume ramp")
		{
			REQUIRE(track.setVolume(0, FrameTime(4)));
		}
		SECTION("Pause fade shorter than the mix block")
		{
			pausing = true;
			REQUIRE(track.pause(FrameTime(4)));
		}
		// 4 倍速では 1 回分は 512 出力フレームしか持たない。
		for (int32 i = 0; i < 2; ++i)
		{
			CHECK(std::ranges::all_of(audio.render<480>(), [](const float value) { return (value == 0); }));
			CHECK(track.state() == State::Seeking);
			CHECK_FALSE(track.isReady());
			CHECK(track.isFading());
			CHECK(track.positionFrames() == Target);
			CHECK(track.elapsed() == FrameTime(1));
		}
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
		CHECK(audio.render<4>() == std::array<float, 8>{ 0, 0.5f, 0, 0.375f, 0, 0.25f, 0, 0.125f });
		CHECK_FALSE(track.isFading());
		CHECK(track.state() == (pausing ? State::Paused : State::Playing));
		CHECK(track.positionFrames() == (Target + 16));
		CHECK(track.elapsed() == FrameTime(5));
	}

	SECTION("Replace the seek while paused and play the short tail")
	{
		REQUIRE(track.pause());
		audio.frame(0, 0);
		CHECK(track.isPaused());
		REQUIRE(track.seekFrame(wave.size() - 1));
		audio.frame(0, 0);
		CHECK_FALSE(track.isReady());
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
		audio.frame(0, 0);
		CHECK(track.isPaused());
		CHECK(track.positionFrames() == (wave.size() - 1));
		CHECK(track.elapsed() == FrameTime(1));
		REQUIRE(track.play());
		audio.frame(0, 0.75f);
		CHECK(track.state() == State::Ended);
		CHECK(track.positionFrames() == wave.size());
	}

	SECTION("The last handle leaves a stop fade pending until the seek is ready")
	{
		REQUIRE(track.stop(FrameTime(4)));
		track.release();
		CHECK(std::ranges::all_of(audio.render<480>(), [](const float value) { return (value == 0); }));
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return (audio.system.readiness(*input.stream) == PlaybackSystem::Readiness::Ready); }));
		CHECK(audio.render<5>() == std::array<float, 10>{ 0, 0.5f, 0, 0.375f, 0, 0.25f, 0, 0.125f, 0, 0 });
		REQUIRE(Test::WaitForAudio([&]
		{
			return ((audio.system.update() == MA_SUCCESS) && (audio.system.readiness(*input.stream) == PlaybackSystem::Readiness::Unregistered));
		}));
	}

	SECTION("Stop without waiting for the second refill")
	{
		REQUIRE(track.stop());
		audio.frame(0, 0);
		CHECK(track.state() == State::Stopped);
		CHECK(track.positionFrames() == 0);
		CHECK(track.elapsed() == Duration{});
		input.gate->resume.set_value();
	}
	CHECK(input.stream->underrunFrames() == 0);
}

TEST_CASE("AudioTrack.failed_live_seek_discards_partial_prefetch")
{
	const Wave wave{ Array<StereoSampleFloat32>(12'288, StereoSampleFloat32{ 0.5f, 0 }) };
	const Blob bytes = wave.encodeWAV(WAVSaveFormat::Float32Stereo);
	Output audio;
	// シーク後の最初の 2,048 フレームは読めるが、次の補充で失敗する。
	const auto stream = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 4096);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(4096) == 4096);
	const auto track = audio.system.makeTrack(stream);
	REQUIRE(track.play());
	audio.frame(0.5f, 0);
	REQUIRE(track.seekFrame(8192));
	audio.frame(0, 0);
	REQUIRE(Test::WaitForAudio([&] { return (stream->status() == s3d::detail::AudioReadStatus::Error); }));
	CHECK(stream->bufferedFrames() == 2048);
	audio.frame(0, 0);
	CHECK(track.state() == State::Failed);
	CHECK(track.elapsed() == FrameTime(1));
	CHECK(stream->underrunFrames() == 0);
}

TEST_CASE("AudioTrack.default_prefetch_covers_a_blocked_read")
{
	const auto check = [](const uint32 speed, const uint32 blockedBlocks)
	{
		// 満杯から 10 ms 分を消費して補充を始める。待ち時間は実時間でなく出力ブロック数で指定する。
		constexpr uint32 Block = 480;
		const uint32 consumed = ((1 + blockedBlocks) * Block * speed);
		const uint32 frames = (Stream::DefaultCapacity + consumed);
		CAPTURE(speed, blockedBlocks, consumed);
		Output audio;
		Wave left{ Array<StereoSampleFloat32>(frames, StereoSampleFloat32{ 0.25f, 0 }) };
		left[consumed] = { 0.75f, 0 };
		BlockedStream input{ left, Stream::DefaultCapacity };
		const Wave right{ Array<StereoSampleFloat32>(frames, StereoSampleFloat32{ 0, 0.5f }) };
		const auto other = Test::OpenAudioStream(right, Stream::DefaultCapacity);
		REQUIRE(other);
		REQUIRE(other->prefetch(other->capacity()) == other->capacity());
		const auto first = audio.system.makeTrack(input.stream);
		const auto second = audio.system.makeTrack(other);
		REQUIRE(first.setSpeed(speed));
		REQUIRE(second.setSpeed(speed));
		REQUIRE(first.play());
		REQUIRE(second.play());
		audio.render<Block>();
		input.wait();
		uint32 mismatches = 0;
		for (uint32 i = 0; i < blockedBlocks; ++i)
		{
			const auto pcm = audio.render<Block>();
			for (uint32 k = 0; k < Block; ++k)
			{
				mismatches += ((pcm[2 * k] != 0.25f) || (pcm[2 * k + 1] != 0.5f));
			}
		}
		input.gate->resume.set_value();
		REQUIRE(mismatches == 0);
		CHECK(first.positionFrames() == consumed);
		CHECK(second.positionFrames() == consumed);
		CHECK(input.stream->underrunFrames() == 0);
		CHECK(other->underrunFrames() == 0);
		// 読み込み再開後、両方のリングが満杯に戻っても次の原音位置は変わらない。
		REQUIRE(Test::WaitForAudio([&]
		{
			return ((input.stream->bufferedFrames() == input.stream->capacity()) && (other->bufferedFrames() == other->capacity()));
		}));
		audio.frame(0.75f, 0.5f);
	};
	SECTION("150 ms at 4x") { check(4, 15); }
	SECTION("450 ms at 1x") { check(1, 45); }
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

TEST_CASE("AudioTrack.fade_boundaries_and_resume")
{
	Output audio;
	const auto track = audio.constant(0.5f, 0);
	CHECK_FALSE(track.play(-1ms));
	REQUIRE(track.play(FrameTime(4)));
	CHECK(track.isFading());
	CHECK_FALSE(track.stop(-1ms));
	CHECK_FALSE(track.pause(-1ms));
	CHECK_FALSE(track.restart(-1ms));
	CHECK_FALSE(track.setVolume(0.25, -1ms));
	CHECK(track.getVolume() == 1);
	audio.frame(0, 0);
	REQUIRE(track.play(FrameTime(4))); // 再指定してもフェードを延長しない
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.125f, 0, 0.25f, 0, 0.375f, 0 });
	CHECK_FALSE(track.isFading());

	REQUIRE(track.pause(FrameTime(2)));
	CHECK(track.isPlaying());
	CHECK_FALSE(track.isPaused());
	CHECK(audio.render<4>() == std::array<float, 8>{ 0.5f, 0, 0.25f, 0, 0, 0, 0, 0 });
	CHECK(track.isPaused());
	CHECK_FALSE(track.isFading());
	CHECK(track.positionFrames() == 6);
	CHECK(track.elapsed() == FrameTime(6));

	REQUIRE(track.play(FrameTime(2)));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0, 0, 0.25f, 0, 0.5f, 0 });
	CHECK(track.positionFrames() == 9);
	REQUIRE(track.restart(FrameTime(2)));
	audio.frame(0, 0);
	CHECK(track.positionFrames() == 1);
	REQUIRE(track.seekFrame(12));
	audio.frame(0.25f, 0);
	CHECK(track.positionFrames() == 13);
	REQUIRE(track.stop(FrameTime(2)));
	CHECK(track.isFading());
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.25f, 0, 0, 0 });
	CHECK_FALSE(track.isFading());
	CHECK(track.state() == State::Stopped);
	CHECK(track.positionFrames() == 0);
	CHECK(track.elapsed() == Duration{});
}

TEST_CASE("AudioTrack.fade_while_waiting_for_the_previous_voice_to_stop")
{
	Output audio{ { 1, 4 } };
	const auto track = audio.constant(0.5f, 0);
	REQUIRE(track.play());
	audio.frame(0.5f, 0);
	REQUIRE(track.stop());
	REQUIRE(track.play(FrameTime(2)));
	CHECK(track.state() == State::Starting);
	CHECK(track.isFading());

	SECTION("Keep the fade")
	{
		audio.frame(0, 0);
		CHECK(track.isFading());
		REQUIRE(audio.system.update() == MA_SUCCESS);
		CHECK(track.isFading());
		CHECK(audio.render<3>() == std::array<float, 6>{ 0, 0, 0.25f, 0, 0.5f, 0 });
		CHECK_FALSE(track.isFading());
	}
	SECTION("Schedule a separate volume ramp on the next voice")
	{
		REQUIRE(track.stop());
		REQUIRE(track.play());
		REQUIRE(track.setVolume(0));
		REQUIRE(track.setVolume(1, FrameTime(2)));
		CHECK(track.isFading());
		audio.frame(0, 0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
		CHECK(audio.render<3>() == std::array<float, 6>{ 0, 0, 0.25f, 0, 0.5f, 0 });
		CHECK_FALSE(track.isFading());
	}
	SECTION("Cancel and replay without a fade")
	{
		REQUIRE(track.stop());
		CHECK_FALSE(track.isFading());
		REQUIRE(track.play());
		CHECK_FALSE(track.isFading());
		audio.frame(0, 0);
		REQUIRE(audio.system.update() == MA_SUCCESS);
		audio.frame(0.5f, 0);
	}
}

TEST_CASE("AudioTrack.fade_stays_pending_until_the_stream_starts")
{
	Output audio;
	BlockedStream input;
	const auto track = audio.system.makeTrack(input.stream);
	REQUIRE(track.play(FrameTime(2)));
	input.wait();
	CHECK(track.isFading());
	audio.frame(0, 0);
	CHECK(track.isFading());
	CHECK(track.elapsed() == Duration{});
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
	audio.frame(0, 0);
	CHECK(track.isFading());
	audio.frame(0, 0.25f);
	CHECK_FALSE(track.isFading());
	audio.frame(0, 0.5f);
}

TEST_CASE("AudioTrack.natural_end_during_pause_or_stop_fade")
{
	const auto check = [](const bool stream, const bool stop, const uint32 fade, const bool split)
	{
		CAPTURE(stream, stop, fade, split);
		Output audio;
		const auto track = (stream ? audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0.5f, 0), 64))
			: audio.constant(0.5f, 0));
		REQUIRE(track.prepare());
		REQUIRE(Test::WaitForAudio([&] { return track.isReady(); }));
		REQUIRE(track.play());
		audio.render<30>();
		REQUIRE((stop ? track.stop(FrameTime(fade)) : track.pause(FrameTime(fade))));
		const float second = ((fade == 2) ? 0.25f : 0.375f);
		if (split)
		{
			CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, second, 0 });
			CHECK(audio.render<2>() == std::array<float, 4>{});
		}
		else
		{
			CHECK(audio.render<4>() == std::array<float, 8>{ 0.5f, 0, second, 0, 0, 0, 0, 0 });
		}
		REQUIRE(audio.system.update() == MA_SUCCESS);
		CHECK(track.state() == (stop ? State::Stopped : State::Ended));
		CHECK(track.positionFrames() == (stop ? 0u : 32u));
		CHECK(track.elapsed() == FrameTime(stop ? 0 : 32));
		CHECK_FALSE(track.isFading());
	};

	for (const bool stream : { false, true })
	{
		for (const bool stop : { false, true })
		{
			for (const uint32 fade : { 2u, 4u })
			{
				check(stream, stop, fade, false);
				check(stream, stop, fade, true);
			}
		}
	}
}

TEST_CASE("AudioTrack.reversing_a_fade_cancels_its_end_action")
{
	Output audio;
	const auto track = audio.constant(0.5f, 0);
	REQUIRE(track.play(0s));
	audio.frame(0.5f, 0);
	SECTION("Fade to pause")
	{
		REQUIRE(track.pause(FrameTime(4)));
	}
	SECTION("Fade to stop")
	{
		REQUIRE(track.stop(FrameTime(4)));
	}
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0.375f, 0 });
	REQUIRE(track.play(FrameTime(4)));
	// 反転前の停止予定時刻を越えても、現在の倍率 0.5 から 1 に戻る。
	CHECK(audio.render<5>() == std::array<float, 10>{ 0.25f, 0, 0.3125f, 0, 0.375f, 0, 0.4375f, 0, 0.5f, 0 });
	CHECK(track.isPlaying());
	CHECK_FALSE(track.isFading());
	REQUIRE(track.stop(1s));
	REQUIRE(track.stop(0s));
	audio.frame(0, 0);
	CHECK_FALSE(track.isPlaying());
	CHECK_FALSE(track.isFading());
}

TEST_CASE("AudioTrack.volume_ramp_is_independent_of_transport")
{
	Output audio;
	const auto track = audio.constant(0.5f, 0.5f);
	const auto copy = track;
	REQUIRE(track.play(FrameTime(4)));
	audio.frame(0, 0);
	REQUIRE(copy.setVolume(0.5, FrameTime(4)));
	CHECK(track.getVolume() == 0.5);
	CHECK_FALSE(track.setVolume(-1, FrameTime(2)));
	audio.frame(0.125f, 0.125f);
	REQUIRE(track.setPan(-1));
	REQUIRE(copy.setSpeed(2));
	audio.frame(0.21875f, 0);
	audio.frame(0.28125f, 0);
	CHECK(track.isFading()); // 再生開始のフェードだけ完了
	audio.frame(0.3125f, 0);
	CHECK_FALSE(copy.isFading());
	audio.frame(0.25f, 0);
	REQUIRE(track.setVolume(1, FrameTime(4)));
	audio.frame(0.25f, 0);
	REQUIRE(track.setVolume(0.125, 0s));
	audio.frame(0.0625f, 0);
	CHECK_FALSE(track.isFading());
}

TEST_CASE("AudioTrack.replacing_options_applies_the_volume_target_immediately")
{
	Output audio;
	const auto track = audio.constant(0.5f, 0.5f);
	REQUIRE(track.play());
	audio.frame(0.5f, 0.5f);
	REQUIRE(track.setVolume(0.5, FrameTime(4)));
	audio.frame(0.5f, 0.5f);
	auto options = track.getOptions();
	REQUIRE(options.volume == 0.5);
	options.pan = -1;
	SECTION("An individual change preserves the ramp")
	{
		REQUIRE(track.setPan(options.pan));
		audio.frame(0.4375f, 0);
		CHECK(track.isFading());
	}
	SECTION("Replacing all settings commits even an unchanged target")
	{
		REQUIRE(track.setOptions(options));
		audio.frame(0.25f, 0);
		CHECK_FALSE(track.isFading());
	}
}

TEST_CASE("AudioTrack.volume_ramp_starts_at_the_immediate_value_in_the_same_block")
{
	Output audio;
	const auto track = audio.constant(0.5f, 0);
	const auto copy = track;
	REQUIRE(track.play());
	audio.frame(0.5f, 0);
	REQUIRE(track.setVolume(0));
	REQUIRE(copy.setVolume(1, FrameTime(4)));
	CHECK(track.isFading());
	CHECK(audio.render<2>() == std::array<float, 4>{ 0, 0, 0.125f, 0 });
	SECTION("Finish the ramp")
	{
		CHECK(audio.render<3>() == std::array<float, 6>{ 0.25f, 0, 0.375f, 0, 0.5f, 0 });
	}
	SECTION("Retarget from the current level without replaying the previous step")
	{
		REQUIRE(track.setVolume(0, FrameTime(2)));
		CHECK(audio.render<3>() == std::array<float, 6>{ 0.25f, 0, 0.125f, 0, 0, 0 });
	}
	SECTION("Keep the last immediate change and last ramp across other controls")
	{
		REQUIRE(track.setVolume(0));
		REQUIRE(copy.setOptions({ .volume = 0.25 }));
		REQUIRE(track.setVolume(0, FrameTime(4)));
		REQUIRE(copy.setVolume(1, FrameTime(2)));
		REQUIRE(track.setPan(-1));
		CHECK(audio.render<3>() == std::array<float, 6>{ 0.125f, 0, 0.3125f, 0, 0.5f, 0 });
	}
	CHECK_FALSE(track.isFading());
}

TEST_CASE("AudioTrack.last_handle_keeps_only_a_requested_fade_to_stop")
{
	Output audio{ { 1, 1 } };
	std::weak_ptr<const Wave> source;
	{
		auto wave = std::make_shared<const Wave>(ConstantWave(0.5f, 0));
		source = wave;
		auto track = audio.system.makeTrack(std::move(wave));
		REQUIRE(track.setLoop(true));
		REQUIRE(track.play());
		audio.frame(0.5f, 0);
		const auto last = track;
		REQUIRE(track.stop(2s));
		track.release();
		CHECK(last.isFading());
	}
	// シーン破棄後も 2 秒間 (256 フレーム × 375 回) だけ再生する。
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK_FALSE(source.expired());
	for (uint32 block = 0; block < 375; ++block)
	{
		const auto output = audio.render<256>();
		for (uint32 i = 0; i < 256; ++i)
		{
			const uint32 frame = (block * 256 + i);
			const double expected = (0.5 * (1 - frame / 96'000.0));
			if (not (std::abs(output[2 * i] - expected) < 1e-6))
			{
				CAPTURE(frame, expected, output[2 * i]);
				FAIL("Incorrect fade after releasing the last handle");
			}
		}
	}
	audio.frame(0, 0);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK(source.expired());
	{
		const auto reused = audio.constant(0, 0.5f);
		REQUIRE(reused.play());
		audio.frame(0, 0.5f);
		REQUIRE(reused.stop(2s));
		REQUIRE(reused.play(1s));
	}
	audio.frame(0, 0);
}

TEST_CASE("AudioTrack.crossfade_switches_both_channels_at_the_same_frame")
{
	Output audio;
	const auto first = audio.constant(0.5f, 0);
	const auto next = audio.constant(0, 0.5f);
	REQUIRE(first.play());
	audio.frame(0.5f, 0);
	REQUIRE(next.seekFrame(3));
	REQUIRE(next.setVolume(0.5));

	SECTION("Linear")
	{
		REQUIRE(first.crossfadeTo(next, FrameTime(4)));
		CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0.375f, 0.0625f });
		CHECK(first.isFading());
		CHECK(next.isFading());
		REQUIRE(first.setVolume(0.5));
		CHECK(audio.render<2>() == std::array<float, 4>{ 0.125f, 0.125f, 0.0625f, 0.1875f });
		CHECK(first.getVolume() == 0.5);
		CHECK(next.positionFrames() == 7);
	}
	SECTION("Equal power")
	{
		REQUIRE(first.crossfadeTo(next, FrameTime(2), AudioFadeCurve::EqualPower));
		audio.frame(0.5f, 0);
		const auto midpoint = audio.render<1>();
		CHECK(std::abs(midpoint[0] - 0.35355339f) < 1e-6f);
		CHECK(std::abs(midpoint[1] - 0.17677670f) < 1e-6f);
		CHECK(next.positionFrames() == 5);
	}
	SECTION("Cut")
	{
		REQUIRE(first.crossfadeTo(next, 0s));
		audio.frame(0, 0.25f);
		CHECK(next.positionFrames() == 4);
	}

	CHECK(first.state() == State::Stopped);
	CHECK(first.positionFrames() == 0);
	CHECK_FALSE(first.isFading());
	CHECK_FALSE(next.isFading());
	CHECK(next.isPlaying());
	CHECK(next.getVolume() == 0.5);
	audio.frame(0, 0.25f);
}

TEST_CASE("AudioTrack.crossfade_rejection_keeps_the_original_playback")
{
	Output audio;
	const auto first = audio.constant(0.5f, 0);
	const auto alias = first;
	const auto next = audio.constant(0, 0.5f);
	const AudioTrack empty;
	REQUIRE(first.play());
	audio.frame(0.5f, 0);
	CHECK_FALSE(first.crossfadeTo(alias, FrameTime(2)));
	CHECK_FALSE(first.crossfadeTo(empty, FrameTime(2)));
	CHECK_FALSE(first.crossfadeTo(next, -1ms));
	CHECK_FALSE(next.isPlaying());
	audio.frame(0.5f, 0);
	REQUIRE(next.play());
	audio.frame(0.5f, 0.5f);
	CHECK_FALSE(first.crossfadeTo(next, FrameTime(2)));
	CHECK_FALSE(first.isFading());
	CHECK_FALSE(next.isFading());
	audio.frame(0.5f, 0.5f);
}

TEST_CASE("AudioTrack.first_ui_sound_and_prepared_scene_change")
{
	Output audio;
	constexpr uint32 Music = AudioMixer::Music.index();
	REQUIRE(audio.system.setBusVolume(AudioMixer::UI.index(), 0.5));
	REQUIRE(audio.system.setBusVolume(Music, 0.5, FrameTime(2)));
	CHECK(audio.backend.calls == "init");
	SECTION("First play opens the output")
	{
		CHECK(audio.system.state() == s3d::detail::AudioDevice::State::Idle);
		CHECK(audio.system.isBusFading(Music));
	}
	SECTION("Opening the output leaves the mix clock idle")
	{
		REQUIRE(audio.system.prepareOutput() == MA_SUCCESS);
		CHECK(audio.backend.calls == "init open");
		CHECK(audio.system.positionFrames() == 0);
		CHECK(audio.system.isBusFading(Music));
	}
	SECTION("An empty running mix advances the fade")
	{
		REQUIRE(audio.system.queueBusGain(AudioMixer::Effects.index(), 1));
		REQUIRE(audio.system.submit() == MA_SUCCESS);
		CHECK(audio.render<2>() == std::array<float, 4>{});
		CHECK_FALSE(audio.system.isBusFading(Music));
	}

	SoundEffect click{ Wave{ Array<StereoSampleFloat32>{ { 0.5f, 0 }, { 0, 0.5f } } } };
	audio.system.bindSoundEffect(click);
	REQUIRE(click.playOneShot(AudioMixer::UI));
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.25f, 0, 0, 0.25f });
	CHECK_FALSE(audio.system.isBusFading(Music));
	const auto stage = audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0, 0.5f), 64));
	{
		const auto title = audio.constant(0.5f, 0);
		REQUIRE(title.play());
		REQUIRE(stage.prepare());
		audio.frame(0.25f, 0);
		REQUIRE(Test::WaitForAudio([&] { return stage.isReady(); }));
		REQUIRE(title.crossfadeTo(stage, FrameTime(2)));
	}
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.25f, 0, 0.125f, 0.125f, 0, 0.25f });
	CHECK(stage.positionFrames() == 3);
	CHECK(audio.backend.calls == "init open start");
}

TEST_CASE("AudioTrack.crossfade_retains_the_outgoing_scene_until_completion")
{
	Output audio;
	const auto stage = audio.constant(0, 0.5f);
	std::weak_ptr<const Wave> source;
	{
		auto wave = std::make_shared<const Wave>(ConstantWave(0.5f, 0));
		source = wave;
		const auto title = audio.system.makeTrack(std::move(wave));
		REQUIRE(title.play());
		audio.frame(0.5f, 0);
		REQUIRE(title.crossfadeTo(stage, FrameTime(2)));
	}
	REQUIRE(audio.system.update() == MA_SUCCESS);
	audio.frame(0.5f, 0);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK_FALSE(source.expired());
	audio.frame(0.25f, 0.25f);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK(source.expired());
	audio.frame(0, 0.5f);
}

TEST_CASE("AudioTrack.crossfade_waits_for_the_outgoing_first_frame")
{
	Output audio;
	BlockedStream input;
	const auto first = audio.system.makeTrack(input.stream);
	const auto next = audio.constant(0.5f, 0);
	REQUIRE(first.play());
	input.wait();
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	CHECK(audio.render<3>() == std::array<float, 6>{});
	CHECK(next.elapsed() == Duration{});
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return first.isReady(); }));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0, 0.5f, 0.25f, 0.25f, 0.5f, 0 });
}

TEST_CASE("AudioTrack.crossfade_without_a_free_voice")
{
	Output audio{ { 2, 2 } };
	const auto first = audio.constant(0.5f, 0);
	const auto next = audio.system.makeTrack(Test::OpenAudioStream(Signal(), 8));
	REQUIRE(next.seekFrame(1));
	REQUIRE(next.prepare());
	REQUIRE(Test::WaitForAudio([&] { return next.isReady(); }));
	REQUIRE(first.play());
	audio.frame(0.5f, 0);
	SoundEffect hit{ Signal() };
	audio.system.bindSoundEffect(hit);
	REQUIRE(hit.playOneShot(0));
	CHECK_FALSE(first.crossfadeTo(next, FrameTime(2)));
	CHECK_FALSE(first.isFading());
	CHECK(next.state() == State::Stopped);
	CHECK(next.positionFrames() == 1);
	CHECK(next.isReady());
	CHECK(audio.render<4>() == std::array<float, 8>{ 0.5f, 0, 0.5f, 0, 0.5f, 0, 0.5f, 0 });
	CHECK_FALSE(hit.isPlaying());
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.4375f, -0.1875f, 0.5f, -0.5f });
	CHECK(next.state() == State::Ended);
}

TEST_CASE("AudioTrack.crossfade_retry_after_full_command_queue")
{
	Output audio{ { 2, 1 } };
	const auto first = audio.constant(0.5f, 0);
	const auto next = audio.constant(0, 0.5f);
	REQUIRE(next.play());
	audio.render<32>();
	REQUIRE(next.state() == State::Ended);
	REQUIRE(first.play()); // 唯一のコマンド枠を使用
	CHECK_FALSE(first.crossfadeTo(next, FrameTime(2)));
	CHECK(next.state() == State::Ended);
	CHECK(next.positionFrames() == 32);
	CHECK(next.elapsed() == FrameTime(32));
	audio.frame(0.5f, 0);
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.25f, 0.25f, 0, 0.5f });
	CHECK(next.positionFrames() == 3);
}

TEST_CASE("AudioTrack.crossfade_retry_after_stream_slot_release")
{
	Output audio{ { 3, 2, 1 } };
	const auto first = audio.constant(0.5f, 0);
	const auto current = Test::OpenAudioStream(Signal(), 8);
	const auto blocker = audio.system.makeTrack(current);
	const auto next = audio.system.makeTrack(Test::OpenAudioStream(Signal(), 8));
	REQUIRE(first.play());
	REQUIRE(blocker.play());
	REQUIRE(Test::WaitForAudio([&] { return blocker.isReady(); }));
	audio.frame(0.625f, -0.125f);
	REQUIRE(next.seekFrame(2));
	CHECK_FALSE(first.crossfadeTo(next, 0s));
	CHECK(next.state() == State::Stopped);
	CHECK(next.positionFrames() == 2);
	audio.render<3>();
	REQUIRE(Test::WaitForAudio([&]
	{
		return ((audio.system.update() == MA_SUCCESS) && (audio.system.readiness(*current) == PlaybackSystem::Readiness::Unregistered));
	}));
	REQUIRE(first.crossfadeTo(next, 0s));
	REQUIRE(Test::WaitForAudio([&] { return next.isReady(); }));
	audio.frame(0.375f, -0.375f);
}

TEST_CASE("AudioTrack.crossfade_does_not_spend_fade_time_on_prefetch")
{
	Output audio;
	const auto first = audio.constant(0.5f, 0);
	BlockedStream input;
	const auto next = audio.system.makeTrack(input.stream);
	REQUIRE(first.play());
	audio.frame(0.5f, 0);
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	input.wait();
	CHECK_FALSE(first.play());
	CHECK_FALSE(first.play(FrameTime(4)));
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.5f, 0, 0.5f, 0 });
	CHECK(next.elapsed() == Duration{});
	CHECK(first.positionFrames() == 4);
	SECTION("Cancel before the first frame")
	{
		REQUIRE(next.stop(1s));
		audio.frame(0.5f, 0);
		CHECK(next.state() == State::Stopped);
		CHECK_FALSE(first.isFading());
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&]
		{
			return ((audio.system.update() == MA_SUCCESS) && (audio.system.readiness(*input.stream) == PlaybackSystem::Readiness::Unregistered));
		}));
		audio.frame(0.5f, 0);
	}
	SECTION("Start when both tracks are ready")
	{
		input.gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return ((audio.system.update() == MA_SUCCESS) && next.isReady()); }));
		audio.frame(0.5f, 0);
		CHECK_FALSE(first.play());
		CHECK_FALSE(first.play(FrameTime(4)));
		CHECK(audio.render<2>() == std::array<float, 4>{ 0.25f, 0.25f, 0, 0.5f });
		CHECK(first.state() == State::Stopped);
		CHECK(next.positionFrames() == 3);
		REQUIRE(first.play());
		audio.frame(0.5f, 0.5f);
	}
	CHECK(input.stream->underrunFrames() == 0);
}

TEST_CASE("AudioTrack.crossfade_prefetch_outlives_the_outgoing_track")
{
	Output audio{ { 2, 4 } };
	auto first = audio.constant(0.5f, 0);
	BlockedStream input;
	const auto next = audio.system.makeTrack(input.stream);
	REQUIRE(first.play());
	audio.render<30>();
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	input.wait();
	const auto other = audio.constant(0.125f, 0);
	bool otherEnds = false;
	SECTION("End within a single block")
	{
		CHECK(audio.render<4>() == std::array<float, 8>{ 0.5f, 0, 0.5f, 0, 0, 0, 0, 0 });
		CHECK(first.state() == State::Ended);
	}
	SECTION("Release the outgoing track and end on the block boundary")
	{
		first.release();
		audio.frame(0.5f, 0);
		audio.frame(0.5f, 0);
		REQUIRE(other.seekFrame(31)); // 同じ枠で次の音も自然終了させる
		otherEnds = true;
	}
	REQUIRE(audio.system.update() == MA_SUCCESS);
	// 元の曲の枠を再利用した別の音には、停止やフェードを適用しない。
	REQUIRE(other.play());
	audio.frame(0.125f, 0);
	CHECK(other.state() == (otherEnds ? State::Ended : State::Playing));
	CHECK(next.state() == State::Starting);
	CHECK(next.elapsed() == Duration{});
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return next.isReady(); }));
	const float left = (otherEnds ? 0.0f : 0.125f);
	CHECK(audio.render<3>() == std::array<float, 6>{ left, 0, left, 0.25f, left, 0.5f });
	CHECK(next.state() == State::Playing);
	CHECK(next.positionFrames() == 3);
	CHECK(other.positionFrames() == (otherEnds ? 32 : 4));
}

TEST_CASE("AudioTrack.crossfade_prefetch_does_not_treat_cancellation_as_natural_end")
{
	Output audio;
	const auto first = audio.constant(0.5f, 0);
	BlockedStream input;
	const auto next = audio.system.makeTrack(input.stream);
	REQUIRE(first.play());
	audio.frame(0.5f, 0);
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	input.wait();
	bool resume = false, ends = false;
	SECTION("Explicit stop") { REQUIRE(first.stop()); }
	SECTION("Explicit pause") { REQUIRE(first.pause()); }
	SECTION("Resume the outgoing track before the destination is ready")
	{
		REQUIRE(first.pause());
		resume = true;
	}
	SECTION("Resume and end naturally before the destination is ready")
	{
		REQUIRE(first.pause());
		resume = ends = true;
	}
	audio.frame(0, 0);
	if (resume)
	{
		REQUIRE(first.play());
		if (ends)
		{
			REQUIRE(first.seekFrame(31));
			audio.frame(0.5f, 0);
			CHECK(first.state() == State::Ended);
		}
	}
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return next.isReady() || (next.state() == State::Failed); }));
	const float left = ((resume && !ends) ? 0.5f : 0);
	CHECK(audio.render<3>() == std::array<float, 6>{ left, 0, left, 0, left, 0 });
	CHECK(next.state() == State::Failed);
	CHECK(next.elapsed() == Duration{});
}

TEST_CASE("AudioTrack.crossfade_does_not_continue_after_outgoing_decode_failure")
{
	const Blob bytes = Signal().encodeWAV(WAVSaveFormat::Float32Stereo);
	Output audio;
	const auto stream = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 8);
	REQUIRE(stream);
	const auto first = audio.system.makeTrack(stream);
	const auto next = audio.constant(0, 0.5f);
	REQUIRE(first.play());
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	REQUIRE(Test::WaitForAudio([&] { return (stream->status() == s3d::detail::AudioReadStatus::Error); }));
	audio.frame(0, 0);
	CHECK(first.state() == State::Failed);
	CHECK(audio.render<3>() == std::array<float, 6>{});
	CHECK(next.state() == State::Failed);
}

TEST_CASE("AudioTrack.failed_crossfade_prefetch_keeps_the_original_playback")
{
	const Blob bytes = Signal().encodeWAV(WAVSaveFormat::Float32Stereo);
	Output audio;
	const auto first = audio.constant(0.5f, 0);
	const auto stream = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 8);
	REQUIRE(stream);
	const auto next = audio.system.makeTrack(stream);
	REQUIRE(first.play());
	audio.frame(0.5f, 0);
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	REQUIRE(Test::WaitForAudio([&] { return (stream->status() == s3d::detail::AudioReadStatus::Error); }));
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.5f, 0, 0.5f, 0 });
	CHECK(first.isPlaying());
	CHECK_FALSE(first.isFading());
	CHECK(next.state() == State::Failed);
	REQUIRE(first.play(FrameTime(2)));
	audio.frame(0.5f, 0);
}

TEST_CASE("AudioTrack.crossfade_outlives_a_short_destination")
{
	Output audio{ { 2, 4 } };
	const auto next = audio.constant(0, 0.5f);
	REQUIRE(next.seekFrame(30)); // 切り替え先は残り 2 フレーム
	std::weak_ptr<const Wave> source;
	AudioTrack retained;
	{
		auto wave = std::make_shared<const Wave>(ConstantWave(0.5f, 0));
		source = wave;
		const auto first = audio.system.makeTrack(std::move(wave));
		REQUIRE(first.setLoop(true));
		REQUIRE(first.play());
		audio.frame(0.5f, 0);
		REQUIRE(first.crossfadeTo(next, FrameTime(4)));
		SECTION("Keep the outgoing track") { retained = first; }
		SECTION("Release the outgoing track") {}
	}
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.5f, 0, 0.375f, 0.125f });
	CHECK(next.state() == State::Ended);
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK_FALSE(source.expired());
	if (retained)
	{
		CHECK_FALSE(retained.play());
		CHECK_FALSE(retained.crossfadeTo(next, FrameTime(2)));
		retained.release();
	}
	CHECK(audio.render<2>() == std::array<float, 4>{ 0.25f, 0, 0.125f, 0 });
	REQUIRE(audio.system.update() == MA_SUCCESS);
	CHECK(source.expired());
	const auto other = audio.constant(0.25f, 0);
	REQUIRE(other.play());
	REQUIRE(next.play());
	audio.frame(0.25f, 0.5f);
}

TEST_CASE("AudioTrack.crossfade_waits_for_the_latest_destination_seek")
{
	Output audio;
	const auto first = audio.constant(0.5f, 0);
	AudioTrack next;
	Test::GatedAudioReader* gate = nullptr;
	SECTION("Resident")
	{
		next = audio.system.makeTrack(std::make_shared<const Wave>(Signal()));
	}
	SECTION("Stream")
	{
		auto reader = std::make_unique<Test::GatedAudioReader>(Signal().encodeWAV(WAVSaveFormat::Float32Stereo));
		gate = reader.get();
		const auto stream = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
		REQUIRE(stream);
		REQUIRE(stream->prefetch(4) == 4);
		gate->armed = true;
		next = audio.system.makeTrack(stream);
	}
	REQUIRE(next.prepare());
	REQUIRE(next.isReady());
	REQUIRE(first.play());
	audio.frame(0.5f, 0);
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	REQUIRE(next.seekFrame(2));
	if (gate)
	{
		audio.frame(0.5f, 0);
		REQUIRE(next.isPlaying());
		REQUIRE(gate->started.get_future().wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
	}
	REQUIRE(next.seekFrame(1));
	if (gate)
	{
		// 最初のシークの復号中に要求を差し替える。旧位置の先読みは使わない。
		audio.frame(0.5f, 0);
		CHECK_FALSE(first.isFading());
		CHECK_FALSE(next.isReady());
		CHECK(next.elapsed() == Duration{});
		gate->resume.set_value();
		REQUIRE(Test::WaitForAudio([&] { return next.isReady(); }));
	}
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.4375f, -0.1875f, 0.5f, -0.5f });
	CHECK(first.state() == State::Stopped);
	CHECK(next.state() == State::Ended);
	CHECK(next.positionFrames() == 4);
	CHECK(next.elapsed() == FrameTime(3));
}

TEST_CASE("AudioTrack.crossfade_can_prepare_a_seek_while_paused")
{
	Output audio;
	const auto first = audio.constant(0.5f, 0);
	BlockedStream input{ 32 };
	const auto next = audio.system.makeTrack(input.stream);
	REQUIRE(first.play());
	audio.frame(0.5f, 0);
	REQUIRE(first.crossfadeTo(next, FrameTime(2)));
	REQUIRE(next.seekFrame(5));
	REQUIRE(next.pause());
	audio.frame(0.5f, 0);
	input.wait();
	CHECK(next.isPaused());
	CHECK_FALSE(next.isReady());
	input.gate->resume.set_value();
	REQUIRE(Test::WaitForAudio([&] { return next.isReady(); }));
	audio.frame(0.5f, 0);
	CHECK(next.positionFrames() == 5);
	REQUIRE(next.play());
	CHECK(audio.render<3>() == std::array<float, 6>{ 0.5f, 0, 0.25f, 0.25f, 0, 0.5f });
	CHECK(next.positionFrames() == 8);
}

TEST_CASE("AudioTrack.crossfade_seek_to_end_keeps_the_original_playback")
{
	for (const bool stream : { false, true })
	{
		Output audio;
		const auto first = audio.constant(0.5f, 0);
		const auto next = (stream ? audio.system.makeTrack(Test::OpenAudioStream(ConstantWave(0, 0.5f), 64))
			: audio.constant(0, 0.5f));
		REQUIRE(first.play());
		audio.frame(0.5f, 0);
		REQUIRE(first.crossfadeTo(next, FrameTime(2)));
		REQUIRE(next.seekFrame(next.frameCount()));
		audio.frame(0.5f, 0);
		REQUIRE(Test::WaitForAudio([&] { return (next.isReady() || (next.state() == State::Ended)); }));
		audio.frame(0.5f, 0);
		CHECK(next.state() == State::Ended);
		CHECK(next.elapsed() == Duration{});
		CHECK_FALSE(first.isFading());
		CHECK(first.isPlaying());
	}
}
