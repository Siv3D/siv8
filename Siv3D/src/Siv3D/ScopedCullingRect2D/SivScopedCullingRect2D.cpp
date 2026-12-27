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

# include <Siv3D/ScopedCullingRect2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <utility>

namespace s3d
{
	ScopedCullingRect2D::ScopedCullingRect2D(None_t)
		: ScopedCullingRect2D{ Optional<RectF>{} } {}

	ScopedCullingRect2D::ScopedCullingRect2D(const Optional<RectF>& rect)
		: m_oldCullingRect{ std::in_place, SIV3D_ENGINE(Renderer2D)->getCullingRect() }
	{
		SIV3D_ENGINE(Renderer2D)->setCullingRect(rect);
	}

	ScopedCullingRect2D::ScopedCullingRect2D(ScopedCullingRect2D&& other) noexcept
		: m_oldCullingRect{ std::exchange(other.m_oldCullingRect, none) } {}

	ScopedCullingRect2D::~ScopedCullingRect2D()
	{
		if (m_oldCullingRect)
		{
			SIV3D_ENGINE(Renderer2D)->setCullingRect(*m_oldCullingRect);
		}
	}
}
