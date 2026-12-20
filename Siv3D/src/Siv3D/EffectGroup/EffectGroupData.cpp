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

# include <Siv3D/Error.hpp>
# include <Siv3D/ScopeExit.hpp>
# include "EffectGroupData.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	EffectGroupData::EffectGroupData(Null)
		: EffectGroupData{ EffectGroup::DefaultMaxLifeTimeSec, false } {}

	EffectGroupData::EffectGroupData(const double maxLifeTimeSec, const bool sortingEnabled)
		: m_maxLifeTimeSec{ Max(maxLifeTimeSec, 0.0) }
		, m_sortingEnabled{ sortingEnabled }
		, m_sortDirty{ sortingEnabled } {}

	////////////////////////////////////////////////////////////////
	//
	//	isInitialized
	//
	////////////////////////////////////////////////////////////////

	bool EffectGroupData::isInitialized() const noexcept
	{
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	add
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::add(std::unique_ptr<IEffect> effect, const double initialElapsedTimeSec)
	{
		SIV3D_ASSERT(effect != nullptr);

		if (m_maxLifeTimeSec <= initialElapsedTimeSec)
		{
			return;
		}

		if (m_sortingEnabled)
		{
			m_sortDirty = true;
		}

		EffectHolder holder
		{
			.effect = std::move(effect),
			// 次の update() で一括加算される時間のうち、追加前の分を相殺する
			.elapsedTimeSec = (initialElapsedTimeSec - m_pendingDeltaSec)
		};

		if (not m_locked)
		{
			m_effects.emplace_back(std::move(holder));
		}
		else // エフェクトの更新中に追加された場合はペンディングに回す
		{
			m_pendingEffects.emplace_back(std::move(holder));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	size_t EffectGroupData::size() const noexcept
	{
		return (m_effects.size() + m_pendingEffects.size());
	}

	////////////////////////////////////////////////////////////////
	//
	//	pause
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::pause() noexcept
	{
		m_paused = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isPaused
	//
	////////////////////////////////////////////////////////////////

	bool EffectGroupData::isPaused() const noexcept
	{
		return m_paused;
	}

	////////////////////////////////////////////////////////////////
	//
	//	resume
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::resume() noexcept
	{
		m_paused = false;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setSpeed, getSpeed
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::setSpeed(const double speed) noexcept
	{
		m_timeScale = speed;
	}

	double EffectGroupData::getSpeed() const noexcept
	{
		return m_timeScale;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setMaxLifeTime, getMaxLifeTime
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::setMaxLifeTime(const double maxLifeTimeSec) noexcept
	{
		m_maxLifeTimeSec = Max(maxLifeTimeSec, 0.0);
	}

	double EffectGroupData::getMaxLifeTime() const noexcept
	{
		return m_maxLifeTimeSec;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setOrderSortingEnabled, isOrderSortingEnabled
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::setOrderSortingEnabled(const bool enabled) noexcept
	{
		if ((not m_sortingEnabled) && enabled)
		{
			m_sortDirty = true;
		}

		m_sortingEnabled = enabled;
	}

	bool EffectGroupData::isOrderSortingEnabled() const noexcept
	{
		return m_sortingEnabled;
	}

	////////////////////////////////////////////////////////////////
	//
	//	advance
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::advance(const double deltaSec)
	{
		if (m_locked)
		{
			throw Error{ "EffectGroup: cannot advance or update a group during its own update()." };
		}

		if (deltaSec < 0.0)
		{
			throw Error{ "EffectGroup: elapsed time must be non-negative." };
		}

		if ((not m_paused) && (size() != 0))
		{
			m_pendingDeltaSec += (deltaSec * m_timeScale);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::update(const double deltaSec)
	{
		advance(deltaSec);

		m_locked = true;
		const ScopeExit unlock{ [this]()
		{
			m_locked = false;

			if (m_clearRequested)
			{
				clear();
			}
		}};

		// ペンディングエフェクトの移動
		if (m_pendingEffects)
		{
			m_effects.insert(
				m_effects.end(),
				std::make_move_iterator(m_pendingEffects.begin()),
				std::make_move_iterator(m_pendingEffects.end())
			);

			m_pendingEffects.clear();

			if (m_sortingEnabled)
			{
				m_sortDirty = true;
			}
		}

		// コールバックが例外を送出した場合も、全員に同じ時間を反映しておく
		if (m_pendingDeltaSec != 0.0)
		{
			for (auto& effect : m_effects)
			{
				effect.elapsedTimeSec += m_pendingDeltaSec;
			}

			m_pendingDeltaSec = 0.0;
		}

		// エフェクトのソート
		if (m_sortingEnabled && m_sortDirty)
		{
			m_effects.sort_by([](const auto& a, const auto& b)
			{
				return (a.effect->getOrder() < b.effect->getOrder());
			});

			m_sortDirty = false;
		}

		// 例外で中断した場合も、処理済みの範囲だけを詰めて未実行の要素を残す
		auto read = m_effects.begin();
		auto write = read;
		const ScopeExit compact{ [&]()
		{
			if (write != read)
			{
				m_effects.erase(write, read);
			}
		}};

		for (; read != m_effects.end(); ++read)
		{
			if ((m_maxLifeTimeSec <= read->elapsedTimeSec) || (not read->effect->update(read->elapsedTimeSec)))
			{
				continue;
			}

			if (write != read)
			{
				*write = std::move(*read);
			}

			++write;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void EffectGroupData::clear()
	{
		if (m_locked)
		{
			m_clearRequested = true;
			return;
		}

		m_effects.clear();
		m_pendingEffects.clear();
		m_pendingDeltaSec = 0.0;
		m_sortDirty = false;
		m_clearRequested = false;
	}
}
