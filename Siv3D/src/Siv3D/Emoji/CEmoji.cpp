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

# include "CEmoji.hpp"
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Emoji.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/CacheDirectory/CacheDirectory.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static GlyphIndex GetSingleGlyphIndex(hb_font_t* hbFont, hb_buffer_t* hbBuffer, const StringView emoji)
		{
			::hb_buffer_reset(hbBuffer);
			::hb_buffer_add_utf32(hbBuffer,
				reinterpret_cast<const uint32*>(emoji.data()),
				static_cast<int32>(emoji.size()), 0, static_cast<int32>(emoji.size()));
			::hb_buffer_guess_segment_properties(hbBuffer);
			::hb_shape(hbFont, hbBuffer, nullptr, 0);

			uint32 glyphCount = 0;
			const hb_glyph_info_t* glyphInfo = ::hb_buffer_get_glyph_infos(hbBuffer, &glyphCount);

			if ((glyphCount != 1) || (glyphInfo == nullptr))
			{
				return GlyphIndexNotdef;
			}

			return static_cast<GlyphIndex>(glyphInfo[0].codepoint);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CEmoji::~CEmoji()
	{
		LOG_SCOPED_DEBUG("CEmoji::~CEmoji()");

		m_renderer.reset();

		if (m_hbBuffer)
		{
			::hb_buffer_destroy(m_hbBuffer);
			m_hbBuffer = nullptr;
		}

		if (m_hbFont)
		{
			::hb_font_destroy(m_hbFont);
			m_hbFont = nullptr;
		}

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

	void CEmoji::init()
	{
		LOG_SCOPED_DEBUG("CEmoji::init()");

		const FilePath emojiFilePath = (CacheDirectory::Engine() + U"font/noto-emoji/Noto-COLRv1.ttf");

		if (not FileSystem::Exists(emojiFilePath))
		{
			LOG_INFO("Emoji font file not found");
			return;
		}

		if (not SIV3D_ENGINE(Font)->newFace(emojiFilePath, 0, m_face))
		{
			LOG_FAIL(U"Failed to load the emoji font file: {}"_fmt(emojiFilePath));
			return;
		}

		// hb-ft はフェイスのサイズを参照する。画像ごとの倍率は描画用フォントにだけ適用する。
		if (::FT_Set_Pixel_Sizes(m_face, 0, Emoji::DefaultSize))
		{
			LOG_FAIL("FT_Set_Pixel_Sizes (): failed");
			return;
		}

		m_hbFont = ::hb_ft_font_create_referenced(m_face);

		if (m_hbFont == ::hb_font_get_empty())
		{
			LOG_FAIL("hb_ft_font_create_referenced (): failed");
			return;
		}

		m_hbBuffer = ::hb_buffer_create();

		if (not ::hb_buffer_allocation_successful(m_hbBuffer))
		{
			LOG_FAIL("hb_buffer_create (): failed");
			return;
		}

		m_renderer = COLRv1Renderer::Create(m_hbFont);
		if (not m_renderer)
		{
			LOG_FAIL("Failed to initialize the emoji renderer");
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasGlyph
	//
	////////////////////////////////////////////////////////////////

	bool CEmoji::hasGlyph(StringView emoji) const
	{
		return (getGlyphIndex(emoji) != GlyphIndexNotdef);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	GlyphIndex CEmoji::getGlyphIndex(const StringView emoji) const
	{
		if (not m_renderer)
		{
			return GlyphIndexNotdef;
		}

		return GetSingleGlyphIndex(m_hbFont, m_hbBuffer, emoji);
	}

	////////////////////////////////////////////////////////////////
	//
	//	render
	//
	////////////////////////////////////////////////////////////////

	Image CEmoji::render(const GlyphIndex glyphIndex, const int32 size)
	{
		if (not m_renderer)
		{
			return{};
		}

		return m_renderer->renderEmoji(glyphIndex, size, false);
	}

	////////////////////////////////////////////////////////////////
	//
	//	renderSilhouette
	//
	////////////////////////////////////////////////////////////////

	Image CEmoji::renderSilhouette(const GlyphIndex glyphIndex, const int32 size)
	{
		if (not m_renderer)
		{
			return{};
		}

		return m_renderer->renderEmoji(glyphIndex, size, true);
	}
}
