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
	constexpr Size SpriteSheetLayout::size() const noexcept
	{
		if ((cellSize.x <= 0) || (cellSize.y <= 0) || (columns <= 0) || (rows <= 0) || (padding < 0))
		{
			return { 0, 0 };
		}

		const uint64 margins = (static_cast<uint64>(padding) * 2);
		const uint64 width = ((cellSize.x + margins) * columns);
		const uint64 height = ((cellSize.y + margins) * rows);
		if ((Image::MaxWidth < width) || (Image::MaxHeight < height))
		{
			return { 0, 0 };
		}

		return { static_cast<int32>(width), static_cast<int32>(height) };
	}

	constexpr Rect SpriteSheetLayout::region(const int32 index) const noexcept
	{
		if ((index < 0) || (size().x == 0) || ((columns * rows) <= index))
		{
			return { 0, 0, 0, 0 };
		}

		return regionUnchecked(index);
	}

	constexpr Rect SpriteSheetLayout::regionUnchecked(const int32 index) const noexcept
	{
		const int32 x = (padding + (index % columns) * (cellSize.x + 2 * padding));
		const int32 y = (padding + (index / columns) * (cellSize.y + 2 * padding));
		return { x, y, cellSize };
	}
}
