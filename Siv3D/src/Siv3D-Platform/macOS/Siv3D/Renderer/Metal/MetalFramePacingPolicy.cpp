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
# include <algorithm>
# include <bit>
# include <limits>
# include <utility>

namespace s3d
{
	namespace
	{
		constexpr double StartupDuration = 0.25;
		constexpr double MinRecoveryDuration = 1.5;
		constexpr double MaxRecoveryDuration = 12.0;
		constexpr double TrialDuration = 5.0;
		constexpr double HeavyWorkRatio = 0.70;
		constexpr double LightWorkRatio = 0.55;
		// 遅れを検出する履歴の幅より短い周期で負荷が繰り返す間は、復帰を進めない。
		constexpr int32 RecoveryPenalty = std::numeric_limits<uint32>::digits;
	}

	MetalFramePacingPolicy::MetalFramePacingPolicy(const double fixedInterval) noexcept
		: m_fixedInterval{ fixedInterval }
		, m_sinceRecovery{ -StartupDuration } {}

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
		if (0.1 < elapsed)
		{
			// 休止やモーダル表示を負荷や復帰時間に含めない。
			*this = MetalFramePacingPolicy{ m_fixedInterval };
			m_lastPresentation = presentedTime;
			return;
		}

		// 可変周期では最高 Hz と実効 Hz が異なる。間隔だけでコマ落ちとみなさない。
		const double interval = ((0.0 < m_fixedInterval) ? m_fixedInterval : elapsed);
		const bool missed = (dropped || ((interval * 1.5) < elapsed));
		if (m_limit == LowLatencyLimit)
		{
			m_sinceRecovery += elapsed;
			if (m_sinceRecovery < 0.0)
			{
				return;
			}

			// 表示の遅れと同じフレームの負荷を別々の履歴で数え、どちらか一方で判断する。
			m_missHistory = ((m_missHistory << 1) | static_cast<uint32>(missed));
			m_busyHistory = ((m_busyHistory << 1) | static_cast<uint32>((interval * HeavyWorkRatio) < workTime));
			if ((std::popcount(m_missHistory) < 2) && (std::popcount(m_busyHistory) < 4))
			{
				return;
			}

			// 2 枚へ戻すたびに表示が遅れる場面では再試行の間隔を延ばす。
			m_recoveryTime = ((m_sinceRecovery < TrialDuration)
				? std::clamp((m_recoveryTime * 2.0), MinRecoveryDuration, MaxRecoveryDuration)
				: MinRecoveryDuration);
			m_lightTime = 0.0;
			m_limit = RelaxedLimit;
		}
		else
		{
			// 固定周期なら負荷が未計測でも表示実績で復帰を判断できる。
			if ((not missed) && (workTime == 0.0) && (m_fixedInterval == 0.0))
			{
				return;
			}
			const bool light = ((not missed) && (workTime < (interval * LightWorkRatio)));
			m_lightTime = (light ? (m_lightTime + elapsed) : std::max(0.0, (m_lightTime - RecoveryPenalty * interval)));
			if (m_lightTime < m_recoveryTime)
			{
				return;
			}

			m_missHistory = 0;
			m_busyHistory = 0;
			m_sinceRecovery = 0.0;
			m_limit = LowLatencyLimit;
		}
	}

	size_t MetalFramePacingPolicy::getLimit() const noexcept
	{
		return m_limit;
	}
}
