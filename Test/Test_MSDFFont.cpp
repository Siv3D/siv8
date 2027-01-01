//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
//
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
//
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <algorithm>
# include <limits>
# include "ImageDrawingTestHelper.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/EngineShader/IEngineShader.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Renderer2DCommon.hpp"

# if SIV3D_PLATFORM(WINDOWS) || SIV3D_PLATFORM(MACOS)

# include <msdfgen/ext/resolve-shape-geometry.h>

namespace
{
	constexpr std::array MSDFShaders{ EnginePS::FontMSDF, EnginePS::FontMSDF_Outline,
		EnginePS::FontMSDF_Shadow, EnginePS::FontMSDF_OutlineShadow, EnginePS::FontPrint };
	constexpr std::array MSDFStyles{ TextStyle::Default(),
		TextStyle::Outline(3.75, ColorF{ 0.1, 0.7, 0.3, 0.6 }),
		TextStyle::Shadow(Vec2{ 3.125, 4.6875 }, ColorF{ 0.6, 0.1, 0.2, 0.5 }),
		TextStyle::OutlineShadow(3.75, ColorF{ 0.1, 0.7, 0.3, 0.6 }, Vec2{ 3.125, 4.6875 }, ColorF{ 0.6, 0.1, 0.2, 0.5 }),
		TextStyle::Default() };
	const std::array MSDFTransforms{ Mat3x2::Scale(0.55), Mat3x2::Identity(),
		Mat3x2::Scale(1.6), Mat3x2::Scale(1.3, 0.7).rotated(29_deg) };

	template <class Draw>
	Image CaptureMSDFDraw(Draw&& draw)
	{
		const ColorF background = Scene::GetBackground();
		const ScopeExit restore{ [&] { Scene::SetBackground(background); } };
		Scene::SetBackground(ColorF{ 0.08, 0.12, 0.18 });
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedViewport2D viewport{ none };
		const ScopedScissorRect2D scissor{ none };
		const ScopedColorMul2D mul{ ColorF{ 0.8, 0.6, 0.9, 0.75 }, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D add{ ColorF{ 0.1, -0.05, 0.15 }, ScopedColorAdd2D::Target::Set };
		const ScopedRenderStates2D states{ BlendState::Default2D, RasterizerState::Default2D, SamplerState::ClampLinear };
		REQUIRE(System::Update());
		draw();
		ScreenCapture::RequestCurrentFrame();
		REQUIRE(System::Update());
		REQUIRE(ScreenCapture::HasNewFrame());
		Image result = ScreenCapture::GetFrame();
		REQUIRE(result.width() >= 520);
		REQUIRE(result.height() >= 360);
		return result;
	}

	void DrawMSDFGlyphs(const TextureRegion& glyph)
	{
		for (size_t style = 0; style < MSDFShaders.size(); ++style)
		{
			const ScopedCustomShader2D shader{ SIV3D_ENGINE(EngineShader)->getPS(MSDFShaders[style]) };
			Graphics2D::SetMSDFParameters(MSDFStyles[style], 24);
			for (size_t row = 0; row < MSDFTransforms.size(); ++row)
			{
				const Transformer2D transform{ MSDFTransforms[row].translated(50 + style * 100, 50 + row * 80) };
				glyph.drawAt(0, 0, ColorF{ 0.9, 0.7, 0.4, 0.8 });
			}
		}
	}

	Image RenderMSDF(const Size size, auto draw)
	{
		REQUIRE(System::Update());
		const RenderTexture canvas{ size, ColorF{ 0, 0 } };
		const ScopedRenderTarget2D target{ canvas };
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		const ScopedScissorRect2D scissor{ none };
		const ScopedColorMul2D mul{ 1.0, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D add{ Float3{ 0, 0, 0 }, ScopedColorAdd2D::Target::Set };
		const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D, SamplerState::ClampLinear };
		draw();
		Image image;
		REQUIRE(canvas.readAsImage(image));
		return image;
	}
}

TEST_CASE("MSDFFont.resolve_overlapping_strokes")
{
	msdfgen::Shape shape;
	const auto addStroke = [&](double left, double top, double right, double bottom)
	{
		auto& contour = shape.addContour();
		contour.addEdge(msdfgen::EdgeHolder{ { left, top }, { right, top } });
		contour.addEdge(msdfgen::EdgeHolder{ { right, top }, { right, bottom } });
		contour.addEdge(msdfgen::EdgeHolder{ { right, bottom }, { left, bottom } });
		contour.addEdge(msdfgen::EdgeHolder{ { left, bottom }, { left, top } });
	};
	addStroke(0, 4, 10, 6);
	addStroke(4, 0, 6, 10);

	REQUIRE(msdfgen::resolveShapeGeometry(shape));
	REQUIRE(shape.validate());
	REQUIRE(shape.contours.size() == 1);

	// The crossing must stay filled without interior edges in the distance field.
	msdfgen::Scanline line;
	shape.scanline(line, 5);
	CHECK(line.countIntersections(11) == 2);
	CHECK(line.filled(5, msdfgen::FILL_NONZERO));
	shape.scanline(line, 2);
	CHECK_FALSE(line.filled(2, msdfgen::FILL_NONZERO));
	CHECK(line.filled(5, msdfgen::FILL_NONZERO));
}

TEST_CASE("MSDFFont.bitmap_preference_and_advances")
{
	// The bundled M+ faces have outlines only. Requesting a strike must preserve antialiasing.
	const auto check = [](const Typeface face, const bool synthetic)
	{
		CAPTURE(face, synthetic);
		const FontOptions options{ .bold = synthetic, .preferEmbeddedBitmap = true };
		const Font reference{ FontMethod::Bitmap, 40, face, FontOptions{ .bold = synthetic } };
		const Font bitmap{ FontMethod::Bitmap, 40, face, options };
		const Font msdf{ FontMethod::MSDF, 40, face, options };
		REQUIRE(reference);
		REQUIRE(bitmap);
		REQUIRE(msdf);
		REQUIRE(bitmap.properties().availableBitmapSizes.isEmpty());
		const auto glyph = bitmap.generateBitmapGlyph(U'A');
		CHECK(glyph.image == reference.generateBitmapGlyph(U'A').image);
		CHECK(std::any_of(glyph.image.begin(), glyph.image.end(), [](const Color c)
		{
			return ((0 < c.a) && (c.a < 255));
		}));

		for (const auto* font : { &bitmap, &msdf })
		{
			CAPTURE(font->method());
			const auto advances = (*font)(U"A あ").getXAdvances();
			REQUIRE(advances.size() == 3);
			CHECK(advances[0] == glyph.advance);
			CHECK(advances[0] == font->getXAdvance(U'A'));
			CHECK(advances[0] == font->generateOutlineGlyph(U'A').advance);
			CHECK(advances[1] == font->spaceXAdvance());
			CHECK(advances[2] == font->getXAdvance(U'あ'));
		}
	};

	check(Typeface::Regular, false);
	check(Typeface::Bold, false);
	check(Typeface::Regular, true);
}

TEST_CASE("MSDFFont.percentage_parameters")
{
	constexpr auto symmetric = TextStyle::Outline(5);
	CHECK(symmetric.innerThickness == 2.5f);
	CHECK(symmetric.outerThickness == 2.5f);

	constexpr Vec2 offset{ -3, 5 };
	constexpr auto style = TextStyle::OutlineShadow(2, 4, offset);
	CHECK(style.innerThickness == 2);
	CHECK(style.outerThickness == 4);
	CHECK(style.shadowOffset == Float2{ -3, 5 });
	// A base size of 100 gives a 2-texel inset and a 4-texel outset in the 16-texel distance range.
	CHECK(style.getShaderParams(100) == Float4{ 0.625f, 0.25f, -3, 5 });
	CHECK(style.getShaderParams(50) == Float4{ 0.5625f, 0.375f, -1.5f, 2.5f });
	CHECK(TextStyle::Shadow(offset).getShaderParams(100) == Float4{ 0.5f, 0.5f, -3, 5 });
	CHECK(TextStyle::Outline(0, 4).getShaderParams(100) == Float4{ 0.5f, 0.25f, 0, 0 });
	CHECK(TextStyle::OutlineShadow(0, Vec2{ 0, 0 }).getShaderParams(100) == TextStyle::Default().getShaderParams(100));
	CHECK(TextStyle::Glow(1).getShaderParams(32) == Float4{ 2, 0, 0, 0 });
}

TEST_CASE("MSDFFont.true_distance_parameters")
{
	constexpr Vec2 offset{ -3, 5 };
	constexpr ColorF tint{ 0.25, 0.5, 1.0, 0.5 };
	constexpr auto round = TextStyle::RoundOutline(6, tint);
	CHECK(round.innerThickness == 3);
	CHECK(round.outerThickness == 3);
	CHECK(round.outlineColor == tint.premultiplied().toFloat4());
	CHECK(TextStyle::RoundOutlineShadow(6, tint, offset, tint).getShaderParams(100) == Float4{ 0.6875f, 3, -3, 5 });
	CHECK(TextStyle::RoundOutlineShadow(2, 6, offset).getShaderParams(50) == Float4{ 0.5625f, 3, -1.5f, 2.5f });
	CHECK(TextStyle::RoundOutline(0, 20).getShaderParams(100).y == 16);

	constexpr auto soft = TextStyle::SoftShadow(offset, 4, tint);
	constexpr auto halo = TextStyle::OuterGlow(8, tint);
	CHECK(soft.radius == 4);
	CHECK(soft.shadowColor == tint.premultiplied().toFloat4());
	CHECK(halo.outlineColor == tint.premultiplied().toFloat4());
	CHECK(soft.getShaderParams(50) == Float4{ 2, 0.5f, -1.5f, 2.5f });
	CHECK(halo.getShaderParams(100) == Float4{ 8, 0.125f, 0, 0 });
	CHECK(TextStyle::SoftShadow(offset, 0, tint).getShaderParams(100) == Float4{ 0, 0, -3, 5 });
	CHECK(TextStyle::OuterGlow(0, tint).getShaderParams(100) == Float4{ 0, 0, 0, 0 });
	CHECK(TextStyle::SoftShadow(offset, 40, tint).getShaderParams(100).x == 8);
	CHECK(TextStyle::OuterGlow(40, tint).getShaderParams(100).x == 16);
}

TEST_CASE("MSDFFont.true_distance_encoding")
{
	const Font font{ FontMethod::MSDF, 48, 18, Typeface::Black };
	REQUIRE(font);
	const auto glyph = font.generateMSDFGlyph(U'H');
	REQUIRE(glyph.image.width() > 36);
	REQUIRE(glyph.image.height() > 36);
	const auto row = glyph.image[glyph.image.height() / 2];
	// On the straight left stem, the RGB median and A measure the same signed distance.
	// A encodes d = 0 at 170, with 255 / 24 levels per texel even beyond the RGB range.
	CHECK(row[0].a == 0);
	CHECK(row[6].a > 0);
	CHECK(Abs((int32(row[18].a) - row[6].a) - 128) <= 1);
	for (int32 x = 12; x <= 19; ++x)
	{
		CAPTURE(x);
		const auto [r, g, b, a] = row[x];
		const int32 median = Max(Min(r, g), Min(Max(r, g), b));
		CHECK(Abs(3 * int32(a) - (2 * median + 255)) <= 4);
	}
}

TEST_CASE("MSDFFont.true_distance_drawing")
{
	// Constant A strips represent distances -16, -8, 0, +8, and about -4 texels.
	// RGB deliberately encodes an empty fill, so all visible color must come from the effect.
	Image atlas{ 128, 8, Color{ 0, 0 } };
	Rect{ 16, 0, 16, 8 }.overwrite(atlas, Color{ 0, 85 });
	Rect{ 32, 0, 16, 8 }.overwrite(atlas, Color{ 0, 170 });
	Rect{ 48, 0, 16, 8 }.overwrite(atlas, Color{ 0, 255 });
	Rect{ 64, 0, 16, 8 }.overwrite(atlas, Color{ 0, 128 });
	const Texture texture{ atlas, TextureDesc::SDF };
	REQUIRE(texture);
	const Image image = RenderMSDF({ 128, 64 }, [&]
	{
		const auto draw = [&](int32 row, const TextStyle& style)
		{
			const ScopedCustomShader2D shader{ Font::GetPixelShader(FontMethod::MSDF, style.type) };
			Graphics2D::SetMSDFParameters(style, 64);
			texture.draw(0, row * 8);
		};
		constexpr Vec2 shift{ -25, 0 }; // One strip to the left
		draw(0, TextStyle::RoundOutline(0, 12.5, Palette::Red));
		draw(1, TextStyle::RoundOutlineShadow(0, 12.5, Palette::Red, shift, Palette::Blue));
		draw(2, TextStyle::SoftShadow(shift, 12.5, Palette::Blue));
		draw(3, TextStyle::OuterGlow(25, Palette::Red));
		draw(4, TextStyle::Glow(1));
		draw(5, TextStyle::RoundOutline(0, 100, Palette::Red));
		draw(6, TextStyle::OuterGlow(100, Palette::Red));
		draw(7, TextStyle::SoftShadow(Vec2{ 0, 0 }, 100, Palette::Blue));
	});
	CHECK(Abs(int32(image[4][24].r) - 128) <= 1);
	CHECK(image[4][40] == Color{ 255, 0, 0, 255 });
	CHECK(Abs(int32(image[12][8].b) - 128) <= 1);
	CHECK(Abs(int32(image[12][24].r) - 128) <= 1);
	CHECK(Abs(int32(image[12][24].b) - 128) <= 1);
	CHECK(image[12][24].a == 255);
	CHECK(image[20][8].a == 0);
	CHECK(Abs(int32(image[20][24].b) - 128) <= 1);
	CHECK(image[20][40] == Color{ 0, 0, 255, 255 });
	CHECK(Abs(int32(image[28][24].r) - 64) <= 1);
	CHECK(image[36][24].a == 0);
	CHECK(image[36][40].a == 255);
	CHECK(Abs(int32(image[36][72].a) - 129) <= 1);
	// A saturated exterior must stay transparent even if the requested effect exceeds its range.
	CHECK(image[44][8].a == 0);
	CHECK(image[52][8].a == 0);
	CHECK(image[60][8].a == 0);
}

TEST_CASE("MSDFFont.zero_true_distance_effects")
{
	const Font font{ FontMethod::MSDF, 48, 12, Typeface::Black };
	REQUIRE(font);
	constexpr Vec2 offset{ 0, 6 };
	const auto render = [&](const std::array<TextStyle, 4>& styles)
	{
		return RenderMSDF({ 192, 320 }, [&]
		{
			for (int32 i = 0; i < 4; ++i)
			{
				font(U"A★").draw(styles[i], 24, 16 + 80 * i);
			}
		});
	};
	const auto reference = render({ TextStyle::Default(), TextStyle::Shadow(offset, Palette::Blue),
		TextStyle::Shadow(offset, Palette::Blue), TextStyle::Default() });
	const auto actual = render({ TextStyle::RoundOutline(0, Palette::Red),
		TextStyle::RoundOutlineShadow(0, 0, Palette::Red, offset, Palette::Blue),
		TextStyle::SoftShadow(offset, 0, Palette::Blue), TextStyle::OuterGlow(0, Palette::Red) });
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(reference));
}

TEST_CASE("MSDFFont.percentage_drawing")
{
	// Synthetic vertical edge at x = 8. A 40-unit font has a 2-texel outer stroke and 4-texel left shadow.
	Image atlas{ 16, 8 };
	for (int32 x = 0; x < 16; ++x)
	{
		Rect{ x, 0, 1, 8 }.overwrite(atlas, Color{ static_cast<uint8>(x * 16 + 8) });
	}
	const Texture texture{ atlas, TextureDesc::SDF };
	REQUIRE(texture);
	const Image image = RenderMSDF({ 32, 24 }, [&]
	{
		const ScopedCustomShader2D shader{ SIV3D_ENGINE(EngineShader)->getPS(EnginePS::FontMSDF_OutlineShadow) };
		Graphics2D::SetMSDFParameters(TextStyle::OutlineShadow(0, 5, Palette::Red, Vec2{ -10, 0 }, Palette::Blue), 40);
		texture.draw(0, 0, Palette::Black);
		texture.scaled(2).draw(0, 8, Palette::Black);
	});
	for (const int32 scale : { 1, 2 })
	{
		CAPTURE(scale);
		const auto row = image[(scale == 1) ? 4 : 16];
		int32 outline = 0, shadow = 0;
		for (int32 x = 0; x < (16 * scale); ++x)
		{
			outline += (row[x].r > 127);
			shadow += (row[x].b > 127);
		}
		CHECK(outline == (2 * scale));
		CHECK(shadow == (4 * scale));
	}
}

TEST_CASE("MSDFFont.coverage_limits")
{
	// Constant distance strips keep every sample, including the shifted shadow, clear of filter boundaries.
	Image atlas{ 512, 128, Color{ 0 } };
	Rect{ 128, 0, 128, 128 }.overwrite(atlas, Color{ 8 });
	Rect{ 256, 0, 128, 128 }.overwrite(atlas, Color{ 128 });
	Rect{ 384, 0, 128, 128 }.overwrite(atlas, Color{ 255 });
	const Texture texture{ atlas, TextureDesc::SDF };
	REQUIRE(texture);
	const Image image = RenderMSDF({ 512, 64 }, [&]
	{
		const auto strip = texture(Rect{ 0, 0, 512, 8 });
		const auto draw = [&](int32 row, EnginePS ps, const TextStyle& style)
		{
			const ScopedCustomShader2D shader{ SIV3D_ENGINE(EngineShader)->getPS(ps) };
			Graphics2D::SetMSDFParameters(style, 128);
			strip.draw(0, row * 8);
		};
		draw(0, EnginePS::FontMSDF, TextStyle::Default());
		draw(1, EnginePS::FontMSDF_Outline, TextStyle::Outline(0.0));
		draw(2, EnginePS::FontMSDF_Outline, TextStyle::Outline(0.25));
		draw(3, EnginePS::FontMSDF_OutlineShadow, TextStyle::OutlineShadow(0.25, Palette::Black, Vec2{ 3.125, 0 }, ColorF{ 0, 0 }));
		draw(4, EnginePS::FontMSDF_Outline, TextStyle::Outline(0.0, 7.5, Palette::Black));
		draw(5, EnginePS::FontMSDF_OutlineShadow, TextStyle::OutlineShadow(0.0, 7.5, Vec2{ 3.125, 0 }));
		for (size_t i = 0; i < MSDFShaders.size(); ++i)
		{
			const ScopedCustomShader2D shader{ SIV3D_ENGINE(EngineShader)->getPS(MSDFShaders[i]) };
			Graphics2D::SetMSDFParameters(TextStyle::OutlineShadow(3.75, Vec2{ 3.125, 4.6875 }), 128);
			texture.scaled(1.0 / 32).draw(static_cast<int32>(i) * 16, 48);
		}
	});
	CHECK(image[4][320] == image[12][320]);
	CHECK(image[20][320] == image[28][320]);
	CHECK(image[20][320].r < image[4][320].r);
	CHECK(image[36][64].a == 0);
	CHECK(image[44][64].a == 0);
	CHECK(Abs(int32(image[36][192].a) - 128) <= 1);
	for (size_t i = 0; i < MSDFShaders.size(); ++i)
	{
		CAPTURE(i);
		CHECK(image[50][i * 16 + 2].a == 0);
		CHECK(image[50][i * 16 + 14].a == 255);
	}
}

TEST_CASE("MSDFFont.fallback_style_parameters")
{
	const Font font{ FontMethod::MSDF, 64, 8 };
	const Font icons{ FontMethod::MSDF, 32, 8, Typeface::Icon_MaterialDesign };
	REQUIRE(font);
	REQUIRE(font.addFallback(icons));

	// Use identical integer positions for the mixed run and each independently styled glyph.
	struct PlaceGlyphs final : ITextEffect
	{
		int32 column = 0;
		int32 row = 0;
		void draw(const TextureRegion& region, const GlyphContext& context) const override
		{
			region.draw(128 * (column + context.index), 128 * row);
		}
	};
	constexpr Vec2 offset{ 6.25, 3.125 };
	constexpr std::array styles{
		TextStyle::OutlineShadow(2.5, Palette::Red, offset, Palette::Blue),
		TextStyle::RoundOutlineShadow(2.5, Palette::Red, offset, Palette::Blue),
		TextStyle::SoftShadow(offset, 3, Palette::Blue),
		TextStyle::OuterGlow(6, Palette::Red) };
	constexpr Size size{ 384, 128 * static_cast<int32>(styles.size()) };
	const Image reference = RenderMSDF(size, [&]
	{
		PlaceGlyphs effect;
		for (const auto& style : styles)
		{
			effect.column = 0;
			font(U"A").draw(style, 0, 0, effect);
			effect.column = 1;
			icons(U"\U000F02DC").draw(style, 64.0, 0, 0, effect);
			effect.column = 2;
			font(U"A").draw(style, 0, 0, effect);
			++effect.row;
		}
	});
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		CAPTURE(direction);
		const auto mixed = font(direction, U"A\U000F02DCA");
		REQUIRE(mixed.resolvedGlyphs().size() == 3);
		REQUIRE(mixed.resolvedGlyphs()[1].fontIndex == 1);
		const Image actual = RenderMSDF(size, [&]
		{
			PlaceGlyphs effect;
			for (const auto& style : styles)
			{
				mixed.draw(style, 0, 0, effect);
				++effect.row;
			}
		});
		CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(reference));
	}
}

TEST_CASE("MSDFFont.nested_effect_restores_custom_shader_across_fallback")
{
	if (not Font::IsAvailable(Typeface::ColorEmoji))
	{
		return;
	}
	const Font font{ FontMethod::MSDF, 40, Typeface::Regular };
	const Font emoji{ FontMethod::Bitmap, 32, Typeface::ColorEmoji };
	REQUIRE(font.addFallback(emoji));

	struct Nested final : ITextEffect
	{
		DrawableText other;
		mutable Array<Optional<PixelShader>> shaders;

		void draw(const TextureRegion&, const GlyphContext&) const override
		{
			shaders.push_back(Graphics2D::GetCustomPixelShader());
			other.draw(TextStyle::Outline(2, Palette::Red), 0, 0, TextEffect::NoDraw{});
			CHECK(Graphics2D::GetCustomPixelShader() == shaders.back());
		}
	};
	const auto& custom = SIV3D_ENGINE(EngineShader)->getPS(EnginePS::Shape2D);
	const ScopedCustomShader2D scoped{ custom };
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		CAPTURE(direction);
		const auto mixed = font(direction, U"A🌙B");
		REQUIRE(mixed.resolvedGlyphs().size() == 3);
		REQUIRE(mixed.resolvedGlyphs()[1].fontIndex == 1);
		for (const auto& style : { TextStyle::CustomTextFontShader(), TextStyle::CustomColorFontShader() })
		{
			CAPTURE(style.type);
			Nested effect;
			effect.other = font(direction, U"X");
			mixed.draw(style, 0, 0, effect);
			REQUIRE(effect.shaders.size() == 3);
			const bool customText = (style.type == TextStyle::Type::CustomTextFontShader);
			CHECK(effect.shaders[0] == (customText ? custom : Font::GetPixelShader(FontMethod::MSDF)));
			CHECK(effect.shaders[1] == (customText ? Font::GetPixelShader(FontMethod::Bitmap) : custom));
			CHECK(effect.shaders[2] == effect.shaders[0]);
			CHECK(Graphics2D::GetCustomPixelShader() == custom);
			if (direction == ReadingDirection::LeftToRight)
			{
				const auto expected = effect.shaders;
				effect.shaders.clear();
				REQUIRE(mixed.draw(style, RectF{ 0, 0, 280, 128 }, effect).fits());
				CHECK((effect.shaders == expected));
				CHECK(Graphics2D::GetCustomPixelShader() == custom);
			}
		}
	}
}

TEST_CASE("MSDFFont.nested_effect_restores_style")
{
	const Font outer{ FontMethod::MSDF, 48, 8, Typeface::Regular };
	const Font inner{ FontMethod::MSDF, 32, 8, Typeface::Bold };
	const auto outerStyle = TextStyle::Outline(2.5, Palette::Red);
	const auto innerStyle = TextStyle::Shadow({ 2, 3 }, Palette::Blue);

	struct Nested final : ITextEffect
	{
		DrawableText other;
		TextStyle style;
		const TextLine* prepared = nullptr;

		void draw(const TextureRegion& region, const GlyphContext& context) const override
		{
			if (prepared)
			{
				REQUIRE(prepared->draw(style, Vec2{ 96, 12 }));
			}
			else
			{
				other.draw(style, 96, 12);
			}
			region.draw(context.pos);
		}
	};
	Nested effect;
	effect.other = inner(U"B");
	effect.style = innerStyle;
	const auto label = outer(U"A");
	constexpr Size size{ 160, 96 };
	const Image reference = RenderMSDF(size, [&]
	{
		effect.other.draw(innerStyle, 96, 12);
		label.draw(outerStyle, 12, 12);
	});
	const Image actual = RenderMSDF(size, [&] { label.draw(outerStyle, 12, 12, effect); });
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(reference));

	const TextLine prepared{ inner, U"B" };
	effect.prepared = &prepared;
	const Image nested = RenderMSDF(size, [&] { label.draw(outerStyle, 12, 12, effect); });
	CHECK_THAT(nested, s3d::ImageDrawingTest::ImageEquals(reference));
}

TEST_CASE("MSDFFont.prepared_line_custom_shaders")
{
	if (not Font::IsAvailable(Typeface::ColorEmoji))
	{
		return;
	}
	const Font font{ FontMethod::MSDF, 40, Typeface::Regular };
	REQUIRE(font.addFallback(Font{ 32, Typeface::ColorEmoji }));
	const Image blue{ 8, 8, Palette::Blue };
	const TextIcon icon{ blue, U"button" };
	const TextLine line{ font, RichText{}.append(U"A🌙B").append(icon, { .backgroundColor = Palette::Red }) };
	REQUIRE(line.runs().size() == 4);
	const auto& button = line.runs().back();
	const Vec2 base{ 12, 64 };
	constexpr Size size{ 224, 96 };
	// Shape2D paints the entire quad. Only the selected kind of glyph should lose its texture.
	const auto& custom = SIV3D_ENGINE(EngineShader)->getPS(EnginePS::Shape2D);
	for (const auto& style : { TextStyle::CustomTextFontShader(), TextStyle::CustomColorFontShader() })
	{
		CAPTURE(style.type);
		const Image expected = RenderMSDF(size, [&]
		{
			RectF{ base.x + button.pen.x, base.y - line.ascender(), button.advance.x, line.height() }.draw(Palette::Red);
			{
				const ScopedCustomShader2D shader{ custom };
				font(U"A🌙B").drawBase(style, base, Palette::Green);
			}
			icon.drawBase(button.size, (base + button.pen), Palette::Green);
		});
		const Image actual = RenderMSDF(size, [&]
		{
			const ScopedCustomShader2D shader{ custom };
			REQUIRE(line.drawBase(style, base, Palette::Green));
			CHECK(Graphics2D::GetCustomPixelShader() == custom);
		});
		CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected));
	}
}

TEST_CASE("MSDFFont.span_style_switches")
{
	const Font font{ FontMethod::MSDF, 32, 8, Typeface::CJK_Regular_JP };
	const auto red = TextStyle::Outline(0, 5, Palette::Red);
	const auto blue = TextStyle::Outline(0, 5, Palette::Blue);
	const auto custom = TextStyle::CustomTextFontShader();
	const Image square{ 8, 8, Palette::Green };
	const TextIcon icon{ square };
	RichText text;
	// The first three glyphs use the same shader and base size. Only the outline color changes.
	text.append(U"あ").append(U"い", { .textStyle = blue }).append(U"う")
		.append(U"え", { .textStyle = TextStyle::Default() }).append(U"お", { .textStyle = custom })
		.append(icon, { .strikethrough = Palette::Gold, .textStyle = blue });
	const TextLine line{ font, text };
	const Vec2 base{ 12, 60 };
	constexpr Size size{ 224, 96 };
	const auto& ps = SIV3D_ENGINE(EngineShader)->getPS(EnginePS::Shape2D);
	const Image expected = RenderMSDF(size, [&]
	{
		// Only the outline goes behind the preceding glyph's custom quad.
		const Vec2 button = base.movedBy(160, 0);
		const RectF strike{ button.x, (button.y - 32 * 0.39), icon.advance(32), (32 * 0.08) };
		strike.drawFrame(0, (32 * 0.05), Palette::Blue);
		font(U"あ").drawBase(red, base);
		font(U"い").drawBase(blue, base.movedBy(32, 0));
		font(U"う").drawBase(red, base.movedBy(64, 0));
		font(U"え").drawBase(base.movedBy(96, 0));
		{
			const ScopedCustomShader2D shader{ ps };
			font(U"お").drawBase(custom, base.movedBy(128, 0));
		}
		icon.drawBase(32, button);
		strike.draw(Palette::Gold);
	});
	const Image actual = RenderMSDF(size, [&]
	{
		const ScopedCustomShader2D shader{ ps };
		REQUIRE(line.drawBase(red, base));
		CHECK(Graphics2D::GetCustomPixelShader() == ps);
	});
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected));
}

TEST_CASE("MSDFFont.paragraph_effect_preserves_outer_layout")
{
	const Font font{ FontMethod::MSDF, 36, 8, Typeface::Regular };
	const Font other{ FontMethod::MSDF, 24, 8, Typeface::Bold };
	const auto outer = font(U"AV\nBC");
	const auto inner = other(U"Z");
	const auto style = TextStyle::Outline(3, Palette::Red);
	const auto shadow = TextStyle::Shadow({ 2, 3 }, Palette::Blue);
	const RectF area{ 12, 8, 128, 144 };
	const RectF small{ 144, 8, 72, 64 };
	const TextDrawOptions options{ .wrap = TextWrap::Phrase, .maxLines = 2, .lineGap = 4 };
	constexpr Size size{ 224, 160 };
	const Image reference = RenderMSDF(size, [&]
	{
		REQUIRE(inner.draw(shadow, small).fits());
		outer.draw(style, area.pos);
	});
	const Image direct = RenderMSDF(size, [&]
	{
		REQUIRE(inner.draw(shadow, small).fits());
		REQUIRE(outer.draw(style, area).fits());
	});
	CHECK_THAT(direct, s3d::ImageDrawingTest::ImageEquals(reference));

	struct Nested final : ITextEffect
	{
		const DrawableText* label;
		RectF* outerArea;
		DrawableText other;
		TextStyle style;
		RectF box;

		void draw(const TextureRegion& region, const GlyphContext& context) const override
		{
			if (context.index == 0)
			{
				outerArea->x += 80;
				CHECK_FALSE(label->fits(box).fits);
				REQUIRE(other.draw(style, box).fits());
			}
			region.draw(context.pos);
		}
	};
	Nested effect;
	RectF movingArea = area;
	effect.outerArea = &movingArea;
	effect.label = &outer;
	effect.other = inner;
	effect.style = shadow;
	effect.box = small;
	const auto measured = outer.fits(style, area, options);
	REQUIRE(measured.fits);
	const Image expected = RenderMSDF(size, [&]
	{
		REQUIRE(inner.draw(shadow, small).fits());
		REQUIRE(outer.draw(style, area, options).fits());
	});
	const Image actual = RenderMSDF(size, [&]
	{
		const auto result = outer.draw(style, movingArea, options, effect);
		REQUIRE(result.fits());
		CHECK(result.region == measured.region);
	});
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected));
}

TEST_CASE("MSDFFont.atlas_dimensions")
{
	const Font font{ FontMethod::MSDF, 24, 8 };
	REQUIRE(font);
	for (const char32 ch : { U'A', U'あ' })
	{
		INFO("code point = " << static_cast<uint32>(ch));
		const auto glyph = font.generateMSDFGlyph(ch);
		REQUIRE(not glyph.image.isEmpty());
		REQUIRE(glyph.image.width() < 80);
		REQUIRE(glyph.image.height() < 80);
		Image reference;
		for (const Size size : { Size{ 128, 128 }, Size{ 512, 128 }, Size{ 128, 256 }, Size{ 768, 256 } })
		{
			INFO("atlas = " << size);
			// Keep glyph texels and their pixel position fixed; only atlas dimensions change.
			const Point origin{ 16, 16 };
			Image atlas{ size, Color{ 0, 0, 0, 0 } };
			glyph.image.overwrite(atlas, origin);
			const Texture texture{ atlas, TextureDesc::SDF };
			REQUIRE(texture);
			const auto region = texture(Rect{ origin, glyph.image.size() });
			const auto actual = CaptureMSDFDraw([&] { DrawMSDFGlyphs(region); });
			if (reference.isEmpty())
			{
				reference = actual;
			}
			for (int32 style = 0; style < 5; ++style)
			{
				INFO("style = " << style);
				int32 differences = 0;
				int32 visiblePixels = 0;
				for (int32 y = 10; y < 330; ++y)
				{
					for (int32 x = (style * 100); x < (style + 1) * 100; ++x)
					{
						const Color a = actual[y][x], b = reference[y][x];
						// Atlas UV normalization and filtering can differ by one RGBA8 unit.
						differences += (Abs(int32(a.r) - int32(b.r)) > 1
							|| Abs(int32(a.g) - int32(b.g)) > 1 || Abs(int32(a.b) - int32(b.b)) > 1
							|| Abs(int32(a.a) - int32(b.a)) > 1);
						visiblePixels += (a != actual[0][0]);
					}
				}
				CHECK(differences == 0);
				CHECK(visiblePixels > 100);
			}
		}
	}
}

TEST_CASE("MSDFFont.scoped_color_mul_styles")
{
	// Style PMA colors and the straight scoped multiplier retain separate shader constants.
	static_assert(sizeof(PSConstants2D) == 80);
	static_assert(offsetof(PSConstants2D, patternBackgroundColorMul) == 0);
	static_assert(offsetof(PSConstants2D, sdfOuterColorPMA) == 48);
	static_assert(offsetof(PSConstants2D, sdfShadowColorPMA) == 64);
	using Mul = ScopedColorMul2D;
	using Add = ScopedColorAdd2D;
	const Font font{ FontMethod::MSDF, 48, 8 };
	REQUIRE(font);
	const SceneConfig oldConfig = Scene::GetConfig();
	const ScopeExit restoreScene{ [&] { Scene::Configure(oldConfig); } };
	Scene::Configure(SceneConfig::Fixed({ 720, 440 }, SceneResolutionMode::SceneSize));
	const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
	const ColorF textColor{ 0.75, 0.5, 0.25, 0.625 };
	const ColorF outerColor{ 0.75, 0.5, 1.0, 0.5 };
	const auto style = [](const int32 variant, const ColorF& tint)
	{
		const ColorF outline = (ColorF{ 0.75, 0.25, 0.5, 0.75 } * tint);
		const ColorF shadow = (ColorF{ 0.25, 0.75, 1.0, 0.5 } * tint);
		switch (variant)
		{
		case 0: return TextStyle::Outline(5, outline);
		case 1: return TextStyle::Shadow(Vec2{ 6.25, 4.6875 }, shadow);
		case 2: return TextStyle::OutlineShadow(5, outline, Vec2{ 6.25, 4.6875 }, shadow);
		case 3: return TextStyle::RoundOutline(5, outline);
		case 4: return TextStyle::RoundOutlineShadow(5, outline, Vec2{ 6.25, 4.6875 }, shadow);
		case 5: return TextStyle::SoftShadow(Vec2{ 6.25, 4.6875 }, 5, shadow);
		case 6: return TextStyle::OuterGlow(8, outline);
		default: return TextStyle::Glow(0.8);
		}
	};
	const auto draw = [&](const int32 column, const int32 row, const int32 variant, const ColorF& tint)
	{
		// The reference bakes tint into straight colors before TextStyle creates PMA.
		font(U"A").draw(style(variant, tint), Vec2{ 20 + column * 85, 20 + row * 100 }, textColor * tint);
	};
	const auto capture = [&](auto render, const Float3& add)
	{
		return CaptureMSDFDraw([&]
		{
			const Mul resetMul{ 1.0, Mul::Target::Set };
			const Add resetAdd{ add, Add::Target::Set };
			render();
		});
	};
	const std::array effective{
		ColorF{ 1.0 }, outerColor, outerColor * ColorF{ 1.0, 0.5 }, outerColor * ColorF{ 1.0, 0.0 },
		outerColor * ColorF{ 1.0, 0.5 }, ColorF{ 1.0 }, outerColor, ColorF{ 1.0 } };
	for (const Float3 add : { Float3{ 0, 0, 0 }, Float3{ 0.125f, -0.0625f, 0.25f } })
	{
		INFO("ColorAdd = " << add);
		const Image reference = capture([&]
		{
			for (int32 row = 0; row < 3; ++row)
			{
				for (int32 column = 0; column < 8; ++column)
				{
					draw(column, row, row, effective[column]);
				}
			}
			for (int32 column = 0; column < 8; ++column)
			{
				draw(column, 3, column, outerColor);
			}
		}, add);
		REQUIRE(reference.size() == Size{ 720, 440 });
		for (int32 row = 0; row < 3; ++row)
		{
			int32 visible = 0;
			int32 transparentDifferences = 0;
			for (int32 y = (20 + row * 100); y < (110 + row * 100); ++y)
			{
				for (int32 x = 10; x < 90; ++x)
				{
					visible += (reference[y][x] != reference[0][0]);
					transparentDifferences += (reference[y][x + 3 * 85] != reference[0][0]);
				}
			}
			CHECK(visible > 100);
			CHECK(transparentDifferences == 0);
		}
		for (const bool flush : { false, true })
		{
			INFO("Flush = " << flush);
			const Image actual = capture([&]
			{
				for (int32 row = 0; row < 3; ++row)
				{
					// Reuse one style while changing only ColorMul, including restoring from zero.
					draw(0, row, row, ColorF{ 1.0 });
					{
						const Mul outer{ outerColor };
						draw(1, row, row, ColorF{ 1.0 });
						{
							const Mul inner{ 1.0, 0.5 };
							draw(2, row, row, ColorF{ 1.0 });
							{
								const Mul invisible{ 1.0, 0.0 };
								draw(3, row, row, ColorF{ 1.0 });
								if (flush) Graphics2D::Flush();
							}
							draw(4, row, row, ColorF{ 1.0 });
							{
								const Mul replace{ 1.0, Mul::Target::Set };
								draw(5, row, row, ColorF{ 1.0 });
							}
						}
						if (flush) Graphics2D::Flush();
						draw(6, row, row, ColorF{ 1.0 });
					}
					draw(7, row, row, ColorF{ 1.0 });
				}
				// Change only the style while the same non-neutral ColorMul remains active.
				const Mul outer{ outerColor };
				for (int32 column = 0; column < 8; ++column)
				{
					draw(column, 3, column, ColorF{ 1.0 });
				}
			}, add);
			CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(reference, 1));
			REQUIRE(actual.size() == reference.size());
			for (int32 row = 0; row < 3; ++row)
			{
				int32 transparentDifferences = 0;
				for (int32 y = (20 + row * 100); y < (110 + row * 100); ++y)
				{
					for (int32 x = (10 + 3 * 85); x < (90 + 3 * 85); ++x)
					{
						transparentDifferences += (actual[y][x] != actual[0][0]);
					}
				}
				CHECK(transparentDifferences == 0);
			}
		}
	}
}

# endif

TEST_CASE("MSDFFont.oversized_image")
{
	const Font large{ FontMethod::MSDF, 20480, Typeface::Mplus_Regular };
	REQUIRE(large);
	const auto tooLarge = large.generateMSDFGlyph(U'田');
	CHECK(tooLarge.image.isEmpty());
	CHECK(tooLarge.advance == 0);
	CHECK(large.generateMSDFGlyph(U' ').advance > 0);

	const Font font{ FontMethod::MSDF, 24, Typeface::CJK_Regular_JP };
	REQUIRE(font);
	REQUIRE(font.generateMSDFGlyphByGlyphIndex(GlyphIndexNotdef).image);
	font.setBufferThickness(std::numeric_limits<int32>::max());
	CHECK(font.generateMSDFGlyph(U'A').image.isEmpty());
	CHECK_FALSE(font.getGlyph(U'A').texture.texture);
	CHECK_FALSE(font.getGlyphByGlyphIndex(GlyphIndexNotdef).texture.texture);
	CHECK_FALSE(font.getTexture());
	font.setBufferThickness(2);
	CHECK(font.getGlyph(U'A').texture.texture);
	CHECK(font.getGlyphByGlyphIndex(GlyphIndexNotdef).texture.size.x > 0);
}

TEST_CASE("MSDFFont.zero_pixel_stroke_keeps_advance")
{
	const Font font{ FontMethod::MSDF, 10, 0, Typeface::Mplus_Regular };
	REQUIRE(font);
	const auto id = font.getGlyphIndex(U'-');
	REQUIRE(id != GlyphIndexNotdef);
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		const auto dash = font.generateMSDFGlyphByGlyphIndex(id, direction);
		REQUIRE(dash.image.isEmpty());
		CHECK(dash.glyphIndex == id);
		CHECK(dash.advance > 0);
		const auto glyphs = font.getGlyphs(U"A-B", { .direction = direction });
		REQUIRE(glyphs.size() == 3);
		CHECK(glyphs[1].advance == dash.advance);
		CHECK(glyphs[0].texture.size.x > 0);
		CHECK(glyphs[2].texture.size.x > 0);
	}
}
