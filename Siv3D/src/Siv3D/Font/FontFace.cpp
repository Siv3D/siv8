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

# include <ThirdParty/skia/include/core/SkStream.h>

namespace s3d
{
	namespace
	{
		static constexpr std::array<hb_feature_t, 5> NoLigatureFeatures{ {
			{ HB_TAG('l','i','g','a'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END }, // 標準合字
			{ HB_TAG('r','l','i','g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END }, // 必須合字
			{ HB_TAG('d','l','i','g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END }, // 分音記号合字
			{ HB_TAG('c','a','l','t'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END }, // コンテキスト依存代替字形
			{ HB_TAG('c','l','i','g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END }, // コンテキスト
		} };

		// 新しい配置経路では必須合字（rlig）と文脈依存の置換（calt）を残す。
		static constexpr std::array<hb_feature_t, 3> NoOptionalLigatureFeatures{
			NoLigatureFeatures[0], NoLigatureFeatures[4], NoLigatureFeatures[2]
		};

		// サイズと可変軸が固定されたフェイスごとに、hb-ft の縦送りと縦原点だけを再利用する。
		// 置換、前後の文字による位置補正、クラスタの決定は引き続き元の区間で行う。
		struct VerticalMetrics
		{
			struct Advance
			{
				hb_codepoint_t id = HB_CODEPOINT_INVALID;
				hb_position_t value;
			};

			struct Origin
			{
				hb_codepoint_t id = HB_CODEPOINT_INVALID;
				hb_position_t x, y;
			};

			std::array<Advance, 256> advances;
			std::array<Origin, 256> origins;

			static hb_position_t GetAdvance(hb_font_t* font, void* data, const hb_codepoint_t id, void*)
			{
				auto& table = static_cast<VerticalMetrics*>(data)->advances;
				auto& entry = table[id % table.size()];
				if (entry.id != id)
				{
					entry = { id, ::hb_font_get_glyph_v_advance(::hb_font_get_parent(font), id) };
				}
				return entry.value;
			}

			static hb_bool_t GetOrigin(hb_font_t* font, void* data, const hb_codepoint_t id, hb_position_t* x, hb_position_t* y, void*)
			{
				auto& table = static_cast<VerticalMetrics*>(data)->origins;
				auto& entry = table[id % table.size()];
				if (entry.id != id)
				{
					if (not ::hb_font_get_glyph_v_origin(::hb_font_get_parent(font), id, x, y))
					{
						return false;
					}
					entry = { id, *x, *y };
					return true;
				}
				*x = entry.x;
				*y = entry.y;
				return true;
			}
		};

		[[nodiscard]]
		hb_font_t* CreateVerticalFont(hb_font_t* parent)
		{
			auto metrics = std::make_unique<VerticalMetrics>();
			auto* font = ::hb_font_create_sub_font(parent);
			if (font == ::hb_font_get_empty())
			{
				return ::hb_font_reference(parent);
			}
			auto* funcs = ::hb_font_funcs_create();
			::hb_font_funcs_set_glyph_v_advance_func(funcs, VerticalMetrics::GetAdvance, nullptr, nullptr);
			::hb_font_funcs_set_glyph_v_origin_func(funcs, VerticalMetrics::GetOrigin, nullptr, nullptr);
			::hb_font_set_funcs(font, funcs, metrics.release(), [](void* data) { delete static_cast<VerticalMetrics*>(data); });
			::hb_font_funcs_destroy(funcs);
			return font;
		}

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

	bool FontFace::init(const std::span<const Byte> memory, ::FT_Face face, const FontMethod fontMethod, int32 baseSize, const FontOptions& options)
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
		}

		if (m_info.properties.isCOLRv1)
		{
			m_info.renderingMethod = FontMethod::Bitmap;

			m_colrv1 = std::make_unique<COLRv1>();
			std::unique_ptr<SkStreamAsset> stream = SkMemoryStream::MakeDirect(memory.data(), memory.size_bytes());

			for (const auto& axes : m_info.properties.variationAxes)
			{
				const std::string tag = axes.tag.toUTF8();
				const float value = static_cast<float>(axes.value);

				if (tag.size() == 4)
				{
					const uint32 tagValue = SkSetFourByteTag(tag[0], tag[1], tag[2], tag[3]);
					m_colrv1->variationCoordinates.emplace_back(tagValue, value);
				}
			}

			SkFontArguments fontArgs{};

			if (m_colrv1->variationCoordinates)
			{
				SkFontArguments::VariationPosition variationPosition{};
				variationPosition.coordinates = m_colrv1->variationCoordinates.data();
				variationPosition.coordinateCount = static_cast<uint32_t>(m_colrv1->variationCoordinates.size());
				fontArgs.setVariationDesignPosition(variationPosition);
			}

			m_colrv1->skTypeface = SkTypeface_FreeType::MakeFromStream(std::move(stream), fontArgs);		
			m_colrv1->skFont.setTypeface(m_colrv1->skTypeface);
		}

		m_face					= face;
		m_info.baseSize			= static_cast<int16>(baseSize);
		m_info.options			= options;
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
			(enableLigatures ? std::span<const hb_feature_t>{} : NoLigatureFeatures), glyphs);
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

		::hb_buffer_add_utf32(hbBuffer, reinterpret_cast<const uint32_t*>(text.data()), static_cast<int32>(text.size()), offset, length);
		::hb_buffer_guess_segment_properties(hbBuffer);
		auto* font = hbFont;
		if (direction == ReadingDirection::TopToBottom)
		{
			if (not hbVerticalFont)
			{
				hbVerticalFont = CreateVerticalFont(hbFont);
			}
			font = hbVerticalFont;
		}
		if (not ::hb_shape_full(font, hbBuffer, features.data(), static_cast<uint32>(features.size()), nullptr))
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

	bool FontFace::getLigatureCarets(const GlyphIndex glyphIndex, const double size, const std::span<double> positions) const
	{
		if ((not m_face) || positions.empty())
		{
			return false;
		}

		// 長い合字でも一時領域を確保し直さず、GDEF の総数と各回の取得数を照合する。
		std::array<hb_position_t, 8> carets;
		const double scale = (size / m_info.baseSize);
		for (uint32 first = 0; first < positions.size();)
		{
			const uint32 requested = static_cast<uint32>(Min(carets.size(), (positions.size() - first)));
			uint32 count = requested;
			const uint32 total = ::hb_ot_layout_get_ligature_carets(m_hbObjects->hbFont, HB_DIRECTION_LTR,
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
		// 合成太字や埋め込み画像によって変わる単体の送りの差だけを加え、ペアの位置調整を残す。
		if (const auto advance = getXAdvanceByGlyphIndex(glyphIndex, m_info.hinting))
		{
			return (*advance - ::hb_font_get_glyph_h_advance(m_hbObjects->hbFont, glyphIndex) / 64.0);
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
			const bool useBitmap = (m_info.renderingMethod == FontMethod::Bitmap)
				&& (m_info.options.preferEmbeddedBitmap || (not m_info.properties.isScalable))
				&& FT_HAS_FIXED_SIZES(m_face);
			if (not useBitmap)
			{
				loadFlag |= FT_LOAD_NO_BITMAP;
			}
			else if (not m_info.options.bold)
			{
				loadFlag |= FT_LOAD_BITMAP_METRICS_ONLY;
			}

			// 合成後の字形や埋め込み画像の送りは、描画時と同じグリフから取得する。
			if (m_info.options.bold || m_info.options.italic || useBitmap)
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
		if (not m_face)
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
		if (not m_face)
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
	//	getSkFont
	//
	////////////////////////////////////////////////////////////////

	SkFont* FontFace::getSkFont() const noexcept
	{
		if (m_colrv1)
		{
			return &m_colrv1->skFont;
		}
		else
		{
			return nullptr;
		}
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

		if (hbVerticalFont)
		{
			::hb_font_destroy(hbVerticalFont);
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

		if (hbFont == nullptr)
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
