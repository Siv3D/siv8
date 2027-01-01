# include <Siv3D.hpp>
# include <Siv3D/EngineOption/EngineOptions.hpp>
# include "MetalPacingBenchmark.hpp"
# include <chrono>
# include <cmath>
# include <cstdio>
# include <thread>

# if defined(SIV3D_BENCH_SMOOTH)
	SIV3D_SET(EngineOption::FramePacing::Smooth);
# elif defined(SIV3D_BENCH_LOW_LATENCY)
	SIV3D_SET(EngineOption::D3D11Driver::WARP);
	SIV3D_SET(EngineOption::FramePacing::LowLatency);
# endif

namespace
{
	# if defined(SIV3D_BENCH_LONG_COOLDOWN)
		constexpr int32 CooldownFrames = 600;
	# else
		constexpr int32 CooldownFrames = 180;
	# endif

	struct Phase
	{
		const char* name;
		int32 frames;
		int32 delayMs = 0;
		int32 layers = 0;
		int32 period = 1;
		bool vsync = true;

		int32 delay(const int32 frame) const noexcept
		{
			// Keep the first periodic spike away from the phase boundary.
			return (((frame % period) == (period / 2)) ? delayMs : 0);
		}
	};

	constexpr Phase Phases[] =
	{
		{ "warmup", 90 },
		{ "light", 180 },
		{ "periodic", 240, 20, 0, 20 },
		{ "sustained", 120, 14 },
		{ "recovery", 180 },
		{ "gpu", 120, 0, 200 },
		{ "mixed", 120, 8, 90 },
		{ "cooldown", CooldownFrames },
		{ "vsync_off", 60, 0, 0, 1, false },
		{ "vsync_on", 60 },
	};

	constexpr int32 FrameCount(const int32 divisor)
	{
		int32 count = 0;
		for (const auto& phase : Phases)
		{
			count += (phase.frames / divisor);
		}
		return count;
	}

	// Slots stay alive even if a callback arrives during shutdown.
	PacingBenchmark::Frame g_frames[FrameCount(1)];
}

void Main()
{
	# if defined(SIV3D_BENCH_LOW_LATENCY)
		constexpr auto ExpectedDriver = EngineOption::D3D11Driver::WARP;
		constexpr auto ExpectedPacing = EngineOption::FramePacing::LowLatency;
	# else
		constexpr auto ExpectedDriver = EngineOption::D3D11Driver::Hardware;
		constexpr auto ExpectedPacing = EngineOption::FramePacing::Smooth;
	# endif
	const auto options = Internal::GetEngineOptions();
	if ((options.d3d11Driver != ExpectedDriver) || (options.framePacing != ExpectedPacing))
	{
		std::fputs("Unexpected engine options at startup\n", stderr);
		return;
	}

	const auto& args = System::GetCommandLineArgs();
	const int32 divisor = (args.contains(U"quick") ? 4 : 1);
	PacingBenchmark::Start(g_frames, g_frames + FrameCount(divisor));
	Window::SetTitle(U"Metal frame pacing");
	Scene::SetBackground(ColorF{ 0.14, 0.18, 0.22 });

	int32 id = 0;
	for (const auto& phase : Phases)
	{
		for (int32 i = 0; i < (phase.frames / divisor); ++i, ++id)
		{
			if (not System::Update())
			{
				return;
			}
			if (i == 0)
			{
				Graphics::SetVSyncEnabled(phase.vsync);
			}
			g_frames[id].delta = Scene::DeltaTime();
			if (const int32 delay = phase.delay(i))
			{
				std::this_thread::sleep_for(std::chrono::milliseconds{ delay });
			}
			for (int32 j = 0; j < phase.layers; ++j)
			{
				Scene::Rect().draw(Pattern::Checker{ ColorF{ 0.14, 0.18, 0.22, 0.15 }, ColorF{ 0.16, 0.20, 0.24, 0.15 }, 40 });
			}
			Circle{ Cursor::Pos(), 18 }.draw(ColorF{ 0.3, 0.85, 0.72 });
			Circle{ (40 + std::fmod(Scene::Time() * 240, 720)), 300, 16 }.draw();
		}
	}

	// The next update submits the final sample. Allow pending presentations to finish.
	for (int32 i = 0; i < 12; ++i)
	{
		if (not System::Update())
		{
			return;
		}
	}

	id = 0;
	for (const auto& phase : Phases)
	{
		for (int32 i = 0; i < (phase.frames / divisor); ++i, ++id)
		{
			const auto& f = g_frames[id];
			std::printf("frame,%d,%s,%d,%d,%d,%d,%zu,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
				id, phase.name, phase.delay(i), phase.layers,
				f.visible, f.vsync, f.limit, f.waitStart, f.presentationReady,
				f.slotReady, f.sample, f.acquire, f.acquired, f.submitted, f.presented.load(), f.gpuTime.load(), f.delta);
		}
	}
}
