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
# include <algorithm>
# include <cmath>

namespace s3d
{
	inline bool SpriteSheet::isEmpty() const noexcept
	{
		return (m_count == 0);
	}

	inline SpriteSheet::operator bool() const noexcept
	{
		return (not isEmpty());
	}

	inline int32 SpriteSheet::frameCount() const noexcept
	{
		return m_count;
	}

	inline Size SpriteSheet::cellSize() const noexcept
	{
		return m_layout.cellSize;
	}

	inline TextureRegion SpriteSheet::operator [](const int32 index) const
	{
		if ((index < 0) || (m_count <= index))
		{
			return {};
		}

		return { m_texture, uvRectUnchecked(index), m_layout.cellSize };
	}

	inline TextureRegion SpriteSheet::loopedAt(const Duration elapsed, const Hertz frameRate) const
	{
		return (*this)[loopedIndexAt(elapsed, frameRate)];
	}

	inline TextureRegion SpriteSheet::loopedAt(const Concept::FloatingPoint auto elapsedSec, const Hertz frameRate) const
	{
		return loopedAt(Duration{ elapsedSec }, frameRate);
	}

	inline TextureRegion SpriteSheet::atProgress(const double progress) const
	{
		return (*this)[indexAtProgress(progress)];
	}

	inline const Texture& SpriteSheet::texture() const& noexcept
	{
		return m_texture;
	}

	inline Texture SpriteSheet::texture() const&&
	{
		return m_texture;
	}

	inline FloatRect SpriteSheet::uvRect(const int32 index) const noexcept
	{
		if ((index < 0) || (m_count <= index))
		{
			return { 0, 0, 0, 0 };
		}

		return uvRectUnchecked(index);
	}

	inline int32 SpriteSheet::loopedIndexAt(const Duration elapsed, const Hertz frameRate) const noexcept
	{
		if (m_count <= 1)
		{
			return (m_count - 1);
		}

		const double frame = (std::max(0.0, elapsed.count()) * std::max(0.0, frameRate.count()));
		return static_cast<int32>((frame < m_count) ? frame : std::fmod(frame, m_count));
	}

	inline int32 SpriteSheet::loopedIndexAt(const Concept::FloatingPoint auto elapsedSec, const Hertz frameRate) const noexcept
	{
		return loopedIndexAt(Duration{ elapsedSec }, frameRate);
	}

	inline int32 SpriteSheet::indexAtProgress(const double progress) const noexcept
	{
		return std::min(static_cast<int32>(std::clamp(progress, 0.0, 1.0) * m_count), (m_count - 1));
	}

	inline FloatRect SpriteSheet::uvRectUnchecked(const int32 index) const noexcept
	{
		const Rect r = m_layout.regionUnchecked(m_first + index);
		return { (r.x * m_invSize.x), (r.y * m_invSize.y),
			((r.x + r.w) * m_invSize.x), ((r.y + r.h) * m_invSize.y) };
	}
}
