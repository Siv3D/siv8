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
# include <Siv3D/Common.hpp>
# include <algorithm>
# include <bit>
# include <limits>

namespace s3d
{
	// LowLatency で先行フレーム数の上限を緩めるかを判定する。
	class FramePacingPolicy
	{
	public:

		struct Sample
		{
			double interval; // 基準となる表示周期（秒）
			double elapsed; // 直前のフレームからの経過時間（秒）
			double workTime; // 待機を除く処理時間（秒）
			bool dropped = false;
			bool canConfirmLightWork = true;
		};

		void observe(const Sample& sample) noexcept
		{
			if (0.1 < sample.elapsed)
			{
				// 休止やモーダル表示を負荷や復帰時間に含めない。
				*this = {};
				return;
			}

			const bool missed = (sample.dropped || ((1.5 * sample.interval) < sample.elapsed));
			if (not m_relaxed)
			{
				m_sinceRecovery += sample.elapsed;
				if (m_sinceRecovery < 0.0)
				{
					return;
				}

				// 同じフレームの遅れと処理負荷を別々の履歴で数える。
				m_missHistory = ((m_missHistory << 1) | static_cast<uint32>(missed));
				m_busyHistory = ((m_busyHistory << 1) | static_cast<uint32>((0.70 * sample.interval) < sample.workTime));
				if ((2 <= std::popcount(m_missHistory)) || (4 <= std::popcount(m_busyHistory)))
				{
					relax();
				}
				return;
			}

			if ((not missed) && (not sample.canConfirmLightWork))
			{
				return;
			}

			// 履歴の幅より短い周期で負荷が繰り返す間は、復帰を進めない。
			constexpr int32 HistoryLength = std::numeric_limits<uint32>::digits;
			const bool light = ((not missed) && (sample.workTime < (0.55 * sample.interval)));
			m_lightTime = (light ? (m_lightTime + sample.elapsed) : std::max(0.0, (m_lightTime - HistoryLength * sample.interval)));
			if (m_recoveryTime <= m_lightTime)
			{
				m_missHistory = 0;
				m_busyHistory = 0;
				m_sinceRecovery = 0.0;
				m_relaxed = false;
			}
		}

		void relax() noexcept
		{
			// 復帰してすぐに再び遅れる場合は、次の試行までの時間を延ばす。
			m_recoveryTime = ((m_sinceRecovery < 5.0) ? std::clamp((m_recoveryTime * 2.0), 1.5, 12.0) : 1.5);
			m_lightTime = 0.0;
			m_relaxed = true;
		}

		[[nodiscard]]
		bool isRelaxed() const noexcept
		{
			return m_relaxed;
		}

	private:

		double m_sinceRecovery = -0.25; // 起動直後は負荷を判定しない
		double m_recoveryTime = 0.0;
		double m_lightTime = 0.0;
		uint32 m_missHistory = 0;
		uint32 m_busyHistory = 0;
		bool m_relaxed = false;
	};
}
