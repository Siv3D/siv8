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

# pragma once
# include <chrono>
# include <memory>
# include "Metal.hpp"

namespace s3d
{
	// 描画スレッドが登録と待機を行い、通知は描画スレッドやレンダラーの寿命に依存しない。
	class MetalPresentationTracker
	{
	public:

		using Clock = std::chrono::steady_clock;

		MetalPresentationTracker();

		MetalPresentationTracker(const MetalPresentationTracker&) = delete;

		MetalPresentationTracker& operator =(const MetalPresentationTracker&) = delete;

		// fixedLimit は 0 なら自動、2 または 3 なら固定。表示先や VSync の変更前の通知を無効にする。
		void reset(double fixedInterval = 0.0, size_t fixedLimit = 0);

		// 入力取得前に表示待ちの空きを確保し、このフレームに適用した上限を返す。
		size_t waitForFrame();

		// 表示を要求する直前に 1 回呼ぶ。途中送信等で処理時間を計れない場合は commands を渡さない。
		void track(CA::MetalDrawable* drawable, MTL::CommandBuffer* commands = nullptr, double cpuTime = 0.0,
			Clock::time_point now = Clock::now());

		[[nodiscard]]
		size_t getPendingCount() const;

	private:

		struct State;

		std::shared_ptr<State> m_state;
	};
}
