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

namespace
{
	template <class Draw>
	Image DrawStrokes(const Size size, Draw draw)
	{
		const RenderTexture output{ size, Palette::Black };
		{
			const ScopedRenderTarget2D target{ output };
			const ScopedRenderStates2D states{ BlendState::Default2D };
			draw();
		}
		Image pixels;
		REQUIRE(output.readAsImage(pixels));
		return pixels;
	}
}

TEST_CASE("Stroke.PointWidthsDistanceAndCaps")
{
	const Image pixels = DrawStrokes({ 80, 92 }, []
	{
		const LineString pressure{ { 8, 12 }, { 24, 12 }, { 24, 12 }, { 72, 12 } };
		const std::array<double, 4> widths{ -16, 0, 16, 0 };
		CHECK(&pressure.drawStroke(widths) == &pressure);

		const LineString taper{ { 8, 36 }, { 16, 36 }, { 72, 36 } };
		CHECK(&taper.drawStroke(20, -20, Palette::Red) == &taper);

		const LineString bend{ { 8, 60 }, { 56, 60 }, { 56, 80 } };
		bend.drawStroke(16, 16, ColorF{ 1.0, 0.5 }, { .startCap = LineCap::Round, .endCap = LineCap::Square });
	});

	// Keep the last width in a run of duplicates, and retain both zero-width tips.
	CHECK(pixels[6][11] == Palette::Black);
	CHECK(pixels[6][23] == Palette::White);
	CHECK(pixels[2][23] == Palette::Black);
	CHECK(pixels[6][64] == Palette::Black);

	// Clamp the end width before interpolation. At x = 40 the full width is 10.
	CHECK(pixels[36][7] == Palette::Black);
	CHECK(pixels[29][16] == Palette::Red);
	CHECK(pixels[32][40] == Palette::Red);
	CHECK(pixels[29][40] == Palette::Black);

	CHECK(pixels[53][1] == Palette::Black);
	CHECK(pixels[60][1].r == Catch::Approx(128).margin(1));
	CHECK(pixels[60][10].r == Catch::Approx(128).margin(1));
	CHECK(pixels[53][62].r == Catch::Approx(128).margin(1));
	CHECK(pixels[86][62].r == Catch::Approx(128).margin(1));
}

TEST_CASE("Stroke.EmptyInputsAndSegmentLimits")
{
	const Image pixels = DrawStrokes({ 32, 32 }, []
	{
		const StrokeOptions round{ .startCap = LineCap::Round, .endCap = LineCap::Round };
		const LineString line{ { 4, 8 }, { 4, 8 }, { 28, 8 } };
		line.drawStroke(std::array{ 8.0, 8.0 }); // Count must match before merging duplicates.
		const LineString point{ { 16, 16 }, { 16, 16 } };
		point.drawStroke(8, 8, Palette::White, round);

		int32 calls = 0;
		const auto sample = [&](double) { ++calls; return StrokeSample{ 8 }; };
		const Bezier2 loop{ { 4, 16 }, { 28, 16 }, { 4, 16 } };
		loop.drawStroke(-1, sample).drawStroke(0, sample).drawStroke(4097, sample);
		CHECK(calls == 0);
		loop.drawStroke(1, sample, round);
		CHECK(calls == 2);
		calls = 0;
		const Bezier3 folded{ { 16, 16 }, { 28, 16 }, { 4, 16 }, { 16, 16 } };
		folded.drawStroke(2, sample, round);
		CHECK(calls == 3);
		calls = 0;
		const Bezier3 constant{ { 16, 16 }, { 16, 16 }, { 16, 16 }, { 16, 16 } };
		constant.drawStroke(4096, sample, round);
		CHECK(calls == 4097);
	});
	CHECK(std::ranges::all_of(pixels, [](Color c) { return (c == Palette::Black); }));
}

TEST_CASE("Stroke.CurveParameterEdgesAndStationaryTangents")
{
	const Image pixels = DrawStrokes({ 80, 96 }, []
	{
		const Bezier2 jet{ { 8, 12 }, { 8, 12 }, { 72, 12 } };
		const auto profile = [](double t)
		{
			return StrokeSample{ ((t == 0.5) ? 20.0 : (8.0 - 24.0 * t)), Palette::Red, Palette::Blue };
		};
		CHECK(&jet.drawStroke(2, profile) == &jet);

		const auto solid = [](double) { return StrokeSample{ 16 }; };
		const Bezier2 reversal{ { 8, 36 }, { 72, 36 }, { 8, 36 } };
		reversal.drawStroke(2, solid);
		const Bezier3 stationary{ { 8, 60 }, { 72, 60 }, { 8, 60 }, { 72, 60 } };
		CHECK(&stationary.drawStroke(2, solid) == &stationary);
		const Bezier3 stop{ { 8, 84 }, { 72, 84 }, { 72, 84 }, { 72, 84 } };
		stop.drawStroke(1, solid);
	});

	// x = 8 + 64t². The widest sample lies at x = 24, with red on the upper edge.
	CHECK(pixels[9][9].r > 160);
	CHECK(pixels[4][23].r > 200);
	CHECK(pixels[19][23].b > 200);
	CHECK(pixels[4][40] == Palette::Black);
	CHECK(pixels[8][69] == Palette::Black);

	// A reversal ends at the turning point. A stationary inflection continues through it.
	CHECK(pixels[30][38] == Palette::White);
	CHECK(pixels[36][41] == Palette::Black);
	CHECK(pixels[54][39] == Palette::White);
	CHECK(pixels[78][70] == Palette::White);
}

TEST_CASE("Stroke.NestedDrawingPreservesSamplesAndCurve")
{
	const Image pixels = DrawStrokes({ 80, 24 }, []
	{
		Bezier2 curve{ { 8, 12 }, { 40, 12 }, { 72, 12 } };
		Array<double> samples;
		curve.drawStroke(4, [&](double t)
		{
			samples << t;
			if (t == 0.5)
			{
				curve.p2 = { 40, 80 };
				const Bezier2 inner{ { 0, 12 }, { 40, 12 }, { 80, 12 } };
				inner.drawStroke(32, [](double) { return StrokeSample{ 18, Palette::Blue }; });
			}
			return StrokeSample{ 8, Palette::Red };
		}, { .startCap = LineCap::Round });
		CHECK(samples == Array<double>{ 0, 0.25, 0.5, 0.75, 1 });
	});
	CHECK(pixels[5][40] == Palette::Blue);
	CHECK(pixels[12][6] == Palette::Red);
	CHECK(pixels[14][12] == Palette::Red);
	CHECK(pixels[12][68] == Palette::Red);
}
