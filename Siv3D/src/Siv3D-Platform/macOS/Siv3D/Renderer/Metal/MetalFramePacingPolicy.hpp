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
# include <Siv3D/Renderer/FramePacingPolicy.hpp>

namespace s3d
{
	// 表示された順にフレームを 1 回ずつ評価する。GPU の再利用枠数とは独立。
	class MetalFramePacingPolicy
	{
	public:

		static constexpr size_t LowLatencyLimit = 2;

		static constexpr size_t RelaxedLimit = 3;

		// 可変周期や周期不明の場合は 0 を指定する。
		explicit MetalFramePacingPolicy(double fixedInterval = 0.0) noexcept;

		// 単位は秒。未提示は presentedTime == 0、負荷の計測なしは workTime == 0。
		void observe(double presentedTime, double workTime, bool consecutive = true) noexcept;

		[[nodiscard]]
		size_t getLimit() const noexcept;

	private:

		double m_fixedInterval;

		double m_lastPresentation = 0.0;

		FramePacingPolicy m_pacing;

		bool m_dropped = false;
	};
}
