//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# pragma once

namespace s3d
{
	inline Spline2DBuilder::Spline2DBuilder(const Vec2 start) noexcept
		: m_start{ start } {}

	inline void Spline2DBuilder::reserve(const size_t segmentCount)
	{
		m_segments.reserve(segmentCount);
	}

	inline Spline2DBuilder& Spline2DBuilder::lineTo(const Vec2 end)
	{
		m_segments.push_back(Bezier3::FromLine(current(), end));
		return *this;
	}

	inline Spline2DBuilder& Spline2DBuilder::quadTo(const Vec2 control, const Vec2 end)
	{
		m_segments.push_back(Bezier2{ current(), control, end }.toBezier3());
		return *this;
	}

	inline Spline2DBuilder& Spline2DBuilder::cubicTo(const Vec2 control1, const Vec2 control2, const Vec2 end)
	{
		m_segments.emplace_back(current(), control1, control2, end);
		return *this;
	}

	inline Spline2D Spline2DBuilder::build(const CloseRing closeRing)
	{
		if (closeRing && (current() != m_start))
		{
			lineTo(m_start);
		}
		Spline2D result;
		result.m_segments.swap(m_segments);
		result.m_closed = (closeRing && not result.m_segments.isEmpty());
		return result;
	}

	inline Vec2 Spline2DBuilder::current() const noexcept
	{
		return (m_segments.isEmpty() ? m_start : m_segments.back().p3);
	}
}
