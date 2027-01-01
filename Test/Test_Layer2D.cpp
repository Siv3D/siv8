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
# include <algorithm>

namespace
{
	template <class... Args>
	concept CanDrawLayer = requires(const Layer2D& layer, Args... args) { layer.draw(args...); };

	static_assert(not CanDrawLayer<double>);
	static_assert(not CanDrawLayer<Vec2, double>);

	Image Read(const RenderTexture& output)
	{
		Image image;
		REQUIRE(output.readAsImage(image));
		return image;
	}
}

TEST_CASE("Layer2D.overlap_fades_once_and_retains_msaa_coverage")
{
	constexpr Size size{ 24, 16 };
	constexpr Color background{ 0, 0, 64, 91 };
	const auto paint = []
	{
		Circle{ 8, 8, 6 }.draw(Palette::White);
		Circle{ 16, 8, 6 }.draw(Palette::White);
	};
	const MSRenderTexture direct{ size, background, Scene::DefaultMSAASampleCount };
	{
		const ScopedRenderTarget2D target{ direct };
		paint();
	}
	direct.resolve();
	Image full;
	REQUIRE(direct.readAsImage(full));
	REQUIRE(std::any_of(full.begin(), full.end(), [](Color c) { return (0 < c.r) && (c.r < 255); }));

	Layer2D layer{ size };
	CHECK(layer.getMSAASampleCount() == Scene::DefaultMSAASampleCount);
	int32 calls = 0;
	layer.render([&] { ++calls; paint(); });
	const RenderTexture output{ size };
	for (const double opacity : { 0.0, 0.5, 1.0 })
	{
		CAPTURE(opacity);
		const ScopedRenderTarget2D target{ output.clear(background) };
		layer.draw(ColorF{ 1.0, opacity });
		// The overlap and either circle alone must both reach 50% red at half opacity.
		Image expected = full;
		for (auto& pixel : expected) { pixel = background.lerp(pixel, opacity); }
		CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 1));
	}
	CHECK(calls == 1);
}

TEST_CASE("Layer2D.modulates_rgb_and_opacity_on_each_draw")
{
	const RenderTexture output{ Size{ 2, 1 }, Palette::Blue };
	const ScopedRenderTarget2D target{ output };
	Layer2D layer{ Size{ 1, 1 }, MSAASampleCount::NoMSAA };
	layer.render([] { Rect{ 1, 1 }.draw(ColorF{ 1, 0.5, 0, 0.5 }); });
	layer.draw(ColorF{ 0.5, 1, 1 });
	layer.draw({ 1, 0 }, ColorF{ 1, 0.5, 1, 0.5 });

	// The two draws leave half and three quarters of the blue background, respectively.
	Image expected{ output.size() };
	expected[0][0] = Color{ 64, 64, 127 };
	expected[0][1] = Color{ 64, 16, 191 };
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("Layer2D.extended_color_range_matches_texture_draw")
{
	const RenderTexture white{ Size{ 1, 1 }, Palette::White };
	Layer2D layer{ white.size(), MSAASampleCount::NoMSAA };
	layer.render([] { Rect{ 1, 1 }.draw(); });

	// A floating-point destination and opaque writes expose unclamped shader output.
	const RenderTexture output{ Size{ 4, 1 }, TextureFormat::R32G32B32A32_Float };
	const ScopedRenderTarget2D target{ output };
	const ScopedRenderStates2D opaque{ BlendState::Opaque };
	constexpr ColorF bright{ 2, -1, 0.5, 1.5 }, negative{ 1, -2, 0, -0.5 };
	layer.draw(bright);
	white.draw(1, 0, bright);
	layer.draw({ 2, 0 }, negative);
	white.draw(3, 0, negative);

	Grid<Float4> pixels;
	REQUIRE(output.read(pixels));
	CHECK(pixels[0][0] == pixels[0][1]);
	CHECK(pixels[0][0] == Float4{ 3, -1.5f, 0.75f, 1.5f });
	CHECK(pixels[0][2] == pixels[0][3]);
	CHECK(pixels[0][2] == Float4{ -0.5f, 1, 0, -0.5f });
}

TEST_CASE("Layer2D.zero_alpha_respects_the_destination_blend")
{
	const RenderTexture white{ Size{ 1, 1 }, Palette::White };
	Layer2D layer{ white.size(), MSAASampleCount::NoMSAA };
	layer.render([] { Rect{ 1, 1 }.draw(); });

	constexpr ColorF transparent{ 1.0, 0.0 };
	const RenderTexture output{ Size{ 4, 1 }, Palette::Red };
	const ScopedRenderTarget2D target{ output };
	{
		const ScopedRenderStates2D blend{ BlendState::Default2D };
		layer.draw(transparent);
		white.draw(1, 0, transparent);
	}
	{
		const ScopedRenderStates2D blend{ BlendState::Opaque };
		layer.draw({ 2, 0 }, transparent);
		white.draw(3, 0, transparent);
	}

	const Image pixels = Read(output);
	CHECK(pixels[0][0] == pixels[0][1]);
	CHECK(pixels[0][1] == Palette::Red);
	CHECK(pixels[0][2] == pixels[0][3]);
	CHECK(pixels[0][3] == Color{ 0, 0 });
}

TEST_CASE("Layer2D.nested_layers_accumulate_premultiplied_color_and_alpha")
{
	constexpr Size size{ 4, 1 };
	Layer2D child{ size, MSAASampleCount::NoMSAA }, parent{ size };
	const RenderTexture output{ size, Palette::Blue };
	const ScopedRenderTarget2D target{ output };
	parent.render([&]
	{
		child.render([]
		{
			Rect{ 0, 0, 2, 1 }.draw(ColorF{ 1, 0, 0, 0.5 });
			Rect{ 1, 0, 2, 1 }.draw(ColorF{ 0, 1, 0, 0.5 });
		}).draw(ColorF{ 1.0, 0.5 });
	}).draw();

	// The overlap starts at (0.25, 0.5, 0, 0.75). Half opacity leaves 5/8 of the blue.
	Image expected{ size, Palette::Blue };
	expected[0][0] = Color{ 64, 0, 191 };
	expected[0][1] = Color{ 32, 64, 159 };
	expected[0][2] = Color{ 0, 64, 191 };
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("Layer2D.texture_shares_repaints_and_survives_resize_and_destruction")
{
	static_assert(std::is_same_v<decltype(std::declval<const Layer2D&>().getTexture()), Texture>);
	const Mesh2D mesh = Mesh2D::Grid(SizeF{ 2, 1 }, Size{ 1, 1 });
	for (const auto samples : { MSAASampleCount::NoMSAA, Scene::DefaultMSAASampleCount })
	{
		CAPTURE(samples);
		const RenderTexture output{ Size{ 3, 1 }, Palette::Blue };
		const ScopedRenderTarget2D target{ output };
		Texture saved;
		{
			Layer2D layer{ Size{ 2, 1 }, samples };
			layer.render([] { Rect{ 2, 1 }.draw(Palette::White); });
			saved = layer.getTexture();
			layer.render([] { Rect{ 1, 1 }.draw(ColorF{ 1, 0, 0, 0.5 }); });
			CHECK(saved == layer.getTexture());

			layer.resize({ 1, 1 });
			layer.render([] { Rect{ 1, 1 }.draw(Palette::Lime); });
			CHECK(saved != layer.getTexture());
			layer.getTexture().draw(2, 0);
		}
		mesh.draw(saved);
		Image expected{ output.size(), Palette::Blue };
		expected[0][0] = Color{ 128, 0, 127 };
		expected[0][2] = Palette::Lime;
		CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 1));
	}
}

TEST_CASE("Layer2D.isolates_paint_and_restores_state_after_failure")
{
	constexpr Color background{ 0, 0, 128 };
	const RenderTexture output{ Size{ 16, 8 }, background };
	const ScopedRenderTarget2D target{ output };
	const ScopedViewport2D viewport{ 1, 1, 14, 7 };
	const ScopedScissorRect2D clip{ 2, 3, 12, 5 };
	const Transformer2D local{ Mat3x2::Translate(2, 0) };
	const Transformer2D camera{ Mat3x2::Translate(0, 1), Transformer2D::Target::SetCamera };
	const ScopedQuadWarp2D warp{ Mat3x3{ Mat3x2::Translate(1, 0) } };
	const ScopedColorMul2D mul{ 0.5, 1, 1, 0.5 };
	const ScopedColorAdd2D add{ 0.25 };
	const ScopedRenderStates2D states{ BlendState::Additive, RasterizerState::WireframeCullNone, SamplerState::ClampNearest };
	const auto& engine = *SIV3D_ENGINE(EngineShader);
	const ScopedCustomShader2D shaders{ engine.getVS(EngineVS::Pattern2D), engine.getPS(EnginePS::Shape2D) };
	const auto checkOuter = [&]
	{
		CHECK(Graphics2D::GetDrawingSize() == output.size());
		CHECK(Graphics2D::GetViewport() == Rect{ 1, 1, 14, 7 });
		CHECK(Graphics2D::GetScissorRect() == Rect{ 2, 3, 12, 5 });
		CHECK(Graphics2D::GetBlendState() == BlendState::Additive);
		CHECK(Graphics2D::GetRasterizerState() == RasterizerState::WireframeCullNone);
		CHECK(Graphics2D::GetPSSamplerState() == SamplerState::ClampNearest);
		CHECK(Graphics2D::GetColorMul() == Float4{ 0.5f, 1, 1, 0.5f });
		CHECK(Graphics2D::GetColorAdd() == Float3::All(0.25f));
		CHECK(Graphics2D::GetCustomVertexShader() == engine.getVS(EngineVS::Pattern2D));
		CHECK(Graphics2D::GetCustomPixelShader() == engine.getPS(EnginePS::Shape2D));
	};

	Layer2D layer{ Size{ 8, 4 } };
	layer.render([] { Rect{ 8, 4 }.draw(); });
	struct Interrupted {};
	CHECK_THROWS_AS(layer.render([] { Rect{ 8, 4 }.draw(); throw Interrupted{}; }), Interrupted);
	CHECK_THROWS_AS((void)layer.getTexture(), Error);
	checkOuter();
	layer.draw(); // Neither the previous recording nor the interrupted one should appear.
	layer.render([&]
	{
		CHECK(Graphics2D::GetDrawingSize() == layer.size());
		CHECK_FALSE(Graphics2D::GetScissorRect());
		CHECK_FALSE(Graphics2D::GetCustomVertexShader());
		CHECK_FALSE(Graphics2D::GetCustomPixelShader());
		CHECK_THROWS_AS(layer.render([] {}), Error);
		CHECK_THROWS_AS(layer.draw(), Error);
		CHECK_THROWS_AS((void)layer.getTexture(), Error);
		CHECK_THROWS_AS(layer.resize({ 1, 1 }), Error);
		Rect{ 8, 4 }.draw(Palette::Red);
	}).draw({ 1, 0 }, ColorF{ 1.0, 0.5 });
	checkOuter();
	// The three translations, draw position and viewport place the layer at (5, 2) before clipping.
	Image expected{ output.size(), background };
	Rect{ 5, 3, 8, 3 }.overwrite(expected, Color{ 48, 16, 144 });
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("Layer2D.repainting_move_resize_and_invalid_arguments")
{
	static_assert(not std::is_copy_constructible_v<Layer2D>);
	constexpr Size size{ 2, 1 };
	CHECK_THROWS_AS((void)(Layer2D{ Size{ 0, 1 } }), Error);
	CHECK_THROWS_AS((void)(Layer2D{ size, static_cast<MSAASampleCount>(3) }), Error);
	const RenderTexture output{ Size{ 8, 1 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	const ScopedRenderStates2D opaque{ BlendState::Opaque };
	Layer2D layer{ size, MSAASampleCount::NoMSAA };
	CHECK_THROWS_AS((void)layer.getTexture(), Error);
	layer.draw(Vec2{ 6, 0 });
	layer.render([] { Rect{ 2, 1 }.draw(Palette::Red); });
	Layer2D moved{ std::move(layer) };
	CHECK_THROWS_AS((void)layer.getTexture(), Error);
	CHECK(layer.size() == Size{ 0, 0 });
	CHECK(layer.getMSAASampleCount() == MSAASampleCount::NoMSAA);
	CHECK(moved.getMSAASampleCount() == MSAASampleCount::NoMSAA);
	CHECK_THROWS_AS(moved.resize({ 1, -1 }), Error);
	CHECK_THROWS_AS(moved.resize({ 16385, 1 }), Error);
	moved.resize(size);
	CHECK(moved.getTexture().size() == size);
	moved.draw();
	moved.render([] { Rect{ 1, 0, 1, 1 }.draw(Palette::Blue); }).draw(Vec2{ 2, 0 });
	moved.resize({ 3, 1 });
	CHECK_THROWS_AS((void)moved.getTexture(), Error);
	CHECK(moved.size() == Size{ 3, 1 });
	moved.draw(Vec2{ 4, 0 });

	Image expected{ output.size(), Palette::Black };
	expected[0][0] = Palette::Red;
	expected[0][1] = Palette::Red;
	expected[0][2] = Color{ 0, 0 };
	expected[0][3] = Palette::Blue;
	CHECK_THAT(Read(output), s3d::ImageDrawingTest::ImageEquals(expected));
}
