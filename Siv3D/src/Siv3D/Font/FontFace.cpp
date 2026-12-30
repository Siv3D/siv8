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

# include "FontFace.hpp"
# include "FontUtility.hpp"
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/GlyphIndex.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include <array>
# include <cmath>

# if SIV3D_PLATFORM(WINDOWS) | SIV3D_PLATFORM(MACOS)
#	include <ThirdParty-prebuilt/harfbuzz/hb-ot.h>
# else
#	include <harfbuzz/hb-ot.h>
# endif

namespace s3d
{
	namespace
	{
		static float GetCapHeight(::hb_font_t* font)
		{
			::hb_position_t height = 0;
			if (::hb_ot_metrics_get_position(font, HB_OT_METRICS_TAG_CAP_HEIGHT, &height) && (0 < height))
			{
				return (height / 64.0f);
			}

			::hb_codepoint_t glyph = 0;
			::hb_glyph_extents_t extents{};
			if (::hb_font_get_nominal_glyph(font, U'H', &glyph)
				&& ::hb_font_get_glyph_extents(font, glyph, &extents) && (0 < extents.y_bearing))
			{
				return (extents.y_bearing / 64.0f);
			}

			return 0.0f;
		}

		// 任意合字を切っても必須合字（rlig）と文脈依存の置換（calt）は残す。
		static constexpr std::array<hb_feature_t, 3> NoOptionalLigatureFeatures{ {
			{ HB_TAG('l','i','g','a'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('d','l','i','g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
			{ HB_TAG('c','l','i','g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END },
		} };

		[[nodiscard]]
		static ::FT_Int SelectBestSize(const ::FT_Face face, const int32 size)
		{
			::FT_Int bestMatch = 0;
			int32 bestDiff = std::numeric_limits<int32>::max();
			
			for (::FT_Int i = 0; i < face->num_fixed_sizes; ++i)
			{
				const int32 diff = std::abs(face->available_sizes[i].height - size);
			
				if (diff < bestDiff)
				{
					bestDiff = diff;
					bestMatch = i;
				}
			}
			
			return bestMatch;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	FontFace::~FontFace()
	{
		m_colrv1.reset();
		m_hbObjects.reset();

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

	bool FontFace::init(::FT_Face face, const FontMethod fontMethod, int32 baseSize, const FontOptions& options)
	{
		SIV3D_ASSERT(m_face == nullptr);

		if (not InRange(baseSize, 1, 32767))
		{
			::FT_Done_Face(face);
			return false;
		}

		{
			::FT_MM_Var* mmVar = nullptr;

			const ScopeExit cleanup([&]()
			{
				if (mmVar)
				{
					SIV3D_ENGINE(Font)->done_MM_Var(mmVar);
					mmVar = nullptr;
				}
			});

			if ((::FT_Get_MM_Var(face, &mmVar) == 0)
				&& (1 <= mmVar->num_namedstyles)) // Variable font
			{
				bool found = false;

				if (options.styleName)
				{
					for (::FT_UInt styleIndex = 0; styleIndex < mmVar->num_namedstyles; ++styleIndex)
					{
						if (::FT_Set_Named_Instance(face, (1 + styleIndex)))
						{
							continue;
						}

						const FontFaceProperties properties = GetFontFaceProperties(face, mmVar, (1 + styleIndex));

						if (properties.styleName == options.styleName)
						{
							m_info.properties = properties;
							found = true;
							break;
						}
					}
				}
				
				if (not found)
				{
					::FT_UInt defaultStyleIndex = 0;

					if (::FT_Get_Default_Named_Instance(face, &defaultStyleIndex))
					{
						::FT_Done_Face(face);
						return false;
					}

					if (::FT_Set_Named_Instance(face, defaultStyleIndex))
					{
						::FT_Done_Face(face);
						return false;
					}

					m_info.properties = GetFontFaceProperties(face, mmVar, defaultStyleIndex);
				}
			}
			else
			{
				m_info.properties = GetFontFaceProperties(face, mmVar);
			}
		}

		m_info.renderingMethod	= (m_info.properties.isScalable ? fontMethod : FontMethod::Bitmap);
		// Bitmap と MSDF のどちらも輪郭をヒンティングせずに描画する。
		m_info.hinting			= EnableHinting::No;
		m_info.useBitmapStrikes = ((m_info.renderingMethod == FontMethod::Bitmap)
			&& (options.preferEmbeddedBitmap || (not m_info.properties.isScalable)) && FT_HAS_FIXED_SIZES(face));

		if (::FT_Set_Pixel_Sizes(face, 0, baseSize))
		{	
			//
			// スケーリングできないフォントの場合
			//

			if (face->num_fixed_sizes == 0)
			{
				::FT_Done_Face(face);
				return false;
			}

			const ::FT_Int bestSizeIndex = SelectBestSize(face, baseSize);

			if (::FT_Select_Size(face, bestSizeIndex) != 0)
			{
				::FT_Done_Face(face);
				return false;
			}

			baseSize = face->available_sizes[bestSizeIndex].height;
		}

		{
			m_hbObjects = std::make_unique<HarfBuzzObjects>();

			if (not m_hbObjects->init(face))
			{
				::FT_Done_Face(face);
				return false;
			}

			// 縦原点も hb-ft が読み込む字形に依存する。輪郭で描く場合は埋め込み画像を参照させない。
			const bool allowBitmap = (m_info.properties.hasColor || m_info.useBitmapStrikes);
			const int32 flags = (m_info.hinting ? FT_LOAD_DEFAULT : FT_LOAD_NO_HINTING) | (allowBitmap ? 0 : FT_LOAD_NO_BITMAP);
			::hb_ft_font_set_load_flags(m_hbObjects->hbFont, flags);
		}

		if (m_info.properties.isCOLRv1)
		{
			m_info.renderingMethod = FontMethod::Bitmap;

			m_colrv1 = COLRv1Renderer::Create(m_hbObjects->hbFont);
			if (not m_colrv1)
			{
				m_hbObjects.reset();
				::FT_Done_Face(face);
				return false;
			}
		}

		m_face					= face;
		m_info.baseSize			= static_cast<int16>(baseSize);
		m_info.options			= options;
		m_info.capHeight		= GetCapHeight(m_hbObjects->hbFont);
		m_info.ascender			= (m_face->size->metrics.ascender / 64.0f);
		m_info.descender		= -(m_face->size->metrics.descender / 64.0f);

		{
			const GlyphIndex glyphIndex = getGlyphIndex(U' ');
			m_info.spaceXAdvance = getXAdvanceByGlyphIndex(glyphIndex, m_info.hinting).value_or(m_info.baseSize);
			m_info.spaceYAdvance = getYAdvanceByGlyphIndex(glyphIndex).value_or(m_info.baseSize);
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getInfo
	//
	////////////////////////////////////////////////////////////////

	const FontFaceInfo& FontFace::getInfo() const noexcept
	{
		return m_info;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTabSize
	//
	////////////////////////////////////////////////////////////////

	void FontFace::setTabSize(const int32 tabSize) noexcept
	{
		m_info.tabSize = static_cast<int16>(Clamp(tabSize, 0, 32767));
	}

	////////////////////////////////////////////////////////////////
	//
	//	getHarfBuzzGlyphInfo
	//
	////////////////////////////////////////////////////////////////

	HarfBuzzGlyphs FontFace::getHarfBuzzGlyphInfo(const StringView s, const EnableLigatures enableLigatures, const ReadingDirection readingDirection, const uint32 offset, const int32 length) const
	{
		if (not m_face)
		{
			return{};
		}

		const auto script = ((readingDirection == ReadingDirection::TopToBottom) ? HB_SCRIPT_HAN
			: (readingDirection == ReadingDirection::RightToLeft) ? HB_SCRIPT_ARABIC : HB_SCRIPT_COMMON);
		HarfBuzzGlyphs glyphs;
		m_hbObjects->shape(s, offset, length, script, HB_LANGUAGE_INVALID, readingDirection,
			(enableLigatures ? std::span<const hb_feature_t>{} : NoOptionalLigatureFeatures), glyphs);
		return glyphs;
	}

	bool FontFace::HarfBuzzObjects::shape(const StringView text, const uint32 offset, const int32 length,
		const hb_script_t script, const hb_language_t language, const ReadingDirection direction,
		const std::span<const hb_feature_t> features, HarfBuzzGlyphs& glyphs)
	{
		::hb_buffer_clear_contents(hbBuffer);
		::hb_buffer_set_direction(hbBuffer, ((direction == ReadingDirection::TopToBottom) ? HB_DIRECTION_TTB
			: (direction == ReadingDirection::RightToLeft) ? HB_DIRECTION_RTL : HB_DIRECTION_LTR));
		::hb_buffer_set_script(hbBuffer, script);
		if (language)
		{
			::hb_buffer_set_language(hbBuffer, language);
		}

		::hb_buffer_add_utf32(hbBuffer, reinterpret_cast<const uint32*>(text.data()), static_cast<int32>(text.size()), offset, length);
		::hb_buffer_guess_segment_properties(hbBuffer);
		if (not ::hb_shape_full(hbFont, hbBuffer, features.data(), static_cast<uint32>(features.size()), nullptr))
		{
			return false;
		}

		uint32 count = 0;
		const auto* info = ::hb_buffer_get_glyph_infos(hbBuffer, &count);
		glyphs = { info, count };
		return true;
	}

	bool FontFace::shapeRun(const StringView text, const TextRange range, const hb_script_t script, const hb_language_t language,
		const ReadingDirection direction, const EnableLigatures ligatures, HarfBuzzGlyphs& glyphs, HarfBuzzPositions& positions) const
	{
		if ((not m_face) || (not m_hbObjects->shape(text, static_cast<uint32>(range.begin), static_cast<int32>(range.end - range.begin),
			script, language, direction, (ligatures ? std::span<const hb_feature_t>{} : NoOptionalLigatureFeatures), glyphs)))
		{
			return false;
		}

		uint32 count = 0;
		const auto* pos = ::hb_buffer_get_glyph_positions(m_hbObjects->hbBuffer, &count);
		if ((count != glyphs.size()) || (not ::hb_buffer_allocation_successful(m_hbObjects->hbBuffer)))
		{
			return false;
		}
		positions = { pos, count };
		return true;
	}

	bool FontFace::getLigatureCarets(const GlyphIndex glyphIndex, const double size, const ReadingDirection direction,
		const std::span<double> positions) const
	{
		if ((not m_face) || positions.empty())
		{
			return false;
		}

		// 形成時の位置補正と同じ座標系に合わせ、縦書きの Y は下向きを正にする。
		const bool vertical = (direction == ReadingDirection::TopToBottom);
		const double scale = ((vertical ? -size : size) / m_info.baseSize);
		// 長い合字でも一時領域を確保し直さず、GDEF の総数と各回の取得数を照合する。
		std::array<hb_position_t, 8> carets;
		for (uint32 first = 0; first < positions.size();)
		{
			const uint32 requested = static_cast<uint32>(Min(carets.size(), (positions.size() - first)));
			uint32 count = requested;
			const uint32 total = ::hb_ot_layout_get_ligature_carets(m_hbObjects->hbFont, (vertical ? HB_DIRECTION_TTB : HB_DIRECTION_LTR),
				glyphIndex, first, &count, carets.data());
			if ((total != positions.size()) || (count != requested))
			{
				return false;
			}
			for (uint32 i = 0; i < count; ++i)
			{
				positions[first + i] = ((carets[i] / 64.0) * scale);
			}
			first += count;
		}
		return true;
	}

	double FontFace::getXAdvanceAdjustment(const GlyphIndex glyphIndex)
	{
		// サイズと合成設定が固定のフェイスごとに、補正が必要になったときだけ確保する。
		if (not m_advanceAdjustments)
		{
			m_advanceAdjustments = std::make_unique<AdvanceAdjustments>();
		}
		auto& entry = (*m_advanceAdjustments)[glyphIndex % m_advanceAdjustments->size()];
		if (entry.valid && (entry.glyphIndex == glyphIndex))
		{
			return entry.value;
		}

		// 合成太字や埋め込み画像によって変わる単体の送りの差だけを加え、ペアの位置調整を残す。
		if (const auto advance = getXAdvanceByGlyphIndex(glyphIndex, m_info.hinting))
		{
			const double adjustment = (*advance - ::hb_font_get_glyph_h_advance(m_hbObjects->hbFont, glyphIndex) / 64.0);
			entry = { glyphIndex, true, adjustment };
			return adjustment;
		}
		return 0.0;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	Optional<float> FontFace::getXAdvanceByGlyphIndex(const GlyphIndex glyphIndex, const EnableHinting enableHinting)
	{
		if (not m_face)
		{
			return none;
		}

		::FT_Int32 loadFlag = (enableHinting ? FT_LOAD_DEFAULT : FT_LOAD_NO_HINTING);

		if (m_info.properties.hasColor)
		{
			::FT_Fixed advance = 0;

			if (::FT_Get_Advance(m_face, glyphIndex, loadFlag, &advance) == 0)
			{
				return (advance / 65536.0f);
			}

			// カラー読み込み失敗時はフォールバック
		}

		{
			if (not m_info.useBitmapStrikes)
			{
				loadFlag |= FT_LOAD_NO_BITMAP;
			}
			else if (not m_info.options.bold)
			{
				loadFlag |= FT_LOAD_BITMAP_METRICS_ONLY;
			}

			// 合成後の字形や埋め込み画像の送りは、描画時と同じグリフから取得する。
			if (m_info.options.bold || m_info.options.italic || m_info.useBitmapStrikes)
			{
				// ロード失敗時は none
				if (::FT_Load_Glyph(m_face, glyphIndex, loadFlag))
				{
					return none;
				}

				if (m_info.options.bold)
				{
					::FT_GlyphSlot_Embolden(m_face->glyph);
				}

				if (m_info.options.italic)
				{
					::FT_GlyphSlot_Oblique(m_face->glyph);
				}

				return (m_face->glyph->metrics.horiAdvance / 64.0f);
			}
			else
			{
				::FT_Fixed advance = 0;

				if (::FT_Get_Advance(m_face, glyphIndex, loadFlag, &advance) == 0)
				{
					// 16.16 の送りを描画用メトリクスと同じ 26.6 の精度にそろえる。
					return (std::round(advance / 1024.0f) / 64.0f);
				}

				// ロード失敗時は none
				return none;
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	Optional<float> FontFace::getYAdvanceByGlyphIndex(const GlyphIndex glyphIndex)
	{
		if (m_info.properties.numGlyphs <= glyphIndex)
		{
			return none;
		}

		const ::hb_position_t vAdvance = ::hb_font_get_glyph_v_advance(m_hbObjects->hbFont, glyphIndex);
		return (-vAdvance / 64.0f);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvance
	//
	////////////////////////////////////////////////////////////////

	float FontFace::getYAdvance(const StringView ch)
	{
		HarfBuzzGlyphs glyphs;
		HarfBuzzPositions positions;
		if (shapeRun(ch, { 0, ch.size() }, HB_SCRIPT_HAN, HB_LANGUAGE_INVALID, ReadingDirection::TopToBottom,
			EnableLigatures::Yes, glyphs, positions) && (not positions.empty()))
		{
			if (positions.size() != 1)
			{
				return getYAdvanceByGlyphIndex(GlyphIndexNotdef).value_or(0.0f);
			}
			return (-positions.front().y_advance / 64.0f);
		}
		return 0.0f;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	GlyphIndex FontFace::getGlyphIndex(const char32 codePoint)
	{
		if (not m_face)
		{
			return GlyphIndexNotdef;
		}

		return ::FT_Get_Char_Index(m_face, codePoint);
	}

	GlyphIndex FontFace::getGlyphIndex(const StringView ch, const ReadingDirection readingDirection)
	{
		if (not m_face)
		{
			return GlyphIndexNotdef;
		}

		if (const size_t length = ch.size();
			length == 0)
		{
			return GlyphIndexNotdef;
		}
		else
		{
			const HarfBuzzGlyphs glyphInfo = getHarfBuzzGlyphInfo(ch, EnableLigatures::Yes, readingDirection);

			if (glyphInfo.size() != 1)
			{
				return GlyphIndexNotdef;
			}

			return glyphInfo[0].codepoint;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphNameByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	String FontFace::getGlyphNameByGlyphIndex(const GlyphIndex glyphIndex)
	{
		if (m_info.properties.numGlyphs <= glyphIndex)
		{
			return{};
		}

		char glyphNameBuffer[256]{};

		if (::FT_Get_Glyph_Name(m_face, glyphIndex, glyphNameBuffer, sizeof(glyphNameBuffer)) != 0)
		{
			return{};
		}

		return Unicode::FromUTF8(glyphNameBuffer);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFace
	//
	////////////////////////////////////////////////////////////////

	::FT_Face FontFace::getFace() const noexcept
	{
		return m_face;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getCOLRv1Renderer
	//
	////////////////////////////////////////////////////////////////

	COLRv1Renderer* FontFace::getCOLRv1Renderer() const noexcept
	{
		return m_colrv1.get();
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	FontFace::HarfBuzzObjects::~HarfBuzzObjects()
	{
		if (hbBuffer)
		{
			::hb_buffer_destroy(hbBuffer);
			hbBuffer = nullptr;
		}

		if (hbFont)
		{
			::hb_font_destroy(hbFont);
			hbFont = nullptr;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	bool FontFace::HarfBuzzObjects::init(::FT_Face face)
	{
		SIV3D_ASSERT(hbFont == nullptr);
		SIV3D_ASSERT(hbBuffer == nullptr);

		hbFont = ::hb_ft_font_create(face, nullptr);

		if (hbFont == ::hb_font_get_empty())
		{
			return false;
		}

		hbBuffer = ::hb_buffer_create();

		if (not ::hb_buffer_allocation_successful(hbBuffer))
		{
			::hb_font_destroy(hbFont);
			hbFont = nullptr;
			return false;
		}

		return true;
	}
}
