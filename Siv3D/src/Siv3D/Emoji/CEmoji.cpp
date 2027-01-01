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
# include <Siv3D/ArrayParallel.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Font/TypefaceUtility.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <algorithm>
# include <limits>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static GlyphIndex GetSingleGlyphIndex(hb_font_t* hbFont, hb_buffer_t* hbBuffer, const StringView emoji)
		{
			::hb_buffer_clear_contents(hbBuffer);
			::hb_buffer_add_utf32(hbBuffer,
				reinterpret_cast<const uint32*>(emoji.data()),
				static_cast<int32>(emoji.size()), 0, static_cast<int32>(emoji.size()));
			::hb_buffer_guess_segment_properties(hbBuffer);
			if (not ::hb_shape_full(hbFont, hbBuffer, nullptr, 0, nullptr))
			{
				return GlyphIndexNotdef;
			}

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

		::hb_buffer_destroy(m_hbBuffer);
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CEmoji::init()
	{
		LOG_SCOPED_DEBUG("CEmoji::init()");

		const auto source = GetTypefaceInfo(Typeface::ColorEmoji, FontMethod::Bitmap);
		ReadOnlyMemoryMappedFile file{ source.path };
		if (not file)
		{
			LOG_INFO("Emoji font file not found");
			return;
		}

		const auto bytes = file.mapAll();
		if ((not bytes) || (std::numeric_limits<unsigned>::max() < bytes.size))
		{
			LOG_FAIL("Failed to map the emoji font");
			return;
		}

		// 字形番号だけを使うため、画像の倍率に依存しない OpenType フォントを描画と共有する。
		auto* blob = ::hb_blob_create_or_fail(static_cast<const char*>(bytes.data),
			static_cast<unsigned>(bytes.size), HB_MEMORY_MODE_READONLY, nullptr, nullptr);
		if (not blob)
		{
			LOG_FAIL("hb_blob_create_or_fail (): failed");
			return;
		}

		auto* face = ::hb_face_create_or_fail(blob, source.faceIndex);
		::hb_blob_destroy(blob);
		if (not face)
		{
			LOG_FAIL("hb_face_create_or_fail (): failed");
			return;
		}

		const ScopeExit releaseFace{ [face] { ::hb_face_destroy(face); } };
		auto renderer = COLRv1Renderer::Create(face);
		if (not renderer)
		{
			LOG_FAIL("Failed to initialize the emoji renderer");
			return;
		}

		m_hbBuffer = ::hb_buffer_create();

		if (not ::hb_buffer_allocation_successful(m_hbBuffer))
		{
			LOG_FAIL("hb_buffer_create (): failed");
			return;
		}

		m_file = std::move(file);
		m_renderer = std::move(renderer);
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
		if ((not m_renderer) || emoji.isEmpty())
		{
			return GlyphIndexNotdef;
		}

		// HasGlyph() の直後の画像生成などで同じ列を再形成しない。長い入力もそのまま形成する。
		if (emoji == StringView{ m_lastEmoji.data(), m_lastLength })
		{
			return m_lastGlyphIndex;
		}

		const GlyphIndex index = GetSingleGlyphIndex(m_renderer->getFont(), m_hbBuffer, emoji);
		if ((index != GlyphIndexNotdef) && (emoji.size() <= m_lastEmoji.size()))
		{
			std::copy(emoji.begin(), emoji.end(), m_lastEmoji.begin());
			m_lastLength = emoji.size();
			m_lastGlyphIndex = index;
		}
		return index;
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

	////////////////////////////////////////////////////////////////
	//
	//	renderBatch
	//
	////////////////////////////////////////////////////////////////

	Array<Image> CEmoji::renderBatch(const std::span<const StringView> emojis, const int32 size, const bool silhouette)
	{
		if ((not m_renderer) || (size <= 0) || (Min(Image::MaxWidth, Image::MaxHeight) < size))
		{
			return Array<Image>(emojis.size());
		}

		// 字形形成は通常のバッファで済ませてから、読み取り専用のフェイスを共有して描画する。
		Array<GlyphIndex> glyphs(Arg::reserve = emojis.size());
		for (const auto emoji : emojis)
		{
			glyphs.push_back(getGlyphIndex(emoji));
		}

		auto* face = ::hb_font_get_face(m_renderer->getFont());
		return glyphs.parallel_map([=](const GlyphIndex glyph) -> Image
		{
			if (glyph == GlyphIndexNotdef)
			{
				return{};
			}

			auto renderer = COLRv1Renderer::Create(face);
			return (renderer ? renderer->renderEmoji(glyph, size, silhouette) : Image{});
		});
	}
}
