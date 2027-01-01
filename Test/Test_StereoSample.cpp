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

# include <Siv3D/StereoSampleFloat32.hpp>
# include "Siv3DTest.hpp"

TEST_CASE("StereoSample.interleaved_layout_and_channels")
{
	static_assert(std::is_standard_layout_v<StereoSampleFloat32>);
	static_assert(std::is_standard_layout_v<StereoSampleInt16>);
	static_assert(std::is_trivially_copyable_v<StereoSampleFloat32>);
	static_assert(std::is_trivially_copyable_v<StereoSampleInt16>);
	static_assert(sizeof(StereoSampleFloat32) == 8);
	static_assert(sizeof(StereoSampleInt16) == 4);
	static_assert(offsetof(StereoSampleFloat32, left) == 0);
	static_assert(offsetof(StereoSampleFloat32, right) == sizeof(float));
	static_assert(offsetof(StereoSampleInt16, left) == 0);
	static_assert(offsetof(StereoSampleInt16, right) == sizeof(int16));

	StereoSampleInt16 pcm;
	CHECK(pcm == StereoSampleInt16::Zero());
	pcm = 100;
	CHECK(pcm == StereoSampleInt16{ 100, 100 });
	CHECK(pcm.set(-2, 3).swapChannels() == StereoSampleInt16{ 3, -2 });
	CHECK(pcm.setZero() == StereoSampleInt16::Zero());

	StereoSampleFloat32 frame;
	CHECK(frame == StereoSampleFloat32::Zero());
	frame = 0.25f;
	CHECK(frame == StereoSampleFloat32{ 0.25f, 0.25f });
	CHECK(frame.set(0.5f, -0.75f).swapChannels() == StereoSampleFloat32{ -0.75f, 0.5f });
	CHECK(frame.setZero() == StereoSampleFloat32::Zero());
}

TEST_CASE("StereoSample.float_mix_and_level")
{
	constexpr StereoSampleFloat32 a{ 0.75f, -0.25f }, b{ 0.75f, 0.5f };
	static_assert(a.toMono() == 0.25f);
	static_assert(a.peak() == 0.75f);
	static_assert(a.lerp(b, 0.5f) == StereoSampleFloat32{ 0.75f, 0.125f });
	static_assert(Math::Lerp(a, b, 0.5f) == a.lerp(b, 0.5f));
	static_assert(StereoSampleFloat32{ -1.0f, 1.0f }.toMono() == 0.0f);
	static_assert(StereoSampleFloat32{ 0.25f, -1.5f }.peak() == 1.5f);
	static_assert((a + b) == StereoSampleFloat32{ 1.5f, 0.25f });
	static_assert((a - b) == StereoSampleFloat32{ 0.0f, -0.75f });
	static_assert((a + (-a)) == StereoSampleFloat32::Zero());
	static_assert((2.0f * a) == StereoSampleFloat32{ 1.5f, -0.5f });
	static_assert((a * 0.5f) == (a / 2.0f));
	static_assert((a * b) == StereoSampleFloat32{ 0.5625f, -0.125f });

	auto frame = a;
	frame += b;
	CHECK(frame == (a + b));
	frame -= b;
	CHECK(frame == a);
	frame *= 2.0f;
	CHECK(frame == (2.0f * a));
	frame /= 2.0f;
	CHECK(frame == a);
	frame *= b;
	CHECK(frame == (a * b));
}

TEST_CASE("StereoSample.pcm16_round_trip")
{
	static_assert(StereoSampleInt16::Min().toFloat32() == StereoSampleFloat32::Min());
	static_assert(StereoSampleInt16::Max().toFloat32() == StereoSampleFloat32::Max());
	static_assert(StereoSampleFloat32::Zero().toInt16() == StereoSampleInt16::Zero());
	static_assert(StereoSampleFloat32{ -2.0f, 1.5f }.toInt16() == StereoSampleInt16{ -32768, 32767 });
	static_assert(StereoSampleInt16::FromFloat32(0.5f) == StereoSampleInt16{ 16384 });
	static_assert(StereoSampleInt16::FromFloat32(-0.5f / 32768, 0.5f / 32767) == StereoSampleInt16{ -1, 1 });
	static_assert(StereoSampleFloat32::FromInt16(-16384) == StereoSampleFloat32{ -0.5f });

	for (int32 i = Smallest<int16>; i <= Largest<int16>; ++i)
	{
		const StereoSampleInt16 pcm{ static_cast<int16>(i), static_cast<int16>(-1 - i) };
		const auto frame = pcm.toFloat32();
		if ((frame.toInt16() != pcm) || (StereoSampleInt16::FromFloat32(frame) != pcm)
			|| (StereoSampleFloat32::FromInt16(pcm) != frame))
		{
			CAPTURE(i);
			FAIL("PCM16 conversion did not preserve the sample pair");
		}
	}
}
