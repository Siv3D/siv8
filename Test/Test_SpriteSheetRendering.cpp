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
# include <algorithm>
# include <iostream>

TEST_CASE("SpriteSheet.small_rotated_frames_keep_coverage_and_isolation")
{
	constexpr SpriteSheetLayout layout{ { 160, 160 }, 3, 1, 16 };
	// Green neighbors and base padding reveal any sampling outside the isolated cell.
	Image atlas{ layout.size(), Palette::Lime };
	ImageProcessing::Generate(atlas(layout.region(1)), [](int32 x, int32)
		{
			return ((x % 8) < 4) ? Color{ 160, 0, 0, 160 } : Color{ 0, 0 };
		});
	const Texture texture{ atlas, ImageProcessing::GenerateMipmaps(atlas, layout) };
	REQUIRE(texture.mipLevels() == 5);
	const SpriteSheet sheet{ texture, layout };
	const RenderTexture output{ Size{ 96, 64 }, Palette::Blue };
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampLinear };
		for (int32 i = 0; i < 3; ++i)
		{
			const auto quad = sheet[1].resized(8 + 4 * i).rotated(17_deg);
			quad.drawAt(16.25 + 32 * i, 16.25);
			quad.drawAt(15.75 + 32 * i, 47.75);
		}
	}
	Image actual;
	REQUIRE(output.readAsImage(actual));
	CHECK(std::none_of(actual.begin(), actual.end(), [](Color c) { return c.g != 0; }));

	// The stripes average to PMA red with alpha 80 over blue, independent of subpixel phase.
	const Image expected{ 4, 4, Color{ 80, 0, 175 } };
	for (const int32 x : { 16, 48, 80 })
	{
		for (const int32 y : { 16, 48 })
		{
			CAPTURE(x, y);
			CHECK_THAT(actual(x - 2, y - 2, 4, 4).cloned(), s3d::ImageDrawingTest::ImageEquals(expected, 4));
		}
	}
}

TEST_CASE("SpriteSheet.pixel_art_keeps_a_fixed_origin")
{
	// Walk across a row break. Only the reach of the arm changes between frames.
	constexpr SpriteSheetLayout layout{ { 5, 7 }, 2, 2 };
	Image atlas{ layout.size(), Palette::Lime };
	for (int32 i = 0; i < 2; ++i)
	{
		auto cell = atlas(layout.region(1 + i));
		cell.fill(Color{ 0, 0 });
		cell.subview({ 2, 1, 1, 5 }).fill(Palette::White);
		cell.subview({ 3, 2, 1 + i, 1 }).fill(Palette::Red);
	}

	const SpriteSheet actor{ atlas, layout };
	const auto walk = actor.clip(1, 2);
	const RenderTexture output{ Size{ 20, 14 }, Palette::Black };
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampNearest };
		walk.loopedAt(0ms, 8_Hz).scaled(2).drawAt(5, 7);
		walk.loopedAt(125ms, 8_Hz).scaled(2).drawAt(15, 7);
	}
	Image expected{ output.size(), Palette::Black }, actual;
	Rect{ 4, 2, 2, 10 }.overwrite(expected, Palette::White);
	Rect{ 14, 2, 2, 10 }.overwrite(expected, Palette::White);
	Rect{ 6, 4, 2, 2 }.overwrite(expected, Palette::Red);
	Rect{ 16, 4, 4, 2 }.overwrite(expected, Palette::Red);
	REQUIRE(output.readAsImage(actual));
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected, 0));
}

TEST_CASE("SpriteSheet.particle_age_progress_and_order")
{
	constexpr SpriteSheetLayout layout{ { 8, 16 }, 3, 2, 2 };
	Image atlas{ layout.size(), Color{ 0, 0 } };
	atlas(layout.region(2)).fill(Color{ 128, 0, 0, 128 });
	atlas(layout.region(3)).fill(Color{ 0, 128, 0, 128 });
	atlas(layout.region(4)).fill(Color{ 0, 0, 128, 128 });
	const SpriteSheet sheet{ atlas, layout };
	// Two variants of two frames each, with a static cell at each end.
	const auto variants = sheet.clip(1, 4);
	const auto animation = variants.clip(0, 2);
	REQUIRE(animation);
	ParticleSystem2D particles;
	REQUIRE(particles.add({ .pos = { 9, 12 }, .lifeTime = 1s, .size = 8, .tag = 0, .age = 750ms }));
	REQUIRE(particles.add({ .pos = { 13, 12 }, .lifeTime = 4s, .size = 8, .tag = 1, .age = 1750ms }));

	const RenderTexture output{ Size{ 24, 48 }, Palette::Black };
	{
		const ScopedRenderTarget2D target{ output };
		const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampLinear };
		auto sprite = variants[0];
		const double aspect = (sprite.size.y / sprite.size.x);
		for (const auto& p : particles.particles())
		{
			const int32 first = (static_cast<int32>(p.tag) * animation.frameCount());
			sprite.size = Float2{ p.size, (p.size * aspect) };
			sprite.uvRect = variants.uvRect(first + animation.loopedIndexAt(p.age, 2_Hz));
			sprite.drawAt(p.pos);
			sprite.uvRect = variants.uvRect(first + animation.indexAtProgress(p.progress()));
			sprite.drawAt(p.pos + Vec2{ 0, 24 });
		}
	}
	Image actual;
	REQUIRE(output.readAsImage(actual));
	// Age selects 2 and 4. Progress selects 2 and 3. The second particle covers the first.
	Image expected{ output.size(), Palette::Black };
	for (const int32 top : { 4, 28 })
	{
		const Color second = ((top == 4) ? Color{ 0, 0, 128 } : Color{ 0, 128, 0 });
		Rect{ 5, top, 4, 16 }.overwrite(expected, Color{ 128, 0, 0 });
		Rect{ 9, top, 4, 16 }.overwrite(expected, Color{ 64, second.g, second.b });
		Rect{ 13, top, 4, 16 }.overwrite(expected, second);
	}
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("SpriteSheet.benchmark.submission", "[.benchmark]")
{
	constexpr int32 count = 10'000;
	constexpr SpriteSheetLayout layout{ { 16, 16 }, 4, 4, 2 };
	const SpriteSheet sheet{ Image{ layout.size(), Palette::White }, layout };
	const auto flame = sheet.clip(4, 12);
	REQUIRE(flame);
	ParticleSystem2D particles{ count };
	particles.reserve(count);
	for (int32 i = 0; i < count; ++i)
	{
		particles.add({ .pos = { (i % 125) * 10.0, (i / 125) * 9.0 },
			.lifeTime = 3s, .size = 16, .age = Duration{ (i % 300) * 0.01 } });
	}
	const RenderTexture output{ Size{ 1280, 720 } };
	REQUIRE(System::Update());
	auto frame = flame[0];
	std::array<Array<int64>, 4> measurements;
	for (int32 run = 0; run < 24; ++run)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			const ScopedRenderTarget2D target{ output };
			const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampLinear };
			const int32 mode = ((i + run) % 4);
			output.clear(Palette::Black);
			const int64 start = Time::GetNanosec();
			switch (mode)
			{
			case 0:
				for (const auto& p : particles.particles()) { frame.drawAt(p.pos); }
				break;
			case 1:
				for (const auto& p : particles.particles()) { flame.loopedAt(p.age, 12_Hz).drawAt(p.pos); }
				break;
			case 2:
				for (const auto& p : particles.particles())
				{
					frame.uvRect = flame.uvRect(flame.loopedIndexAt(p.age, 12_Hz));
					frame.drawAt(p.pos);
				}
				break;
			case 3:
				for (const auto& p : particles.particles())
				{
					frame.uvRect = flame.uvRect(flame.indexAtProgress(p.progress()));
					frame.drawAt(p.pos);
				}
				break;
			}
			const int64 elapsed = (Time::GetNanosec() - start);
			Graphics2D::Flush();
			if (3 <= run)
			{
				measurements[mode].push_back(elapsed);
			}
		}
		REQUIRE(System::Update());
		REQUIRE(Profiler::GetFrameMetrics().triangleCount == (4 * count * 2));
	}
	const char* names[] = { "fixed", "loopedAt", "loop UV", "progress UV" };
	for (size_t i = 0; i < measurements.size(); ++i)
	{
		auto& samples = measurements[i];
		samples.sort();
		std::cout << names[i] << " ns/sprite: " << (double(samples[samples.size() / 2]) / count) << '\n';
	}
}
