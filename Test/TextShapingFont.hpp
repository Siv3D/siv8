//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# pragma once
# include "Siv3DTest.hpp"
# include <Siv3D/Font/FontCommon.hpp>
# include <Siv3D/Font/TypefaceUtility.hpp>

namespace s3d::Test
{
	inline constexpr FilePathView JoiningPrimary = U"../../Test/data/font/joining-primary.ttf";
	inline constexpr FilePathView JoiningFallback = U"../../Test/data/font/joining-fallback.ttf";
	inline constexpr FilePathView JoiningAlternate = U"../../Test/data/font/joining-alternate.ttf";

	// Direct reference with its own face, independent of the engine's buffers and atlas.
	class ShapingFont
	{
		ReadOnlyMemoryMappedFile m_file;

		ShapingFont() = default;

	public:

		FT_Library library = nullptr;
		FT_Face face = nullptr;
		hb_font_t* font = nullptr;
		hb_buffer_t* buffer = nullptr;

		ShapingFont(FilePathView path, int32 baseSize, uint32 faceIndex = 0)
			: ShapingFont{}
		{
			REQUIRE(m_file.open(path));
			const auto bytes = m_file.mapAll();
			REQUIRE(bytes);
			REQUIRE(FT_Init_FreeType(&library) == 0);
			REQUIRE(FT_New_Memory_Face(library, static_cast<const FT_Byte*>(bytes.data),
				static_cast<FT_Long>(bytes.size), static_cast<FT_Long>(faceIndex), &face) == 0);
			REQUIRE(FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(baseSize)) == 0);
			font = hb_ft_font_create(face, nullptr);
			REQUIRE(font != hb_font_get_empty());
			buffer = hb_buffer_create();
			REQUIRE(hb_buffer_allocation_successful(buffer));
		}

		ShapingFont(const ShapingFont&) = delete;
		ShapingFont& operator =(const ShapingFont&) = delete;

		~ShapingFont()
		{
			if (buffer) { hb_buffer_destroy(buffer); }
			if (font) { hb_font_destroy(font); }
			if (face) { FT_Done_Face(face); }
			if (library) { FT_Done_FreeType(library); }
		}
	};
}
