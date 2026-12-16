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
# include <Siv3D/EffectGroup.hpp>

namespace s3d
{
	class SIV3D_NOVTABLE ISiv3DEffectGroup
	{
	public:

		[[nodiscard]]
		static ISiv3DEffectGroup* Create();

		virtual ~ISiv3DEffectGroup() = default;

		virtual void init() = 0;

		virtual EffectGroup::IDType create(double maxLifeTimeSec, bool sortingEnabled) = 0;

		virtual void release(EffectGroup::IDType handleID) = 0;

		virtual void add(EffectGroup::IDType handleID, std::unique_ptr<IEffect> effect, double initialElapsedTimeSec) = 0;

		virtual size_t size(EffectGroup::IDType handleID) = 0;

		virtual void pause(EffectGroup::IDType handleID) = 0;

		virtual bool isPaused(EffectGroup::IDType handleID) = 0;

		virtual void resume(EffectGroup::IDType handleID) = 0;

		virtual void setSpeed(EffectGroup::IDType handleID, double speed) = 0;

		virtual double getSpeed(EffectGroup::IDType handleID) = 0;

		virtual void setMaxLifeTime(EffectGroup::IDType handleID, double maxLifeTimeSec) = 0;

		virtual double getMaxLifeTime(EffectGroup::IDType handleID) = 0;

		virtual void setOrderSortingEnabled(EffectGroup::IDType handleID, bool enabled) = 0;

		virtual bool isOrderSortingEnabled(EffectGroup::IDType handleID) = 0;

		virtual void advance(EffectGroup::IDType handleID, double deltaSec) = 0;

		virtual void update(EffectGroup::IDType handleID, double deltaSec) = 0;

		virtual void clear(EffectGroup::IDType handleID) = 0;
	};
}
