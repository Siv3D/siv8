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

# include <Siv3D/TextLayout.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include "CFont.hpp"
# include "GlyphCache/GlyphCacheCommon.hpp"

namespace s3d
{
	namespace
	{
		// 挿入した画像だけは前後の Prepend や結合記号と独立した 1 要素にする。
		void GetGraphemes(const StringView text, const std::span<const TextSpan> spans, Array<TextRange>& result)
		{
			Array<TextRange> part;
			size_t begin = 0;
			const auto append = [&](const size_t end)
			{
				Unicode::GraphemeRanges(text.substr(begin, (end - begin)), part);
				for (const auto range : part)
				{
					result.push_back({ (begin + range.begin), (begin + range.end) });
				}
			};

			for (const auto& span : spans)
			{
				if (span.icon)
				{
					if (begin == 0)
					{
						result.reserve(text.size());
					}
					append(span.source.begin);
					result.push_back(span.source);
					begin = span.source.end;
				}
			}
			if (begin == 0)
			{
				Unicode::GraphemeRanges(text, result);
			}
			else
			{
				append(text.size());
			}
		}

		[[nodiscard]]
		hb_language_t Language(const String& tag)
		{
			if (tag.isEmpty())
			{
				return HB_LANGUAGE_INVALID;
			}
			const auto utf8 = tag.toUTF8();
			return ::hb_language_from_string(utf8.c_str(), static_cast<int>(utf8.size()));
		}

		[[nodiscard]]
		bool IsHardBreak(const char32 ch) noexcept
		{
			return (((U'\n' <= ch) && (ch <= U'\r')) || (ch == U'\x85') || (ch == U'\u2028') || (ch == U'\u2029'));
		}

		// 形を変える書式と色の境界は別々に記録する。先頭の共通文字は後続の文字体系に含める。
		struct Segment
		{
			TextRange source;
			const Font* font;
			double size;
			hb_language_t language;
			hb_script_t script;
			const TextIcon* icon;
			bool control;
		};

		struct Paint
		{
			size_t begin;
			ColorF color;
		};

		[[nodiscard]]
		bool SplitLine(const StringView text, const Array<TextRange>& graphemes, const std::span<const TextSpan> spans,
			const Font& primary, const double size, const hb_language_t language, const bool multiline, Array<Segment>& segments, Array<Paint>& paints)
		{
			auto* unicode = ::hb_unicode_funcs_get_default();
			const TextSpan* current = nullptr;
			const Font* font = nullptr;
			double fontSize = 0;
			hb_language_t lang = HB_LANGUAGE_INVALID;
			for (const TextRange range : graphemes)
			{
				if ((not current) || (current->source.end <= range.begin))
				{
					do
					{
						current = (current ? (current + 1) : spans.data());
					} while (current->source.end <= range.begin);

					const auto& style = current->style;
					font = ((style.font && (not current->icon)) ? &*style.font : &primary);
					fontSize = style.size.value_or(size);
					if ((not *font) || (fontSize <= 0))
					{
						return false;
					}
					lang = (style.language.isEmpty() ? language : Language(style.language));
					if (paints.isEmpty() || (paints.back().color != style.color))
					{
						paints.push_back({ range.begin, style.color });
					}
				}

				const char32 ch = text[range.begin];
				const bool hardBreak = IsHardBreak(ch);
				if (hardBreak && (not multiline))
				{
					return false;
				}

				const bool control = (hardBreak || (ch < U' ') || ((U'\x7F' <= ch) && (ch < U'\xA0')));
				if (current->icon || control)
				{
					segments.push_back({ range, font, fontSize, lang, HB_SCRIPT_COMMON,
						(current->icon ? &current->icon : nullptr), control });
					continue;
				}

				hb_script_t script = ::hb_unicode_script(unicode, ch);
				// OpenType ではひらがなとカタカナの両方に kana を使用する。
				if (script == HB_SCRIPT_KATAKANA)
				{
					script = HB_SCRIPT_HIRAGANA;
				}
				else if ((script == HB_SCRIPT_INHERITED) || (script == HB_SCRIPT_UNKNOWN))
				{
					script = HB_SCRIPT_COMMON;
				}
				if (segments)
				{
					auto& previous = segments.back();
					if ((not previous.icon) && (not previous.control) && (previous.font->id() == font->id())
						&& (previous.size == fontSize) && (previous.language == lang)
						&& ((previous.script == script) || (previous.script == HB_SCRIPT_COMMON) || (script == HB_SCRIPT_COMMON)))
					{
						previous.source.end = range.end;
						if (previous.script == HB_SCRIPT_COMMON)
						{
							previous.script = script;
						}
						continue;
					}
				}
				segments.push_back({ range, font, fontSize, lang, script, nullptr, false });
			}
			return true;
		}
	}

	bool CFont::layoutTextLine(TextLine& line, const Font& font, const std::span<const TextSpan> spans, const TextLineOptions& options, const bool multiline)
	{
		const Font* currentFont = &font;
		auto* data = m_fonts[font.id()];
		const auto& primary = data->getInfo();
		const double size = options.size.value_or(primary.baseSize);
		if ((size <= 0) || (options.direction == ReadingDirection::TopToBottom))
		{
			return false;
		}

		GetGraphemes(line.m_text, spans, line.m_graphemes);
		Array<Segment> segments;
		Array<Paint> paints;
		if (not SplitLine(line.m_text, line.m_graphemes, spans, font, size, Language(options.language), multiline, segments, paints))
		{
			return false;
		}

		const bool rtl = (options.direction == ReadingDirection::RightToLeft);
		if (rtl)
		{
			std::reverse(segments.begin(), segments.end());
		}

		size_t paint = ((rtl && paints) ? (paints.size() - 1) : 0);
		const auto colorAt = [&](const size_t index)
		{
			if (rtl)
			{
				while (index < paints[paint].begin)
				{
					--paint;
				}
			}
			else
			{
				while (((paint + 1) < paints.size()) && (paints[paint + 1].begin <= index))
				{
					++paint;
				}
			}
			return paints[paint].color;
		};

		Vec2 pen{ 0, 0 };
		const auto includeFont = [&](const FontFaceInfo& info, const double fontSize)
		{
			const double scale = (fontSize / info.baseSize);
			line.m_ascender = Max(line.m_ascender, (info.ascender * scale - pen.y));
			line.m_descender = Max(line.m_descender, (info.descender * scale + pen.y));
		};
		includeFont(primary, size);

		Array<ShapedGlyph> shaped;
		if (segments.size() == 1)
		{
			shaped.reserve(line.m_text.size());
		}
		auto& runs = line.m_runs;
		auto& glyphs = line.m_glyphs;
		glyphs.reserve(line.m_text.size());
		for (const auto& segment : segments)
		{
			const TextRange range = segment.source;
			const double fontSize = segment.size;
			if (segment.icon || segment.control)
			{
				Vec2 advance{ 0, 0 };
				if (segment.icon)
				{
					const auto rect = segment.icon->regionBase(fontSize, pen);
					line.m_ascender = Max(line.m_ascender, -rect.y);
					line.m_descender = Max(line.m_descender, (rect.y + rect.h));
					advance.x = segment.icon->advance(fontSize);
				}
				else if (line.m_text[range.begin] == U'\t')
				{
					advance.x = GetTabAdvance(primary.spaceXAdvance, (size / primary.baseSize), 0.0, pen.x, primary.tabSize);
				}
				runs.push_back({ range, glyphs.size(), 0, *segment.font, fontSize, colorAt(range.begin),
					(segment.icon ? *segment.icon : TextIcon{}), pen, advance });
				pen += advance;
				continue;
			}

			// 同じ書体で文字体系だけが頻繁に変わる行では、書体の検索とロックを繰り返さない。
			if (currentFont->id() != segment.font->id())
			{
				currentFont = segment.font;
				data = m_fonts[currentFont->id()];
			}
			shaped.clear();
			if (not data->shapeRun(line.m_text, range, segment.script, segment.language, options.direction,
				options.ligatures, fontSize, shaped))
			{
				return false;
			}

			const Font* face = segment.font;
			uint32 fontIndex = 0;
			for (const auto& glyph : shaped)
			{
				if (fontIndex != glyph.fontIndex)
				{
					fontIndex = glyph.fontIndex;
					face = (fontIndex ? &getFallbackFont(segment.font->id(), fontIndex) : segment.font);
				}

				// 合字や結合列の全グリフに、原文上の先頭の色を適用する。
				const auto color = colorAt(glyph.source.begin);
				if (runs.isEmpty() || (runs.back().glyphCount == 0) || (runs.back().font.id() != face->id())
					|| (runs.back().size != fontSize) || (runs.back().color != color))
				{
					includeFont((fontIndex ? getInfo(face->id()) : data->getInfo()), fontSize);
					runs.push_back({ glyph.source, glyphs.size(), 0, *face, fontSize, color, {}, pen, { 0, 0 } });
				}

				auto& run = runs.back();
				run.source.begin = Min(run.source.begin, glyph.source.begin);
				run.source.end = Max(run.source.end, glyph.source.end);
				++run.glyphCount;
				glyphs.push_back({ glyph.source, glyph.glyphIndex, pen, glyph.advance, glyph.offset, glyph.unsafeToBreak });
				pen += glyph.advance;
				run.advance = (pen - run.pen);
			}
		}
		line.m_width = pen.x;
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	TextLine::TextLine(const Font& font, const StringView text, const TextLineOptions& options)
		: m_text{ text }
	{
		const TextSpan span{ { 0, text.size() }, {}, {} };
		if (font && SIV3D_ENGINE(Font)->layoutTextLine(*this, font, { &span, 1 }, options, false))
		{
			m_valid = true;
		}
		else
		{
			*this = TextLine{};
		}
	}

	TextLine::TextLine(const Font& font, const RichText& text, const TextLineOptions& options)
		: m_text{ text.text() }
	{
		if (font && SIV3D_ENGINE(Font)->layoutTextLine(*this, font, text.spans(), options, false))
		{
			m_valid = true;
		}
		else
		{
			*this = TextLine{};
		}
	}

	TextLine::operator bool() const noexcept
	{
		return m_valid;
	}

	////////////////////////////////////////////////////////////////
	//
	//	text / graphemes / runs / glyphs
	//
	////////////////////////////////////////////////////////////////

	const String& TextLine::text() const noexcept
	{
		return m_text;
	}

	const Array<TextRange>& TextLine::graphemes() const noexcept
	{
		return m_graphemes;
	}

	const Array<TextLineRun>& TextLine::runs() const noexcept
	{
		return m_runs;
	}

	const Array<TextLineGlyph>& TextLine::glyphs() const noexcept
	{
		return m_glyphs;
	}

	////////////////////////////////////////////////////////////////
	//
	//	metrics
	//
	////////////////////////////////////////////////////////////////

	double TextLine::width() const noexcept
	{
		return m_width;
	}

	double TextLine::height() const noexcept
	{
		return (m_ascender + m_descender);
	}

	double TextLine::ascender() const noexcept
	{
		return m_ascender;
	}

	double TextLine::descender() const noexcept
	{
		return m_descender;
	}

	RectF TextLine::region(const Vec2 pos) const noexcept
	{
		return{ pos, width(), height() };
	}

	RectF TextLine::regionBase(const Vec2 pos) const noexcept
	{
		return region({ pos.x, (pos.y - m_ascender) });
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw / drawBase
	//
	////////////////////////////////////////////////////////////////

	bool TextLine::draw(const Vec2 pos, const ColorF& color) const
	{
		return drawBase({ pos.x, (pos.y + m_ascender) }, color);
	}

	bool TextLine::drawBase(const Vec2 pos, const ColorF& color) const
	{
		return (m_valid && SIV3D_ENGINE(Font)->drawTextLines(m_runs, m_glyphs, {}, pos, color));
	}
}
