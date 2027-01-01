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

# include "MetalPresentationTracker.hpp"
# include "MetalFramePacingPolicy.hpp"
# include <algorithm>
# include <array>
# include <condition_variable>
# include <mutex>
# include <utility>

namespace s3d
{
	namespace
	{
		constexpr std::chrono::milliseconds PresentationTimeout{ 100 };
	}

	struct MetalPresentationTracker::State
	{
		struct Pending
		{
			uint64 id = 0;
			Clock::time_point deadline;
			double workTime = 0.0;
		};

		std::mutex mutex;
		std::condition_variable condition;
		std::array<Pending, MetalFramePacingPolicy::RelaxedLimit> pending{};
		size_t count = 0;
		uint64 serial = 0;
		uint64 lastObserved = 0;
		uint64 stalledAfter = 0;

		MetalFramePacingPolicy policy;
		size_t fixedLimit = 0;
		double fixedInterval = 0.0;
		Clock::time_point transitionEnd{};

		size_t limit() const noexcept
		{
			return (fixedLimit ? fixedLimit : policy.getLimit());
		}

		void forgetHistory()
		{
			policy = MetalFramePacingPolicy{ fixedInterval };
			lastObserved = serial;
			transitionEnd = {};
		}

		void complete(const uint64 id, const double workTime)
		{
			const std::lock_guard lock{ mutex };
			for (size_t i = 0; i < count; ++i)
			{
				if (pending[i].id == id)
				{
					pending[i].workTime = workTime;
					return;
				}
			}
		}

		void present(const uint64 id, const double time)
		{
			{
				const std::lock_guard lock{ mutex };
				if (stalledAfter)
				{
					// 停止中は数えず、停止後に登録した最初の通知で再開する。
					if (stalledAfter < id)
					{
						stalledAfter = 0;
					}
					return;
				}

				const auto end = (pending.begin() + count);
				const auto it = std::find_if(pending.begin(), end, [id](const Pending& frame) { return (frame.id == id); });
				if (it == end)
				{
					return;
				}

				if ((not fixedLimit) && (lastObserved < id))
				{
					const size_t previous = policy.getLimit();
					policy.observe(time, it->workTime, (id == (lastObserved + 1)));
					if ((policy.getLimit() != previous) && (0.0 < fixedInterval))
					{
						// 上限変更による 1 周期分のずれを前後の更新に分ける。
						transitionEnd = (Clock::now() + std::chrono::duration_cast<Clock::duration>(
							std::chrono::duration<double>{ fixedInterval * 0.5 }));
					}
				}
				lastObserved = std::max(lastObserved, id);

				std::move(it + 1, end, it);
				--count;
			}
			condition.notify_one();
		}
	};

	MetalPresentationTracker::MetalPresentationTracker()
		: m_state{ std::make_shared<State>() } {}

	void MetalPresentationTracker::reset(const double fixedInterval, const size_t fixedLimit)
	{
		const std::lock_guard lock{ m_state->mutex };
		m_state->count = 0;
		m_state->stalledAfter = 0;
		m_state->fixedLimit = fixedLimit;
		m_state->fixedInterval = fixedInterval;
		m_state->forgetHistory();
	}

	size_t MetalPresentationTracker::waitForFrame()
	{
		auto& state = *m_state;
		std::unique_lock lock{ state.mutex };
		for (;;)
		{
			if (not state.count)
			{
				return state.limit();
			}

			// 後続だけが届き続けても、先頭の期限は延ばさない。
			const auto now = Clock::now();
			if (state.pending[0].deadline <= now)
			{
				if (state.lastObserved < state.pending[0].id)
				{
					// 後続も届いていない。各フレームの期限ごとに待ち直すのを避ける。
					state.count = 0;
					state.stalledAfter = state.serial;
					state.forgetHistory();
				}
				else
				{
					std::move(state.pending.begin() + 1, state.pending.begin() + state.count, state.pending.begin());
					--state.count;
				}
				continue;
			}

			if ((state.count == MetalFramePacingPolicy::LowLatencyLimit) && (now < state.transitionEnd))
			{
				// 2 → 3 では連続更新を、3 → 2 では一度に 2 周期待つのを避ける。
				const auto until = std::exchange(state.transitionEnd, Clock::time_point{});
				state.condition.wait_until(lock, until, [&] { return (state.count < MetalFramePacingPolicy::LowLatencyLimit); });
				return MetalFramePacingPolicy::RelaxedLimit;
			}

			if (state.count < state.limit())
			{
				return state.limit();
			}

			const auto deadline = state.pending[0].deadline;
			state.condition.wait_until(lock, deadline);
		}
	}

	void MetalPresentationTracker::track(CA::MetalDrawable* drawable, MTL::CommandBuffer* commands,
		const double cpuTime, const Clock::time_point now)
	{
		if (not drawable)
		{
			return;
		}

		const auto state = m_state;
		uint64 serial;
		bool adaptive;
		{
			const std::lock_guard lock{ state->mutex };
			serial = ++state->serial;
			if (not state->stalledAfter)
			{
				SIV3D_ASSERT(state->count < state->pending.size());
				state->pending[state->count++] = { serial, (now + PresentationTimeout), 0.0 };
			}
			adaptive = (not state->fixedLimit && not state->stalledAfter);
		}

		// 同じ drawable の GPU 完了が表示より先に届いたときだけ処理時間を使用する。
		if (commands && adaptive)
		{
			commands->addCompletedHandler(^(MTL::CommandBuffer* completed)
			{
				if (completed->status() == MTL::CommandBufferStatusCompleted)
				{
					const double start = completed->GPUStartTime();
					const double end = completed->GPUEndTime();
					if ((0.0 < start) && (start < end))
					{
						state->complete(serial, (cpuTime + (end - start)));
					}
				}
			});
		}

		[(__bridge id<CAMetalDrawable>)drawable addPresentedHandler:^(id<MTLDrawable> presented)
		{
			state->present(serial, (adaptive ? presented.presentedTime : 0.0));
		}];
	}

	size_t MetalPresentationTracker::getPendingCount() const
	{
		const std::lock_guard lock{ m_state->mutex };
		return m_state->count;
	}
}
