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

# include "CIcon.hpp"
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Font/TypefaceUtility.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Font/GlyphRenderer/BitmapGlyphRenderer.hpp>
# include <Siv3D/Font/GlyphRenderer/MSDFGlyphRenderer.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CIcon::~CIcon()
	{
		LOG_SCOPED_DEBUG("CIcon::~CIcon()");

		if (m_face)
		{
			::FT_Done_Face(m_face);
			m_face = nullptr;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CIcon::init()
	{
		LOG_SCOPED_DEBUG("CIcon::init()");

		const auto source = GetTypefaceInfo(Typeface::Icon_MaterialDesign, FontMethod::Bitmap);
		ReadOnlyMemoryMappedFile file{ source.path };
		if (not file)
		{
			LOG_INFO("Could not open the icon font file");
			return;
		}

		const auto mapped = file.mapAll();
		FT_Face face = nullptr;
		if ((not mapped) || (not SIV3D_ENGINE(Font)->newFace(mapped.data, mapped.size, source.faceIndex, face)))
		{
			LOG_FAIL(U"Failed to load the icon font file: {}"_fmt(source.path));
			return;
		}

		m_file = std::move(file);
		m_face = face;
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasGlyph
	//
	////////////////////////////////////////////////////////////////

	bool CIcon::hasGlyph(const char32 icon) const
	{
		return (getGlyphIndex(icon) != GlyphIndexNotdef);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	GlyphIndex CIcon::getGlyphIndex(const char32 icon) const
	{
		// Material Design Icons の各アイコンは 1 コードポイントで指定できる。
		return (m_face ? ::FT_Get_Char_Index(m_face, icon) : GlyphIndexNotdef);
	}

	////////////////////////////////////////////////////////////////
	//
	//	render
	//
	////////////////////////////////////////////////////////////////

	Image CIcon::render(const GlyphIndex glyphIndex, const int32 size)
	{
		if (not setPixelSize(size))
		{
			return{};
		}

		if (auto glyph = RenderBitmapGlyph(m_face, glyphIndex, m_faceInfo, ReadingDirection::LeftToRight, nullptr))
		{
			return std::move(glyph->image);
		}
		return{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	renderMSDF
	//
	////////////////////////////////////////////////////////////////

	Image CIcon::renderMSDF(const GlyphIndex glyphIndex, const int32 size, const int32 bufferSize)
	{
		if (not setPixelSize(size))
		{
			return{};
		}

		if (auto glyph = RenderMSDFGlyph(m_face, glyphIndex, m_faceInfo, bufferSize, ReadingDirection::LeftToRight))
		{
			return std::move(glyph->image);
		}
		return{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	setPixelSize
	//
	////////////////////////////////////////////////////////////////

	bool CIcon::setPixelSize(const int32 size)
	{
		if (not m_face)
		{
			return false;
		}

		if (m_pixelSize == size)
		{
			return true;
		}

		if (::FT_Set_Pixel_Sizes(m_face, 0, size))
		{
			m_pixelSize.reset();
			return false;
		}

		m_pixelSize				= size;
		m_faceInfo.baseSize		= static_cast<int16>(size);
		m_faceInfo.ascender		= (m_face->size->metrics.ascender / 64.0f);
		m_faceInfo.descender	= -(m_face->size->metrics.descender / 64.0f);
		return true;
	}
}
