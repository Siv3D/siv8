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
# include <Siv3D/EffectGroup/IEffectGroup.hpp>
# include <Siv3D/Troubleshooting/Troubleshooting.hpp>
# include <Siv3D/AssetMonitor/IAssetMonitor.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace
	{
		static void CheckEngine(const StringView type = U"EffectGroup")
		{
			if (Siv3DEngine::isNull())
			{
				Troubleshooting::Show(Troubleshooting::Error::AssetInitializationBeforeEngineStartup, type);
				std::exit(EXIT_FAILURE);
			}
		}
	}

	template <>
	AssetIDWrapper<AssetHandle<EffectGroup>>::AssetIDWrapper()
	{
		CheckEngine();
	}

	template <>
	AssetIDWrapper<AssetHandle<EffectGroup>>::~AssetIDWrapper()
	{
		if (not Siv3DEngine::isAvailable())
		{
			return;
		}

		SIV3D_ENGINE(EffectGroup)->release(m_id);
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	EffectGroup::EffectGroup(const SortingEnabled sortingEnabled)
		: EffectGroup{ DefaultMaxLifeTimeSec, sortingEnabled } {}

	EffectGroup::EffectGroup(const double maxLifeTimeSec, const SortingEnabled sortingEnabled)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(EffectGroup)->create(maxLifeTimeSec, sortingEnabled.getBool()))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	EffectGroup::EffectGroup(const Duration& maxLifeTimeSec, const SortingEnabled sortingEnabled)
		: EffectGroup{ maxLifeTimeSec.count(), sortingEnabled } {}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	EffectGroup::~EffectGroup() {}

	////////////////////////////////////////////////////////////////
	//
	//	add
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::add(std::unique_ptr<IEffect> effect, const double initialElapsedTimeSec) const
	{
		if (effect)
		{
			SIV3D_ENGINE(EffectGroup)->add(m_handle->id(), std::move(effect), initialElapsedTimeSec);
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	EffectGroup::operator bool() const
	{
		return (size() != 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	bool EffectGroup::isEmpty() const
	{
		return (size() == 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	size_t EffectGroup::size() const
	{
		return SIV3D_ENGINE(EffectGroup)->size(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	pause
	//
	////////////////////////////////////////////////////////////////

	void EffectGroup::pause() const
	{
		SIV3D_ENGINE(EffectGroup)->pause(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	isPaused
	//
	////////////////////////////////////////////////////////////////

	bool EffectGroup::isPaused() const
	{
		return SIV3D_ENGINE(EffectGroup)->isPaused(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	resume
	//
	////////////////////////////////////////////////////////////////

	void EffectGroup::resume() const
	{
		SIV3D_ENGINE(EffectGroup)->resume(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	setSpeed
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::setSpeed(const double speed) const
	{
		SIV3D_ENGINE(EffectGroup)->setSpeed(m_handle->id(), speed);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSpeed
	//
	////////////////////////////////////////////////////////////////

	double EffectGroup::getSpeed() const
	{
		return SIV3D_ENGINE(EffectGroup)->getSpeed(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	setMaxLifeTime
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::setMaxLifeTime(const double maxLifeTimeSec) const
	{
		SIV3D_ENGINE(EffectGroup)->setMaxLifeTime(m_handle->id(), maxLifeTimeSec);
		return *this;
	}

	const EffectGroup& EffectGroup::setMaxLifeTime(const Duration& maxLifeTimeSec) const
	{
		return setMaxLifeTime(maxLifeTimeSec.count());
	}

	////////////////////////////////////////////////////////////////
	//
	//	getMaxLifeTime
	//
	////////////////////////////////////////////////////////////////

	double EffectGroup::getMaxLifeTime() const
	{
		return SIV3D_ENGINE(EffectGroup)->getMaxLifeTime(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	setOrderSortingEnabled
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::setOrderSortingEnabled(const bool enabled) const
	{
		SIV3D_ENGINE(EffectGroup)->setOrderSortingEnabled(m_handle->id(), enabled);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOrderSortingEnabled
	//
	////////////////////////////////////////////////////////////////

	bool EffectGroup::isOrderSortingEnabled() const
	{
		return SIV3D_ENGINE(EffectGroup)->isOrderSortingEnabled(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	advance
	//
	////////////////////////////////////////////////////////////////

	const EffectGroup& EffectGroup::advance(const double deltaSec) const
	{
		SIV3D_ENGINE(EffectGroup)->advance(m_handle->id(), deltaSec);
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
		// コールバックが最後のハンドルを解放しても、実行終了までグループを保持する
		const auto handle = m_handle;
		SIV3D_ENGINE(EffectGroup)->update(handle->id(), deltaSec);
	}

	void EffectGroup::update(const Duration& deltaTime) const
	{
		update(deltaTime.count());
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void EffectGroup::clear() const
	{
		SIV3D_ENGINE(EffectGroup)->clear(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	void EffectGroup::swap(EffectGroup& other) noexcept
	{
		m_handle.swap(other.m_handle);
	}
}
