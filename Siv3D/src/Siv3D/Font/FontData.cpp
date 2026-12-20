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

# include <algorithm>
# include <limits>
# include "FontData.hpp"
# include "FontUtility.hpp"
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include "GlyphCache/BitmapGlyphCache.hpp"
# include "GlyphCache/MSDFGlyphCache.hpp"
# include "GlyphRenderer/BitmapGlyphRenderer.hpp"
# include "GlyphRenderer/MSDFGlyphRenderer.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	FontData::FontData(Null)
	{
		m_face = std::make_unique<FontFace>();

		m_glyphCache = std::make_unique<BitmapGlyphCache>();

		m_initialized = true;
	}

	FontData::FontData(const FontMethod fontMethod, const int32 baseSize, const FilePathView path, const FontOptions& options)
		: m_source{ std::in_place_type<ReadOnlyMemoryMappedFile>, path }
	{
		const auto mapped = std::get<ReadOnlyMemoryMappedFile>(m_source).mapAll();
		init(mapped.asSpan(), fontMethod, baseSize, options);
	}

	FontData::FontData(const FontMethod fontMethod, const int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options)
		: m_source{ std::in_place_type<Blob>, std::move(reader) }
	{
		init(std::get<Blob>(m_source).subspan(0), fontMethod, baseSize, options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void FontData::init(const std::span<const Byte> memory, const FontMethod fontMethod, const int32 baseSize, const FontOptions& options)
	{
		if (memory.empty())
		{
			return;
		}

		FT_Face baseFace = nullptr;

		if (not SIV3D_ENGINE(Font)->newFace(memory.data(), memory.size_bytes(), options.faceIndex, baseFace))
		{
			return;
		}

		m_face = std::make_unique<FontFace>();

		if (not m_face->init(memory, baseFace, fontMethod, baseSize, options))
		{
			return;
		}

		m_renderingMethod = m_face->getInfo().renderingMethod;

		switch (m_renderingMethod)
		{
		case FontMethod::Bitmap:
			m_glyphCache = std::make_unique<BitmapGlyphCache>();
			break;
		case FontMethod::MSDF:
			m_glyphCache = std::make_unique<MSDFGlyphCache>();
			break;
		}
		m_initialized = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	FontData::~FontData() = default;

	////////////////////////////////////////////////////////////////
	//
	//	isInitialized
	//
	////////////////////////////////////////////////////////////////

	bool FontData::isInitialized() const noexcept
	{
		return m_initialized;
	}

	////////////////////////////////////////////////////////////////
	//
	//	toString
	//
	////////////////////////////////////////////////////////////////

	String FontData::toString() const
	{
		const auto& info = m_face->getInfo();
		return U"({0}, {1}, baseSize = {2}, bold = {3}, italic = {4}, preferEmbeddedBitmap = {5})"_fmt(info.properties.postscriptName, info.renderingMethod, info.baseSize, info.options.bold, info.options.italic, info.options.preferEmbeddedBitmap);
	}

	////////////////////////////////////////////////////////////////
	//
	//	addFallbackFont
	//
	////////////////////////////////////////////////////////////////

	void FontData::addFallbackFont(const Font::IDType handleID, FontData& font)
	{
		m_fallbackFonts.push_back({ handleID, &font });
		m_period.reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFallbackFonts
	//
	////////////////////////////////////////////////////////////////

	const Array<FontData::FallbackFont>& FontData::getFallbackFonts() const noexcept
	{
		return m_fallbackFonts;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFallbackFontID
	//
	////////////////////////////////////////////////////////////////

	Font::IDType FontData::getFallbackFontID(const size_t index) const noexcept
	{
		return m_fallbackFonts[index].id;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFace
	//
	////////////////////////////////////////////////////////////////

	::FT_Face FontData::getFace() noexcept
	{
		return m_face->getFace();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getInfo
	//
	////////////////////////////////////////////////////////////////

	const FontFaceInfo& FontData::getInfo() const noexcept
	{
		return m_face->getInfo();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTabSize
	//
	////////////////////////////////////////////////////////////////

	void FontData::setTabSize(const int32 tabSize) noexcept
	{
		m_face->setTabSize(tabSize);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	GlyphIndex FontData::getGlyphIndex(const char32 codePoint)
	{
		return m_face->getGlyphIndex(codePoint);
	}

	GlyphIndex FontData::getGlyphIndex(const StringView ch, const ReadingDirection readingDirection)
	{
		return m_face->getGlyphIndex(ch, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphNameByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	String FontData::getGlyphNameByGlyphIndex(const GlyphIndex glyphIndex)
	{
		return m_face->getGlyphNameByGlyphIndex(glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	double FontData::getXAdvanceByGlyphIndex(const GlyphIndex glyphIndex)
	{
		return m_face->getXAdvanceByGlyphIndex(glyphIndex, getInfo().hinting).value_or(0.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	double FontData::getYAdvanceByGlyphIndex(const GlyphIndex glyphIndex)
	{
		return m_face->getYAdvanceByGlyphIndex(glyphIndex).value_or(0.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvance
	//
	////////////////////////////////////////////////////////////////

	double FontData::getYAdvance(const StringView ch)
	{
		return m_face->getYAdvance(ch);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getResolvedGlyphs
	//
	////////////////////////////////////////////////////////////////

	namespace
	{
		struct GlyphCluster
		{
			size_t end;
			bool missing;
		};

		// 基底文字を出力する前に、同じクラスタの結合文字も確認する。
		[[nodiscard]]
		GlyphCluster ReadCluster(const HarfBuzzGlyphs glyphs, const size_t first)
		{
			size_t end = (first + 1);
			bool missing = (glyphs[first].codepoint == GlyphIndexNotdef);
			while ((end < glyphs.size()) && (glyphs[end].cluster == glyphs[first].cluster))
			{
				missing |= (glyphs[end].codepoint == GlyphIndexNotdef);
				++end;
			}
			return{ end, missing };
		}

		// 代替先で合字の数が変わっても、主書体のクラスタ境界でのみ範囲を分割する。
		// 欠字の前後はまとめて再処理し、描画順に取り出せるよう終端を逆順で積む。
		[[nodiscard]]
		bool SplitFallbackRun(const HarfBuzzGlyphs primary, const size_t first, const size_t last,
			const HarfBuzzGlyphs glyphs, const bool rtl, Array<size_t>& pending)
		{
			const size_t base = pending.size();
			size_t g = 0;
			bool previousMissing = false;
			for (size_t i = first; i < last;)
			{
				const size_t next = ReadCluster(primary, i).end;
				bool missing = false;
				while ((g < glyphs.size()) && (rtl ? (primary[i].cluster <= glyphs[g].cluster)
					: ((next == last) || (glyphs[g].cluster < primary[next].cluster))))
				{
					missing |= (glyphs[g].codepoint == GlyphIndexNotdef);
					++g;
				}
				if ((i != first) && (previousMissing != missing))
				{
					pending.push_back(i);
				}
				previousMissing = missing;
				i = next;
			}

			if (pending.size() == base)
			{
				return false;
			}
			pending.push_back(last);
			std::reverse(pending.begin() + base, pending.end());
			return true;
		}

		// HarfBuzz の既定のクラスタ順は RTL のときだけ降順。上限は原文順で次のクラスタの先頭。
		[[nodiscard]]
		uint32 ClusterRangeEnd(const HarfBuzzGlyphs glyphs, const size_t first, const size_t last, const bool rtl, const uint32 runEnd)
		{
			return rtl ? (first ? glyphs[first - 1].cluster : runEnd)
				: ((last < glyphs.size()) ? glyphs[last].cluster : runEnd);
		}

		// 主書体と代替書体のバッファは独立。採用した区間は次の shape で上書きされる前に append で消費する。
		bool ResolveFallbacks(const HarfBuzzGlyphs primary, const uint32 runEnd, const bool rtl,
			const Array<FontData::FallbackFont>& fallbacks, const auto& shape, const auto& append)
		{
			Array<size_t> pending;
			for (size_t i = 0; i < primary.size();)
			{
				size_t last;
				if (pending.isEmpty())
				{
					// 正常な区間と連続する欠字をそれぞれまとめ、代替先により結果が混在するときだけ分割する。
					const auto cluster = ReadCluster(primary, i);
					last = cluster.end;
					while (last < primary.size())
					{
						const auto next = ReadCluster(primary, last);
						if (next.missing != cluster.missing)
						{
							break;
						}
						last = next.end;
					}
					if (not cluster.missing)
					{
						append(primary, i, last, 0, runEnd);
						i = last;
						continue;
					}
				}
				else
				{
					last = pending.back();
					pending.pop_back();
				}

				const uint32 begin = primary[rtl ? (last - 1) : i].cluster;
				const uint32 end = ClusterRangeEnd(primary, i, last, rtl, runEnd);
				uint32 fontIndex = 0;
				bool usePrimary = true;
				for (const auto& fallback : fallbacks)
				{
					++fontIndex;
					HarfBuzzGlyphs glyphs;
					if (not shape(*fallback.data, begin, end, glyphs))
					{
						return false;
					}
					if (glyphs.empty())
					{
						continue;
					}

					const auto missing = [](const auto& glyph) { return (glyph.codepoint == GlyphIndexNotdef); };
					if (std::none_of(glyphs.begin(), glyphs.end(), missing))
					{
						append(glyphs, 0, glyphs.size(), fontIndex, end);
						i = last;
						usePrimary = false;
						break;
					}

					// 一部だけ描ける候補を後続の書体で上書きせず、範囲ごとに登録順を再評価する。
					if ((primary[i].cluster != primary[last - 1].cluster)
						&& (not std::all_of(glyphs.begin(), glyphs.end(), missing))
						&& SplitFallbackRun(primary, i, last, glyphs, rtl, pending))
					{
						usePrimary = false;
						break;
					}
				}

				if (usePrimary)
				{
					append(primary, i, last, 0, runEnd);
					i = last;
				}
			}
			return true;
		}
	}

	Array<ResolvedGlyph> FontData::getResolvedGlyphs(const StringView s, const ReadingDirection readingDirection, const EnableFontFallback enableFontFallback, const EnableLigatures enableLigatures)
	{
		const auto primary = m_face->getHarfBuzzGlyphInfo(s, enableLigatures, readingDirection);
		if ((not enableFontFallback) || m_fallbackFonts.isEmpty())
		{
			Array<ResolvedGlyph> result(primary.size());
			for (size_t i = 0; i < primary.size(); ++i)
			{
				result[i] = { 0, primary[i].codepoint, primary[i].cluster };
			}
			return result;
		}

		Array<ResolvedGlyph> result(Arg::reserve = primary.size());
		const auto shape = [&](FontData& fallback, const uint32 begin, const uint32 end, HarfBuzzGlyphs& glyphs)
		{
			glyphs = fallback.m_face->getHarfBuzzGlyphInfo(s, enableLigatures, readingDirection, begin, static_cast<int32>(end - begin));
			return true;
		};
		const auto append = [&](const HarfBuzzGlyphs glyphs, const size_t first, const size_t last, const uint32 fontIndex, uint32)
		{
			for (const auto& glyph : glyphs.subspan(first, last - first))
			{
				result.push_back({ fontIndex, glyph.codepoint, glyph.cluster });
			}
		};
		ResolveFallbacks(primary, static_cast<uint32>(s.size()), (readingDirection == ReadingDirection::RightToLeft),
			m_fallbackFonts, shape, append);
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	shapeRun
	//
	////////////////////////////////////////////////////////////////

	bool FontData::shapeRun(const StringView text, const TextRange range, const hb_script_t script, const hb_language_t language,
		const ReadingDirection direction, const EnableLigatures ligatures, const double size, Array<ShapedGlyph>& dst,
		const EnableFontFallback enableFontFallback)
	{
		if ((range.end < range.begin) || (text.size() < range.end) || (static_cast<size_t>(std::numeric_limits<int32>::max()) < text.size()))
		{
			return false;
		}
		if (range.begin == range.end)
		{
			return true;
		}

		HarfBuzzGlyphs primary;
		HarfBuzzPositions primaryPositions, fallbackPositions;
		if ((not m_face) || (not m_face->shapeRun(text, range, script, language, direction, ligatures, primary, primaryPositions)))
		{
			return false;
		}

		const bool rtl = (direction == ReadingDirection::RightToLeft);
		const uint32 runEnd = static_cast<uint32>(range.end);
		const auto shape = [&](FontData& fallback, const uint32 begin, const uint32 end, HarfBuzzGlyphs& glyphs)
		{
			return fallback.m_face->shapeRun(text, { begin, end }, script, language, direction, ligatures, glyphs, fallbackPositions);
		};

		const auto append = [&](const HarfBuzzGlyphs glyphs, const size_t first, const size_t last,
			const uint32 fontIndex, const uint32 end)
		{
			const auto positions = (fontIndex ? fallbackPositions : primaryPositions);
			auto& face = *(fontIndex ? m_fallbackFonts[fontIndex - 1].data->m_face : m_face);
			const auto& info = face.getInfo();
			const double scale = (size / info.baseSize);
			const bool adjust = (not info.properties.hasColor) && (info.options.bold || info.properties.availableBitmapSizes);

			for (size_t i = first; i < last;)
			{
				// 1 クラスタが複数の字形になっても原文の範囲と分割時の再形成の要否を共有する。
				size_t next = i;
				bool unsafe = false;
				do
				{
					unsafe |= ((hb_glyph_info_get_glyph_flags(&glyphs[next]) & HB_GLYPH_FLAG_UNSAFE_TO_BREAK) != 0);
					++next;
				} while ((next < last) && (glyphs[next].cluster == glyphs[i].cluster));

				const TextRange source{ glyphs[i].cluster, ClusterRangeEnd(glyphs, i, next, rtl, end) };
				for (; i < next; ++i)
				{
					const auto id = glyphs[i].codepoint;
					const auto& pos = positions[i];
					double xAdvance = (pos.x_advance / 64.0);
					// 結合記号や不可視文字のゼロ送りを維持する。
					if (adjust && pos.x_advance)
					{
						xAdvance += face.getXAdvanceAdjustment(id);
					}
					dst.push_back({ source, fontIndex, id,
						{ xAdvance * scale, (pos.y_advance / -64.0) * scale },
						{ (pos.x_offset / 64.0) * scale, (pos.y_offset / -64.0) * scale }, unsafe });
				}
			}
		};

		if ((not enableFontFallback) || m_fallbackFonts.isEmpty())
		{
			append(primary, 0, primary.size(), 0, runEnd);
			return true;
		}

		const size_t initialSize = dst.size();
		if (not ResolveFallbacks(primary, runEnd, rtl, m_fallbackFonts, shape, append))
		{
			dst.resize(initialSize);
			return false;
		}
		return true;
	}

	const ShapedGlyph* FontData::getPeriod()
	{
		if (not m_period)
		{
			Array<ShapedGlyph> result;
			if (not shapeRun(U".", { 0, 1 }, HB_SCRIPT_COMMON, HB_LANGUAGE_INVALID, ReadingDirection::LeftToRight,
				EnableLigatures::Yes, getInfo().baseSize, result) || (result.size() != 1) || (result.front().glyphIndex == 0))
			{
				return nullptr;
			}
			m_period = result.front();
		}
		return &*m_period;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLigatureCarets
	//
	////////////////////////////////////////////////////////////////

	bool FontData::getLigatureCarets(const GlyphIndex glyphIndex, const double size, const std::span<double> positions) const
	{
		return (m_face && m_face->getLigatureCarets(glyphIndex, size, positions));
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphCache
	//
	////////////////////////////////////////////////////////////////

	IGlyphCache& FontData::getGlyphCache() const
	{
		return *m_glyphCache;
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateBitmapGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	BitmapGlyph FontData::generateBitmapGlyphByGlyphIndex(const GlyphIndex glyphIndex, const ReadingDirection readingDirection)
	{
		return RenderBitmapGlyph(m_face->getFace(), glyphIndex, m_face->getInfo(), readingDirection, m_face->getSkFont());
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMSDFGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////
	
	MSDFGlyph FontData::generateMSDFGlyphByGlyphIndex(const GlyphIndex glyphIndex, const int32 bufferThickness, const ReadingDirection readingDirection)
	{
		return RenderMSDFGlyph(m_face->getFace(), glyphIndex, m_face->getInfo(), bufferThickness, readingDirection);
	}
}
