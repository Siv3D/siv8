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
# include <cmath>

namespace s3d
{
	constexpr FloatRect::FloatRect(const float _left, const float _top, const float _right, const float _bottom) noexcept
		: left{ _left }
		, top{ _top }
		, right{ _right }
		, bottom{ _bottom } {}

	constexpr FloatRect::FloatRect(const Concept::Arithmetic auto _left, const Concept::Arithmetic auto _top, const Concept::Arithmetic auto _right, const Concept::Arithmetic auto _bottom) noexcept
		: left{ static_cast<float>(_left) }
		, top{ static_cast<float>(_top) }
		, right{ static_cast<float>(_right) }
		, bottom{ static_cast<float>(_bottom) } {}

	constexpr FloatRect::FloatRect(const Rect& rect) noexcept
		: left{ static_cast<float>(rect.x) }
		, top{ static_cast<float>(rect.y) }
		, right{ static_cast<float>(rect.x + rect.w) }
		, bottom{ static_cast<float>(rect.y + rect.h) } {}

	constexpr FloatRect::FloatRect(const RectF& rect) noexcept
		: left{ static_cast<float>(rect.x) }
		, top{ static_cast<float>(rect.y) }
		, right{ static_cast<float>(rect.x + rect.w) }
		, bottom{ static_cast<float>(rect.y + rect.h) } {}

	////////////////////////////////////////////////////////////////
	//
	//	isFinite
	//
	////////////////////////////////////////////////////////////////

	inline bool FloatRect::isFinite() const noexcept
	{
		return (std::isfinite(left)
			&& std::isfinite(top)
			&& std::isfinite(right)
			&& std::isfinite(bottom));
	}
}
