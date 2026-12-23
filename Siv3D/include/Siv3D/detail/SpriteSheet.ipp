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
# include "../Utility.hpp"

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

	namespace detail
	{
		[[nodiscard]]
		inline int32 LoopedSpriteIndex(const int32 count, const Duration elapsed, const Hertz frameRate) noexcept
		{
			if (count <= 1)
			{
				return (count - 1);
			}

			const double frame = (Max(0.0, elapsed.count()) * Max(0.0, frameRate.count()));
			return static_cast<int32>((frame < count) ? frame : std::fmod(frame, count));
		}

		[[nodiscard]]
		inline int32 SpriteIndexAtProgress(const int32 count, const double progress) noexcept
		{
			return Min(static_cast<int32>(std::clamp(progress, 0.0, 1.0) * count), (count - 1));
		}
	}

	inline int32 SpriteSheet::loopedIndexAt(const Duration elapsed, const Hertz frameRate) const noexcept
	{
		return detail::LoopedSpriteIndex(m_count, elapsed, frameRate);
	}

	inline int32 SpriteSheet::loopedIndexAt(const Concept::FloatingPoint auto elapsedSec, const Hertz frameRate) const noexcept
	{
		return loopedIndexAt(Duration{ elapsedSec }, frameRate);
	}

	inline int32 SpriteSheet::indexAtProgress(const double progress) const noexcept
	{
		return detail::SpriteIndexAtProgress(m_count, progress);
	}

	inline FloatRect SpriteSheet::uvRectUnchecked(const int32 index) const noexcept
	{
		const Rect r = m_layout.regionUnchecked(m_first + index);
		return { (r.x * m_invSize.x), (r.y * m_invSize.y),
			((r.x + r.w) * m_invSize.x), ((r.y + r.h) * m_invSize.y) };
	}
}
