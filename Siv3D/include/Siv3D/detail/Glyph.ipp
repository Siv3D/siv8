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
	inline Glyph::Glyph(const GlyphInfo& glyphInfo)
		: GlyphInfo{ glyphInfo } {}

	inline Glyph::Glyph(const GlyphInfo& glyphInfo, const Texture& atlas, const FloatRect& uv, const Size size, const char32 ch)
		: GlyphInfo{ glyphInfo }
		, texture{ atlas, uv, SizeF{ size } }
		, codePoint{ ch } {}
}
