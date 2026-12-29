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

# include <Siv3D/ScopedTexture2D.hpp>
# include <Siv3D/Graphics2D.hpp>
# include <utility>

namespace s3d
{
	template <ShaderStage Stage>
	ScopedTexture2D<Stage>::ScopedTexture2D(const uint32 slot, const Texture& texture)
		: m_previous{ texture }
		, m_slot{ slot }
		, m_active{ true }
	{
		Graphics2D::Internal::SwapTexture(Stage, m_slot, m_previous);
	}

	template <ShaderStage Stage>
	ScopedTexture2D<Stage>::ScopedTexture2D(const uint32 slot, None_t)
		: m_slot{ slot }
		, m_active{ true }
	{
		Graphics2D::Internal::SwapTexture(Stage, m_slot, m_previous);
	}

	template <ShaderStage Stage>
	ScopedTexture2D<Stage>::ScopedTexture2D(ScopedTexture2D&& other) noexcept
		: m_previous{ std::exchange(other.m_previous, none) }
		, m_slot{ other.m_slot }
		, m_active{ std::exchange(other.m_active, false) } {}

	template <ShaderStage Stage>
	ScopedTexture2D<Stage>::~ScopedTexture2D()
	{
		if (m_active)
		{
			Graphics2D::Internal::SwapTexture(Stage, m_slot, m_previous);
		}
	}

	template class ScopedTexture2D<ShaderStage::Vertex>;
	template class ScopedTexture2D<ShaderStage::Pixel>;
}
