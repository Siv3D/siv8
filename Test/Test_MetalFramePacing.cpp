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

# if SIV3D_PLATFORM(MACOS)

// Xcode compiles this file as Objective-C++ with NO_S3D_USING.
# include <Siv3D/Renderer/Metal/MetalFramePacingPolicy.hpp>
# include <Siv3D/Renderer/Metal/MetalPresentationTracker.hpp>
# include <future>

// One frame stands in for both the drawable and its final command buffer.
// The two callbacks can be delivered independently, even after a reset.
@interface Siv3DTestPacingFrame : NSObject
@property(nonatomic) CFTimeInterval presentedTime;
@property(nonatomic) CFTimeInterval GPUStartTime;
@property(nonatomic) CFTimeInterval GPUEndTime;
@property(nonatomic) MTLCommandBufferStatus status;
@property(nonatomic, copy) MTLDrawablePresentedHandler presentation;
@property(nonatomic, copy) MTLCommandBufferHandler completion;
- (void)addPresentedHandler:(MTLDrawablePresentedHandler)handler;
- (void)addCompletedHandler:(MTLCommandBufferHandler)handler;
@end

@implementation Siv3DTestPacingFrame
- (void)addPresentedHandler:(MTLDrawablePresentedHandler)handler
{
	self.presentation = handler;
}
- (void)addCompletedHandler:(MTLCommandBufferHandler)handler
{
	self.completion = handler;
}
@end

namespace s3d
{
	namespace
	{
		constexpr double Refresh = (1.0 / 60.0);
		constexpr size_t Low = MetalFramePacingPolicy::LowLatencyLimit;
		constexpr size_t Relaxed = MetalFramePacingPolicy::RelaxedLimit;
		using Clock = MetalPresentationTracker::Clock;

		struct Timeline
		{
			MetalFramePacingPolicy policy;
			double time = 1.0;

			void advance(const int32 count, const double step = Refresh, const double work = 0.002)
			{
				for (int32 i = 0; i < count; ++i)
				{
					time += step;
					policy.observe(time, work);
				}
			}
		};

		Siv3DTestPacingFrame* Track(MetalPresentationTracker& tracker, const double cpu = 0.0,
			const Clock::time_point now = Clock::now())
		{
			auto* frame = [[Siv3DTestPacingFrame alloc] init];
			auto* commands = ((0.0 < cpu) ? (__bridge MTL::CommandBuffer*)frame : nullptr);
			tracker.track((__bridge CA::MetalDrawable*)frame, commands, cpu, now);
			return frame;
		}

		void Present(Siv3DTestPacingFrame* frame, const double time)
		{
			REQUIRE((frame.presentation != nil));
			frame.presentedTime = time;
			frame.presentation((id<MTLDrawable>)frame);
		}

		void Complete(Siv3DTestPacingFrame* frame, const double gpu,
			const MTLCommandBufferStatus status = MTLCommandBufferStatusCompleted)
		{
			REQUIRE((frame.completion != nil));
			frame.status = status;
			frame.GPUStartTime = 1.0;
			frame.GPUEndTime = (1.0 + gpu);
			frame.completion((id<MTLCommandBuffer>)frame);
		}
	}

	TEST_CASE("MetalFramePacing.policy.load_recovery_and_backoff")
	{
		for (const int32 hz : { 60, 120 })
		{
			CAPTURE(hz);
			const double period = (1.0 / hz);
			Timeline t{ MetalFramePacingPolicy{ period } };
			t.advance(6, period, period);
			CHECK(t.policy.getLimit() == Low);
			t.advance(hz, period);
			t.advance(3, period, period);
			CHECK(t.policy.getLimit() == Low);
			t.advance(1, period, period);
			REQUIRE(t.policy.getLimit() == Relaxed);
			t.advance(hz, period);
			CHECK(t.policy.getLimit() == Relaxed);
			t.advance(hz, period);
			REQUIRE(t.policy.getLimit() == Low);

			// A second failed attempt to sustain the low limit needs more light time.
			t.advance(4, period, period);
			t.advance(2 * hz, period);
			CHECK(t.policy.getLimit() == Relaxed);
			t.advance(2 * hz, period);
			CHECK(t.policy.getLimit() == Low);
		}
	}

	TEST_CASE("MetalFramePacing.policy.periodic_load_does_not_cause_repeated_transitions")
	{
		Timeline t{ MetalFramePacingPolicy{ Refresh } };
		t.advance(90);
		t.advance(1, 2 * Refresh, 0.020);
		t.advance(19);
		t.advance(1, 2 * Refresh, 0.020);
		REQUIRE(t.policy.getLimit() == Relaxed);

		// The extra frame absorbs each spike. The workload itself has not changed.
		for (int32 i = 0; i < 120; ++i)
		{
			t.advance(19);
			REQUIRE(t.policy.getLimit() == Relaxed);
			t.advance(1, Refresh, 0.020);
		}
		t.advance(120);
		CHECK(t.policy.getLimit() == Low);
	}

	TEST_CASE("MetalFramePacing.policy.presentation_history")
	{
		Timeline t{ MetalFramePacingPolicy{ Refresh } };
		t.advance(60);
		for (int32 i = 0; i < 4; ++i)
		{
			// One late, expensive frame is one observation. It ages out of history.
			t.advance(1, 2 * Refresh, Refresh);
			t.advance(32);
			CHECK(t.policy.getLimit() == Low);
		}

		t.advance(1, 2 * Refresh, 0.0);
		CHECK(t.policy.getLimit() == Low);
		t.advance(1, 2 * Refresh, 0.0);
		CHECK(t.policy.getLimit() == Relaxed);
		t.advance(1, 1.0);
		CHECK(t.policy.getLimit() == Low);
	}

	TEST_CASE("MetalFramePacing.policy.drops_and_variable_refresh")
	{
		Timeline t{ MetalFramePacingPolicy{ Refresh } };
		t.advance(60);
		t.policy.observe(0.0, 0.0);
		t.advance(1);
		CHECK(t.policy.getLimit() == Low);
		t.policy.observe(0.0, 0.0);
		t.advance(1);
		CHECK(t.policy.getLimit() == Relaxed);

		// A 120 Hz capable display may deliberately run at a steady 60 Hz.
		Timeline variable{ MetalFramePacingPolicy{} };
		variable.advance(120, Refresh / 2);
		variable.advance(600, Refresh);
		CHECK(variable.policy.getLimit() == Low);

		for (Timeline* timeline : { &t, &variable })
		{
			timeline->advance(4, Refresh, Refresh);
			REQUIRE(timeline->policy.getLimit() == Relaxed);
			timeline->advance(120, Refresh, 0.0);
		}
		CHECK(t.policy.getLimit() == Low);
		CHECK(variable.policy.getLimit() == Relaxed);
		variable.advance(120, Refresh);
		CHECK(variable.policy.getLimit() == Low);
	}

	TEST_CASE("MetalFramePacing.tracker.reordered_notifications_are_not_drops")
	{
		MetalPresentationTracker tracker;
		tracker.reset(Refresh);
		double time = 1.0;
		for (int32 i = 0; i < 24; ++i)
		{
			Present(Track(tracker), (time += Refresh));
			auto* first = Track(tracker);
			auto* second = Track(tracker);
			time += (2 * Refresh);
			Present(second, time);
			Present(first, (time - Refresh));
		}
		CHECK(tracker.waitForFrame() == Low);
	}

	TEST_CASE("MetalFramePacing.tracker.work_belongs_to_one_presented_frame")
	{
		MetalPresentationTracker tracker;
		tracker.reset(Refresh);
		double time = 1.0;
		for (int32 i = 0; i < 24; ++i)
		{
			Present(Track(tracker), (time += Refresh));
		}

		for (int32 i = 0; i < 6; ++i)
		{
			// Both frames take 10 ms. Combining different frames would give 18 ms and 2 ms.
			auto* first = Track(tracker, 0.009);
			auto* second = Track(tracker, 0.001);
			Complete(second, 0.009);
			Complete(first, 0.001);
			Present(first, (time += Refresh));
			Present(second, (time += Refresh));
		}
		REQUIRE(tracker.waitForFrame() == Low);

		for (int32 i = 0; i < 6; ++i)
		{
			// An error or a completion after presentation cannot become a later sample.
			auto* late = Track(tracker, 0.009);
			Present(late, (time += Refresh));
			auto* failed = Track(tracker, 0.009);
			Complete(late, 0.009);
			Complete(failed, 0.009, MTLCommandBufferStatusError);
			Present(failed, (time += Refresh));
		}
		REQUIRE(tracker.waitForFrame() == Low);

		for (int32 i = 0; i < 4; ++i)
		{
			auto* heavy = Track(tracker, 0.007);
			Complete(heavy, 0.007);
			Present(heavy, (time += Refresh));
		}
		CHECK(tracker.waitForFrame() == Relaxed);
	}

	TEST_CASE("MetalFramePacing.tracker.fixed_limit_skips_timing")
	{
		MetalPresentationTracker tracker;
		tracker.reset(Refresh, Relaxed);
		tracker.track(nullptr);
		CHECK(tracker.getPendingCount() == 0);
		auto* first = Track(tracker, 0.001);
		auto* second = Track(tracker);
		CHECK((first.completion == nil));
		CHECK(tracker.waitForFrame() == Relaxed);
		auto* third = Track(tracker);
		CHECK(tracker.getPendingCount() == 3);
		Present(second, 2.0);
		Present(first, 1.0);
		CHECK(tracker.getPendingCount() == 1);
		Present(third, 0.0);
		CHECK(tracker.getPendingCount() == 0);
	}

	TEST_CASE("MetalFramePacing.tracker.wait_for_presentation")
	{
		MetalPresentationTracker tracker;
		auto* first = Track(tracker, 0.001);
		auto* second = Track(tracker);
		Complete(first, 0.002);
		CHECK(tracker.getPendingCount() == 2);
		REQUIRE((first.presentation != nil));
		first.presentedTime = 1.0;
		auto notify = std::async(std::launch::async, [first]
		{
			@autoreleasepool
			{
				first.presentation((id<MTLDrawable>)first);
			}
		});
		CHECK(tracker.waitForFrame() == Low);
		notify.get();
		CHECK(tracker.getPendingCount() == 1);
		Present(second, 2.0);
	}

	TEST_CASE("MetalFramePacing.tracker.missing_one_notification")
	{
		MetalPresentationTracker tracker;
		const auto expired = (Clock::now() - std::chrono::seconds{ 1 });
		Track(tracker, 0.0, expired);
		Present(Track(tracker), 2.0);
		// The count is already below the limit. The stale entry must still expire.
		CHECK(tracker.waitForFrame() == Low);
		CHECK(tracker.getPendingCount() == 0);

		tracker.reset();
		auto* lost = Track(tracker, 0.0, expired);
		Present(Track(tracker), 1.5);
		auto* live = Track(tracker);
		CHECK(tracker.waitForFrame() == Low);
		CHECK(tracker.getPendingCount() == 1);
		auto* next = Track(tracker);
		Present(lost, 1.0);
		CHECK(tracker.getPendingCount() == 2);
		Present(live, 2.0);
		Present(next, 3.0);
		CHECK(tracker.getPendingCount() == 0);
	}

	TEST_CASE("MetalFramePacing.tracker.stalled_generation_and_restart")
	{
		MetalPresentationTracker tracker;
		const auto expired = (Clock::now() - std::chrono::seconds{ 1 });
		auto* first = Track(tracker, 0.0, expired);
		// Registrations have different deadlines. Losing both must only cost one timeout.
		auto* second = Track(tracker);
		CHECK(tracker.waitForFrame() == Low);
		CHECK(tracker.getPendingCount() == 0);
		auto* probe = Track(tracker);
		Present(first, 1.0);
		auto* delayed = Track(tracker);
		CHECK(tracker.getPendingCount() == 0);
		Present(probe, 2.0);
		auto* active = Track(tracker);
		Present(second, 1.5);
		Present(delayed, 2.5);
		CHECK(tracker.getPendingCount() == 1);
		Present(active, 3.0);
		CHECK(tracker.getPendingCount() == 0);
	}

	TEST_CASE("MetalFramePacing.tracker.reset_and_late_callbacks")
	{
		auto tracker = std::make_unique<MetalPresentationTracker>();
		auto* previous = Track(*tracker, 0.001);
		tracker->reset(Refresh);
		auto* current = Track(*tracker, 0.001);
		Complete(previous, 0.020);
		Present(previous, 1.0);
		CHECK(tracker->getPendingCount() == 1);
		tracker.reset();
		Complete(current, 0.001);
		Present(current, 2.0);
	}
}
# endif
