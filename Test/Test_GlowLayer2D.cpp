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
	Image Read(const RenderTexture& output)
	{
		Image image;
		REQUIRE(output.readAsImage(image));
		return image;
	}
}

TEST_CASE("GlowLayer2D.source_and_glow_preserve_destination_alpha")
{
	const Color background{ 0, 0, 17, 91 };
	const RenderTexture output{ Size{ 5, 1 }, background };
	const ScopedRenderTarget2D target{ output };
	GlowLayer2D glow{ Size{ 1, 1 }, 0.5 };
	int calls = 0;
	glow.render([&]
	{
		++calls;
		CHECK(Graphics2D::GetDrawingSize() == Size{ 1, 1 });
		const ScopedRenderStates2D add{ BlendState::Additive };
		for (int i = 0; i < 2; ++i) { Rect{ 1, 1 }.draw(ColorF{ 1, 0.5, 0, 0.125 }); }
	}).drawGlow(16, 0);

	// Additive drawing on transparent black stores light even when alpha stays zero.
	{ const Transformer2D t{ Mat3x2::Translate(1, 0) }; glow.draw(16, 0); }
	{ const Transformer2D t{ Mat3x2::Translate(2, 0) }; glow.drawGlow(0, 2); }
	{ const Transformer2D t{ Mat3x2::Translate(3, 0) }; glow.draw(0, 0.5); }
	{ const Transformer2D t{ Mat3x2::Translate(4, 0) }; glow.draw(256, 0.5); }
	CHECK(calls == 1);
	Image expected{ output.size(), background };
	expected[0][1] = Color{ 64, 32, 17, 91 };
	expected[0][2] = Color{ 128, 64, 17, 91 };
	expected[0][3] = expected[0][4] = Color{ 96, 48, 17, 91 };
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 2));
}

TEST_CASE("GlowLayer2D.bright_sources_retain_energy_before_blurring")
{
	const Size size{ 8, 8 };
	const RenderTexture output{ size, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	GlowLayer2D glow{ size };
	glow.render([&]
	{
		const ScopedRenderStates2D add{ BlendState::Additive };
		Rect{ size }.draw(ColorF{ 0.75, 0, 0 }).draw(ColorF{ 0.75, 0, 0 });
	}).drawGlow(2, 0.5);
	// Clamping to 1 before applying the gain would give 128 instead of 191.
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(Image{ size, Color{ 191, 0, 0 } }, 1));
}

TEST_CASE("GlowLayer2D.scaled_blur_tracks_radius_and_new_source")
{
	constexpr Size size{ 31, 17 }, pixels{ 16, 9 };
	GlowLayer2D glow{ size, 0.5 };
	constexpr TextureFormat format = TextureFormat::R16G16B16A16_Float;
	const RenderTexture source{ pixels, format }, blur{ pixels, format }, reference{ size }, output{ size };
	RenderTextureOps::Workspace work;
	for (const int32 x : { 2, 20 })
	{
		const auto paint = [x] { Rect{ x, 3, 8, 9 }.draw(Color{ 128, 64, 0 }); };
		glow.render([&]
		{
			CHECK(Graphics2D::GetDrawingSize() == pixels);
			paint();
		});
		{
			const ScopedRenderTarget2D target{ source };
			const Transformer2D scale{ Mat3x2::Scale(16.0 / 31, 9.0 / 17) };
			source.clear(ColorF{ 0, 0 });
			paint();
		}
		// Same radius after repainting, different intensities for one cached blur.
		for (const double radius : { 2.0, 10.0, 2.0 })
		{
			CAPTURE(x, radius);
			RenderTextureOps::DualKawaseBlur(source, blur, radius * 0.5, work);
			{
				const ScopedRenderTarget2D target{ reference };
				const ScopedRenderStates2D add{ BlendState::Additive };
				reference.clear(Palette::Black);
				source.resized(size).draw();
				blur.resized(size).draw(ColorF{ 0.75 });
			}
			{
				const ScopedRenderTarget2D target{ output };
				const ScopedRenderStates2D nearest{ SamplerState::ClampNearest };
				output.clear(Palette::Black);
				glow.drawGlow(radius, 0.25).draw(radius, 0.5);
			}
			const Image expected = Read(reference);
			CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 2));
		}
	}
}

TEST_CASE("GlowLayer2D.msaa_isolates_paint_and_restores_scopes_on_failure")
{
	const RenderTexture output{ Size{ 16, 8 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	const ScopedViewport2D viewport{ 1, 1, 14, 7 };
	const ScopedScissorRect2D clip{ 2, 3, 12, 5 };
	const Transformer2D local{ Mat3x2::Translate(2, 0) };
	const Transformer2D camera{ Mat3x2::Translate(0, 1), Transformer2D::Target::SetCamera };
	const ScopedQuadWarp2D warp{ Mat3x3{ Mat3x2::Translate(1, 0) } };
	const ScopedColorMul2D mul{ 0.5, 1, 1, 0.5 };
	const ScopedColorAdd2D add{ 0.25 };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::WireframeCullNone, SamplerState::ClampNearest };
	const auto& engine = *SIV3D_ENGINE(EngineShader);
	const ScopedCustomShader2D shaders{ engine.getVS(EngineVS::Pattern2D), engine.getPS(EnginePS::Shape2D) };
	const auto checkOuter = [&]
	{
		CHECK(Graphics2D::GetDrawingSize() == output.size());
		CHECK(Graphics2D::GetViewport() == Rect{ 1, 1, 14, 7 });
		CHECK(Graphics2D::GetScissorRect() == Rect{ 2, 3, 12, 5 });
		CHECK(Graphics2D::GetBlendState() == BlendState::Opaque);
		CHECK(Graphics2D::GetRasterizerState() == RasterizerState::WireframeCullNone);
		CHECK(Graphics2D::GetPSSamplerState() == SamplerState::ClampNearest);
		CHECK(Graphics2D::GetColorMul() == Float4{ 0.5f, 1, 1, 0.5f });
		CHECK(Graphics2D::GetColorAdd() == Float3::All(0.25f));
		CHECK(Graphics2D::GetCustomVertexShader() == engine.getVS(EngineVS::Pattern2D));
		CHECK(Graphics2D::GetCustomPixelShader() == engine.getPS(EnginePS::Shape2D));
	};

	GlowLayer2D glow{ Size{ 8, 4 }, 1, MSAASampleCount::X4MSAA };
	glow.render([] { Rect{ 8, 4 }.draw(); });
	struct Interrupted {};
	CHECK_THROWS_AS(glow.render([] { Rect{ 8, 4 }.draw(); throw Interrupted{}; }), Interrupted);
	checkOuter();
	glow.draw();
	glow.render([&]
	{
		CHECK_FALSE(Graphics2D::GetCustomVertexShader());
		CHECK_FALSE(Graphics2D::GetCustomPixelShader());
		CHECK(Graphics2D::GetBlendState() == BlendState::Default2D);
		CHECK_THROWS_AS(glow.render([] {}), Error);
		CHECK_THROWS_AS(glow.drawGlow(), Error);
		CHECK_THROWS_AS(glow.resize({ 1, 1 }), Error);
		const ScopedRenderStates2D opaque{ BlendState::Opaque };
		Rect{ 8, 4 }.draw(ColorF{ 1, 0.5, 0, 0.5 });
	}).drawGlow(2);
	checkOuter();
	// The three translations and viewport place the layer at (4, 2) before clipping.
	Image expected{ output.size(), Palette::Black };
	Rect{ 4, 3, 8, 3 }.overwrite(expected, Color{ 32, 32, 0 });
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("GlowLayer2D.move_resize_and_invalid_arguments")
{
	static_assert(not std::is_copy_constructible_v<GlowLayer2D>);
	constexpr Size size{ 4, 4 };
	CHECK_THROWS_AS((void)(GlowLayer2D{ size, 0 }), Error);
	CHECK_THROWS_AS((void)(GlowLayer2D{ size, 1.1 }), Error);
	CHECK_THROWS_AS((void)(GlowLayer2D{ size, 1, static_cast<MSAASampleCount>(3) }), Error);
	const RenderTexture output{ size, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	GlowLayer2D inner{ size }, outer{ size, 0.5 };
	outer.draw();
	outer.render([&] { inner.render([] { Rect{ 4, 4 }.draw(Color{ 64, 0, 0 }); }).drawGlow(0); });
	GlowLayer2D moved{ std::move(outer) };
	CHECK(outer.size() == Size{ 0, 0 });
	moved.resize(size);
	CHECK_THROWS_AS(moved.resize({ 0, 1 }), Error);
	CHECK_THROWS_AS(moved.draw(257), Error);
	CHECK_THROWS_AS(moved.drawGlow(16, -1), Error);
	moved.drawGlow();
	moved.resize({ 3, 3 }); // Logical size changed, but both sizes use a 2 × 2 target.
	CHECK(moved.size() == Size{ 3, 3 });
	moved.draw();
	const Image expected{ size, Color{ 64, 0, 0 } };
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 1));
}
