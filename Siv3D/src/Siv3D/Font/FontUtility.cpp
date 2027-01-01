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

# include "FontUtility.hpp"

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static String ToString(const ::FT_SfntName& name)
		{
			if ((name.platform_id == TT_PLATFORM_APPLE_UNICODE)
				|| ((name.platform_id == TT_PLATFORM_MICROSOFT) && (name.encoding_id == 1)) // Unicode BMP
				|| ((name.platform_id == TT_PLATFORM_MICROSOFT) && (name.encoding_id == 10)) // UTS
				)
			{
				const size_t nameBytes = name.string_len;

				if ((nameBytes % 2) == 0)
				{
					const char16_t* pName = static_cast<const char16_t*>(static_cast<const void*>(name.string));
					const size_t nameLength = (nameBytes / sizeof(char16_t));
					return Unicode::FromUTF16BE(std::u16string_view{ pName, nameLength });
				}
			}
			else
			{
				const char* pName = static_cast<const char*>(static_cast<const void*>(name.string));
				const size_t nameLength = name.string_len;
				return Unicode::FromUTF8(std::string_view{ pName, nameLength });
			}

			return{};
		}

		[[nodiscard]]
		static bool IsCOLRv1(const ::FT_Face face)
		{
			// テーブルの先頭 4 バイト（version）を取得
			::FT_Byte buffer[4]{};
			::FT_ULong length = sizeof(buffer);
			::FT_Error error = ::FT_Load_Sfnt_Table(face, FT_MAKE_TAG('C', 'O', 'L', 'R'), 0, buffer, &length);

			if ((error != 0) || (length < 4))
			{
				return false;
			}

			const FT_UInt versionMajor = ((buffer[0] << 8) | buffer[1]);
			return (versionMajor == 1);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	GetFontFaceProperties
	//
	////////////////////////////////////////////////////////////////

	[[nodiscard]]
	FontFaceProperties GetFontFaceProperties(const ::FT_Face face, const ::FT_MM_Var* mmVar, const ::FT_UInt instanceIndex)
	{
		if (not face)
		{
			return{};
		}

		FontFaceProperties properties;

		if (face->family_name)
		{
			properties.familyName = Unicode::FromUTF8(face->family_name);
		}

		if (face->style_name)
		{
			properties.styleName = Unicode::FromUTF8(face->style_name);
		}

		if (const char* postscriptName = ::FT_Get_Postscript_Name(face))
		{
			properties.postscriptName = Unicode::FromUTF8(postscriptName);
		}

		if (const ::FT_UInt nameCount = ::FT_Get_Sfnt_Name_Count(face))
		{
			for (::FT_UInt i = 0; i < nameCount; ++i)
			{
				::FT_SfntName name;

				if (::FT_Get_Sfnt_Name(face, i, &name))
				{
					continue;
				}

				if (name.name_id == TT_NAME_ID_VERSION_STRING)
				{
					properties.version = ToString(name);
					break;
				}
			}
		}

		for (int32 i = 0; i < face->num_fixed_sizes; ++i)
		{
			properties.availableBitmapSizes << face->available_sizes[i].height;
		}

		properties.numGlyphs	= static_cast<uint32>(face->num_glyphs);
		properties.unitsPerEM	= face->units_per_EM;
		properties.isBold		= ((face->style_flags & FT_STYLE_FLAG_BOLD) != 0);

		if (mmVar)
		{
			// FreeType のインスタンス番号は 1 始まり。0 は各軸の既定値を使う。
			const ::FT_Fixed* namedStyleCoords = ((0 < instanceIndex) && (instanceIndex <= mmVar->num_namedstyles))
				? mmVar->namedstyle[instanceIndex - 1].coords : nullptr;

			for (::FT_UInt axisIndex = 0; axisIndex < mmVar->num_axis; ++axisIndex)
			{
				const ::FT_Var_Axis& mmVarAxis = mmVar->axis[axisIndex];

				FontVariationAxis axis;

				// name
				if (mmVarAxis.name)
				{
					axis.name = Unicode::FromUTF8(mmVarAxis.name);
				}

				// tag
				{
					char32 tag[4]{};
					tag[0] = static_cast<char>(mmVarAxis.tag >> 24);
					tag[1] = static_cast<char>(mmVarAxis.tag >> 16);
					tag[2] = static_cast<char>(mmVarAxis.tag >> 8);
					tag[3] = static_cast<char>(mmVarAxis.tag >> 0);
					axis.tag = String{ tag[0], tag[1], tag[2], tag[3] };
				}

				axis.minValue		= (mmVarAxis.minimum / 65536.0f);
				axis.defaultValue	= (mmVarAxis.def / 65536.0f);
				axis.maxValue		= (mmVarAxis.maximum / 65536.0f);
				axis.value			= (namedStyleCoords ? (namedStyleCoords[axisIndex] / 65536.0f) : axis.defaultValue);

				if ((axis.tag == U"wght")
					&& (700 <= axis.value))
				{
					properties.isBold = true;
				}

				properties.variationAxes << axis;
			}
		}

		properties.hasColor			= FT_HAS_COLOR(face);
		properties.isCOLRv1			= (properties.hasColor && IsCOLRv1(face));
		properties.isItalic			= ((face->style_flags & FT_STYLE_FLAG_ITALIC) != 0);
		properties.isScalable		= FT_IS_SCALABLE(face);
		properties.isVariable		= FT_HAS_MULTIPLE_MASTERS(face);
		properties.isFixedPitch		= FT_IS_FIXED_WIDTH(face);
		properties.hasHorizontal	= FT_HAS_HORIZONTAL(face);
		properties.hasVertical		= FT_HAS_VERTICAL(face);
		properties.hasKerning		= FT_HAS_KERNING(face);
		properties.hasGlyphNames	= FT_HAS_GLYPH_NAMES(face);

		return properties;
	}

	bool LoadGlyphForImage(const ::FT_Face face, const GlyphIndex glyphIndex, const FontFaceInfo& info,
		const FontMethod method, const ReadingDirection direction)
	{
		const bool vertical = (direction == ReadingDirection::TopToBottom);
		if ((method == FontMethod::Bitmap) && info.properties.hasColor)
		{
			// COLRv1 の画素は HarfBuzz が描く。FreeType は従来どおり送りと縦位置の取得に使う。
			const FT_Int32 flags = (info.properties.isCOLRv1 ? (vertical ? FT_LOAD_VERTICAL_LAYOUT : FT_LOAD_NO_BITMAP) : FT_LOAD_COLOR);
			return (::FT_Load_Glyph(face, glyphIndex, flags) == 0);
		}

		uint32 flags = FT_LOAD_NO_HINTING;
		if ((method == FontMethod::MSDF) || (not info.options.preferEmbeddedBitmap))
		{
			flags |= FT_LOAD_NO_BITMAP;
		}
		if (vertical)
		{
			flags |= FT_LOAD_VERTICAL_LAYOUT;
		}
		if (::FT_Load_Glyph(face, glyphIndex, flags))
		{
			return false;
		}
		if (info.options.bold)
		{
			::FT_GlyphSlot_Embolden(face->glyph);
		}
		if (info.options.italic)
		{
			::FT_GlyphSlot_Oblique(face->glyph);
		}
		return true;
	}

	void SetVerticalGlyphMetrics(GlyphInfo& glyph, const ::FT_Glyph_Metrics& metrics, const bool colrv1)
	{
		glyph.left		= (metrics.vertBearingX / 64.0f);
		glyph.top		= (metrics.vertBearingY / 64.0f);
		glyph.advance	= (metrics.vertAdvance / 64.0f);

		if (colrv1)
		{
			if (glyph.top == 0.0f)
			{
				glyph.top = ((glyph.advance - glyph.height) / 2.0f);
			}
		}
		else if ((glyph.left == 0.0f) && (glyph.top == 0.0f) && (glyph.advance == 0.0f))
		{
			glyph.left		= -(glyph.width / 2.0f);
			glyph.advance	= glyph.height;
		}
	}
}
