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
# include <algorithm>
# include <array>
# include <Siv3D/Audio/AudioMixer.hpp>

namespace
{
	using s3d::detail::AudioLoop;
	using Mixer = s3d::detail::AudioMixer;
	constexpr auto Invalid = Mixer::VoiceID::Invalid;

	static_assert(Mixer::SampleRate == 48'000);

	template <size_t Frames>
	[[nodiscard]]
	std::array<float, (2 * Frames)> Render(Mixer& mixer)
	{
		std::array<float, (2 * Frames)> output;
		output.fill(9.0f);
		mixer.render(output.data(), static_cast<uint32>(Frames));
		return output;
	}
}

TEST_CASE("AudioMixer.silence_and_clock")
{
	Mixer mixer{ 0 };
	const Wave source{ 1 };
	CHECK(mixer.play(source, { 0 }) == Invalid);
	mixer.render(nullptr, 0);
	CHECK(mixer.positionFrames() == 0);

	std::array<float, 8> output;
	output.fill(3.0f);
	mixer.render(output.data() + 1, 3);
	CHECK(output == std::array<float, 8>{ 3, 0, 0, 0, 0, 0, 0, 3 });
	CHECK(mixer.positionFrames() == 3);
	CHECK(mixer.voiceCount() == 0);
}

TEST_CASE("AudioMixer.overlapping_plays_and_individual_stop")
{
	const Wave source{ Array<StereoSampleFloat32>{ { 1, -1 }, { 0.5f, -0.25f }, { -1, 0 } } };
	Mixer mixer{ 2 };
	const auto a = mixer.play(source, { 1 });
	const auto b = mixer.play(source, { 2, 2.0f });
	REQUIRE(a != Invalid);
	REQUIRE(b != Invalid);
	CHECK(a != b);
	REQUIRE(mixer.stop(a, 3));
	mixer.render(nullptr, 0);
	CHECK(mixer.voiceCount() == 2);
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 0, 0, 1, -1, 2.5f, -2.25f });
	CHECK_FALSE(mixer.contains(a));
	CHECK(mixer.contains(b));
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 1, -0.5f, -2, 0, 0, 0 });
	CHECK(mixer.voiceCount() == 0);
	CHECK(mixer.positionFrames() == 6);
}

TEST_CASE("AudioMixer.admission_cancellation_and_reuse")
{
	const Wave source{ Array<StereoSampleFloat32>{ { 0.5f, 1 } } };
	const Wave otherRate{ 1, Arg::sampleRate = 44'100 };
	Mixer mixer{ 1, 12 };
	CHECK(mixer.play(source.subview(1), { 12 }) == Invalid);
	CHECK(mixer.play(otherRate, { 12 }) == Invalid);
	CHECK(mixer.play(source, { 11 }) == Invalid);
	CHECK_FALSE(mixer.contains(Invalid));

	const auto queued = mixer.play(source, { 20 });
	REQUIRE(queued != Invalid);
	CHECK(mixer.play(source, { 12 }) == Invalid);
	CHECK(mixer.contains(queued));
	CHECK_FALSE(mixer.stop(queued, 11));
	REQUIRE(mixer.stop(queued, 20));
	CHECK_FALSE(mixer.contains(queued));

	const auto first = mixer.play(source, { 12 });
	REQUIRE(first != Invalid);
	CHECK_FALSE(mixer.stop(queued, 12));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 0.5f, 1 });
	CHECK_FALSE(mixer.contains(first));

	const auto second = mixer.play(source, { 13, 0.5f, AudioLoop{} });
	REQUIRE(second != Invalid);
	CHECK_FALSE(mixer.setGain(first, 0, 13, 13));
	CHECK_FALSE(mixer.stop(first, 13));
	CHECK(Render<2>(mixer) == std::array<float, 4>{ 0.25f, 0.5f, 0.25f, 0.5f });
	REQUIRE(mixer.stop(second, mixer.positionFrames()));
	CHECK(mixer.voiceCount() == 0);
	CHECK(Render<1>(mixer) == std::array<float, 2>{});
}

TEST_CASE("AudioMixer.loop_subview_and_scheduled_stop")
{
	const Wave source{ Array<StereoSampleFloat32>{ { 0, 9 }, { 1, 0 }, { 0, 1 }, { 9, 0 } } };
	Mixer mixer{ 1 };
	const auto id = mixer.play(source.subview(1, 2), { 2, 1.0f, AudioLoop{} });
	REQUIRE(id != Invalid);
	REQUIRE(mixer.stop(id, 7));
	CHECK(Render<2>(mixer) == std::array<float, 4>{});
	CHECK(mixer.contains(id));
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 1, 0, 0, 1, 1, 0 });
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 0, 1, 1, 0, 0, 0 });
	CHECK_FALSE(mixer.contains(id));
}

TEST_CASE("AudioMixer.exact_loop_frames_and_outro")
{
	// 秒を経由すると 1 フレーム手前に戻り得る位置。後者は 1 フレームだけを繰り返す。
	constexpr size_t End = 1566;
	Wave source{ End + 1 };
	for (size_t i = 0; i < source.size(); ++i)
	{
		source[i].set(static_cast<float>(i + 1), -static_cast<float>(i + 1));
	}
	for (const size_t begin : { 1001u, 1565u })
	{
		CAPTURE(begin);
		Mixer mixer{ 1 };
		const auto id = mixer.play(source, { 0, 1, AudioLoop{ begin, End, 2 } });
		REQUIRE(id != Invalid);
		CHECK(Render<End>(mixer).back() == source[End - 1].right);
		REQUIRE(mixer.contains(id));

		const size_t length = (End - begin);
		Array<float> output(2 * (2 * length + 2));
		mixer.render(output.data(), static_cast<uint32>(2 * length + 2));
		for (size_t i = 0; i < 2 * length; ++i)
		{
			const auto expected = source[begin + i % length];
			if ((output[2 * i] != expected.left) || (output[2 * i + 1] != expected.right))
			{
				CAPTURE(i, output[2 * i], output[2 * i + 1], expected);
				FAIL("Unexpected resident loop frame");
			}
		}
		CHECK(output[4 * length] == source[End].left);
		CHECK(output[4 * length + 1] == source[End].right);
		CHECK(output[4 * length + 2] == 0);
		CHECK(output[4 * length + 3] == 0);
		CHECK_FALSE(mixer.contains(id));
	}
}

TEST_CASE("AudioMixer.loop_range_validation_and_stop")
{
	const Wave source{ Array<StereoSampleFloat32>{ { 1, -1 }, { 2, -2 }, { 3, -3 } } };
	Mixer mixer{ 1 };
	CHECK(mixer.play(source, { 0, 1, AudioLoop{ 1, 1 } }) == Invalid);
	CHECK(mixer.play(source, { 0, 1, AudioLoop{ 2, 1 } }) == Invalid);
	CHECK(mixer.play(source, { 0, 1, AudioLoop{ 2, 4 } }) == Invalid);
	CHECK(mixer.play(source, { 0, 1, AudioLoop{ 3 } }) == Invalid);

	REQUIRE(mixer.play(source, { 0, 1, AudioLoop{ 1, 2, 0 } }) != Invalid);
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 1, -1, 2, -2, 3, -3 });
	// 最後の周回に入っても、予約済みの停止位置は動かさない。
	const auto id = mixer.play(source, { 4, 1, AudioLoop{ 1, 2, 1 } });
	REQUIRE(id != Invalid);
	REQUIRE(mixer.stop(id, 7));
	CHECK(Render<5>(mixer) == std::array<float, 10>{ 0, 0, 1, -1, 2, -2, 2, -2, 0, 0 });
	CHECK_FALSE(mixer.contains(id));
	CHECK_FALSE(mixer.exitLoop(id));
}

TEST_CASE("AudioMixer.exit_loop_mid_pass_and_at_eof")
{
	const Wave source{ Array<StereoSampleFloat32>{ { 1, -1 }, { 2, -2 }, { 3, -3 }, { 4, -4 } } };
	Mixer mixer{ 1 };
	const auto id = mixer.play(source, { 0, 1, AudioLoop{ 1, 3 } });
	REQUIRE(id != Invalid);
	CHECK(Render<4>(mixer) == std::array<float, 8>{ 1, -1, 2, -2, 3, -3, 2, -2 });
	REQUIRE(mixer.exitLoop(id));
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 3, -3, 4, -4, 0, 0 });
	CHECK_FALSE(mixer.contains(id));

	const auto next = mixer.play(source, { 7, 1, AudioLoop{ 2 } });
	REQUIRE(next != Invalid);
	CHECK(Render<6>(mixer) == std::array<float, 12>{ 1, -1, 2, -2, 3, -3, 4, -4, 3, -3, 4, -4 });
	REQUIRE(mixer.exitLoop(next));
	CHECK_FALSE(mixer.contains(next));
	CHECK(Render<1>(mixer) == std::array<float, 2>{});
}

TEST_CASE("AudioMixer.synchronized_crossfade")
{
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>{ { 0, 1 } } };
	Mixer mixer{ 2 };
	const auto a = mixer.play(left, { 0, 1.0f, AudioLoop{} });
	const auto b = mixer.play(right, { 2, 0.0f, AudioLoop{} });
	REQUIRE(mixer.crossfade(a, b, 2, 6, 1, Mixer::FadeOutAction::Stop));

	CHECK(Render<3>(mixer) == std::array<float, 6>{ 1, 0, 1, 0, 1, 0 });
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 0.75f, 0.25f, 0.5f, 0.5f, 0.25f, 0.75f });
	CHECK_FALSE(mixer.contains(a));
	CHECK(mixer.contains(b));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 0, 1 });
}

TEST_CASE("AudioMixer.crossfade_checks_both_timelines")
{
	using Action = Mixer::FadeOutAction;
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>{ { 0, 1 } } };
	constexpr uint64 Now = (uint64{ 1 } << 55);
	Mixer mixer{ 2, Now };
	const auto a = mixer.play(left, { Now, 1, AudioLoop{} });
	const auto b = mixer.play(right, { Now + 1, 0, AudioLoop{ 0, none, 3 } });
	CHECK_FALSE(mixer.crossfade(a, a, Now, Now + 1));
	CHECK_FALSE(mixer.crossfade(a, b, Now, Now + 2));
	CHECK_FALSE(mixer.crossfade(a, b, Now + 1, Now + 6));
	// 4 フレーム再生した時点で切り替え先が尽きる。瞬時切り替えでも元の音を止めない。
	CHECK_FALSE(mixer.crossfade(a, b, Now + 5, Now + 5, 1, Action::Stop));
	REQUIRE(mixer.pause(b, Now + 2));
	CHECK_FALSE(mixer.crossfade(a, b, Now + 1, Now + 3, 1, Action::Stop));
	CHECK_FALSE(mixer.crossfade(a, b, Now + 2, Now + 2, 1, Action::Stop));
	REQUIRE(mixer.resume(b, Now + 3));
	REQUIRE(mixer.stop(a, Now + 5));
	CHECK_FALSE(mixer.crossfade(a, b, Now + 3, Now + 6));
	REQUIRE(mixer.crossfade(a, b, Now + 3, Now + 5, 0.5f, Action::Stop));
	CHECK(Render<6>(mixer) == std::array<float, 12>{ 1, 0, 1, 0, 1, 0, 1, 0, 0.5f, 0.25f, 0, 0.5f });
	CHECK(mixer.voiceCount() == 0);
}

TEST_CASE("AudioMixer.gain_retarget_and_step")
{
	const Wave source{ Array<StereoSampleFloat32>{ { 1, -1 } } };
	Mixer mixer{ 1 };
	const auto id = mixer.play(source, { 1, 1.0f, AudioLoop{} });
	REQUIRE(mixer.stop(id, 10));
	CHECK_FALSE(mixer.setGain(id, 0, 0, 1));
	CHECK_FALSE(mixer.setGain(id, 0, 2, 1));
	CHECK_FALSE(mixer.setGain(id, 0, 10, 11));
	REQUIRE(mixer.setGain(id, 0, 1, 5));
	CHECK_FALSE(mixer.setGain(id, 1, 4, 6));
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 0, 0, 1, -1, 0.75f, -0.75f });

	// 直前の出力は 0.75 だが、次のフレームのゲイン 0.5 から切り替える。
	CHECK_FALSE(mixer.setGain(id, 1, 2, 4));
	REQUIRE(mixer.setGain(id, 1, 3, 5));
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 0.5f, -0.5f, 0.75f, -0.75f, 1, -1 });
	REQUIRE(mixer.setGain(id, 0, 7, 7));
	CHECK(Render<2>(mixer) == std::array<float, 4>{ 1, -1, 0, 0 });
	REQUIRE(mixer.setGain(id, 1, 8, 9));
	CHECK(Render<2>(mixer) == std::array<float, 4>{ 0, 0, 1, -1 });
	CHECK(mixer.voiceCount() == 0);
}

TEST_CASE("AudioMixer.voice_controls_and_stereo_balance_during_a_fade")
{
	const Wave source{ Array<StereoSampleFloat32>{ { 2, -4 } } };
	Mixer mixer{ 1 };
	CHECK(mixer.play(source, { .controls = { .volume = -1 } }) == Invalid);
	CHECK(mixer.play(source, { .controls = { .pan = 1.25f } }) == Invalid);
	CHECK(mixer.play(source, { .controls = { .speed = 0 } }) == Invalid);
	CHECK(mixer.play(source, { .controls = { .bus = Mixer::MasterBus } }) == Invalid);

	const auto id = mixer.play(source, { 0, 1, AudioLoop{}, { .volume = 0.5f, .pan = 0.5f } });
	REQUIRE(mixer.setGain(id, 0, 0, 4));
	CHECK_FALSE(mixer.setVolume(id, -1));
	CHECK_FALSE(mixer.setPan(id, -1.25f));
	CHECK_FALSE(mixer.setSpeed(id, 4.25f));
	CHECK_FALSE(mixer.setBus(id, Mixer::MasterBus));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 0.5f, -2 });
	REQUIRE(mixer.setVolume(id, 2));
	REQUIRE(mixer.setPan(id, -0.5f));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 3, -3 });
	REQUIRE(mixer.setPan(id, -1));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 2, 0 });
	REQUIRE(mixer.setPan(id, 1));
	CHECK(Render<2>(mixer) == std::array<float, 4>{ 0, -2, 0, 0 });
}

TEST_CASE("AudioMixer.bus_routing_mute_and_master_fade")
{
	constexpr uint32 Bus = (Mixer::BusCount - 1);
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>{ { 0, 8 } } };
	Mixer mixer{ 3 };
	CHECK_FALSE(mixer.muteBus(Mixer::MasterBus + 1, true));
	CHECK_FALSE(mixer.setBusGain(Bus, -1, 0, 4));
	CHECK_FALSE(mixer.setBusGain(Bus, 0, 4, 3));
	REQUIRE(mixer.setBusGain(Bus, 0, 0, 4));
	REQUIRE(mixer.setBusGain(Mixer::MasterBus, 0, 0, 8));
	CHECK_FALSE(mixer.setBusGain(Bus, 1, 2, 6));
	const auto id = mixer.play(left, { 0, 1, AudioLoop{}, { .bus = Bus } });
	REQUIRE(mixer.play(left, { 0, 3, AudioLoop{}, { .bus = Bus } }) != Invalid);
	REQUIRE(mixer.play(right, { 0, 1, AudioLoop{} }) != Invalid);
	CHECK(Render<2>(mixer) == std::array<float, 4>{ 4, 8, 2.625f, 7 });
	REQUIRE(mixer.muteBus(Bus, true));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 0, 6 });
	REQUIRE(mixer.muteBus(Bus, false));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 0.625f, 5 });
	REQUIRE(mixer.setBus(id, 0));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 0.5f, 4 });
	REQUIRE(mixer.muteBus(Mixer::MasterBus, true));
	CHECK(Render<2>(mixer) == std::array<float, 4>{});
	REQUIRE(mixer.muteBus(Mixer::MasterBus, false));
	REQUIRE(mixer.setBusGain(Mixer::MasterBus, 0.375f, 7, 9));
	CHECK(Render<3>(mixer) == std::array<float, 6>{ 0.125f, 1, 0.25f, 2, 0.375f, 3 });
}

TEST_CASE("AudioMixer.fractional_cursor_across_loop_pause_and_outro")
{
	const Wave wave{ Array<StereoSampleFloat32>{ { 0, 0 }, { 2, -2 }, { 6, -6 }, { 12, -12 } } };
	for (const uint32 block : { 1u, 3u, 5u, 15u })
	{
		CAPTURE(block);
		Mixer::Progress progress;
		progress.finished.store(false);
		Mixer mixer{ 1 };
		const auto id = mixer.play(wave, { 0, 1, AudioLoop{ 1, 3, 1 }, { .speed = 0.5f } }, &progress);
		REQUIRE(mixer.pause(id, 5));
		REQUIRE(mixer.resume(id, 7));
		std::array<float, 30> output{};
		for (uint32 i = 0; i < 15; i += block)
		{
			mixer.render(output.data() + 2 * i, Min(block, 15u - i));
		}
		// 6 の次は初回がループ先の 2、最終周が後続の 12。曲末では最後の値を保持する。
		CHECK(output == std::array<float, 30>{
			0, 0, 1, -1, 2, -2, 4, -4, 6, -6, 0, 0, 0, 0, 4, -4,
			2, -2, 4, -4, 6, -6, 9, -9, 12, -12, 12, -12, 0, 0 });
		const auto state = progress.read();
		CHECK(state.state == Mixer::VoiceState::Ended);
		CHECK(state.elapsedFrames == 12);
		CHECK(state.sourceFrame == wave.size());
	}
}

TEST_CASE("AudioMixer.speed_change_preserves_fraction_and_seek_resets_it")
{
	const Wave wave{ Array<StereoSampleFloat32>{ { 0, 0 }, { 4, -4 }, { 8, -8 }, { 12, -12 } } };
	Mixer mixer{ 1 };
	const auto id = mixer.play(wave, { 0, 1, none, { .speed = 1.5f } });
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 0, 0 });
	REQUIRE(mixer.setSpeed(id, 1));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 6, -6 });
	REQUIRE(mixer.setSpeed(id, 0.25f));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 10, -10 });
	REQUIRE(mixer.seek(id, 1));
	CHECK(Render<2>(mixer) == std::array<float, 4>{ 4, -4, 5, -5 });
	REQUIRE(mixer.setSpeed(id, 4));
	CHECK(Render<2>(mixer) == std::array<float, 4>{ 6, -6, 0, 0 });
	CHECK_FALSE(mixer.contains(id));
}

TEST_CASE("AudioMixer.crossfade_bounds_follow_playback_speed")
{
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>{ { 0, 1 }, { 0, 1 }, { 0, 1 } } };
	Mixer mixer{ 2 };
	const auto a = mixer.play(left, { 0, 1, AudioLoop{ 0, none, 19 }, { .speed = 4 } });
	const auto b = mixer.play(right, { 0, 0, none, { .speed = 0.5f } });
	// 4 倍速で 5 フレーム、半速で 6 フレーム。切り替え開始時には低速側もまだ再生できる。
	CHECK_FALSE(mixer.crossfade(a, b, 3, 6));
	REQUIRE(mixer.crossfade(a, b, 3, 5));
	CHECK(Render<7>(mixer) == std::array<float, 14>{ 1, 0, 1, 0, 1, 0, 1, 0, 0.5f, 0.5f, 0, 1, 0, 0 });
	CHECK(mixer.voiceCount() == 0);
}

TEST_CASE("AudioMixer.stable_sum_when_a_voice_ends")
{
	constexpr float Small = 0x1p-25f;
	const Wave source{ Array<StereoSampleFloat32>{ { 1, 1 }, { 1, 1 } } };
	Mixer mixer{ 4 };
	REQUIRE(mixer.play(source.subview(0, 1), { 0, 0.0f }) != Invalid);
	REQUIRE(mixer.play(source, { 0 }) != Invalid);
	REQUIRE(mixer.play(source, { 0, -1.0f }) != Invalid);
	REQUIRE(mixer.play(source, { 0, Small }) != Invalid);
	// 末尾を空き位置へ移すと Small + 1 - 1 が 0 に丸められる。
	CHECK(Render<1>(mixer) == std::array<float, 2>{ Small, Small });
	CHECK(Render<1>(mixer) == std::array<float, 2>{ Small, Small });
}

TEST_CASE("AudioMixer.partitioned_render_at_large_frame")
{
	// 絶対フレームを double に変換してから差を取ると、隣り合うフレームを区別できない。
	constexpr uint64 Origin = ((uint64{ 1 } << 53) + 1);
	constexpr uint32 Frames = 4097;
	constexpr uint32 Chunks[] = { 1, 127, 128, 511, 512, 3, 64 };
	Wave source{ 257 };
	for (size_t i = 0; i < source.size(); ++i)
	{
		source[i].set(static_cast<float>(i % 61) / 64, -static_cast<float>(i % 31) / 32);
	}

	const auto render = [&](const uint64 origin, const bool split)
	{
		Mixer mixer{ 3, origin };
		const auto a = mixer.play(source, { origin + 1, 1.0f, AudioLoop{}, { .speed = 1.1f, .bus = 1 } });
		const auto b = mixer.play(source.subview(4, 53), { origin + 128, 0.0f, AudioLoop{} });
		REQUIRE(mixer.play(source, { origin + 511 }) != Invalid);
		REQUIRE(mixer.setGain(a, 0, origin + 128, origin + 3121));
		REQUIRE(mixer.setBusGain(1, 0.25f, origin + 76, origin + 2112));
		REQUIRE(mixer.setGain(b, 1, origin + 128, origin + 3121));
		REQUIRE(mixer.stop(a, origin + 3121));
		REQUIRE(mixer.stop(b, origin + 4096));
		REQUIRE(mixer.stop(b, origin + 5000));

		Array<float> result((2 * Frames), 9.0f);
		uint32 pos = 0;
		size_t call = 0;
		while (pos < Frames)
		{
			const uint32 block = (split ? Chunks[call++ % std::size(Chunks)] : Frames);
			const uint32 count = Min(block, (Frames - pos));
			mixer.render(result.data() + 2 * pos, count);
			pos += count;
			CHECK(mixer.positionFrames() == (origin + pos));
		}
		CHECK(mixer.voiceCount() == 0);
		return result;
	};

	const auto whole = render(0, false);
	const auto pieces = render(Origin, true);
	CHECK(std::ranges::equal(whole, pieces));
	CHECK(pieces[2 * 4095] == source[4 + ((4095 - 128) % 53)].left);
	CHECK(pieces[2 * 4096] == 0);
	CHECK(pieces[2 * 4096 + 1] == 0);
}

TEST_CASE("AudioMixer.prepared_effects_match_offline_mix")
{
	Wave source{ 441, Arg::sampleRate = 44'100 };
	source.front().left = 1;
	source[121].right = -1;
	source.back().left = -0.5f;
	const Wave effect = WaveProcessing::Resample(source, Mixer::SampleRate);
	REQUIRE(effect.size() == 480);

	// 準備済みの 1 音源を共有し、同時開始と時間差のある再生を混在させる。
	constexpr size_t Voices = 64;
	constexpr size_t Frames = 640;
	Mixer mixer{ Voices };
	Wave expected{ Frames };
	for (size_t i = 0; i < Voices; ++i)
	{
		const size_t start = ((i / 4) * 7);
		const float gain = ((i % 2) ? 0.125f : 0.25f);
		REQUIRE(mixer.play(effect, { start, gain }) != Invalid);
		WaveProcessing::Mix(effect, expected, start, gain);
	}

	CHECK(mixer.voiceCount() == Voices);
	CHECK(mixer.play(effect, { 0 }) == Invalid);
	const auto actual = Render<Frames>(mixer);
	CHECK(mixer.voiceCount() == 0);
	for (size_t i = 0; i < Frames; ++i)
	{
		CAPTURE(i);
		REQUIRE(actual[2 * i] == expected[i].left);
		REQUIRE(actual[2 * i + 1] == expected[i].right);
	}
}

TEST_CASE("AudioMixer.pause_interval_is_independent_of_block_boundaries")
{
	constexpr uint64 Origin = ((uint64{ 1 } << 55) + 1);
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>{ { 0, 1 } } };
	for (const uint32 block : { 1u, 2u, 3u, 5u, 7u, 12u })
	{
		CAPTURE(block);
		Mixer mixer{ 2, Origin };
		const auto id = mixer.play(left, { Origin + 1, 1, AudioLoop{ 1, 3, 1 } });
		REQUIRE(id != Invalid);
		REQUIRE(mixer.play(right, { Origin, 1, AudioLoop{} }) != Invalid);
		REQUIRE(mixer.setGain(id, 0.5f, Origin + 1, Origin + 5));
		REQUIRE(mixer.pause(id, Origin + 3));
		REQUIRE(mixer.resume(id, Origin + 6));
		CHECK_FALSE(mixer.pause(id, Origin + 8));
		std::array<float, 24> output{};
		for (uint32 i = 0; i < 12; i += block)
		{
			mixer.render(output.data() + 2 * i, Min(block, 12u - i));
		}
		CHECK(output == std::array<float, 24>{
			0, 1, 1, 1, 1.75f, 1, 0, 1, 0, 1, 0, 1, 2.25f, 1, 1.25f, 1, 1.5f, 1, 2, 1, 0, 1, 0, 1 });
		CHECK(mixer.positionFrames() == (Origin + 12));
		CHECK_FALSE(mixer.contains(id));
		CHECK_FALSE(mixer.resume(id, Origin + 12));
		CHECK_FALSE(mixer.mute(id, true));
	}
}

TEST_CASE("AudioMixer.pause_before_start_and_retarget")
{
	const Wave wave{ Array<StereoSampleFloat32>{ { 1, -1 }, { 1, -1 }, { 1, -1 } } };
	Mixer mixer{ 1, 20 };
	const auto id = mixer.play(wave, { 22 });
	REQUIRE(id != Invalid);
	CHECK_FALSE(mixer.pause(id, 19));
	CHECK_FALSE(mixer.resume(id, 19));
	REQUIRE(mixer.pause(id, 20));
	REQUIRE(mixer.setGain(id, 0, 22, 24));
	CHECK(Render<6>(mixer) == std::array<float, 12>{});
	REQUIRE(mixer.resume(id, 26));
	CHECK(Render<1>(mixer) == std::array<float, 2>{ 1, -1 });
	REQUIRE(mixer.pause(id, 27));
	CHECK(Render<3>(mixer) == std::array<float, 6>{});

	// 一時停止時のゲイン 0.5 を、新しいフェードの開始値にする。
	REQUIRE(mixer.setGain(id, 1, 30, 31));
	REQUIRE(mixer.resume(id, 32));
	CHECK(Render<5>(mixer) == std::array<float, 10>{ 0, 0, 0, 0, 0.5f, -0.5f, 1, -1, 0, 0 });
	CHECK_FALSE(mixer.contains(id));
}

TEST_CASE("AudioMixer.fade_at_scheduled_resume")
{
	const Wave wave{ Array<StereoSampleFloat32>(4, StereoSampleFloat32{ 1, -1 }) };
	for (const uint64 begin : { 3u, 5u })
	{
		CAPTURE(begin);
		Mixer mixer{ 1 };
		const auto id = mixer.play(wave, { 0, 0 });
		REQUIRE(mixer.pause(id, 0));
		REQUIRE(mixer.resume(id, 5));
		REQUIRE(mixer.setGain(id, 1, begin, begin + 2));
		CHECK(Render<2>(mixer) == std::array<float, 4>{});
		CHECK(Render<7>(mixer) == std::array<float, 14>{ 0, 0, 0, 0, 0, 0, 0, 0, 0.5f, -0.5f, 1, -1, 1, -1 });
		CHECK_FALSE(mixer.contains(id));
	}
}
