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
# include <algorithm>
# include <array>
# include <iostream>

TEST_CASE("ParticleSprite2D.submission_benchmark", "[.benchmark]")
{
	const bool vsync = Graphics::IsVSyncEnabled();
	const DefaultRNG saved = GetDefaultRNG();
	const ScopeExit restore{ [&]
	{
		Graphics::SetVSyncEnabled(vsync);
		GetDefaultRNG() = saved;
	} };
	Graphics::SetVSyncEnabled(false);

	constexpr SpriteSheetLayout layout{ { 16, 16 }, 12, 4, 8 };
	ProceduralImage::v1::FlameGenerator fire;
	const Image atlas = ProceduralImage::v1::GenerateSheet(layout, [&](MutableImageView cell, const ProceduralImage::v1::SheetFrame& f)
	{
		fire.generate(cell, { .seed = static_cast<uint64>(f.variant), .phase = f.phase });
	}, { .variants = layout.rows });
	fire.release();
	const SpriteSheet sheet{ atlas, layout };
	const auto clip = sheet.clip(0, layout.columns);
	REQUIRE(clip);
	const auto fixed = sheet[0];
	const auto byTag = ParticleFrame2D::ByTag();
	const auto overLife = ParticleFrame2D::OverLife();
	const auto loop = ParticleFrame2D::Loop(12_Hz);
	const auto variants = ParticleFrame2D::Loop(12_Hz, { .variants = layout.rows, .phaseByTag = true });
	const auto custom = [&](const Particle2D& p) { return clip.loopedIndexAt(p.age, 12_Hz); };
	const ParticleStyle2D style{
		.scaleY = { 6, 1 },
		.alpha = { 1, 0, EaseOutQuad },
		.tint = { Palette::White, Palette::Orange },
		.alignToVelocity = true
	};

	const RenderTexture output{ Size{ 1280, 720 } };
	REQUIRE(output);
	REQUIRE(System::Update());
	for (const size_t count : { 1'000u, 10'000u })
	{
		ParticleSystem2D particles{ count };
		particles.reserve(count);
		DefaultRNG rng{ uint64{ 42 } };
		for (size_t i = 0; i < count; ++i)
		{
			particles.add({
				.pos = RandomVec2(1280.0, 720.0, rng),
				.velocity = RandomVec2(200.0, rng),
				.lifeTime = 3s,
				.size = Random(2.0, 4.0, rng),
				.tag = Random(0u, static_cast<uint32>(sheet.frameCount() - 1), rng),
				.age = Duration{ Random(0.0, 3.0, rng) }
			});
		}
		REQUIRE(particles.size() == count);

		// Check batching in isolation first. Then rotate all modes through the same frame.
		constexpr std::array names{ "fixed", "tag", "lifetime", "age loop", "variant loop + shift", "custom age loop" };
		constexpr size_t warmup = names.size(), samples = (5 * names.size());
		std::array<std::array<int64, samples>, names.size()> times{};
		for (size_t run = 0; run < (warmup + samples); ++run)
		{
			for (size_t i = 0; i < names.size(); ++i)
			{
				const size_t mode = ((run + i) % names.size());
				CAPTURE(count, run, names[mode]);
				{
					const ScopedRenderTarget2D target{ output };
					const ScopedRenderStates2D states{ BlendState::Default2D, SamplerState::ClampLinear };
					output.clear(Palette::Black);
					const int64 start = Time::GetNanosec();
					switch (mode)
					{
					case 0: particles.draw(fixed, style); break;
					case 1: particles.draw(sheet, byTag, style); break;
					case 2: particles.draw(clip, overLife, style); break;
					case 3: particles.draw(clip, loop, style); break;
					case 4: particles.draw(sheet, variants, style); break;
					case 5: particles.draw(clip, custom, style); break;
					}
					const int64 elapsed = (Time::GetNanosec() - start);
					if (warmup <= run) times[mode][run - warmup] = elapsed;
				}
				Graphics2D::Flush();
				if (run == 0)
				{
					REQUIRE(System::Update());
					REQUIRE(Profiler::GetFrameMetrics().drawCalls == 1);
					REQUIRE(Profiler::GetFrameMetrics().triangleCount == static_cast<int64>(count * 2));
				}
			}
			if (run != 0)
			{
				REQUIRE(System::Update());
				REQUIRE(Profiler::GetFrameMetrics().triangleCount == static_cast<int64>(count * 2 * names.size()));
			}
		}
		for (size_t mode = 0; mode < names.size(); ++mode)
		{
			std::ranges::sort(times[mode]);
			const double median = ((times[mode][samples / 2 - 1] + times[mode][samples / 2]) * 0.5);
			std::cout << "ParticleSprite2D " << count << ' ' << names[mode]
				<< " median_ms=" << (median * 1e-6) << " ns/particle=" << (median / static_cast<double>(count)) << '\n';
		}
	}
}
