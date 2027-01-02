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
	template <class P> requires std::convertible_to<P, PatternParameters>
	inline Brush2D::Brush2D(P&& pattern) noexcept(std::is_nothrow_convertible_v<P, PatternParameters>)
		: m_data{ std::in_place_type<PatternParameters>, std::forward<P>(pattern) } {}

	inline Brush2D::Brush2D(const std::shared_ptr<const Array<Float4>>& data, const ColorInterpolation interpolation, const Float4& placement) noexcept
		: m_data{ Gradient{ placement, data, interpolation } } {}

	inline const Float4& Brush2D::vertexData() const noexcept
	{
		if (const auto* pattern = std::get_if<PatternParameters>(&m_data))
		{
			return pattern->primaryColor;
		}

		return std::get_if<Gradient>(&m_data)->placement;
	}
}
