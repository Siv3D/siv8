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

# include <Siv3D/SpriteSheet.hpp>
# include <Siv3D/ImageProcessing.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	SpriteSheet::SpriteSheet(const Texture& texture, const SpriteSheetLayout& layout)
		: m_texture{ texture }
	{
		if (texture.isEmpty())
		{
			return;
		}

		const Size size = layout.size();
		if (size.isZero() || (size != texture.size()))
		{
			m_texture.release();
			return;
		}

		m_layout = layout;
		m_invSize = { (1.0 / size.x), (1.0 / size.y) };
		m_count = (layout.columns * layout.rows);
	}

	SpriteSheet::SpriteSheet(const Image& image, const SpriteSheetLayout& layout)
		: SpriteSheet{ ((image && (image.size() == layout.size()))
			? Texture{ image, ImageProcessing::GenerateMipmaps(image, layout) }
			: Texture{}), layout } {}

	////////////////////////////////////////////////////////////////
	//
	//	clip
	//
	////////////////////////////////////////////////////////////////

	SpriteSheet SpriteSheet::clip(const int32 first, const int32 count) const
	{
		if ((first < 0) || (count <= 0) || ((m_count - count) < first))
		{
			return {};
		}

		SpriteSheet result = *this;
		result.m_first += first;
		result.m_count = count;
		return result;
	}
}
