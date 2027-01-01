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

# include <Siv3D/Geometry2D/ComposePolygons.hpp>
# include "PolygonGlyphRenderer.hpp"
# include "OutlineGlyphRenderer.hpp"

namespace s3d
{
	PolygonGlyph RenderPolygonGlyph(const ::FT_Face face, const GlyphIndex glyphIndex, const FontFaceInfo& info, const ReadingDirection readingDirection)
	{
		const OutlineGlyph outlineGlyph = RenderOutlineGlyph(face, glyphIndex, CloseRing::No, info, readingDirection);

		return{ outlineGlyph, Geometry2D::ComposePolygons(outlineGlyph.rings) };
	}
}
