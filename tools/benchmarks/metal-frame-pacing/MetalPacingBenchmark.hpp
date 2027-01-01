# pragma once
# include <Siv3D/Types.hpp>
# include <atomic>
# include <cstddef>

namespace CA { class MetalDrawable; }
namespace MTL { class CommandBuffer; }

namespace s3d::PacingBenchmark
{
	struct Frame
	{
		double waitStart = 0, presentationReady = 0, slotReady = 0, sample = 0;
		double acquire = 0, acquired = 0, submitted = 0, delta = 0;
		size_t limit = 0;
		bool visible = false, vsync = false;

		// Only the two Metal handlers write asynchronously.
		std::atomic<double> presented{ -1.0 };
		std::atomic<double> gpuTime{ -1.0 };
	};

	void Start(Frame* first, Frame* end);
	bool IsBaseline();
	bool IsFixedTwo();
	bool IsIntervalOnly();
	void BeginWait();
	void EndPresentationWait(size_t limit);
	void EndWait();
	void SampleInput();
	void BeginAcquisition();
	void EndAcquisition(CA::MetalDrawable* drawable, MTL::CommandBuffer* buffer, bool visible, bool vsync);
	void Submitted();
}
