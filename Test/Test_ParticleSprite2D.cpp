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
# include "ImageDrawingTestHelper.hpp"
# include <array>
# include <limits>

TEST_CASE("ParticleSprite2D::clipped_variants_preserve_order_and_aspect")
{
	constexpr SpriteSheetLayout layout{ { 8, 12 }, 3, 2, 2 };
	const Image atlas = ProceduralImage::v1::GenerateSheet(layout, [](MutableImageView cell, const ProceduralImage::v1::SheetFrame& f)
	{
		constexpr Color frames[][2]{
			{ Color{ 0, 128, 0, 128 }, Color{ 0, 0, 128, 128 } },
			{ Color{ 128, 0, 0, 128 }, Color{ 128, 128, 0, 128 } }
		};
		cell.fill(frames[f.variant][f.index]);
	}, { .first = 1, .count = 4, .variants = 2 });
	const auto clip = SpriteSheet{ atlas, layout }.clip(1, 4);
	REQUIRE(clip);

	// A higher variant is behind a lower one. Sorting by frame would reverse the blend.
	ParticleSystem2D particles;
	REQUIRE(particles.add({ .pos = { 8, 8 }, .lifeTime = 2s, .size = 8, .tag = 1, .age = 500ms }));
	REQUIRE(particles.add({ .pos = { 12, 8 }, .lifeTime = 1500ms, .size = 8, .tag = 2, .age = 1250ms }));
	const RenderTexture output{ Size{ 20, 32 }, Palette::Black };
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampNearest };
		particles.draw(clip, ParticleFrame2D::Loop(2_Hz, { .variants = 2 }), { .alpha = 1 });
		const Transformer2D shift{ Mat3x2::Translate(0, 16) };
		particles.draw(clip, ParticleFrame2D::OverLife(2), { .alpha = 1 });
	}
	Image expected{ output.size(), Palette::Black }, actual;
	// Loop selects atlas cells 4 and 1. Lifetime selects 3 and 2.
	Rect{ 4, 2, 4, 12 }.overwrite(expected, Color{ 128, 128, 0 });
	Rect{ 8, 2, 4, 12 }.overwrite(expected, Color{ 64, 192, 0 });
	Rect{ 12, 2, 4, 12 }.overwrite(expected, Color{ 0, 128, 0 });
	Rect{ 4, 18, 4, 12 }.overwrite(expected, Color{ 128, 0, 0 });
	Rect{ 8, 18, 4, 12 }.overwrite(expected, Color{ 64, 0, 128 });
	Rect{ 12, 18, 4, 12 }.overwrite(expected, Color{ 0, 0, 128 });
	REQUIRE(output.readAsImage(actual));
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("ParticleSprite2D::tag_phase_and_replay")
{
	constexpr SpriteSheetLayout layout{ { 4, 4 }, 3, 2 };
	constexpr std::array colors{ Palette::Red, Palette::Lime, Palette::Blue, Palette::Cyan, Palette::Magenta, Palette::Yellow };
	Image atlas{ layout.size() };
	for (int32 i = 0; i < 6; ++i)
	{
		atlas(layout.region(i)).fill(colors[i]);
	}
	const SpriteSheet sheet{ atlas, layout };
	ParticleSystem2D particles;
	particles.restart(42);
	REQUIRE(particles.add({ .pos = { 2, 2 }, .lifeTime = 2s, .size = 4 }));
	REQUIRE(particles.add({ .pos = { 6, 2 }, .lifeTime = 2s, .size = 4, .tag = 2, .age = 500ms }));
	REQUIRE(particles.add({ .pos = { 10, 2 }, .lifeTime = 2s, .size = 4, .tag = 5, .age = 1s }));
	REQUIRE(particles.add({ .pos = { 14, 2 }, .lifeTime = 2s, .size = 4, .tag = std::numeric_limits<uint32>::max(), .age = 1750ms }));
	REQUIRE(particles.add({ .pos = { 18, 2 }, .lifeTime = Duration{ 20'000'000'001.0 }, .size = 4, .tag = 4,
		.age = Duration{ 10'000'000'000.5 } }));

	const RenderTexture output{ Size{ 20, 28 }, Palette::Black };
	Image expected{ output.size(), Palette::Black }, actual;
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampNearest };
		const auto row = [&](const int32 y, const ParticleFrame2D& frame, const std::array<int32, 5>& cells)
		{
			const Transformer2D shift{ Mat3x2::Translate(0, y) };
			particles.draw(sheet, frame, { .alpha = 1 });
			for (int32 x = 0; x < 5; ++x)
			{
				Rect{ (4 * x), y, 4, 4 }.overwrite(expected, colors[cells[x]]);
			}
		};
		const DefaultRNG saved = GetDefaultRNG();
		row(0, ParticleFrame2D::ByTag(), { 0, 2, 5, 3, 4 });
		row(4, ParticleFrame2D::OverLife(), { 0, 1, 3, 5, 3 });
		row(8, ParticleFrame2D::Loop(2_Hz), { 0, 1, 2, 3, 3 });
		// Even/odd tags choose the variant. Each pair of tags advances the starting frame.
		row(12, ParticleFrame2D::Loop(2_Hz, { .variants = 2, .phaseByTag = true }), { 0, 2, 4, 4, 2 });
		row(16, ParticleFrame2D::Loop(0_Hz, { .variants = 2, .phaseByTag = true }), { 0, 1, 5, 4, 2 });
		row(20, ParticleFrame2D::Loop(Hertz{ -2 }, { .variants = 2, .phaseByTag = true }), { 0, 1, 5, 4, 2 });
		row(24, ParticleFrame2D::Loop(2_Hz, { .phaseByTag = true }), { 0, 3, 1, 0, 1 });
		CHECK(GetDefaultRNG() == saved);
	}
	REQUIRE(output.readAsImage(actual));
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected));
	REQUIRE(particles.size() == 5);
	CHECK(particles.particles()[3].tag == std::numeric_limits<uint32>::max());
	CHECK(particles.particles()[3].age == 1750ms);
	REQUIRE(particles.clear().emit(1, {}) == 1);
	const Vec2 next = particles.particles().front().velocity;
	REQUIRE(particles.restart().emit(1, {}) == 1);
	CHECK(particles.particles().front().velocity == next);
}

TEST_CASE("ParticleSprite2D::style_rotation_and_additive_blend")
{
	constexpr SpriteSheetLayout layout{ { 8, 4 }, 2 };
	Image atlas{ layout.size(), Palette::Lime };
	auto frame = atlas(layout.region(1));
	frame.fill(Palette::White);
	frame.subview({ 4, 0, 4, 4 }).fill(Palette::Red);
	const SpriteSheet sheet{ atlas, layout };
	ParticleSystem2D particles;
	REQUIRE(particles.add({ .pos = { 8, 8 }, .velocity = { 1, 0 }, .size = 8,
		.color = ColorF{ 1, 0.5, 1, 0.5 }, .rotation = 90_deg, .tag = 1, .age = 500ms }));
	const ParticleStyle2D style{ .scale = { 1, 3 }, .scaleX = 0.5, .scaleY = { 1, 2 },
		.tint = { ColorF{ 1, 1, 0 }, ColorF{ 0, 1, 1 } }, .alignToVelocity = true };
	constexpr Color background{ 0, 0, 32 };
	const RenderTexture output{ Size{ 32, 16 }, background };
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Additive, SamplerState::ClampNearest };
		particles.draw(sheet, style);
		const Transformer2D shift{ Mat3x2::Translate(16, 0) };
		particles.draw(sheet, [](const Particle2D&) { return 1; }, style);
	}
	// Both selectors produce an 8 x 12 frame rotated through 180 degrees at quarter opacity.
	Image expected{ output.size(), background }, actual;
	for (const int32 x : { 4, 20 })
	{
		Rect{ x, 2, 4, 12 }.overwrite(expected, Color{ 32, 0, 32 });
		Rect{ (x + 4), 2, 4, 12 }.overwrite(expected, Color{ 32, 32, 64 });
	}
	REQUIRE(output.readAsImage(actual));
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("ParticleSprite2D::invalid_selections_and_mixed_frames_share_a_batch")
{
	constexpr SpriteSheetLayout layout{ { 4, 4 }, 3 };
	Image atlas{ layout.size(), Palette::Red };
	atlas(layout.region(1)).fill(Palette::Lime);
	atlas(layout.region(2)).fill(Palette::Blue);
	const SpriteSheet sheet{ atlas, layout };
	ParticleSystem2D particles;
	for (uint32 i = 0; i < 5; ++i)
	{
		REQUIRE(particles.add({ .pos = { (2.0 + 4 * i), 2 }, .size = 4, .tag = i }));
	}
	const RenderTexture output{ Size{ 20, 4 }, Palette::Black };
	REQUIRE(System::Update());
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampNearest };
		particles.draw(SpriteSheet{}, ParticleFrame2D::ByTag())
			.draw(sheet, ParticleFrame2D::OverLife(0))
			.draw(sheet, ParticleFrame2D::OverLife(-1))
			.draw(sheet, ParticleFrame2D::Loop(4_Hz, { .variants = 2 }))
			.draw(sheet, ParticleFrame2D::ByTag(), { .scaleX = -1 });
		// The second pass replaces only three of the five cells.
		constexpr std::array<int32, 5> indices{ 2, -1, 0, 3, 2 };
		particles.draw(sheet)
			.draw(sheet, [&](const Particle2D& p) { return indices[p.tag]; });
	}
	REQUIRE(System::Update());
	CHECK(Profiler::GetFrameMetrics().triangleCount == 16);
	CHECK(Profiler::GetFrameMetrics().drawCalls == 1);
	Image expected{ output.size(), Palette::Red }, actual;
	Rect{ 0, 0, 4, 4 }.overwrite(expected, Palette::Blue);
	Rect{ 4, 0, 4, 4 }.overwrite(expected, Palette::Lime);
	Rect{ 16, 0, 4, 4 }.overwrite(expected, Palette::Blue);
	REQUIRE(output.readAsImage(actual));
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected));
}
