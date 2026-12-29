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

# include "MetalFramePacingPolicy.hpp"
# include <utility>

namespace s3d
{
	MetalFramePacingPolicy::MetalFramePacingPolicy(const double fixedInterval) noexcept
		: m_fixedInterval{ fixedInterval } {}

	void MetalFramePacingPolicy::observe(const double presentedTime, const double workTime, const bool consecutive) noexcept
	{
		if (presentedTime == 0.0)
		{
			// 未提示と次の表示までの空白を同じ遅れとして扱う。
			m_dropped = true;
			return;
		}

		if (presentedTime <= m_lastPresentation)
		{
			return;
		}

		const bool dropped = std::exchange(m_dropped, false);
		const double previous = std::exchange(m_lastPresentation, presentedTime);
		// 通知の抜けや逆転をまたぐ間隔は評価せず、次の表示の基準だけを更新する。
		if ((previous == 0.0) || (not consecutive))
		{
			return;
		}

		const double elapsed = (presentedTime - previous);
		// 可変周期では実際の表示間隔を使い、負荷が未計測なら軽負荷と判断しない。
		m_pacing.observe({
			.interval = ((0.0 < m_fixedInterval) ? m_fixedInterval : elapsed),
			.elapsed = elapsed,
			.workTime = workTime,
			.dropped = dropped,
			.canConfirmLightWork = ((m_fixedInterval != 0.0) || (workTime != 0.0))
		});
	}

	size_t MetalFramePacingPolicy::getLimit() const noexcept
	{
		return (m_pacing.isRelaxed() ? RelaxedLimit : LowLatencyLimit);
	}
}
