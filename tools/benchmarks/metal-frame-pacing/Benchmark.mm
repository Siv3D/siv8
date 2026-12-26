# include "MetalPacingBenchmark.hpp"
# import <QuartzCore/QuartzCore.h>
# import <Metal/Metal.h>

namespace s3d::PacingBenchmark
{
	namespace
	{
		Frame* g_next = nullptr;
		Frame* g_end = nullptr;
		Frame* g_frame = nullptr;
	}

	void Start(Frame* first, Frame* end)
	{
		g_next = first;
		g_end = end;
	}

	// The renderer can configure the display before Main() runs.
	bool IsBaseline()
	{
		static const bool selected = [NSProcessInfo.processInfo.arguments containsObject:@"baseline"];
		return selected;
	}

	bool IsFixedTwo()
	{
		static const bool selected = [NSProcessInfo.processInfo.arguments containsObject:@"fixed2"];
		return selected;
	}

	bool IsIntervalOnly()
	{
		static const bool selected = [NSProcessInfo.processInfo.arguments containsObject:@"interval"];
		return selected;
	}

	void BeginWait()
	{
		// Skip the engine's initial frame and the trailing frames that drain callbacks.
		g_frame = ((g_next == g_end) ? nullptr : g_next++);
		if (g_frame)
		{
			g_frame->waitStart = CACurrentMediaTime();
		}
	}

	void EndPresentationWait(const size_t limit)
	{
		if (g_frame)
		{
			g_frame->presentationReady = CACurrentMediaTime();
			g_frame->limit = limit;
		}
	}

	void EndWait()
	{
		if (g_frame)
		{
			g_frame->slotReady = CACurrentMediaTime();
		}
	}

	void SampleInput()
	{
		if (g_frame)
		{
			g_frame->sample = CACurrentMediaTime();
		}
	}

	void BeginAcquisition()
	{
		if (g_frame)
		{
			g_frame->acquire = CACurrentMediaTime();
		}
	}

	void EndAcquisition(CA::MetalDrawable* drawable, MTL::CommandBuffer* buffer, const bool visible, const bool vsync)
	{
		// Capture the same stable slot in both handlers, never the drawable or the renderer.
		Frame* const frame = g_frame;
		if (not frame)
		{
			return;
		}

		frame->acquired = CACurrentMediaTime();
		frame->visible = visible;
		frame->vsync = vsync;
		if (drawable)
		{
			[(__bridge id<CAMetalDrawable>)drawable addPresentedHandler:^(id<MTLDrawable> presented)
			{
				frame->presented.store(presented.presentedTime);
			}];
		}
		else
		{
			frame->presented.store(-2.0);
		}

		[(__bridge id<MTLCommandBuffer>)buffer addCompletedHandler:^(id<MTLCommandBuffer> completed)
		{
			if (completed.status == MTLCommandBufferStatusCompleted)
			{
				frame->gpuTime.store(completed.GPUEndTime - completed.GPUStartTime);
			}
		}];
	}

	void Submitted()
	{
		if (g_frame)
		{
			g_frame->submitted = CACurrentMediaTime();
		}
	}
}
