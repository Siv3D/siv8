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

# include "CodecIOTest.hpp"
# include <algorithm>
# include <array>
# include <barrier>
# include <span>
# include <thread>
# include <Siv3D/Audio/AudioPlayback.hpp>
# include <Siv3D/Audio/AudioStream.hpp>

namespace
{
	using s3d::detail::AudioLoop;
	using Stream = s3d::detail::AudioStream;
	using Playback = s3d::detail::AudioPlayback;
	using Status = s3d::detail::AudioReadStatus;

	class SeekFailureReader final : public MemoryViewReader
	{
	public:

		using MemoryViewReader::MemoryViewReader;

		int64 setPos(const int64 pos) override
		{
			return (fail ? getPos() : MemoryViewReader::setPos(pos));
		}

		bool fail = false;
	};

	Wave Signal(const size_t count, const uint32 rate = 48'000)
	{
		Wave wave{ count, Arg::sampleRate = rate };
		for (size_t i = 0; i < count; ++i)
		{
			wave[i].set(static_cast<float>(i % 59 + 1) / 64, -static_cast<float>(i % 31 + 1) / 32);
		}
		return wave;
	}

	std::shared_ptr<Stream> OpenWAV(const Wave& wave, const uint32 capacity, const Optional<AudioLoop> loop = none)
	{
		return Stream::Open(std::make_unique<MemoryReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo)), AudioFormat::WAV, capacity, loop);
	}

	template <size_t Frames>
	std::array<float, 2 * Frames> Render(Playback& playback)
	{
		std::array<float, 2 * Frames> result;
		result.fill(9.0f);
		playback.render(result.data(), static_cast<uint32>(Frames));
		return result;
	}
}

TEST_CASE("AudioStream.synchronized_underflow_holds_only_the_group")
{
	using Track = Playback::Track;
	const auto a = OpenWAV(Wave{ Array<StereoSampleFloat32>(9, StereoSampleFloat32{ 1, 0 }) }, 2);
	const auto b = OpenWAV(Wave{ Array<StereoSampleFloat32>{ { 0, 0.25f }, { 0, 0.5f }, { 0, 0.75f }, { 0, 1 },
		{ 0, -1 }, { 0, -0.75f }, { 0, -0.5f }, { 0, -0.25f } } }, 8);
	const auto wave = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0.25f, 0 } });
	const auto effect = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0, 0.25f } });
	REQUIRE(a);
	REQUIRE(b);
	REQUIRE(a->prefetch(2) == 2);
	Playback playback{ 4, 6 };
	const std::array tracks{ Track{ .stream = a }, Track{ .wave = wave, .loop = AudioLoop{} }, Track{ .stream = b, .gain = 0 } };
	std::array<Playback::VoiceID, 3> ids{};
	CHECK_FALSE(playback.queueSynchronized(tracks, 1, ids));
	CHECK_FALSE(playback.hasPending());
	REQUIRE(b->prefetch(8) == 8);
	REQUIRE(playback.queueSynchronized(tracks, 1, ids));
	REQUIRE(playback.queueCrossfade(ids[0], ids[2], 1, 5));
	REQUIRE(playback.queuePlay(effect, { 0, 1, AudioLoop{} }));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{ 0, 0.25f, 1.25f, 0.25f, 1, 0.375f, 0, 0.25f, 0, 0.25f });
	for (const auto id : ids)
	{
		const auto snapshot = playback.snapshot(id);
		REQUIRE(snapshot);
		CHECK(snapshot->state == Playback::VoiceState::Starved);
		CHECK(snapshot->elapsedFrames == 2);
	}
	CHECK(a->underrunFrames() == 2);
	CHECK(b->underrunFrames() == 0);

	// ゲインはミキサー時計で目標に達し、PCM は全員が未消費の 3 フレーム目から再開する。
	REQUIRE(a->prefetch(2) == 2);
	CHECK(Render<2>(playback) == std::array<float, 4>{ 0.25f, 1, 0.25f, 1.25f });
	CHECK(a->positionFrames() == 4);
	CHECK(b->positionFrames() == 4);
	REQUIRE(playback.queuePause(ids[0], 8));
	playback.submit();
	// 予約しただけでは同期を外れない。8 からは個別に一時停止した音源を待たない。
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0, 0.25f, 0.25f, -0.75f, 0.25f, -0.5f });
	CHECK(playback.snapshot(ids[0])->state == Playback::VoiceState::Paused);
	CHECK(playback.snapshot(ids[1])->elapsedFrames == 6);
	CHECK(b->positionFrames() == 6);
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioStream.synchronized_stop_during_underflow_is_sample_exact")
{
	using Track = Playback::Track;
	const Wave left{ Array<StereoSampleFloat32>(10, StereoSampleFloat32{ 1, 0 }) };
	const auto right = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 } });
	for (const uint32 block : { 1u, 2u, 4u, 5u, 9u })
	{
		CAPTURE(block);
		const auto stream = OpenWAV(left, 1);
		REQUIRE(stream);
		REQUIRE(stream->prefetch(1) == 1);
		Playback playback{ 2, 5 };
		const std::array tracks{ Track{ .stream = stream }, Track{ .wave = right, .gain = 0 } };
		std::array<Playback::VoiceID, 2> ids{};
		REQUIRE(playback.queueSynchronized(tracks, 3, ids));
		REQUIRE(playback.queuePause(ids[0], 3));
		playback.submit();
		CHECK(Render<1>(playback) == std::array<float, 2>{});
		// 開始前に取り消した一時停止は同期に影響しない。
		REQUIRE(playback.queueResume(ids[0]));
		REQUIRE(playback.queueCrossfade(ids[0], ids[1], 3, 7, 1, Playback::FadeOutAction::Stop));
		playback.submit();
		std::array<float, 18> output{};
		for (uint32 i = 0; i < 9; i += block)
		{
			playback.render(output.data() + 2 * i, Min(block, 9u - i));
		}
		CHECK(output == std::array<float, 18>{ 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 3, 0, 4 });
		CHECK(stream->underrunFrames() == 3);
		CHECK(playback.snapshot(ids[0])->state == Playback::VoiceState::Stopped);
		CHECK(playback.snapshot(ids[1])->state == Playback::VoiceState::Ended);
		CHECK(playback.rejectedCommands() == 0);
	}
}

TEST_CASE("AudioStream.group_pause_during_underflow_holds_crossfade_and_stop")
{
	using Track = Playback::Track;
	const Wave left{ Array<StereoSampleFloat32>(5, StereoSampleFloat32{ 1, 0 }) };
	const auto right = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0, 0.25f }, { 0, 0.5f }, { 0, 0.75f }, { 0, 1 } });
	for (const uint32 block : { 1u, 2u, 4u, 7u })
	{
		CAPTURE(block);
		const auto stream = OpenWAV(left, 1);
		REQUIRE(stream);
		REQUIRE(stream->prefetch(1) == 1);
		Playback playback{ 2, 5 };
		const std::array tracks{ Track{ .stream = stream }, Track{ .wave = right, .gain = 0 } };
		std::array<Playback::VoiceID, 2> ids{};
		REQUIRE(playback.queueSynchronized(tracks, 0, ids));
		REQUIRE(playback.queueCrossfade(ids[0], ids[1], 0, 4, 1, Playback::FadeOutAction::Stop));
		REQUIRE(playback.queuePauseGroup(ids[0], 2));
		REQUIRE(playback.queueResumeGroup(ids[1], 6));
		playback.submit();

		// 欠落は 1 と 6 のみ。[2, 6) は先読みが空でもフェードと停止を保留する。
		std::array<float, 14> output{};
		for (uint32 i = 0; i < 7; i += block)
		{
			playback.render(output.data() + 2 * i, Min(block, 7u - i));
		}
		CHECK(output == std::array<float, 14>{ 1 });
		CHECK(stream->underrunFrames() == 2);
		for (const auto id : ids)
		{
			const auto waiting = playback.snapshot(id);
			REQUIRE(waiting);
			CHECK(waiting->state == Playback::VoiceState::Starved);
			CHECK(waiting->elapsedFrames == 1);
		}

		// 原音位置 1 からフェードの最後の 1 フレームを合成し、出力位置 8 で左だけを停止。
		REQUIRE(stream->prefetch(1) == 1);
		CHECK(Render<3>(playback) == std::array<float, 6>{ 0.25f, 0.375f, 0, 0.75f, 0, 1 });
		CHECK(stream->underrunFrames() == 2);
		CHECK(playback.snapshot(ids[0])->state == Playback::VoiceState::Stopped);
		CHECK(playback.snapshot(ids[1])->state == Playback::VoiceState::Ended);
		CHECK(playback.rejectedCommands() == 0);
	}
}

TEST_CASE("AudioStream.group_resume_waits_for_silent_layer_at_fractional_loop_boundary")
{
	using Track = Playback::Track;
	const auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0.25f, 0.25f }, { 0.75f, 0.75f } });
	const auto stream = OpenWAV(*source, 4, AudioLoop{});
	REQUIRE(stream);
	REQUIRE(stream->prefetch(2) == 2);
	const std::array tracks{
		Track{ .stream = stream, .gain = 0, .controls = { .pan = -1, .speed = 0.5f } },
		Track{ .wave = source, .loop = AudioLoop{}, .controls = { .pan = 1, .speed = 0.5f } },
	};
	std::array<Playback::VoiceID, 2> ids{};
	Playback playback{ 2, 3 };
	REQUIRE(playback.queueSynchronized(tracks, 0, ids));
	REQUIRE(playback.queuePauseGroup(ids[1], 3));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{ 0, 0.25f, 0, 0.5f, 0, 0.75f, 0, 0, 0, 0 });
	CHECK(stream->underrunFrames() == 0);
	for (const auto id : ids)
	{
		const auto paused = playback.snapshot(id);
		REQUIRE(paused);
		CHECK(paused->state == Playback::VoiceState::Paused);
		CHECK(paused->sourceFrame == 1);
		CHECK(paused->elapsedFrames == 3);
	}

	// 左が無音でも、位置 1.5 の補間に必要な次周の先頭が届くまで右も待つ。
	REQUIRE(playback.queueResumeGroup(ids[0]));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{});
	CHECK(stream->underrunFrames() == 2);
	REQUIRE(stream->prefetch(2) == 2);
	REQUIRE(playback.queueGain(ids[0], 1, 7, 7));
	REQUIRE(playback.queueStopGroup(ids[1], 9));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0.5f, 0.5f, 0.25f, 0.25f, 0, 0 });
	for (const auto id : ids)
	{
		const auto stopped = playback.snapshot(id);
		REQUIRE(stopped);
		CHECK(stopped->state == Playback::VoiceState::Stopped);
		CHECK(stopped->elapsedFrames == 5);
		CHECK(stopped->sourceFrame == 0);
	}
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioStream.variable_speed_matches_resident_across_loop_and_ring_boundaries")
{
	const auto source = std::make_shared<const Wave>(Signal(10));
	const AudioLoop loop{ 2, 5, 3 };
	constexpr uint32 Frames = (10 + 3 * 3);
	for (const uint32 quarterSteps : { 1u, 6u, 15u, 16u })
	{
		const float speed = (static_cast<float>(quarterSteps) * 0.25f);
		CAPTURE(speed);
		const auto stream = OpenWAV(*source, 4, loop);
		REQUIRE(stream);
		Playback resident{ 1, 1 };
		Playback streaming{ 1, 1 };
		REQUIRE(resident.queuePlay(source, { .loop = loop, .controls = { .speed = speed } }));
		const auto id = streaming.queueStream(stream, 0, 1, { .speed = speed });
		REQUIRE(id);
		resident.submit();
		streaming.submit();

		// 常駐音源は一括合成。最小容量のリングでは速度に合わせて小分けに合成する。
		const uint32 count = ((Frames * 4 + quarterSteps - 1) / quarterSteps);
		const uint32 block = Max(1u, (3 * 4 / quarterSteps));
		Array<float> expected(2 * count);
		Array<float> actual(2 * count);
		resident.render(expected.data(), count);
		for (uint32 i = 0; i < count; i += block)
		{
			(void) stream->prefetch(4);
			streaming.render(actual.data() + 2 * i, Min(block, (count - i)));
		}
		CHECK(actual == expected);
		if (speed < 1)
		{
			CHECK(actual.back() == source->back().right);
		}
		CHECK(stream->positionFrames() == Frames);
		CHECK(stream->underrunFrames() == 0);
		const auto ended = streaming.snapshot(*id);
		REQUIRE(ended);
		CHECK(ended->state == Playback::VoiceState::Ended);
		CHECK(ended->elapsedFrames == count);
		CHECK(ended->sourceFrame == source->size());
	}
}

TEST_CASE("AudioStream.synchronized_speed_preserves_fraction_during_underflow")
{
	using Track = Playback::Track;
	const auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{
		{ 0.25f, 0.25f }, { 0.5f, 0.5f }, { 1, 1 }, { -0.25f, -0.25f }, { 0.5f, 0.5f }, { 0, 0 }, { 1, 1 }, { 1, 1 }, { 0, 0 } });
	const auto stream = OpenWAV(*source, 4);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(2) == 2);
	const std::array tracks{
		Track{ .stream = stream, .controls = { .volume = 0.5f, .pan = -1, .speed = 0.5f, .bus = 1 } },
		Track{ .wave = source, .controls = { .pan = 1, .speed = 0.5f } },
	};
	std::array<Playback::VoiceID, 2> ids{};
	Playback playback{ 2, 3 };
	REQUIRE(playback.queueBusGain(1, 2));
	REQUIRE(playback.queueSynchronized(tracks, 0, ids));
	playback.submit();
	// 位置 1.5 の補間に必要な次のフレームが無い。左右とも同じ位置で待つ。
	CHECK(Render<5>(playback) == std::array<float, 10>{ 0.25f, 0.25f, 0.375f, 0.375f, 0.5f, 0.5f, 0, 0, 0, 0 });
	CHECK(stream->underrunFrames() == 2);
	for (const auto id : ids)
	{
		const auto waiting = playback.snapshot(id);
		REQUIRE(waiting);
		CHECK(waiting->state == Playback::VoiceState::Starved);
		CHECK(waiting->sourceFrame == 1);
		CHECK(waiting->elapsedFrames == 3);
	}

	// 等速に戻しても端数を維持する。4 倍速では 1 出力分を消費できるまで進まない。
	REQUIRE(playback.queueSpeed(ids[1], 1));
	playback.submit();
	REQUIRE(stream->prefetch(2) == 2);
	CHECK(Render<2>(playback) == std::array<float, 4>{ 0.75f, 0.75f, 0.375f, 0.375f });
	REQUIRE(playback.queueSpeed(ids[0], 4));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	CHECK(stream->positionFrames() == 3);
	CHECK(stream->underrunFrames() == 3);
	REQUIRE(stream->prefetch(3) == 3);
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.125f, 0.125f });
	CHECK(stream->positionFrames() == 7);

	// 個別シーク後は速度が独立し、移動先の整数位置から再開する。
	REQUIRE(playback.queueSeek(ids[0], 1));
	REQUIRE(playback.queueSpeed(ids[0], 0.5f));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0, 0.5f });
	CHECK(playback.snapshot(ids[1])->state == Playback::VoiceState::Ended);
	REQUIRE(stream->prefetch(4) == 4);
	CHECK(Render<2>(playback) == std::array<float, 4>{ 0.5f, 0, 0.75f, 0 });
	CHECK(playback.snapshot(ids[0])->sourceFrame == 2);
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioStream.fractional_position_survives_stop_until_explicit_seek")
{
	const auto stream = OpenWAV(Wave{ Array<StereoSampleFloat32>{ { 0, 1 }, { 1, -1 }, { -1, 0 } } }, 4);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(4) == 3);
	Playback playback{ 1, 2 };
	const auto first = playback.queueStream(stream, 0, 1, { .speed = 0.5f });
	REQUIRE(first);
	REQUIRE(playback.queueStop(*first, 1));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0, 1 });
	playback.collect();
	CHECK(stream->positionFrames() == 0);

	const auto next = playback.queueStream(stream);
	REQUIRE(next);
	REQUIRE(playback.queueStop(*next, 2));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, 0 });
	playback.collect();
	REQUIRE(stream->seekFrame(1));
	REQUIRE(stream->prefetch(4) == 2);
	REQUIRE(playback.queueStream(stream));
	playback.submit();
	CHECK(Render<2>(playback) == std::array<float, 4>{ 1, -1, -1, 0 });
}

TEST_CASE("AudioStream.stereo_loop_across_partial_blocks")
{
	// 512 フレームの途中で先頭に戻るときも、左右とも今のブロックの同じ位置から続く。
	for (const size_t length : { 1, 511, 512, 513, 768, 1000, 1023, 1024 })
	{
		CAPTURE(length);
		const Blob bytes = Signal(length).encodeWAV(WAVSaveFormat::PCM16Stereo);
		const Wave pcm = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(pcm.size() == length);
		auto stream = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), AudioFormat::WAV, 773, AudioLoop{});
		REQUIRE(stream);
		Playback playback{ 1, 1 };
		REQUIRE(playback.queueStream(stream));
		playback.submit();
		for (size_t block = 0; block < 5; ++block)
		{
			REQUIRE(stream->prefetch(512) == 512);
			CHECK(stream->sourcePositionFrames() == ((block * 512) % length));
			const auto output = Render<512>(playback);
			for (size_t i = 0; i < 512; ++i)
			{
				const auto expected = pcm[(block * 512 + i) % length];
				if ((output[2 * i] != expected.left) || (output[2 * i + 1] != expected.right))
				{
					CAPTURE(block, i, expected, output[2 * i], output[2 * i + 1]);
					FAIL("Stereo loop changed the PCM sequence");
				}
			}
		}
		CHECK(stream->underrunFrames() == 0);
	}
}

TEST_CASE("AudioStream.capacity_wrap_and_exact_end")
{
	const Wave wave = Signal(9);
	auto stream = OpenWAV(wave, 5);
	REQUIRE(stream);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();

	CHECK(stream->prefetch(0) == 0);
	CHECK(stream->prefetch(64) == 5);
	CHECK(stream->bufferedFrames() == 5);
	CHECK(stream->prefetch(1) == 0);
	CHECK(stream->positionFrames() == 0);
	const auto first = Render<4>(playback);
	CHECK(first.front() == wave.front().left);
	CHECK(first.back() == wave[3].right);
	CHECK(stream->bufferedFrames() == 1);

	// 残り 4 フレームは末尾の 1 フレームと折り返した 3 フレームに分かれる。
	CHECK(stream->prefetch(4) == 4);
	CHECK(stream->status() == Status::End);
	CHECK(stream->prefetch(4) == 0);
	CHECK(playback.contains(*id));
	const auto last = Render<5>(playback);
	for (size_t i = 0; i < 5; ++i)
	{
		CHECK(last[2 * i] == wave[i + 4].left);
		CHECK(last[2 * i + 1] == wave[i + 4].right);
	}
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->positionFrames() == 9);
	CHECK(stream->underrunFrames() == 0);
	CHECK(stream->bufferedFrames() == 0);
}

TEST_CASE("AudioStream.underrun_preserves_other_voices_and_automation")
{
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, 0 }, { 0.5f, 0 }, { 0.25f, 0 } } };
	auto stream = OpenWAV(wave, 1);
	REQUIRE(stream);
	Playback playback{ 2, 3 };
	REQUIRE(playback.queuePlay(std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 0, -1 } }), { 0, 1, AudioLoop{} }));
	const auto id = playback.queueStream(stream, 1, 0.0f);
	REQUIRE(id);
	REQUIRE(playback.queueGain(*id, 1, 1, 5));
	playback.submit();

	CHECK(Render<3>(playback) == std::array<float, 6>{ 0, -1, 0, -1, 0, -1 });
	CHECK(stream->underrunFrames() == 2);
	CHECK(stream->positionFrames() == 0);
	CHECK(stream->sourcePositionFrames() == 0);
	REQUIRE(playback.snapshot(*id));
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Starved);
	CHECK(playback.snapshot(*id)->elapsedFrames == 0);
	REQUIRE(stream->prefetch(8) == 1);
	CHECK(Render<2>(playback) == std::array<float, 4>{ 0.5f, -1, 0, -1 });
	CHECK(stream->underrunFrames() == 3);
	CHECK(stream->sourcePositionFrames() == 1);
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Starved);
	CHECK(playback.snapshot(*id)->elapsedFrames == 1);
	REQUIRE(stream->prefetch(1) == 1);
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, -1 });
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Playing);
	REQUIRE(stream->prefetch(1) == 1);
	CHECK(Render<3>(playback) == std::array<float, 6>{ 0.25f, -1, 0, -1, 0, -1 });
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->positionFrames() == 3);
	CHECK(stream->underrunFrames() == 3);
	CHECK(playback.positionFrames() == 9);
}

TEST_CASE("AudioStream.crossfade_across_wrap_and_resume")
{
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 }, { 1, 0 }, { 0.5f, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>(5, StereoSampleFloat32{ 0, 1 }) };
	auto outgoing = OpenWAV(left, 5, AudioLoop{});
	auto incoming = OpenWAV(right, 5);
	REQUIRE(outgoing);
	REQUIRE(incoming);
	REQUIRE(outgoing->prefetch(5) == 5);
	REQUIRE(incoming->prefetch(5) == 5);
	Playback playback{ 2, 4 };
	const auto a = playback.queueStream(outgoing);
	REQUIRE(a);
	playback.submit();
	(void) Render<4>(playback);

	// 先頭の 2 フレームと折り返した 2 フレームで 1 回のフェードを構成する。
	REQUIRE(outgoing->prefetch(4) == 4);
	const auto b = playback.queueStream(incoming, 4, 0.0f);
	REQUIRE(b);
	REQUIRE(playback.queueGain(*a, 0, 4, 8));
	REQUIRE(playback.queueGain(*b, 1, 4, 8));
	REQUIRE(playback.queueStop(*a, 8));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{ 1, 0, 0.375f, 0.25f, 0.5f, 0.5f, 0.25f, 0.75f, 0, 1 });
	CHECK_FALSE(playback.contains(*a));
	CHECK_FALSE(playback.contains(*b));
	CHECK(outgoing->positionFrames() == 8);
	CHECK(outgoing->bufferedFrames() == 1);
	playback.collect();

	REQUIRE(playback.queueStream(outgoing));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ 0.5f, 0 });
	CHECK(outgoing->positionFrames() == 9);
	CHECK(outgoing->underrunFrames() == 0);
}

TEST_CASE("AudioStream.error_drains_only_published_frames")
{
	const Wave wave = Signal(7);
	const Blob bytes = wave.encodeWAV(WAVSaveFormat::Float32Stereo);
	auto stream = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 7);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(2) == 2);
	CHECK(stream->prefetch(5) == 0);
	CHECK(stream->status() == Status::Error);
	CHECK(stream->bufferedFrames() == 2);
	CHECK_FALSE(stream->seekFrame(0));
	CHECK_FALSE(stream->setLoop(AudioLoop{}));
	CHECK(stream->prefetch(5) == 0);

	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{ wave[0].left, wave[0].right });
	CHECK(playback.contains(*id));
	CHECK(Render<2>(playback) == std::array<float, 4>{ wave[1].left, wave[1].right, 0, 0 });
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->positionFrames() == 2);
	CHECK(stream->sourcePositionFrames() == 2);
	REQUIRE(playback.snapshot(*id));
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Failed);
	CHECK(playback.snapshot(*id)->elapsedFrames == 2);
	CHECK(stream->underrunFrames() == 0);
}

TEST_CASE("AudioStream.empty_loop_and_invalid_sources")
{
	constexpr uint8 EmptyAIFF[] = {
		'F','O','R','M', 0,0,0,30, 'A','I','F','F',
		'C','O','M','M', 0,0,0,18, 0,1, 0,0,0,0, 0,16, 0x40,0x0E,0xAC,0x44,0,0,0,0,0,0
	};
	CHECK_FALSE(Stream::Open(nullptr, AudioFormat::WAV, 1));
	CHECK_FALSE(Stream::Open(std::make_unique<MemoryReader>(), AudioFormat::MP3, 1));
	CHECK_FALSE(OpenWAV(Signal(3), 0));
	CHECK_FALSE(Stream::FromWave(nullptr, 1));
	CHECK_FALSE(Stream::FromWave(std::make_shared<Wave>(), 1));
	CHECK_FALSE(Stream::FromWave(std::make_shared<Wave>(Signal(3)), 0));
	CHECK_FALSE(Stream::FromWave(std::make_shared<Wave>(Signal(3)), 1, AudioLoop{ 1, 4 }));
	auto stream = Stream::Open(std::make_unique<MemoryViewReader>(EmptyAIFF, sizeof(EmptyAIFF)), AudioFormat::AIFF, 7, AudioLoop{});
	REQUIRE(stream);
	CHECK(stream->sourceFrameCount() == 0);
	CHECK(stream->prefetch(7) == 0);
	CHECK(stream->status() == Status::End);
	CHECK(stream->prefetch(7) == 0);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->underrunFrames() == 0);
}

TEST_CASE("AudioStream.reservation_discard_stop_and_seek")
{
	const Wave wave = Signal(9);
	auto stream = OpenWAV(wave, 5);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(5) == 5);
	Playback playback{ 2, 2 };
	CHECK_FALSE(playback.queueStream(nullptr));
	REQUIRE(playback.queueStream(stream));
	CHECK_FALSE(playback.queueStream(stream));
	CHECK_FALSE(stream->seekFrame(1));
	CHECK_FALSE(stream->setLoop(AudioLoop{}));
	CHECK_FALSE(stream->loop());
	playback.discard();

	const auto id = playback.queueStream(stream, 2, 0.5f);
	REQUIRE(id);
	REQUIRE(playback.queueStop(*id, 4));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{
		0, 0, 0, 0, wave[0].left * 0.5f, wave[0].right * 0.5f, wave[1].left * 0.5f, wave[1].right * 0.5f, 0, 0 });
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->positionFrames() == 2);
	CHECK(stream->bufferedFrames() == 3);
	playback.collect();
	CHECK_FALSE(stream->seekFrame(10));
	CHECK(stream->bufferedFrames() == 3);
	REQUIRE(stream->seekFrame(7));
	CHECK(stream->bufferedFrames() == 0);
	CHECK(stream->positionFrames() == 0);
	REQUIRE(stream->prefetch(5) == 2);
	CHECK(stream->status() == Status::End);

	const std::weak_ptr<Stream> weak = stream;
	const auto last = playback.queueStream(stream);
	REQUIRE(last);
	REQUIRE(playback.snapshot(*last));
	CHECK(playback.snapshot(*last)->sourceFrame == 7);
	CHECK(playback.snapshot(*last)->elapsedFrames == 0);
	stream.reset();
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{ wave[7].left, wave[7].right, wave[8].left, wave[8].right, 0, 0 });
	CHECK_FALSE(playback.contains(*last));
	CHECK_FALSE(weak.expired());
	playback.collect();
	CHECK(weak.expired());
	CHECK(playback.snapshot(*last)->state == Playback::VoiceState::Ended);
	CHECK(playback.snapshot(*last)->sourceFrame == 9);
	CHECK(playback.snapshot(*last)->elapsedFrames == 2);
}

TEST_CASE("AudioStream.queue_full_and_teardown_release_reservations")
{
	auto stream = OpenWAV(Signal(1), 3, AudioLoop{});
	REQUIRE(stream);
	auto other = OpenWAV(Signal(3), 3);
	REQUIRE(other);
	{
		Playback playback{ 2, 1 };
		REQUIRE(playback.queueStream(stream));
		CHECK_FALSE(playback.queueStream(other));
		CHECK(other->seekFrame(1));
		playback.submit();
		REQUIRE(stream->prefetch(3) == 3);
		(void) Render<2>(playback);
		REQUIRE(playback.queueStream(other));
		playback.submit();
		CHECK_FALSE(stream->seekFrame(0));
		CHECK_FALSE(other->seekFrame(0));
	}
	CHECK(stream->seekFrame(0));
	CHECK(other->seekFrame(0));
}

namespace
{
	Wave WithRepeats(const Wave& wave, const size_t begin, const size_t end, const size_t repeats)
	{
		Wave result = wave.slice(0, end);
		for (size_t i = 0; i < repeats; ++i)
		{
			result.append(wave.subview(begin, end - begin));
		}
		result.append(wave.subview(end));
		return result;
	}

	void CheckPCM(const std::span<const float> output, const WaveView expected)
	{
		REQUIRE(output.size() == (2 * expected.size()));
		for (size_t i = 0; i < expected.size(); ++i)
		{
			if ((not (std::abs(output[2 * i] - expected[i].left) < 1e-6f))
				|| (not (std::abs(output[2 * i + 1] - expected[i].right) < 1e-6f)))
			{
				CAPTURE(i, output[2 * i], output[2 * i + 1], expected[i]);
				FAIL("Stream output differs from offline PCM");
			}
		}
	}

	// 先読みの補充量と合成ブロックの境界をずらして比較する。
	void CheckOutput(Playback& playback, const std::shared_ptr<Stream>& stream, const WaveView expected)
	{
		constexpr uint32 Chunks[] = { 1, 127, 64, 257, 3, 251 };
		Array<float> output(2 * expected.size());
		size_t pos = 0;
		size_t block = 0;
		while (pos < expected.size())
		{
			const auto n = static_cast<uint32>(Min<size_t>(Chunks[block++ % std::size(Chunks)], (expected.size() - pos)));
			(void) stream->prefetch(317);
			REQUIRE(stream->bufferedFrames() >= n);
			playback.render(output.data() + 2 * pos, n);
			pos += n;
		}
		CHECK(stream->positionFrames() == expected.size());
		CHECK(stream->underrunFrames() == 0);
		CheckPCM(output, expected);
	}

	void CheckAgainstWave(const std::shared_ptr<Stream>& stream, const WaveView expected, const bool loop = false)
	{
		Playback playback{ 1, 2 };
		const auto id = playback.queueStream(stream);
		REQUIRE(id);
		if (loop)
		{
			REQUIRE(playback.queueStop(*id, expected.size()));
		}
		playback.submit();
		CheckOutput(playback, stream, expected);
		CHECK(stream->status() == (loop ? Status::Data : Status::End));
		CHECK_FALSE(playback.contains(*id));
	}
}

TEST_CASE("AudioStream.synchronized_mixed_formats_after_seek_and_reuse")
{
	constexpr std::array Formats{ AudioFormat::WAV, AudioFormat::AIFF, AudioFormat::FLAC,
		AudioFormat::OggVorbis, AudioFormat::Opus, AudioFormat::MP3 };
	constexpr uint32 TrackCount = static_cast<uint32>(Formats.size());
	constexpr size_t Frames = (6 * 1'152);
	constexpr uint32 Capacity = 317, Block = 257;
	constexpr float Gain = 0.125f;
	std::array<Playback::Track, Formats.size()> tracks{};
	Wave mixed{ Frames, Arg::sampleRate = 48'000 };
	for (size_t i = 0; i < tracks.size(); ++i)
	{
		const auto format = Formats[i];
		CAPTURE(format);
		// 各声で波形をずらし、非可逆圧縮も含めて全復号した PCM の和と比較する。
		Blob bytes = ((format == AudioFormat::MP3) ? Test::MakeMP3Signal(Frames / 1'152)
			: Signal(Frames + i).slice(i).encode(format));
		const Wave pcm = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(pcm.size() == Frames);
		for (size_t frame = 0; frame < Frames; ++frame)
		{
			mixed[frame] += (pcm[frame] * Gain);
		}
		tracks[i].gain = Gain;
		tracks[i].stream = Stream::Open(std::make_unique<MemoryReader>(std::move(bytes)), format, Capacity);
		REQUIRE(tracks[i].stream);
	}

	Playback playback{ TrackCount, (TrackCount + 1) };
	std::array<Playback::VoiceID, Formats.size()> ids{};
	// 先読みを残して全員を停止し、同じ復号器と再生枠で前の位置に戻る。
	for (const size_t first : { 4'079, 1'121 })
	{
		CAPTURE(first);
		for (size_t i = 0; i < tracks.size(); ++i)
		{
			CAPTURE(Formats[i]);
			REQUIRE(tracks[i].stream->seekFrame(first));
			REQUIRE(tracks[i].stream->prefetch(Capacity) == Capacity);
		}
		const uint64 start = playback.positionFrames();
		REQUIRE(playback.queueSynchronized(tracks, start, ids));
		REQUIRE(playback.queueStopGroup(ids.front(), start + Block));
		playback.submit();
		CheckPCM(Render<Block>(playback), mixed.subview(first, Block));
		for (size_t i = 0; i < ids.size(); ++i)
		{
			CAPTURE(Formats[i]);
			const auto snapshot = playback.snapshot(ids[i]);
			REQUIRE(snapshot);
			CHECK(snapshot->state == Playback::VoiceState::Stopped);
			CHECK(snapshot->elapsedFrames == Block);
			CHECK(snapshot->sourceFrame == (first + Block));
			CHECK(tracks[i].stream->underrunFrames() == 0);
		}
		playback.collect();
	}
}

TEST_CASE("AudioStream.source_frame_loop_with_intro_and_outro")
{
	// 秒に変換してから切り捨てると 1 フレーム手前に戻り得る始点。
	for (const uint32 rate : { 44'100u, 48'000u })
	{
		const size_t first = ((rate == 44'100) ? 1001 : 1565);
		const Wave source = Signal(7501, rate);
		for (const size_t length : { 1, 257, 4096, 4097 })
		{
			CAPTURE(rate, length);
			const size_t end = (first + length);
			auto stream = OpenWAV(source, 317, AudioLoop{ first, end, 3 });
			REQUIRE(stream);
			const Wave joined = WithRepeats(source, first, end, 3);
			const Wave expected = WaveProcessing::Resample(joined, 48'000);
			CheckAgainstWave(stream, expected);
			CHECK(stream->sourcePositionFrames() == source.size());
		}
	}

	const Blob aiff = Signal(1901).encodeAIFF();
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ aiff.data(), aiff.size() });
	REQUIRE(decoded.size() == 1901);
	for (const uint64 repeats : { 0, 1, 3 })
	{
		auto stream = Stream::Open(std::make_unique<MemoryViewReader>(aiff.data(), aiff.size()),
			AudioFormat::AIFF, 317, AudioLoop{ 1565, none, repeats });
		REQUIRE(stream);
		const Wave expected = WithRepeats(decoded, 1565, decoded.size(), repeats);
		CheckAgainstWave(stream, expected);
	}
}

TEST_CASE("AudioStream.wave_reader_owns_source_and_resamples_after_repeats")
{
	for (const size_t length : { 1, 257, 4097 })
	{
		CAPTURE(length);
		constexpr size_t First = 1001;
		auto source = std::make_shared<Wave>(Signal(7123, 44'100));
		const std::weak_ptr<const Wave> held = source;
		auto stream = Stream::FromWave(source, 317, AudioLoop{ First, (First + length), 3 });
		REQUIRE(stream);
		const Wave expected = WaveProcessing::Resample(WithRepeats(*source, First, (First + length), 3), 48'000);
		const Wave outro = WaveProcessing::Resample(source->subview(First + length), 48'000);
		source.reset();
		REQUIRE_FALSE(held.expired());
		CHECK(stream->sourceSampleRate() == 44'100);
		CHECK(stream->sourceFrameCount() == 7123);
		CheckAgainstWave(stream, expected);
		CHECK(stream->sourcePositionFrames() == 7123);
		REQUIRE(stream->seekFrame(First + length));
		CHECK(stream->sourcePositionFrames() == (First + length));
		CheckAgainstWave(stream, outro);
		stream.reset();
		CHECK(held.expired());
	}
}

TEST_CASE("AudioStream.resampled_loop_has_no_cumulative_rounding_error")
{
	// 1,000 フレームごとに 1,088 に丸めると 147 周で 64 フレーム短くなる。
	const auto source = std::make_shared<const Wave>(Signal(1'000, 44'100));
	const Wave expected = WaveProcessing::Resample(WithRepeats(*source, 0, 1'000, 146), 48'000);
	REQUIRE(expected.size() == 160'000);
	const AudioLoop loop{ 0, none, 146 };
	for (const auto& input : { Stream::FromWave(source, 317, loop), OpenWAV(*source, 317, loop) })
	{
		REQUIRE(input);
		CheckAgainstWave(input, expected);
		CHECK(input->sourcePositionFrames() == 1'000);
	}
}

TEST_CASE("AudioStream.loop_change_discards_prepared_pcm_and_defers_io")
{
	const Wave source = Signal(1201);
	const Blob bytes = source.encodeWAV(WAVSaveFormat::Float32Stereo);
	auto reader = std::make_unique<SeekFailureReader>(bytes.data(), bytes.size());
	auto* const input = reader.get();
	const auto stream = Stream::Open(std::move(reader), AudioFormat::WAV, 317, AudioLoop{ 3, 5 });
	REQUIRE(stream);
	REQUIRE(stream->prefetch(317) == 317);
	REQUIRE_FALSE(stream->setLoop(AudioLoop{ 1200, 1200 }));
	CHECK(stream->bufferedFrames() == 317);
	REQUIRE(stream->loop());
	CHECK(stream->loop()->begin == 3);
	CHECK(stream->loop()->end == 5);
	CHECK_FALSE(stream->loop()->repeats);

	input->fail = true;
	REQUIRE(stream->setLoop(AudioLoop{ 1001, none, 2 }));
	CHECK(stream->bufferedFrames() == 0);
	CHECK_FALSE(stream->startupStatus(1));
	CHECK(stream->sourcePositionFrames() == 0);
	REQUIRE(stream->loop());
	CHECK_FALSE(stream->loop()->end);
	CHECK(stream->loop()->repeats == 2);
	input->fail = false;
	REQUIRE(stream->prefetch(317) == 317);
	const Wave expected = WithRepeats(source, 1001, source.size(), 2);
	CheckAgainstWave(stream, expected);

	REQUIRE(stream->setLoop(none));
	CHECK_FALSE(stream->loop());
	CHECK(stream->sourcePositionFrames() == 0);
	REQUIRE(stream->seekFrame(1001));
	CheckAgainstWave(stream, source.subview(1001));
}

TEST_CASE("AudioStream.vorbis_loop_change_replaces_checkpoint_and_history")
{
	const Blob bytes = Signal(10591, 44'100).encodeOggVorbis();
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == 10591);
	const auto stream = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()),
		AudioFormat::OggVorbis, 317, AudioLoop{ 7001, 9013, 1 });
	REQUIRE(stream);
	const Wave initial = WaveProcessing::Resample(WithRepeats(decoded, 7001, 9013, 1), 48'000);
	CheckAgainstWave(stream, initial);
	REQUIRE(stream->setLoop(AudioLoop{ 1001, 6001, 2 }));
	REQUIRE(stream->prefetch(317) == 317);
	const Wave changed = WaveProcessing::Resample(WithRepeats(decoded, 1001, 6001, 2), 48'000);
	CheckAgainstWave(stream, changed);
}

TEST_CASE("AudioStream.reconfigured_loop_prepares_first_return")
{
	class CountingReader final : public MemoryViewReader
	{
	public:

		using MemoryViewReader::MemoryViewReader;
		using MemoryViewReader::read;

		int64 read(void* dst, const int64 count) override
		{
			const int64 n = MemoryViewReader::read(dst, count);
			bytesRead += n;
			return n;
		}

		int64 bytesRead = 0;
	};

	constexpr size_t Frames = 288'000;
	const auto check = [&](const Blob& bytes, const AudioFormat format)
	{
		constexpr size_t First = 270'123;
		constexpr size_t End = 285'123;
		constexpr size_t Target = (End - 37);
		const AudioLoop loop{ First, End, 2 };
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded.size() == Frames);
		const Wave expected = WithRepeats(decoded, First, End, 2);

		// アウトロへ進むだけなら先頭まで戻らない。後退時に用意した状態は次のシークで使う。
		{
			auto reader = std::make_unique<CountingReader>(bytes.data(), bytes.size());
			auto* const input = reader.get();
			const auto stream = Stream::Open(std::move(reader), format, 317);
			REQUIRE(stream);
			REQUIRE(stream->seekFrame(First + 6'000));
			REQUIRE(stream->setLoop(loop));
			input->bytesRead = 0;
			REQUIRE(stream->seekFrame(Frames));
			CHECK(input->bytesRead < (bytes.ssize() / 2));
			REQUIRE(stream->seekFrame(End));
			input->bytesRead = 0;
			REQUIRE(stream->seekFrame(Target));
			CHECK(input->bytesRead < (bytes.ssize() / 2));
			CheckAgainstWave(stream, expected.subview(Target));
		}

		// 始点直前で止めた場合も、その位置を含むパケットは既に復号済みになり得る。
		for (const size_t position : { (First - 1), (First + 6'000) })
		{
			CAPTURE(position);
			auto reader = std::make_unique<CountingReader>(bytes.data(), bytes.size());
			auto* const input = reader.get();
			const auto stream = Stream::Open(std::move(reader), format, 317);
			REQUIRE(stream);
			REQUIRE(stream->seekFrame(position));

			for (const bool reapply : { false, true })
			{
				CAPTURE(reapply);
				if (reapply)
				{
					REQUIRE(stream->seekFrame(First + 6'000));
					REQUIRE(stream->prefetch(317) == 317);
				}
				// 前方へのシーク中に復帰に必要な履歴を用意する。
				input->bytesRead = 0;
				REQUIRE(stream->setLoop(loop));
				CHECK(input->bytesRead == 0);
				REQUIRE(stream->seekFrame(Target));
				if (reapply)
				{
					// 同じ始点の再指定ならシーク時にもイントロを読み直さない。
					CHECK(input->bytesRead < (bytes.ssize() / 2));
				}

				// 最初の補充で折り返す。長いイントロの再読込を検出し、2 周とアウトロの PCM を照合する。
				input->bytesRead = 0;
				REQUIRE(stream->prefetch(317) == 317);
				CHECK(input->bytesRead < (bytes.ssize() / 2));
				CheckAgainstWave(stream, expected.subview(Target));
				CHECK(stream->sourcePositionFrames() == Frames);
			}
		}
	};

	SECTION("Ogg Vorbis")
	{
		check(Signal(Frames).encodeOggVorbis(), AudioFormat::OggVorbis);
	}
	SECTION("Ogg Opus")
	{
		check(Signal(Frames).encodeOpus(), AudioFormat::Opus);
	}
	SECTION("MP3")
	{
		check(Test::MakeMP3Signal(Frames / 1'152), AudioFormat::MP3);
	}
}

TEST_CASE("AudioStream.source_position_through_resampled_vorbis_loops")
{
	// イントロ 147、終端までの 294 フレームを計 3 回。全長には反復とレート変換を含めない。
	const Blob bytes = Signal(441, 44'100).encodeOggVorbis();
	const auto stream = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()),
		AudioFormat::OggVorbis, 1200, AudioLoop{ 147, none, 2 });
	REQUIRE(stream);
	CHECK(stream->sourceSampleRate() == 44'100);
	CHECK(stream->sourceFrameCount() == 441);
	REQUIRE(stream->prefetch(1200) == 1120);
	REQUIRE(stream->status() == Status::End);
	CHECK(stream->sourcePositionFrames() == 0);

	Playback playback{ 1, 3 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	REQUIRE(playback.queuePause(*id, 159));
	REQUIRE(playback.queueResume(*id, 161));
	playback.submit();
	(void) Render<159>(playback);
	const auto paused = playback.snapshot(*id);
	REQUIRE(paused);
	CHECK(paused->state == Playback::VoiceState::Paused);
	CHECK(paused->elapsedFrames == 159);
	CHECK(paused->sourceFrame == 146);
	CHECK(paused->sourceSampleRate == 44'100);
	CHECK(Render<2>(playback) == std::array<float, 4>{});
	CHECK(stream->sourcePositionFrames() == 146);
	(void) Render<1>(playback);
	CHECK(stream->sourcePositionFrames() == 147);
	for (uint32 i = 0; i < 3; ++i)
	{
		(void) Render<319>(playback);
		CHECK(stream->sourcePositionFrames() == 440);
		(void) Render<1>(playback);
		CHECK(stream->sourcePositionFrames() == ((i < 2) ? 147 : 441));
	}
	CHECK(stream->positionFrames() == 1120);
	const auto ended = playback.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == Playback::VoiceState::Ended);
	CHECK(ended->elapsedFrames == 1120);
	CHECK(ended->sourceFrame == 441);
	CHECK(playback.positionFrames() == 1122);

	// 1.5 倍速では 48 kHz の端数を含めて 44.1 kHz の位置へ戻す。
	playback.collect();
	REQUIRE(stream->seekFrame(0));
	REQUIRE(stream->prefetch(1200) == 1120);
	const auto fast = playback.queueStream(stream, 0, 1, { .speed = 1.5f });
	REQUIRE(fast);
	playback.submit();
	(void) Render<1>(playback);
	CHECK(stream->positionFrames() == 1);
	CHECK(playback.snapshot(*fast)->sourceFrame == 1);
	(void) Render<319>(playback);
	CHECK(playback.snapshot(*fast)->sourceFrame == 147);
	(void) Render<427>(playback);
	const auto final = playback.snapshot(*fast);
	REQUIRE(final);
	CHECK(final->state == Playback::VoiceState::Ended);
	CHECK(final->elapsedFrames == 747);
	CHECK(final->sourceFrame == 441);
	CHECK(stream->positionFrames() == 1120);
	CHECK(stream->sourceFrameCount() == 441);
}

TEST_CASE("AudioStream.source_position_after_seek_and_rounded_end")
{
	// 96 kHz の 7 フレームを 4 フレームへ、44.1 kHz の 2 フレームを 2 フレームへ変換。
	// 最後の位置は逆換算した 8 / 1 ではなく、それぞれ実際の原音末尾になる。
	for (const uint32 rate : { 96'000u, 44'100u })
	{
		const uint32 count = ((rate == 96'000) ? 7 : 2);
		const uint32 frames = ((rate == 96'000) ? 4 : 2);
		const auto stream = OpenWAV(Signal(1234 + count, rate), 10);
		REQUIRE(stream);
		REQUIRE(stream->seekFrame(1234));
		REQUIRE(stream->prefetch(10) == frames);
		CHECK(stream->sourcePositionFrames() == 1234);
		Playback playback{ 1, 1 };
		REQUIRE(playback.queueStream(stream));
		playback.submit();
		(void) Render<1>(playback);
		CHECK(stream->sourcePositionFrames() == (1234 + rate / 48'000));
		(void) Render<4>(playback);
		CHECK(stream->sourcePositionFrames() == (1234 + count));
	}

	// 1 原音フレームでも出力は最低 1 フレーム。低速再生でその途中を報告しても末尾を越えない。
	const auto stream = Stream::FromWave(std::make_shared<Wave>(Signal(1, 384'000)), 4);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(4) == 1);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream, 0, 1, { .speed = 0.25f });
	REQUIRE(id);
	playback.submit();
	(void) Render<3>(playback);
	REQUIRE(playback.contains(*id));
	CHECK(playback.snapshot(*id)->sourceFrame == 1);
	(void) Render<1>(playback);
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Ended);
	CHECK(playback.snapshot(*id)->sourceFrame == 1);
}

TEST_CASE("AudioStream.exit_preserves_prefetched_pcm_and_seek_restarts_loop")
{
	const Wave source = Signal(7);
	auto stream = OpenWAV(source, 9, AudioLoop{ 2, 5 });
	REQUIRE(stream);
	REQUIRE(stream->prefetch(9) == 9);
	Playback playback{ 1, 2 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	REQUIRE(playback.queueExitLoop(*id));
	playback.submit();

	// 先読み済みの 0 1 2 3 4 2 3 4 2 に続き、解除後は 3 4 5 6。
	const auto first = Render<4>(playback);
	REQUIRE(stream->prefetch(4) == 4);
	CHECK(stream->status() == Status::End);
	CHECK(stream->sourcePositionFrames() == 4);
	std::array<float, 18> last{};
	playback.render(last.data(), 4);
	CHECK(stream->sourcePositionFrames() == 2);
	playback.render(last.data() + 8, 3);
	CHECK(stream->sourcePositionFrames() == 5);
	playback.render(last.data() + 14, 2);
	CHECK(stream->sourcePositionFrames() == 7);
	CHECK_FALSE(playback.contains(*id));
	const Wave expected = WithRepeats(source, 2, 5, 2);
	for (size_t i = 0; i < expected.size(); ++i)
	{
		const float* const sample = ((i < 4) ? (first.data() + 2 * i) : (last.data() + 2 * (i - 4)));
		CHECK(sample[0] == expected[i].left);
		CHECK(sample[1] == expected[i].right);
	}

	playback.collect();
	REQUIRE(stream->seekFrame(3));
	REQUIRE(stream->prefetch(5) == 5);
	CHECK(stream->status() == Status::Data);
	CHECK(stream->sourcePositionFrames() == 3);
	stream->requestLoopExit();
	CHECK(stream->prefetch(4) == 2);
	CHECK(stream->status() == Status::End);
	REQUIRE(stream->seekFrame(5));
	CHECK(stream->prefetch(9) == 2);
	CHECK(stream->status() == Status::End);
	CHECK(stream->sourcePositionFrames() == 5);
}

TEST_CASE("AudioStream.reject_invalid_loop_ranges")
{
	const Wave source = Signal(17);
	for (const auto format : { AudioFormat::WAV, AudioFormat::AIFF, AudioFormat::FLAC, AudioFormat::OggVorbis, AudioFormat::Opus })
	{
		CAPTURE(format);
		const Blob bytes = source.encode(format);
		REQUIRE(bytes);
		for (const auto loop : { AudioLoop{ 4, 4 }, AudioLoop{ 9, 8 }, AudioLoop{ 2, 18 }, AudioLoop{ 17 } })
		{
			CHECK_FALSE(Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), format, 37, loop));
		}
	}
}

TEST_CASE("AudioStream.exit_keeps_resampler_history_and_pending_frames")
{
	// 735 原音フレームは 48 kHz でちょうど 800 フレーム。フィルタの先読み量に依存せず、
	// 実際の終端から周回数を求め、途中の解除で波形や出力長が変化しないことを確認する。
	const Wave source = Signal(1400, 44'100);
	auto stream = OpenWAV(source, 32'768, AudioLoop{ 265, 1000 });
	REQUIRE(stream);
	REQUIRE(stream->prefetch(8192) == 8192);
	stream->requestLoopExit();
	(void) stream->prefetch(stream->capacity());
	REQUIRE(stream->status() == Status::End);
	const size_t base = WaveProcessing::Resample(source, 48'000).size();
	REQUIRE(stream->bufferedFrames() > base);
	const size_t extra = (stream->bufferedFrames() - base);
	REQUIRE(extra % 800 == 0);
	const Wave joined = WithRepeats(source, 265, 1000, extra / 800);
	const Wave expected = WaveProcessing::Resample(joined, 48'000);
	CheckAgainstWave(stream, expected);
}

TEST_CASE("AudioStream.resample_and_seek_discard_history")
{
	const Wave wave = Signal(8193, 44'100);
	auto stream = OpenWAV(wave, 317);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(173) == 173);
	REQUIRE(stream->seekFrame(1234));
	const Wave suffix = WaveProcessing::Resample(wave.subview(1234), 48'000);
	CheckAgainstWave(stream, suffix);
	REQUIRE(stream->seekFrame(0));
	const Wave whole = WaveProcessing::Resample(wave, 48'000);
	CheckAgainstWave(stream, whole);

	const Blob bytes = wave.encodeAIFF();
	auto aiff = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), AudioFormat::AIFF, 317);
	REQUIRE(aiff);
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == wave.size());
	const Wave expected = WaveProcessing::Resample(decoded, 48'000);
	CheckAgainstWave(aiff, expected);
}

TEST_CASE("AudioStream.live_seek_resampled_vorbis")
{
	const Blob bytes = Signal(8193, 44'100).encodeOggVorbis();
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == 8193);
	const auto stream = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), AudioFormat::OggVorbis, 9000);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(9000) > 0);
	REQUIRE(stream->status() == Status::End);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();
	(void) Render<257>(playback);

	// 先読みは終端まで完了済み。シーク中は残りの PCM を使わず、補充後は原音から変換し直す。
	REQUIRE(playback.queueSeek(*id, 1001));
	playback.submit();
	CHECK(Render<3>(playback) == std::array<float, 6>{});
	REQUIRE(playback.snapshot(*id));
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Seeking);
	CHECK(playback.snapshot(*id)->sourceFrame == 1001);
	CHECK(playback.snapshot(*id)->elapsedFrames == 257);
	CHECK(stream->underrunFrames() == 0);
	const Wave suffix = WaveProcessing::Resample(decoded.subview(1001), 48'000);
	CheckOutput(playback, stream, suffix);
	const auto ended = playback.snapshot(*id);
	REQUIRE(ended);
	CHECK(ended->state == Playback::VoiceState::Ended);
	CHECK(ended->elapsedFrames == (257 + suffix.size()));
	CHECK(ended->sourceFrame == decoded.size());
}

namespace
{
	void CheckLiveSeekWithLoop(const Blob& bytes, const AudioFormat format, const Wave& decoded,
		const size_t first, const size_t end, const size_t target)
	{
		const auto stream = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()),
			format, 317, AudioLoop{ first, end, 2 });
		REQUIRE(stream);
		CHECK(stream->sourceFrameCount() == decoded.size());
		CHECK_FALSE(stream->seekFrame(decoded.size() + 1));
		REQUIRE(stream->prefetch(317) == 317);
		Playback playback{ 1, 1 };
		const auto id = playback.queueStream(stream);
		REQUIRE(id);
		playback.submit();
		(void) Render<31>(playback);

		REQUIRE(playback.queueSeek(*id, target));
		playback.submit();
		CHECK(Render<1>(playback) == std::array<float, 2>{});
		const auto seeking = playback.snapshot(*id);
		REQUIRE(seeking);
		CHECK(seeking->state == Playback::VoiceState::Seeking);
		CHECK(seeking->sourceFrame == target);
		const Wave joined = WithRepeats(decoded, first, end, 2);
		const Wave expected = WaveProcessing::Resample(joined.subview(target), 48'000);
		CheckOutput(playback, stream, expected);
		const auto ended = playback.snapshot(*id);
		REQUIRE(ended);
		CHECK(ended->state == Playback::VoiceState::Ended);
		CHECK(ended->sourceFrame == decoded.size());
		CHECK(ended->elapsedFrames == (31 + expected.size()));
	}
}

TEST_CASE("AudioStream.deep_vorbis_seek_retains_loop_and_outro")
{
	constexpr size_t Frames = 352'817;
	constexpr size_t First = 340'123;
	constexpr size_t End = 350'117;
	constexpr size_t Target = (End - 37);
	const Blob bytes = Signal(Frames, 44'100).encodeOggVorbis();
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == Frames);
	// 長いイントロとループ始点を飛び越し、折り返し直前へ移動する。ループは PCM キャッシュより長い。
	CheckLiveSeekWithLoop(bytes, AudioFormat::OggVorbis, decoded, First, End, Target);
}

TEST_CASE("AudioStream.opus_live_seek_retains_loop_and_outro")
{
	const Blob bytes = Signal(96'017).encodeOpus();
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == 96'017);
	constexpr size_t First = 80'123;
	// ループ直前へシークし、1 フレーム、キャッシュより長い区間、末尾までの区間で前後の PCM を比較する。
	for (const size_t end : { 80'124, 95'123, 96'017 })
	{
		CAPTURE(end);
		CheckLiveSeekWithLoop(bytes, AudioFormat::Opus, decoded, First, end, (First - 1'001));
	}
}

TEST_CASE("AudioStream.mp3_loop_with_trailing_zero_padding")
{
	for (const bool known : { false, true })
	{
		CAPTURE(known);
		Blob bytes = Test::MakeMP3Signal(16, known);
		const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(decoded.size() == (16 * 1'152));
		bytes.resize(bytes.size() + 1);
		const auto stream = Stream::Open(std::make_unique<MemoryReader>(std::move(bytes)), AudioFormat::MP3, 317, AudioLoop{});
		REQUIRE(stream);
		CHECK(stream->sourceFrameCount() == decoded.size());
		const Wave expected = WithRepeats(decoded, 0, decoded.size(), 2);
		CheckAgainstWave(stream, expected, true);
	}
}

TEST_CASE("AudioStream.mp3_live_seek_retains_loop_and_outro")
{
	constexpr size_t First = 80'123;
	const Blob bytes = Test::MakeMP3Signal(84, false);
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == (84 * 1'152));
	// ループ始点を飛び越してから折り返す。パケット途中の 1 フレーム、長区間と末尾までを確認する。
	const size_t ends[] = { (First + 1), 95'123, decoded.size() };
	for (const size_t end : ends)
	{
		CAPTURE(end);
		CheckLiveSeekWithLoop(bytes, AudioFormat::MP3, decoded, First, end, (end - 1));
	}
}

TEST_CASE("AudioStream.live_seek_paused_then_restart_loop")
{
	const Wave wave = Signal(7);
	const auto stream = OpenWAV(wave, 8, AudioLoop{ 1, 4 });
	REQUIRE(stream);
	REQUIRE(stream->prefetch(8) == 8);
	Playback playback{ 1, 4 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	REQUIRE(playback.queuePause(*id, 2));
	playback.submit();
	(void) Render<3>(playback);
	REQUIRE(stream->prefetch(2) == 2);

	// 同じバッチでシークの後に出したループ解除を、復号側での初期化で失わない。
	REQUIRE(playback.queueMute(*id, true));
	REQUIRE(playback.queueSeek(*id, 3));
	REQUIRE(playback.queueExitLoop(*id));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	REQUIRE(playback.snapshot(*id));
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Seeking);
	REQUIRE(stream->prefetch(8) == 4);
	CHECK(stream->status() == Status::End);
	CHECK(Render<2>(playback) == std::array<float, 4>{});
	const auto paused = playback.snapshot(*id);
	REQUIRE(paused);
	CHECK(paused->state == Playback::VoiceState::Paused);
	CHECK(paused->muted);
	CHECK(paused->sourceFrame == 3);
	CHECK(paused->elapsedFrames == 2);

	REQUIRE(playback.queueRestart(*id));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	CHECK(playback.snapshot(*id)->muted);
	REQUIRE(stream->prefetch(8) == 8);
	REQUIRE(playback.queueMute(*id, false));
	playback.submit();
	CHECK(Render<5>(playback) == std::array<float, 10>{ wave[0].left, wave[0].right, wave[1].left, wave[1].right,
		wave[2].left, wave[2].right, wave[3].left, wave[3].right, wave[1].left, wave[1].right });
	const auto restarted = playback.snapshot(*id);
	REQUIRE(restarted);
	CHECK(restarted->state == Playback::VoiceState::Playing);
	CHECK(restarted->elapsedFrames == 5);
	CHECK(restarted->sourceFrame == 2);
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioStream.live_seek_replaces_pending_target_and_expires_pause")
{
	const Wave wave = Signal(9);
	const auto stream = OpenWAV(wave, 4);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(4) == 4);
	Playback playback{ 1, 5 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	REQUIRE(playback.queueSeek(*id, 6));
	REQUIRE(playback.queueSeek(*id, 4));
	REQUIRE(playback.queuePause(*id, 1));
	REQUIRE(playback.queueResume(*id, 2));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Seeking);
	CHECK(Render<1>(playback) == std::array<float, 2>{});

	// シーク中に終了した一時停止区間は、次の予約を妨げない。
	REQUIRE(playback.queuePause(*id, 3));
	REQUIRE(playback.queueStop(*id, 5));
	playback.submit();
	REQUIRE(stream->prefetch(4) == 4);
	CHECK(Render<3>(playback) == std::array<float, 6>{ wave[4].left, wave[4].right, 0, 0, 0, 0 });
	const auto stopped = playback.snapshot(*id);
	REQUIRE(stopped);
	CHECK(stopped->state == Playback::VoiceState::Stopped);
	CHECK(stopped->sourceFrame == 5);
	CHECK(stopped->elapsedFrames == 1);
	CHECK(playback.rejectedCommands() == 0);
}

TEST_CASE("AudioStream.live_seek_to_end_of_implicit_loop")
{
	const Wave wave = Signal(257);
	for (const auto format : { AudioFormat::WAV, AudioFormat::AIFF, AudioFormat::FLAC, AudioFormat::OggVorbis, AudioFormat::Opus })
	{
		CAPTURE(format);
		const Blob bytes = wave.encode(format);
		const auto stream = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), format, 8, AudioLoop{ 3 });
		REQUIRE(stream);
		CHECK(stream->sourceFrameCount() == wave.size());
		REQUIRE(stream->prefetch(8) == 8);
		CHECK_FALSE(stream->seekFrame(wave.size() + 1));
		CHECK(stream->bufferedFrames() == 8);
		CHECK(stream->status() == Status::Data);
		Playback playback{ 1, 1 };
		const auto id = playback.queueStream(stream);
		REQUIRE(id);
		playback.submit();
		(void) Render<1>(playback);
		CHECK_FALSE(playback.queueSeek(*id, wave.size() + 1));
		CHECK_FALSE(playback.hasPending());
		REQUIRE(playback.queueSeek(*id, wave.size()));
		playback.submit();
		CHECK(Render<1>(playback) == std::array<float, 2>{});
		CHECK(stream->prefetch(8) == 0);
		CHECK(stream->status() == Status::End);
		CHECK(Render<1>(playback) == std::array<float, 2>{});
		const auto ended = playback.snapshot(*id);
		REQUIRE(ended);
		CHECK(ended->state == Playback::VoiceState::Ended);
		CHECK(ended->sourceFrame == wave.size());
		CHECK(ended->elapsedFrames == 1);
	}
}

TEST_CASE("AudioStream.live_seek_drains_pcm_published_before_error")
{
	const Wave wave = Signal(7);
	const Blob bytes = wave.encodeWAV(WAVSaveFormat::Float32Stereo);
	const auto stream = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 4);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(4) == 4);
	Playback playback{ 1, 2 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	REQUIRE(playback.queueSeek(*id, 3));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});

	// 開始しきい値を持たない低レベルのストリームは、移動先で公開した分だけを合成する。
	REQUIRE(stream->prefetch(2) == 2);
	CHECK(stream->prefetch(2) == 0);
	REQUIRE(stream->status() == Status::Error);
	CHECK(Render<3>(playback) == std::array<float, 6>{ wave[3].left, wave[3].right, wave[4].left, wave[4].right, 0, 0 });
	const auto failed = playback.snapshot(*id);
	REQUIRE(failed);
	CHECK(failed->state == Playback::VoiceState::Failed);
	CHECK(failed->sourceFrame == 5);
	CHECK(failed->elapsedFrames == 2);
	CHECK(stream->underrunFrames() == 0);
}

TEST_CASE("AudioStream.failed_live_vorbis_rewind_discards_buffer")
{
	const Blob bytes = Signal(257).encodeOggVorbis();
	auto reader = std::make_unique<SeekFailureReader>(bytes.data(), bytes.size());
	auto* const input = reader.get();
	const auto stream = Stream::Open(std::move(reader), AudioFormat::OggVorbis, 8);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(8) == 8);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();
	(void) Render<2>(playback);
	// 全長の範囲内でも、実際の読み戻しに失敗した場合は移動前の PCM を再生しない。
	input->fail = true;
	REQUIRE(playback.queueSeek(*id, 0));
	playback.submit();
	CHECK(Render<1>(playback) == std::array<float, 2>{});
	CHECK(stream->prefetch(8) == 0);
	CHECK(stream->status() == Status::Error);
	CHECK(stream->bufferedFrames() == 0);
	CHECK(Render<8>(playback) == std::array<float, 16>{});
	CHECK_FALSE(playback.contains(*id));
	REQUIRE(playback.snapshot(*id));
	CHECK(playback.snapshot(*id)->state == Playback::VoiceState::Failed);
	CHECK(playback.snapshot(*id)->elapsedFrames == 2);
}

TEST_CASE("AudioStream.loop_preserves_fractional_position")
{
	const Wave wave = Signal(1'000, 44'100);
	auto stream = OpenWAV(wave, 317, AudioLoop{});
	REQUIRE(stream);

	// 147 周で 160,000 フレーム。参照波形には変換フィルタ用に後続の周回も含める。
	Wave joined{ Arg::sampleRate = wave.sampleRate() };
	for (size_t i = 0; i < 155; ++i)
	{
		joined.append(wave);
	}
	const Wave reference = WaveProcessing::Resample(joined, 48'000);
	REQUIRE(reference.size() > 160'000);
	CheckAgainstWave(stream, reference.subview(0, 160'000), true);
	CHECK(stream->sourcePositionFrames() == 0);
}

TEST_CASE("AudioStream.vorbis_end_rewind_and_continuous_loop")
{
	const Blob bytes = Signal(8193, 44'100).encodeOggVorbis();
	const auto open = [&](const Optional<AudioLoop> loop)
	{
		return Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()), AudioFormat::OggVorbis, 317, loop);
	};
	Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == 8193);
	const Wave expected = WaveProcessing::Resample(decoded, 48'000);
	auto single = open(none);
	REQUIRE(single);
	CheckAgainstWave(single, expected);
	REQUIRE(single->seekFrame(1001));
	const Wave suffix = WaveProcessing::Resample(decoded.subview(1001), 48'000);
	CheckAgainstWave(single, suffix);
	REQUIRE(single->seekFrame(0));
	CheckAgainstWave(single, expected);

	auto loop = open(AudioLoop{});
	REQUIRE(loop);
	decoded.append(decoded);
	decoded.append(decoded);
	const Wave reference = WaveProcessing::Resample(decoded, 48'000);
	REQUIRE(reference.size() > 26'000);
	CheckAgainstWave(loop, reference.subview(0, 26'000), true);
}

TEST_CASE("AudioStream.flac_seek_and_loop_match_repeated_decoded_pcm")
{
	const Blob bytes = Signal(32'017, 44'100).encodeFLAC();
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == 32'017);
	constexpr size_t First = 8'175;
	// 1 フレーム、ブロック境界をまたぐ短い区間、キャッシュより長い区間、原音末尾。
	for (const size_t end : { 8'176, 8'213, 17'003, 32'017 })
	{
		CAPTURE(end);
		auto stream = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()),
			AudioFormat::FLAC, 317, AudioLoop{ First, end, 3 });
		REQUIRE(stream);
		REQUIRE(stream->prefetch(317) == 317);
		REQUIRE(stream->seekFrame(7'001));
		const Wave joined = WithRepeats(decoded, First, end, 3);
		const Wave expected = WaveProcessing::Resample(joined.subview(7'001), 48'000);
		CheckAgainstWave(stream, expected);
	}
}

TEST_CASE("AudioStream.vorbis_range_matches_repeated_decoded_pcm")
{
	const Blob bytes = Signal(96'017, 44'100).encodeOggVorbis();
	const Wave decoded = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
	REQUIRE(decoded.size() == 96'017);
	constexpr size_t First = 80'123;
	for (const size_t end : { 80'124, 80'380, 95'123, 96'017 })
	{
		CAPTURE(end);
		auto stream = Stream::Open(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size()),
			AudioFormat::OggVorbis, 317, AudioLoop{ First, end, 3 });
		REQUIRE(stream);
		const Wave joined = WithRepeats(decoded, First, end, 3);
		const Wave expected = WaveProcessing::Resample(joined, 48'000);
		CheckAgainstWave(stream, expected);
	}
}

TEST_CASE("AudioStream.physical_seek_failure_is_terminal")
{
	class ThrowingReader final : public MemoryViewReader
	{
	public:

		using MemoryViewReader::MemoryViewReader;

		int64 setPos(const int64 pos) override
		{
			const int64 result = MemoryViewReader::setPos(pos);
			if (fail)
			{
				throw Error{ U"Injected seek failure" };
			}
			return result;
		}

		bool fail = false;
	};

	const Blob bytes = Signal(16).encodeWAV(WAVSaveFormat::Float32Stereo);
	auto input = std::make_unique<ThrowingReader>(bytes.data(), bytes.size());
	auto* const reader = input.get();
	auto stream = Stream::Open(std::move(input), AudioFormat::WAV, 8);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(2) == 2);
	reader->fail = true;
	CHECK_FALSE(stream->seekFrame(7));
	CHECK(stream->status() == Status::Error);
	CHECK(stream->bufferedFrames() == 2);
	reader->fail = false;
	CHECK_FALSE(stream->seekFrame(0));
	CHECK(stream->prefetch(8) == 0);
}

TEST_CASE("AudioStream.failed_vorbis_loop_rewind")
{
	const Blob bytes = Signal(257).encodeOggVorbis();
	auto reader = std::make_unique<SeekFailureReader>(bytes.data(), bytes.size());
	auto* const input = reader.get();
	auto stream = Stream::Open(std::move(reader), AudioFormat::OggVorbis, 300, AudioLoop{});
	REQUIRE(stream);
	REQUIRE(stream->prefetch(257) == 257);
	CHECK(stream->status() == Status::Data);
	input->fail = true;
	CHECK(stream->prefetch(43) == 0);
	CHECK(stream->status() == Status::Error);
	CHECK(stream->bufferedFrames() == 257);
}

TEST_CASE("AudioStream.concurrent_decode_and_mix")
{
	// 各回の開始時に 1 ブロックを準備し、空きも 1 ブロック以上にする。実行順に依存しない。
	constexpr size_t Blocks = 512;
	constexpr uint32 Frames = 7;
	const Wave source = Signal((Blocks + 1) * Frames);
	auto stream = OpenWAV(source, 17);
	REQUIRE(stream);
	REQUIRE(stream->prefetch(Frames) == Frames);
	Playback playback{ 1, 1 };
	const auto id = playback.queueStream(stream);
	REQUIRE(id);
	playback.submit();

	Array<float> output(source.size() * 2);
	std::barrier phase{ 2 };
	bool complete = true;
	std::jthread producer{ [&, stream]
	{
		for (size_t i = 0; i < Blocks; ++i)
		{
			phase.arrive_and_wait();
			if (stream->prefetch(Frames) != Frames)
			{
				complete = false;
			}
			phase.arrive_and_wait();
		}
	} };
	for (size_t i = 0; i < Blocks; ++i)
	{
		phase.arrive_and_wait();
		playback.render(output.data() + 2 * i * Frames, Frames);
		phase.arrive_and_wait();
	}
	producer.join();
	REQUIRE(complete);
	CHECK(stream->status() == Status::End);
	CHECK(playback.contains(*id));
	playback.render(output.data() + 2 * Blocks * Frames, Frames);
	CHECK_FALSE(playback.contains(*id));
	CHECK(stream->underrunFrames() == 0);
	CHECK(stream->positionFrames() == source.size());
	for (size_t i = 0; i < source.size(); ++i)
	{
		CAPTURE(i);
		REQUIRE(output[2 * i] == source[i].left);
		REQUIRE(output[2 * i + 1] == source[i].right);
	}
}
