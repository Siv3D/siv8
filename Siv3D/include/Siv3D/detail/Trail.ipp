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

namespace s3d
{
	inline Trail::Trail(const double lifeTimeSec) noexcept
		: m_lifeTime{ lifeTimeSec } {}

	inline Trail::Trail(const Duration& lifeTime) noexcept
		: Trail{ lifeTime.count() } {}

	inline Trail& Trail::setLifeTime(const Duration& lifeTime) noexcept
	{
		return setLifeTime(lifeTime.count());
	}

	inline double Trail::getLifeTime() const noexcept
	{
		return m_lifeTime;
	}

	inline Trail& Trail::clear() noexcept
	{
		m_active = {};
		m_closed.clear();
		m_oldest = 0;
		m_first = m_size = 0;
		m_time = m_rounding = 0.0;
		m_tailTime.reset();
		m_newSegment = true;
		return *this;
	}

	inline size_t Trail::size() const noexcept
	{
		return m_size;
	}

	inline bool Trail::isEmpty() const noexcept
	{
		return (m_size == 0);
	}

	inline Trail::Point Trail::operator [](const size_t index) const noexcept
	{
		const auto& point = m_buffer[slot(index)];
		return{ point.pos, ColorF{ point.color }, point.width };
	}

	inline Trail::Point Trail::front() const noexcept
	{
		return (*this)[0];
	}

	inline Trail::Point Trail::back() const noexcept
	{
		return (*this)[m_size - 1];
	}

	inline double Trail::remainingLife(const size_t index) const noexcept
	{
		return (m_lifeTime - (m_time - m_buffer[slot(index)].time));
	}

	inline Trail& Trail::startNewSegment() noexcept
	{
		m_newSegment = true;
		return *this;
	}

	inline Trail& Trail::update(const Duration& deltaTime) noexcept
	{
		return update(deltaTime.count());
	}

	inline Trail& Trail::update(const Vec2 pos, const double deltaSec)
	{
		return update(deltaSec).add(pos);
	}

	inline Trail& Trail::update(const Vec2 pos, const Duration& deltaTime)
	{
		return update(pos, deltaTime.count());
	}

	inline const Trail& Trail::draw(const Texture& texture, const TrailStyle& style) const
	{
		return draw(1.0, texture, Palette::White, style);
	}

	inline size_t Trail::slot(const size_t index) const noexcept
	{
		const size_t i = (m_first + index);
		return ((i < m_buffer.size()) ? i : (i - m_buffer.size()));
	}
}
