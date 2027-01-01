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
# include <Siv3D/ImageContours.hpp>

TEST_CASE("ImageContours.threshold_and_local_coordinates")
{
	using ImageProcessing::FindContours;
	Image atlas{ 17, 8, Color{ 255 } };
	const auto region = atlas(2, 3, 9, 4);
	region.fill(Color{ 200, 0, 0, 127 });
	region[1, 7] = Color{ 0, 0, 255, 128 };

	const Array<LineString> one{ LineString{ { 7, 1 }, { 8, 1 }, { 8, 2 }, { 7, 2 } } };
	const Array<LineString> all{ LineString{ { 0, 0 }, { 9, 0 }, { 9, 4 }, { 0, 4 } } };
	CHECK(FindContours(region) == one);
	CHECK(FindContours(region, 255, ImageChannel::Blue) == one);
	CHECK(FindContours(region, 0, ImageChannel::Green) == all);
	CHECK(FindContours(region, 29, ImageChannel::Grayscale) == all);
	CHECK(FindContours(region, 129).empty());
	CHECK(FindContours(ImageView{}).empty());

	Array<LineString> dst;
	FindContours(region, dst);
	REQUIRE(dst == one);
	const auto* vertices = dst.front().data();
	FindContours(region, dst, 127);
	REQUIRE(dst == all);
	CHECK(vertices == dst.front().data());
	FindContours(ImageView{}, dst);
	CHECK(dst.empty());
}

TEST_CASE("ImageContours.holes_and_islands")
{
	Image src{ 17, 12, Color{ 0, 0 } };
	src(0, 0, 12, 12).fill(Color{ 255 });
	src(1, 1, 10, 10).fill(Color{ 0, 0 });
	src(4, 3, 3, 5).fill(Color{ 255 });
	src(14, 4, 3, 5).fill(Color{ 255 });
	src(14, 5, 2, 1).fill(Color{ 0, 0 });

	const auto rings = ImageProcessing::FindContours(src);
	REQUIRE(rings.size() == 4);
	size_t holes = 0;
	for (const auto& ring : rings)
	{
		holes += (not Geometry2D::IsClockwise(ring));
	}
	CHECK(holes == 1);
	const auto polygons = Geometry2D::ComposePolygons(rings);
	REQUIRE(polygons.size() == 3);
	Image restored{ src.size(), Color{ 0, 0 } };
	polygons.overwrite(restored, Color{ 255 }, EnableAntialiasing::No);
	CHECK(restored == src);
}

TEST_CASE("ImageContours.diagonal_contacts")
{
	Image diagonal{ 2, 2, Color{ 0, 0 } };
	diagonal[0, 0] = Color{ 255 };
	diagonal[1, 1] = Color{ 255 };
	const auto rings = ImageProcessing::FindContours(diagonal);
	REQUIRE(rings.size() == 2);
	CHECK(rings[0].size() == 4);
	CHECK(rings[1].size() == 4);
	CHECK(Geometry2D::IsClockwise(rings[0]));
	CHECK(Geometry2D::IsClockwise(rings[1]));
}

TEST_CASE("ImageContours.every_3x3_mask")
{
	// Independent center-scan oracle, including self-touching boundaries.
	Image image{ 3, 3 };
	Array<LineString> rings;
	for (uint32 mask = 0; mask < 512; ++mask)
	{
		CAPTURE(mask);
		for (int32 i = 0; i < 9; ++i)
		{
			image[i / 3, i % 3] = Color{ 0, ((mask & (1u << i)) ? 255 : 0) };
		}
		ImageProcessing::FindContours(image, rings);

		int32 winding[3][3]{};
		for (const auto& ring : rings)
		{
			REQUIRE(4 <= ring.size());
			for (size_t i = 0; i < ring.size(); ++i)
			{
				const Vec2 a = ring[i];
				const Vec2 b = ring[(i + 1) % ring.size()];
				const Vec2 c = ring[(i + 2) % ring.size()];
				REQUIRE((a.x == b.x) != (a.y == b.y));
				REQUIRE((a.x == b.x) != (b.x == c.x));
				if (a.x == b.x)
				{
					for (int32 y = 0; y < 3; ++y)
					{
						if ((Min(a.y, b.y) <= (y + 0.5)) && ((y + 0.5) < Max(a.y, b.y)))
						{
							for (int32 x = 0; (x < 3) && ((x + 0.5) < a.x); ++x)
							{
								winding[y][x] += ((a.y < b.y) ? 1 : -1);
							}
						}
					}
				}
			}
		}
		for (int32 i = 0; i < 9; ++i)
		{
			REQUIRE(winding[i / 3][i % 3] == static_cast<int32>((mask >> i) & 1u));
		}
	}
}
