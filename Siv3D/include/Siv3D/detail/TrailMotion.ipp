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
# include <utility>

namespace s3d
{
	inline TrailMotion::TrailMotion(const Duration& lifeTime, const Hertz frequency) noexcept
		: TrailMotion{ lifeTime.count(), frequency } {}

	inline TrailMotion& TrailMotion::setPositionFunction(std::function<Vec2(double)> function) noexcept
	{
		m_positionFunction = std::move(function);
		m_sampleFunction = nullptr;
		return *this;
	}

	inline TrailMotion& TrailMotion::setSampleFunction(std::function<Sample(double)> function) noexcept
	{
		m_sampleFunction = std::move(function);
		m_positionFunction = nullptr;
		return *this;
	}

	inline TrailMotion& TrailMotion::setCenter(const Vec2 center) noexcept
	{
		m_center = center;
		return *this;
	}

	inline Vec2 TrailMotion::getCenter() const noexcept
	{
		return m_center;
	}

	inline Hertz TrailMotion::getFrequency() const noexcept
	{
		return m_frequency;
	}

	inline const Trail& TrailMotion::getTrail() const& noexcept
	{
		return m_trail;
	}

	inline TrailMotion& TrailMotion::update(const Duration& deltaTime)
	{
		return update(deltaTime.count());
	}

	inline TrailMotion& TrailMotion::clear() noexcept
	{
		m_trail.clear();
		return *this;
	}

	inline TrailMotion& TrailMotion::restart() noexcept
	{
		m_origin = m_elapsed = m_rounding = 0.0;
		return clear();
	}

	inline TrailMotion& TrailMotion::rebuildBounds() noexcept
	{
		m_trail.rebuildBounds();
		return *this;
	}

	inline const TrailMotion& TrailMotion::draw(const double width, const ColorF& color, const TrailStyle& style) const
	{
		m_trail.draw(width, color, style);
		return *this;
	}

	inline const TrailMotion& TrailMotion::draw(const Texture& texture, const TrailStyle& style) const
	{
		m_trail.draw(texture, style);
		return *this;
	}

	inline const TrailMotion& TrailMotion::draw(const double width, const Texture& texture, const ColorF& color, const TrailStyle& style) const
	{
		m_trail.draw(width, texture, color, style);
		return *this;
	}
}
