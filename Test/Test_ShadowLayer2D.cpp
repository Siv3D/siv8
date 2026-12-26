//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "ImageDrawingTestHelper.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/EngineShader/IEngineShader.hpp"

namespace
{
	constexpr ShadowQuality Qualities[]{ ShadowQuality::Fast, ShadowQuality::Balanced, ShadowQuality::High };

	Image Read(const RenderTexture& output)
	{
		Image image;
		REQUIRE(output.readAsImage(image));
		return image;
	}

	Image DrawMask(const ShadowLayer2D& layer, const RenderTexture& output)
	{
		{
			const ScopedRenderTarget2D target{ output };
			output.clear(Palette::Black);
			layer.drawShadow({ 0, 0 }, Palette::White);
		}
		return Read(output);
	}
}

TEST_CASE("ShadowLayer2D.coverage_tint_and_cached_placement")
{
	const Color background{ 0, 0, 0, 91 };
	for (const auto quality : Qualities)
	{
		CAPTURE(quality);
		const RenderTexture output{ Size{ 15, 3 }, background };
		const ScopedRenderTarget2D target{ output };
		ShadowLayer2D layer{ Size{ 7, 3 }, quality };
		CHECK(layer.quality() == quality);
		int32 calls = 0;
		layer.render(0, [&]
		{
			++calls;
			Rect{ 1, 1, 3, 1 }.draw(ColorF{ 1, 0, 0, 0.5 });
			Rect{ 3, 1, 2, 1 }.draw(ColorF{ 0, 1, 0, 0.5 });
		}).drawShadow({ 0, 0 }, Palette::Blue);
		{
			const ScopedColorMul2D mul{ 0.5, 1, 1, 0.5 };
			const ScopedColorAdd2D add{ 0, 0, 0.25 };
			layer.drawShadow({ 7, 0 }, ColorF{ 1, 0, 0 });
		}
		CHECK(calls == 1);
		// 50% coverage on either side and 75% where the two paints overlap.
		Image expected{ output.size(), background };
		for (const int32 x : { 1, 2, 3, 4 })
		{
			expected[1][x] = Color{ 0, 0, (x == 3) ? 191u : 128u, 91 };
			expected[1][x + 7] = (x == 3) ? Color{ 48, 0, 24, 91 } : Color{ 32, 0, 16, 91 };
		}
		CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 2));
	}
}

TEST_CASE("ShadowLayer2D.glow_reuses_shadow_alpha_and_adds_tint")
{
	constexpr Size size{ 65, 47 };
	const Color background{ 24, 48, 72, 91 };
	const RenderTexture output{ size };
	for (const auto quality : Qualities)
	{
		ShadowLayer2D layer{ size, quality };
		for (const double blur : { 0.0, 4.0, 24.0 })
		{
			CAPTURE(quality, blur);
			int32 calls = 0;
			layer.render(blur, [&]
			{
				++calls;
				Rect{ 10, 8, 24, 30 }.draw(ColorF{ 1, 0, 0, 0.5 });
				Rect{ 22, 8, 32, 30 }.draw(ColorF{ 0, 1, 0, 0.5 });
			});
			// A white shadow on black gives the filtered coverage for both input colors.
			Image expected = DrawMask(layer, output);
			REQUIRE(expected[23][28].r > 0);
			{
				const ScopedRenderTarget2D target{ output };
				output.clear(background);
				layer.drawGlow(Palette::White, 0).drawGlow(ColorF{ 1, 0 }, 2);
				{
					const ScopedColorMul2D mul{ 0.5, 1, 1, 0.5 };
					const ScopedColorAdd2D add{ 0, 0, 0.25 };
					CHECK(&layer.drawGlow(ColorF{ 1, 0, 0, 0.75 }, 2) == &layer);
					CHECK(Graphics2D::GetColorAdd() == Float3{ 0, 0, 0.25f });
				}
				layer.drawGlow(ColorF{ 0, 1, 0, 0.125 });
			}
			CHECK(calls == 1);
			for (auto& pixel : expected)
			{
				// Intensity scales the additive color too. Both draws leave alpha untouched.
				const uint32 coverage = pixel.r;
				pixel = Color{ background.r + (3 * coverage + 4) / 8, background.g + (coverage + 4) / 8,
					background.b + (3 * coverage + 8) / 16, background.a };
			}
			CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 2));
		}
	}
}

TEST_CASE("ShadowLayer2D.odd_extent_reuse_across_blur_widths")
{
	constexpr Size size{ 255, 191 };
	const RenderTexture output{ size };
	const auto paint = [] { Rect{ 63, 63, 128, 64 }.draw(); };
	for (const auto quality : Qualities)
	{
		ShadowLayer2D layer{ size, quality };
		layer.render(2, [] { Rect{ 1, 1, 253, 189 }.draw(); });
		for (const double blur : { 0.0, 0.001, 4.0, 6.0, 10.0, 12.5, 16.0, 24.0, 192.0, 15.75 })
		{
			CAPTURE(quality, blur);
			ShadowLayer2D fresh{ size, quality };
			const Image expected = DrawMask(fresh.render(blur, paint), output);
			const Image result = DrawMask(layer.render(blur, paint), output);
			CHECK_THAT(result, s3d::ImageDrawingTest::ImageEquals(expected, 2));
			CHECK(result[95][127].r > 0);
			if (blur < 1)
			{
				CHECK(result[95][62].r == 0);
				CHECK(result[95][63].r == 255);
			}
			else if (blur == 24)
			{
				CHECK(result[95][127].r >= 250);
				CHECK(result[95][59].r > 10);
				CHECK(result[95][59].r < 100);
				CHECK(result[95][40].r == 0);
			}
		}
		layer.render(72, [] {});
		CHECK_THAT(DrawMask(layer, output), s3d::ImageDrawingTest::ImageEquals(Image{ size, Palette::Black }));
	}
}

TEST_CASE("ShadowLayer2D.fast_box_coverage_and_wide_blur")
{
	constexpr Size size{ 192, 192 };
	const RenderTexture output{ size };
	ShadowLayer2D layer{ size, ShadowQuality::Fast };
	// At blur 24, one 3×3 logical square covers one of the 16 mask texels
	// contributing to each of the four central filtered texels.
	layer.render(24, [] { Rect{ 96, 96, 3, 3 }.draw(); });
	const Image spot = DrawMask(layer, output);
	for (const int32 y : { 94, 97 })
	{
		for (const int32 x : { 94, 97 })
		{
			CHECK(spot[y][x].r >= 15);
			CHECK(spot[y][x].r <= 17);
		}
	}
	CHECK(spot[96][80].r == 0);

	// A small change within a pitch step should keep the same sampling grid.
	const auto paint = [] { Rect{ 57, 57, 78, 78 }.draw(); };
	const Image before = DrawMask(layer.render(99.75, paint), output);
	const Image after = DrawMask(layer.render(100, paint), output);
	CHECK(after[96][96].r > 200);
	CHECK_THAT(after, s3d::ImageDrawingTest::ImageEquals(before, 4));
}

TEST_CASE("ShadowLayer2D.transparent_edges_do_not_depend_on_capacity")
{
	// The even axis fills the last reduced texel. The odd axis can grow by
	// one texel when a reduction precedes the unfiltered draw.
	constexpr Size size{ 31, 32 };
	const auto paint = [=] { Rect{ size }.draw(); };
	const RenderTexture output{ size * 2 };
	const Transformer2D scale{ Mat3x2::Scale(2) };
	for (const auto quality : Qualities)
	{
		ShadowLayer2D reused{ size, quality };
		reused.render(0, paint);
		for (const double blur : { 24.0, 16.0, 12.5, 0.0 })
		{
			CAPTURE(quality, blur);
			ShadowLayer2D fresh{ size, quality };
			const Image expected = DrawMask(fresh.render(blur, paint), output);
			const Image result = DrawMask(reused.render(blur, paint), output);
			CHECK_THAT(result, s3d::ImageDrawingTest::ImageEquals(expected, 2));
		}
	}
}

TEST_CASE("ShadowLayer2D.fine_coverage_survives_wide_blur")
{
	constexpr Size size{ 193, 129 };
	const RenderTexture output{ size };
	for (const auto quality : { ShadowQuality::Balanced, ShadowQuality::High })
	{
		CAPTURE(quality);
		ShadowLayer2D layer{ size, quality };
		layer.render(72, [] { RectF{ 48, 64.25, 96, 1 }.draw(); });
		const Image mask = DrawMask(layer, output);
		CHECK(mask[64][96].r > 0);
		CHECK(mask[64][96].r < 20);
	}
}

TEST_CASE("ShadowLayer2D.isolates_paint_and_restores_state")
{
	const RenderTexture output{ Size{ 18, 9 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	const ScopedViewport2D viewport{ 1, 1, 16, 8 };
	const ScopedScissorRect2D clip{ 7, 4, 7, 4 };
	const Transformer2D local{ Mat3x2::Translate(2, 0) };
	const Transformer2D camera{ Mat3x2::Translate(0, 1), Transformer2D::Target::SetCamera };
	const ScopedQuadWarp2D warp{ Mat3x3{ Mat3x2::Translate(1, 0) } };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::WireframeCullNone, SamplerState::ClampNearest };
	const auto& engine = *SIV3D_ENGINE(EngineShader);
	const ScopedCustomShader2D shaders{ engine.getVS(EngineVS::Pattern2D), engine.getPS(EnginePS::Shape2D) };
	const auto checkOuter = [&]
	{
		CHECK(Graphics2D::GetDrawingSize() == output.size());
		CHECK(Graphics2D::GetViewport() == Rect{ 1, 1, 16, 8 });
		CHECK(Graphics2D::GetScissorRect() == Rect{ 7, 4, 7, 4 });
		CHECK(Graphics2D::GetBlendState() == BlendState::Opaque);
		CHECK(Graphics2D::GetRasterizerState() == RasterizerState::WireframeCullNone);
		CHECK(Graphics2D::GetPSSamplerState() == SamplerState::ClampNearest);
		CHECK(Graphics2D::GetCustomVertexShader() == engine.getVS(EngineVS::Pattern2D));
		CHECK(Graphics2D::GetCustomPixelShader() == engine.getPS(EnginePS::Shape2D));
	};

	ShadowLayer2D layer{ Size{ 8, 6 } };
	layer.render(0, [] { Rect{ 8, 6 }.draw(); });
	struct Interrupted {};
	CHECK_THROWS_AS(layer.render(8, [] { Rect{ 8, 6 }.draw(); throw Interrupted{}; }), Interrupted);
	checkOuter();
	layer.drawShadow({ 0, 0 }, Palette::White);
	layer.drawGlow(Palette::White);
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(Image{ output.size(), Palette::Black }));
	layer.render(0, [&]
	{
		CHECK_FALSE(Graphics2D::GetCustomVertexShader());
		CHECK_FALSE(Graphics2D::GetCustomPixelShader());
		CHECK_FALSE(Graphics2D::GetScissorRect());
		CHECK_THROWS_AS(layer.render(0, [] {}), Error);
		CHECK_THROWS_AS(layer.drawShadow({ 0, 0 }), Error);
		CHECK_THROWS_AS(layer.drawGlow(Palette::White, 0), Error);
		CHECK_THROWS_AS(layer.resize({ 1, 1 }), Error);
		Rect{ 1, 1, 5, 4 }.draw();
	}).drawShadow({ 1, 0 }, Palette::Red);
	checkOuter();
	layer.drawGlow(Palette::Blue);
	checkOuter();
	// The shadow starts at (6, 3), one pixel to the right of the glow.
	Image expected{ output.size(), Palette::Black };
	Rect{ 7, 4, 4, 3 }.overwrite(expected, Palette::Red);
	Rect{ 7, 4, 3, 3 }.overwrite(expected, Palette::Magenta);
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("ShadowLayer2D.move_resize_and_invalid_arguments")
{
	static_assert(not std::is_copy_constructible_v<ShadowLayer2D>);
	CHECK(Format(ShadowQuality::Fast, U"/", ShadowQuality::Balanced, U"/", ShadowQuality::High) == U"Fast/Balanced/High");
	constexpr Size size{ 4, 4 };
	CHECK_THROWS_AS((void)(ShadowLayer2D{ Size{ 0, 1 } }), Error);
	CHECK_THROWS_AS((void)(ShadowLayer2D{ size, static_cast<ShadowQuality>(255) }), Error);
	const RenderTexture output{ size, Palette::White };
	const ScopedRenderTarget2D target{ output };
	ShadowLayer2D layer{ size };
	CHECK(layer.quality() == ShadowQuality::Balanced);
	CHECK_THROWS_AS(layer.drawGlow(Palette::White, -1), Error);
	CHECK_THROWS_AS(layer.drawGlow(Palette::White, std::numeric_limits<double>::quiet_NaN()), Error);
	layer.render(0, [] { Rect{ 4, 4 }.draw(); });
	layer.resize(size);
	CHECK_THROWS_AS(layer.resize({ 1, -1 }), Error);
	CHECK_THROWS_AS(layer.resize({ 16385, 1 }), Error);
	ShadowLayer2D moved{ std::move(layer) };
	CHECK(layer.size() == Size{ 0, 0 });
	CHECK(layer.quality() == ShadowQuality::Balanced);
	CHECK_THROWS_AS(layer.drawShadow({ 0, 0 }), Error);
	CHECK_THROWS_AS(layer.drawGlow(Palette::White), Error);
	CHECK(moved.size() == size);
	moved.drawShadow({ 0, 0 });
	moved.resize({ 3, 3 });
	CHECK(moved.size() == Size{ 3, 3 });
	moved.drawShadow({ 0, 0 });
	moved.drawGlow(Palette::White);
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(Image{ size, Color{ 128 } }, 1));
	bool painted = false;
	for (const double invalid : { -1.0, 192.01, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN() })
	{
		CHECK_THROWS_AS(moved.render(invalid, [&] { painted = true; }), Error);
	}
	CHECK_FALSE(painted);
}
