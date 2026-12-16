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

# include "CEffectGroup.hpp"
# include <Siv3D/Error/InternalEngineError.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	CEffectGroup::CEffectGroup() = default;

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CEffectGroup::~CEffectGroup()
	{
		LOG_SCOPED_DEBUG("CEffectGroup::~CEffectGroup()");

		m_effectGroups.destroy();
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::init()
	{
		LOG_SCOPED_DEBUG("CEffectGroup::init()");

		// null EffectGroup を管理に登録
		{
			// null EffectGroup を作成
			auto nullEffectGroup = std::make_unique<EffectGroupData>(EffectGroupData::Null{});

			if (not nullEffectGroup->isInitialized()) // もし作成に失敗していたら
			{
				throw InternalEngineError{ "Failed to create a null EffectGroup" };
			}

			// 管理に登録
			m_effectGroups.setNullData(std::move(nullEffectGroup));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	create
	//
	////////////////////////////////////////////////////////////////

	EffectGroup::IDType CEffectGroup::create(const double maxLifeTimeSec, const bool sortingEnabled)
	{
		// EffectGroup を作成
		auto group = std::make_unique<EffectGroupData>(maxLifeTimeSec, sortingEnabled);

		if (not group->isInitialized()) // もし作成に失敗していたら
		{
			return EffectGroup::IDType::Null();
		}

		// EffectGroup を管理に登録
		return m_effectGroups.add(std::move(group));
	}

	////////////////////////////////////////////////////////////////
	//
	//	release
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::release(const EffectGroup::IDType handleID)
	{
		m_effectGroups.erase(handleID);
	}

	////////////////////////////////////////////////////////////////
	//
	//	add
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::add(const EffectGroup::IDType handleID, std::unique_ptr<IEffect> effect, const double initialElapsedTimeSec)
	{
		m_effectGroups[handleID]->add(std::move(effect), initialElapsedTimeSec);
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	size_t CEffectGroup::size(const EffectGroup::IDType handleID)
	{
		return m_effectGroups[handleID]->size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	pause
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::pause(const EffectGroup::IDType handleID)
	{
		m_effectGroups[handleID]->pause();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isPaused
	//
	////////////////////////////////////////////////////////////////

	bool CEffectGroup::isPaused(const EffectGroup::IDType handleID)
	{
		return m_effectGroups[handleID]->isPaused();
	}

	////////////////////////////////////////////////////////////////
	//
	//	resume
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::resume(const EffectGroup::IDType handleID)
	{
		m_effectGroups[handleID]->resume();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setSpeed, getSpeed
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::setSpeed(const EffectGroup::IDType handleID, const double speed)
	{
		m_effectGroups[handleID]->setSpeed(speed);
	}

	double CEffectGroup::getSpeed(const EffectGroup::IDType handleID)
	{
		return m_effectGroups[handleID]->getSpeed();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setMaxLifeTime, getMaxLifeTime
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::setMaxLifeTime(const EffectGroup::IDType handleID, const double maxLifeTimeSec)
	{
		m_effectGroups[handleID]->setMaxLifeTime(maxLifeTimeSec);
	}

	double CEffectGroup::getMaxLifeTime(const EffectGroup::IDType handleID)
	{
		return m_effectGroups[handleID]->getMaxLifeTime();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setOrderSortingEnabled, isOrderSortingEnabled
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::setOrderSortingEnabled(const EffectGroup::IDType handleID, const bool enabled)
	{
		m_effectGroups[handleID]->setOrderSortingEnabled(enabled);
	}

	bool CEffectGroup::isOrderSortingEnabled(const EffectGroup::IDType handleID)
	{
		return m_effectGroups[handleID]->isOrderSortingEnabled();
	}

	////////////////////////////////////////////////////////////////
	//
	//	advance
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::advance(const EffectGroup::IDType handleID, const double deltaSec)
	{
		m_effectGroups[handleID]->advance(deltaSec);
	}

	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::update(const EffectGroup::IDType handleID, const double deltaSec)
	{
		m_effectGroups[handleID]->update(deltaSec);
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void CEffectGroup::clear(const EffectGroup::IDType handleID)
	{
		m_effectGroups[handleID]->clear();
	}
}
