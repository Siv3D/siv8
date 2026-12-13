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

namespace s3d
{
	constexpr std::span<const P2ContactPoint> P2Contact::getPoints() const& noexcept
	{
		return{ m_points.data(), static_cast<size_t>(m_pointCount) };
	}
}
