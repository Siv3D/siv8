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

# include <Siv3D/EffectGroup.hpp>
# include <Siv3D/Array.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d
{
	struct EffectGroup::Data
	{
		struct EffectHolder
		{
			std::unique_ptr<IEffect> effect;
			double elapsedTimeSec;
		};

		Array<EffectHolder> effects;
		Array<EffectHolder> pendingEffects;
		double maxLifeTimeSec;
		double timeScale = 1.0;
		double pendingDeltaSec = 0.0;
		bool sortingEnabled;
		bool sortDirty = false;
		bool paused = false;
		bool locked = false;
		bool clearRequested = false;

		Data(const double lifeTimeSec, const bool sort)
			: maxLifeTimeSec{ Max(lifeTimeSec, 0.0) }
			, sortingEnabled{ sort } {}

		void update();

		void clear();
	};

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	EffectGroup::EffectGroup(const SortingEnabled sortingEnabled)
		: EffectGroup{ DefaultMaxLifeTimeSec, sortingEnabled } {}

	EffectGroup::EffectGroup(const double maxLifeTimeSec, const SortingEnabled sortingEnabled)
		: m_data{ std::make_shared<Data>(maxLifeTimeSec, sortingEnabled.getBool()) } {}

	EffectGroup::EffectGroup(const Duration& maxLifeTimeSec, const SortingEnabled sortingEnabled)
		: EffectGroup{ maxLifeTimeSec.count(), sortingEnabled } {}

	////////////////////////////////////////////////////////////////
	//
	//	add
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::add(std::unique_ptr<IEffect> effect, const double initialElapsedTimeSec) const
	{
		if ((not effect) || (m_data->maxLifeTimeSec <= initialElapsedTimeSec))
		{
			return *this;
		}

		if (m_data->sortingEnabled)
		{
			m_data->sortDirty = true;
		}

		auto& dst = (m_data->locked ? m_data->pendingEffects : m_data->effects);
		dst.push_back(Data::EffectHolder{
			.effect = std::move(effect),
			// 次の update() で一括加算される時間のうち、追加前の分を相殺する
			.elapsedTimeSec = (initialElapsedTimeSec - m_data->pendingDeltaSec)
		});
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	EffectGroup::operator bool() const noexcept
	{
		return (size() != 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	bool EffectGroup::isEmpty() const noexcept
	{
		return (size() == 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	size_t EffectGroup::size() const noexcept
	{
		return (m_data->effects.size() + m_data->pendingEffects.size());
	}

	////////////////////////////////////////////////////////////////
	//
	//	pause
	//
	////////////////////////////////////////////////////////////////

	void EffectGroup::pause() const noexcept
	{
		m_data->paused = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isPaused
	//
	////////////////////////////////////////////////////////////////

	bool EffectGroup::isPaused() const noexcept
	{
		return m_data->paused;
	}

	////////////////////////////////////////////////////////////////
	//
	//	resume
	//
	////////////////////////////////////////////////////////////////

	void EffectGroup::resume() const noexcept
	{
		m_data->paused = false;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setSpeed
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::setSpeed(const double speed) const noexcept
	{
		m_data->timeScale = speed;
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSpeed
	//
	////////////////////////////////////////////////////////////////

	double EffectGroup::getSpeed() const noexcept
	{
		return m_data->timeScale;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setMaxLifeTime
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::setMaxLifeTime(const double maxLifeTimeSec) const noexcept
	{
		m_data->maxLifeTimeSec = Max(maxLifeTimeSec, 0.0);
		return *this;
	}

	const EffectGroup& EffectGroup::setMaxLifeTime(const Duration& maxLifeTimeSec) const noexcept
	{
		return setMaxLifeTime(maxLifeTimeSec.count());
	}

	////////////////////////////////////////////////////////////////
	//
	//	getMaxLifeTime
	//
	////////////////////////////////////////////////////////////////

	double EffectGroup::getMaxLifeTime() const noexcept
	{
		return m_data->maxLifeTimeSec;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setOrderSortingEnabled
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::setOrderSortingEnabled(const bool enabled) const noexcept
	{
		if ((not m_data->sortingEnabled) && enabled)
		{
			m_data->sortDirty = true;
		}

		m_data->sortingEnabled = enabled;
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOrderSortingEnabled
	//
	////////////////////////////////////////////////////////////////

	bool EffectGroup::isOrderSortingEnabled() const noexcept
	{
		return m_data->sortingEnabled;
	}

	////////////////////////////////////////////////////////////////
	//
	//	advance
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::advance(const double deltaSec) const
	{
		if (m_data->locked)
		{
			throw Error{ "EffectGroup: cannot advance or update a group during its own update()." };
		}

		if (deltaSec < 0.0)
		{
			throw Error{ "EffectGroup: elapsed time must be non-negative." };
		}

		if ((not m_data->paused) && (size() != 0))
		{
			m_data->pendingDeltaSec += (deltaSec * m_data->timeScale);
		}

		return *this;
	}

	const EffectGroup& EffectGroup::advance(const Duration& deltaTime) const
	{
		return advance(deltaTime.count());
	}

	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	void EffectGroup::update(const double deltaSec) const
	{
		advance(deltaSec);

		// コールバックでグループが差し替えられても、実行中のグループを最後まで保持する。
		const auto data = m_data;
		data->update();
	}

	void EffectGroup::update(const Duration& deltaTime) const
	{
		update(deltaTime.count());
	}

	void EffectGroup::Data::update()
	{
		locked = true;
		const ScopeExit unlock{ [this]()
		{
			locked = false;

			if (clearRequested)
			{
				clear();
			}
		}};

		// ペンディングエフェクトの移動
		if (pendingEffects)
		{
			effects.insert(
				effects.end(),
				std::make_move_iterator(pendingEffects.begin()),
				std::make_move_iterator(pendingEffects.end())
			);

			pendingEffects.clear();

			if (sortingEnabled)
			{
				sortDirty = true;
			}
		}

		// コールバックが例外を送出した場合も、全員に同じ時間を反映しておく
		if (pendingDeltaSec != 0.0)
		{
			for (auto& effect : effects)
			{
				effect.elapsedTimeSec += pendingDeltaSec;
			}

			pendingDeltaSec = 0.0;
		}

		// エフェクトのソート
		if (sortingEnabled && sortDirty)
		{
			effects.sort_by([](const auto& a, const auto& b)
			{
				return (a.effect->getOrder() < b.effect->getOrder());
			});

			sortDirty = false;
		}

		// 例外で中断した場合も、処理済みの範囲だけを詰めて未実行の要素を残す
		auto read = effects.begin();
		auto write = read;
		const ScopeExit compact{ [&]()
		{
			if (write != read)
			{
				effects.erase(write, read);
			}
		}};

		for (; read != effects.end(); ++read)
		{
			if ((maxLifeTimeSec <= read->elapsedTimeSec) || (not read->effect->update(read->elapsedTimeSec)))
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

	void EffectGroup::clear() const
	{
		const auto data = m_data;
		data->clear();
	}

	void EffectGroup::Data::clear()
	{
		if (locked)
		{
			clearRequested = true;
			return;
		}

		effects.clear();
		pendingEffects.clear();
		pendingDeltaSec = 0.0;
		sortDirty = false;
		clearRequested = false;
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	void EffectGroup::swap(EffectGroup& other) noexcept
	{
		m_data.swap(other.m_data);
	}
}
