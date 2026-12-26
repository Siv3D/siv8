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
# include <cmath>
# include <limits>

namespace
{
	constexpr SpriteSheetLayout Layout{ { 10, 18 }, 4, 4, 2 };

	void CheckUV(const FloatRect uv, const FloatRect expected)
	{
		CHECK(uv.left == expected.left);
		CHECK(uv.top == expected.top);
		CHECK(uv.right == expected.right);
		CHECK(uv.bottom == expected.bottom);
	}

	template <class T>
	concept LoopTime = requires (const SpriteSheet& sheet, T time) { sheet.loopedAt(time, 12_Hz); };

	static_assert(std::same_as<decltype(std::declval<const SpriteSheet&>().texture()), const Texture&>);
	static_assert(std::same_as<decltype(SpriteSheet{}.texture()), Texture>);
	static_assert(LoopTime<Duration> && LoopTime<double> && (not LoopTime<int32>));
}

TEST_CASE("SpriteSheet.clip_and_ownership")
{
	SpriteSheet clip;
	{
		Texture texture{ Image{ Layout.size(), Color{ 0, 0 } }, TextureDesc::NoMipmap };
		const SpriteSheet sheet{ texture, Layout };
		REQUIRE(sheet);
		CHECK(sheet.frameCount() == 16);
		CHECK(sheet.texture() == texture);
		clip = sheet.clip(1, 15).clip(2, 12);
		CHECK(clip.texture() == texture);
		texture.release();
	}
	REQUIRE(clip);
	CHECK(clip.cellSize() == Layout.cellSize);
	CHECK(clip.frameCount() == 12);
	CHECK(clip.texture().mipLevels() == 1);
	for (int32 i = 0; i < clip.frameCount(); ++i)
	{
		const auto expected = clip.texture()(Layout.region(3 + i));
		const auto frame = clip[i];
		CHECK(frame.texture == clip.texture());
		CheckUV(frame.uvRect, expected.uvRect);
		CheckUV(clip.uvRect(i), expected.uvRect);
		CHECK(frame.regionAt(0, 0) == RectF{ -5, -9, 10, 18 });
		CHECK(frame.scaled(0.5).size == Float2{ 5, 9 });
	}
	const auto last = clip[11];
	clip = {};
	CHECK(last.texture);
	CHECK(last.size == Float2{ 10, 18 });
}

TEST_CASE("SpriteSheet.empty_and_invalid")
{
	const Image image{ Layout.size(), Palette::White };
	const SpriteSheet sheet{ image, Layout };
	REQUIRE(sheet);
	constexpr int32 limit = std::numeric_limits<int32>::max();
	for (const auto& empty : { SpriteSheet{}, SpriteSheet{ Texture{}, Layout }, SpriteSheet{ Image{}, Layout },
		SpriteSheet{ sheet.texture(), {} }, SpriteSheet{ sheet.texture(), { { 10, 18 }, 4, 4, -1 } },
		SpriteSheet{ image, { { 10, 18 }, 4, 4 } }, SpriteSheet{ sheet.texture(), { { 10, 18 }, 4 } },
		sheet.clip(-1, 1), sheet.clip(1, -1), sheet.clip(0, 0), sheet.clip(16, 1), sheet.clip(15, 2),
		sheet.clip(1, limit), sheet.clip(limit, limit), sheet.clip(4, 3).clip(2, 2) })
	{
		CHECK_FALSE(empty);
		CHECK(empty.isEmpty());
		CHECK(empty.texture().isEmpty());
		CHECK(empty.cellSize() == Size{ 0, 0 });
		CHECK(empty.frameCount() == 0);
		CHECK(empty[0].texture.isEmpty());
		CHECK(empty.loopedIndexAt(1s, 12_Hz) == -1);
		CHECK(empty.indexAtProgress(1) == -1);
		CHECK(empty.loopedAt(1.0, 12_Hz).texture.isEmpty());
		CHECK(empty.atProgress(0).texture.isEmpty());
	}
	const auto clip = sheet.clip(2, 3);
	for (const int32 i : { -1, 3, limit })
	{
		CHECK(clip[i].texture.isEmpty());
		CheckUV(clip.uvRect(i), { 0, 0, 0, 0 });
	}
}

TEST_CASE("SpriteSheet.loop_and_progress")
{
	const SpriteSheet sheet{ Image{ Layout.size(), Palette::White }, Layout };
	REQUIRE(sheet.texture().mipLevels() == 2);
	const auto flame = sheet.clip(4, 12);
	for (int32 i = 0; i < 12; ++i)
	{
		const double t = (i / 12.0);
		const auto expected = sheet.uvRect(4 + i);
		CHECK(flame.loopedIndexAt(t, 12_Hz) == i);
		CheckUV(flame.loopedAt(Duration{ t }, 12_Hz).uvRect, expected);
		CHECK(flame.indexAtProgress(t) == i);
		CheckUV(flame.atProgress(t).uvRect, expected);
	}
	CHECK(flame.loopedIndexAt(250ms, 2_Hz) == 0);
	CHECK(flame.loopedIndexAt(500ms, 2.5_Hz) == 1);
	CHECK(flame.loopedIndexAt(std::nextafter(1.0, 0.0), 12_Hz) == 11);
	CHECK(flame.loopedIndexAt(1s, 12_Hz) == 0);
	CHECK(flame.loopedIndexAt(10'000'000'000.5, 12_Hz) == 6);
	CHECK(flame.loopedIndexAt(-100ms, 12_Hz) == 0);
	CHECK(flame.loopedIndexAt(1.5, 0_Hz) == 0);
	CHECK(flame.loopedIndexAt(1s, Hertz{ -3 }) == 0);
	CHECK(flame.indexAtProgress(-0.1) == 0);
	CHECK(flame.indexAtProgress(std::nextafter(0.5, 0.0)) == 5);
	CHECK(flame.indexAtProgress(1) == 11);
	CHECK(flame.indexAtProgress(1.5) == 11);

	const auto single = flame.clip(11, 1);
	CheckUV(single.loopedAt(3.5, 7_Hz).uvRect, sheet.uvRect(15));
	CheckUV(single.atProgress(1).uvRect, sheet.uvRect(15));

	const SpriteSheet strip{ Image{ 48, 16, Palette::White }, { { 16, 16 }, 3 } };
	CHECK(strip.texture().mipLevels() == 1);
	CheckUV(strip[2].uvRect, { (2.0 / 3), 0, 1, 1 });
}
