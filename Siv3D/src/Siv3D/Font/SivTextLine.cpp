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

# include <array>
# include <Siv3D/Char.hpp>
# include <Siv3D/DrawableText.hpp>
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
			return ::hb_language_from_string(utf8.c_str(), static_cast<int32>(utf8.size()));
		}

		[[nodiscard]]
		bool IsHardBreak(const char32 ch) noexcept
		{
			return (((U'\n' <= ch) && (ch <= U'\r')) || (ch == U'\x85') || (ch == U'\u2028') || (ch == U'\u2029'));
		}

		// 字形を変える書式と、色・装飾の境界は別々に記録する。先頭の共通文字は後続の文字体系に含める。
		struct Segment
		{
			TextRange source;
			const Font* font;
			double size;
			hb_language_t language;
			hb_script_t script;
			bool control;
			const TextIcon* icon;
		};

		struct Paint
		{
			size_t begin;
			const TextSpanStyle* style;
		};

		// 字間と行高倍率は区間ごとの描画に使わない。未指定（継承）と明示的な Default は区別する。
		[[nodiscard]]
		bool SameEffect(const Optional<TextStyle>& a, const Optional<TextStyle>& b) noexcept
		{
			if ((not a) || (not b))
			{
				return (a.has_value() == b.has_value());
			}

			return ((a->type == b->type) && (a->innerThickness == b->innerThickness) && (a->outerThickness == b->outerThickness)
				&& (a->shadowOffset == b->shadowOffset) && (a->outlineColor == b->outlineColor) && (a->shadowColor == b->shadowColor)
				&& (a->glow == b->glow) && (a->radius == b->radius));
		}

		[[nodiscard]]
		bool SamePaint(const TextSpanStyle& a, const TextSpanStyle& b) noexcept
		{
			return ((a.color == b.color) && (a.underline == b.underline)
				&& (a.strikethrough == b.strikethrough) && (a.backgroundColor == b.backgroundColor)
				&& SameEffect(a.textStyle, b.textStyle));
		}

		// 長い行でも文字体系を混ぜず、同じ書体、サイズ、言語の短い区間をまとめて形成する。
		// 原文とは異なる隣接関係になるため、切り離せると確認できた区間だけを採用する。
		class LineShaper
		{
		public:

			LineShaper(const StringView text, const std::span<const Segment> segments,
				const ReadingDirection direction, const EnableLigatures ligatures)
				: m_text{ text }
				, m_segments{ segments }
				, m_direction{ direction }
				, m_ligatures{ ligatures } {}

			// 描画順に呼び出す。返した字形は次の shape() まで有効。失敗時は none。
			[[nodiscard]]
			Optional<std::span<const ShapedGlyph>> shape(FontData& font, const size_t index,
				const EnableFontFallback fallback = EnableFontFallback::Yes)
			{
				const auto& segment = m_segments[index];
				const size_t length = (segment.source.end - segment.source.begin);
				if ((MinSegments <= m_segments.size()) && (m_direction != ReadingDirection::RightToLeft))
				{
					if (m_end <= index)
					{
						prepare(font, index);
					}
					const size_t offset = m_offsets[index - m_begin];
					if (offset != Unused)
					{
						if (const auto result = group(segment.script).extract(offset, segment.source, m_hasFallback))
						{
							return result;
						}
					}
				}

				m_buffer.clear();
				m_buffer.reserve(length);
				if (not font.shapeRun(m_text, segment.source, segment.script, segment.language, m_direction, m_ligatures, segment.size, m_buffer, fallback))
				{
					return none;
				}
				return std::span<const ShapedGlyph>{ m_buffer };
			}

		private:

			static constexpr size_t MinSegments = 16;
			static constexpr size_t MaxSegments = 256;
			static constexpr size_t MaxLength = 12;
			static constexpr uint16 Unused = 0xFFFF;
			static_assert(MaxSegments * MaxLength < Unused);

			// 結合記号、異体字セレクタ、接合子などを含む区間は前後の文脈ごと個別に形成する。
			[[nodiscard]]
			static bool IsSimple(const char32 ch) noexcept
			{
				return (InRange(ch, U'一', U'\u9FFF') || InRange(ch, U'ぁ', U'ゖ') || InRange(ch, U'ァ', U'ヺ')
					|| (ch == U'ー') || InRange(ch, U' ', U'~') || InRange(ch, U'\u3000', U'\u301F') || InRange(ch, U'！', U'～'));
			}

			struct Group
			{
				struct Entry
				{
					uint16 offset, length;
				};

				String input;
				Array<ShapedGlyph> glyphs;
				std::array<Entry, 128> entries;
				size_t count;

				void clear()
				{
					input.clear();
					glyphs.clear();
					entries.fill({});
					count = 0;
				}

				// 同じ区間の再出現は同じ位置を参照する。衝突時は文字列を照合し、古い位置も有効に保つ。
				[[nodiscard]]
				uint16 append(const StringView part)
				{
					++count;
					auto& entry = entries[part.hash() % entries.size()];
					if ((entry.length != part.size()) || (StringView{ input }.substr(entry.offset, entry.length) != part))
					{
						entry = { static_cast<uint16>(input.size()), static_cast<uint16>(part.size()) };
						input.append(part);
					}
					return entry.offset;
				}

				void shape(FontData& font, const Segment& first, const hb_script_t script,
					const ReadingDirection direction, const EnableLigatures ligatures)
				{
					// 代替書体の解決は欠字を含む元の区間に対して行う。
					if ((count < 4) || (not font.shapeRun(input, { 0, input.size() }, script, first.language,
						direction, ligatures, first.size, glyphs, EnableFontFallback::No)))
					{
						return;
					}

					// 合字や分解で 1 対 1 の対応が崩れた場合はこの組を採用しない。
					if (glyphs.size() != input.size())
					{
						glyphs.clear();
						return;
					}
					for (size_t i = 0; i < glyphs.size(); ++i)
					{
						if (glyphs[i].source != TextRange{ i, i + 1 })
						{
							glyphs.clear();
							return;
						}
					}
				}

				[[nodiscard]]
				Optional<std::span<const ShapedGlyph>> extract(const size_t offset, const TextRange range, const bool hasFallback)
				{
					const size_t end = (offset + (range.end - range.begin));
					// 連結によるカーニングなどが両端のどちらかにあれば、元の区間を再形成する。
					// 区間内の位置調整と unsafeToBreak はそのまま残す。
					if (glyphs.isEmpty() || glyphs[offset].unsafeToBreak || ((end < glyphs.size()) && glyphs[end].unsafeToBreak))
					{
						return none;
					}
					for (size_t i = offset; i < end; ++i)
					{
						if (hasFallback && (glyphs[i].glyphIndex == GlyphIndexNotdef))
						{
							return none;
						}
						const size_t pos = (range.begin + (i - offset));
						glyphs[i].source = { pos, pos + 1 };
					}
					return std::span<const ShapedGlyph>{ glyphs.data() + offset, end - offset };
				}
			};

			[[nodiscard]]
			Group& group(const hb_script_t script) noexcept
			{
				return ((script == HB_SCRIPT_HAN) ? m_han : ((script == HB_SCRIPT_HIRAGANA) ? m_kana : m_latin));
			}

			void prepare(FontData& font, const size_t begin)
			{
				m_begin = begin;
				m_end = Min((begin + MaxSegments), m_segments.size());
				m_hasFallback = (not font.getFallbackFonts().isEmpty());
				const auto& first = m_segments[begin];
				m_han.clear();
				m_kana.clear();
				m_latin.clear();
				for (size_t i = begin; i < m_end; ++i)
				{
					const auto& s = m_segments[i];
					auto& offset = m_offsets[i - begin];
					offset = Unused;
					const size_t length = (s.source.end - s.source.begin);
					if (((s.script != HB_SCRIPT_HAN) && (s.script != HB_SCRIPT_HIRAGANA) && (s.script != HB_SCRIPT_LATIN))
						|| (MaxLength < length) || (s.font->id() != first.font->id())
						|| (s.size != first.size) || (s.language != first.language))
					{
						continue;
					}
					const auto part = m_text.substr(s.source.begin, length);
					if (std::all_of(part.begin(), part.end(), IsSimple))
					{
						offset = group(s.script).append(part);
					}
				}
				m_han.shape(font, first, HB_SCRIPT_HAN, m_direction, m_ligatures);
				m_kana.shape(font, first, HB_SCRIPT_HIRAGANA, m_direction, m_ligatures);
				m_latin.shape(font, first, HB_SCRIPT_LATIN, m_direction, m_ligatures);
			}

			StringView m_text;
			std::span<const Segment> m_segments;
			ReadingDirection m_direction;
			EnableLigatures m_ligatures;
			bool m_hasFallback = false;
			size_t m_begin = 0, m_end = 0;
			std::array<uint16, MaxSegments> m_offsets;
			Group m_han, m_kana, m_latin;
			Array<ShapedGlyph> m_buffer;
		};

		// 書記素の先頭の文字体系を使い、同じ条件で形成できる区間をまとめる。
		void AppendGrapheme(Array<Segment>& segments, hb_unicode_funcs_t* unicode, const char32 ch, Segment segment)
		{
			if (segment.icon || segment.control)
			{
				segments.push_back(segment);
				return;
			}

			auto& script = segment.script;
			script = ::hb_unicode_script(unicode, ch);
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
				if ((not previous.icon) && (not previous.control) && (previous.font->id() == segment.font->id())
					&& (previous.size == segment.size) && (previous.language == segment.language)
					&& ((previous.script == script) || (previous.script == HB_SCRIPT_COMMON) || (script == HB_SCRIPT_COMMON)))
				{
					previous.source.end = segment.source.end;
					if (previous.script == HB_SCRIPT_COMMON)
					{
						previous.script = script;
					}
					return;
				}
			}
			segments.push_back(segment);
		}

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
					fontSize = (style.size ? style.size->resolve(size) : size);
					if ((not *font) || (fontSize <= 0))
					{
						return false;
					}
					lang = (style.language.isEmpty() ? language : Language(style.language));
					paints.push_back({ range.begin, &style });
				}

				const char32 ch = text[range.begin];
				const bool hardBreak = IsHardBreak(ch);
				if (hardBreak && (not multiline))
				{
					return false;
				}

				AppendGrapheme(segments, unicode, ch, { range, font, fontSize, lang, HB_SCRIPT_COMMON,
					(hardBreak || IsControl(ch)), (current->icon ? &current->icon : nullptr) });
			}
			return true;
		}

		[[nodiscard]]
		ResolvedGlyph ToResolvedGlyph(const ShapedGlyph& glyph) noexcept
		{
			return{ glyph.fontIndex, glyph.glyphIndex, static_cast<uint32>(glyph.source.begin), static_cast<uint32>(glyph.source.end) };
		}

		// 文字列一括取得、preload、DrawableText は同じ文字体系・方向・合字設定で字形を選ぶ。
		[[nodiscard]]
		bool ShapeLabel(const Font& font, FontData& data, const StringView text, const ReadingDirection direction,
			const EnableLigatures ligatures, const EnableFontFallback fallback, const auto& emit)
		{
			const double size = data.getInfo().baseSize;
			const bool rtl = (direction == ReadingDirection::RightToLeft);

			// 印字可能な ASCII だけなら常に 1 区間。書記素と区間の一時配列を作らずに形成できる。
			hb_script_t script = HB_SCRIPT_COMMON;
			for (const char32 ch : text)
			{
				if ((ch < U' ') || (U'~' < ch))
				{
					script = HB_SCRIPT_INVALID;
					break;
				}
				if (IsAlpha(ch))
				{
					script = HB_SCRIPT_LATIN;
				}
			}

			Array<Segment> parts;
			const Segment ascii{ { 0, text.size() }, &font, size, HB_LANGUAGE_INVALID, script, false, nullptr };
			std::span<const Segment> segments{ &ascii, 1 };
			if (script == HB_SCRIPT_INVALID)
			{
				auto* unicode = ::hb_unicode_funcs_get_default();
				for (const auto range : Unicode::GraphemeRanges(text))
				{
					const char32 ch = text[range.begin];
					AppendGrapheme(parts, unicode, ch, { range, &font, size, HB_LANGUAGE_INVALID,
						HB_SCRIPT_COMMON, IsControl(ch), nullptr });
				}
				if (rtl)
				{
					// 行の順序と CRLF は保ち、明示改行で区切った行の中だけを右から読む。
					auto begin = parts.begin();
					for (auto it = begin; it != parts.end(); ++it)
					{
						if (text[it->source.end - 1] == U'\n')
						{
							std::reverse(begin, it);
							begin = (it + 1);
						}
					}
					std::reverse(begin, parts.end());
				}
				segments = parts;
			}

			LineShaper shaper{ text, segments, direction, ligatures };
			for (size_t i = 0; i < segments.size(); ++i)
			{
				const auto& segment = segments[i];
				if (segment.control)
				{
					// CRLF も原文の 2 要素に対応させる。タブの送りは配置時に決める。
					for (size_t pos = segment.source.begin; pos < segment.source.end; ++pos)
					{
						if (not emit(ShapedGlyph{ { pos, pos + 1 }, 0, 0, { 0, 0 }, { 0, 0 }, false }))
						{
							return false;
						}
					}
					continue;
				}
				const auto shaped = shaper.shape(data, i, fallback);
				if (not shaped)
				{
					return false;
				}
				for (const auto& glyph : *shaped)
				{
					if (not emit(glyph))
					{
						return false;
					}
				}
			}
			return true;
		}
	}

	Array<ResolvedGlyph> CFont::getResolvedGlyphs(const Font& font, const StringView text, const GlyphOptions options, const EnableFontFallback fallback)
	{
		if ((not font) || text.isEmpty())
		{
			return{};
		}
		Array<ResolvedGlyph> result(Arg::reserve = text.size());
		const auto append = [&](const ShapedGlyph& glyph)
		{
			result.push_back(ToResolvedGlyph(glyph));
			return true;
		};
		if (not ShapeLabel(font, *m_fonts[font.id()], text, options.direction, options.ligatures, fallback, append))
		{
			return{};
		}
		return result;
	}

	bool CFont::preload(const Font& font, const StringView text, const GlyphOptions options)
	{
		if (not font)
		{
			return false;
		}
		auto& data = *m_fonts[font.id()];
		auto& cache = data.getGlyphCache();
		// 方向に応じて選んだ字形の画像は、描画と同じく横書きの原点で登録する。
		const auto prepare = [&](const ShapedGlyph& glyph)
		{
			return (IsControl(text[glyph.source.begin]) || cache.cache(data, glyph.glyphIndex, ReadingDirection::LeftToRight));
		};
		return (ShapeLabel(font, data, text, options.direction, options.ligatures, EnableFontFallback::No, prepare) && cache.updateTexture());
	}

	void CFont::resolveDrawableText(const DrawableText& label, const EnableLigatures ligatures)
	{
		auto& source = *label.m_source;
		if ((not label.m_font) || source.text.isEmpty())
		{
			return;
		}

		source.glyphs.reserve(source.text.size());
		source.positions.reserve(source.text.size());
		const auto append = [&](const ShapedGlyph& glyph)
		{
			source.glyphs.push_back(ToResolvedGlyph(glyph));
			source.positions.push_back({ glyph.advance, glyph.offset });
			return true;
		};
		if (not ShapeLabel(label.m_font, *m_fonts[label.m_font.id()], source.text, label.m_readingDirection, ligatures, EnableFontFallback::Yes, append))
		{
			source.glyphs.clear();
			source.positions.clear();
		}
	}

	bool CFont::layoutTextLine(TextLine& line, const Font& font, const std::span<const TextSpan> spans, const TextLineOptions& options,
		const bool multiline, Array<Vec2>* const runExtents)
	{
		const Font* currentFont = &font;
		auto* data = m_fonts[font.id()];
		const auto& primary = data->getInfo();
		const double size = options.size.value_or(primary.baseSize);
		const bool vertical = (options.direction == ReadingDirection::TopToBottom);
		if ((size <= 0) || (vertical && (not multiline)))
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
		const auto paintAt = [&](const size_t index) -> const TextSpanStyle&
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
			return *paints[paint].style;
		};

		Vec2 pen{ 0, 0 };
		// 段落では、折り返した後に各行・列の寸法を決めるために区間ごとの寸法も残す。
		const auto fontExtents = [vertical](const FontFaceInfo& info, const double fontSize)
		{
			const double scale = (fontSize / info.baseSize);
			if (vertical)
			{
				const double half = (info.height() * scale * 0.5);
				return Vec2{ half, half };
			}
			return Vec2{ info.ascender * scale, info.descender * scale };
		};
		const auto include = [&](const Vec2 extents)
		{
			const double offset = (vertical ? -pen.x : pen.y);
			line.m_ascender = Max(line.m_ascender, (extents.x - offset));
			line.m_descender = Max(line.m_descender, (extents.y + offset));
		};
		include(fontExtents(primary, size));

		LineShaper shaper{ line.m_text, segments, options.direction, options.ligatures };
		auto& runs = line.m_runs;
		auto& glyphs = line.m_glyphs;
		glyphs.reserve(line.m_text.size());
		for (size_t i = 0; i < segments.size(); ++i)
		{
			const auto& segment = segments[i];
			const TextRange range = segment.source;
			const double fontSize = segment.size;
			if (segment.icon || segment.control)
			{
				Vec2 advance{ 0, 0 };
				Vec2 extents{ 0, 0 };
				if (segment.icon)
				{
					const auto rect = segment.icon->regionBase(fontSize);
					if (vertical)
					{
						extents = { (rect.w * 0.5), (rect.w * 0.5) };
						advance.y = segment.icon->verticalAdvance(fontSize);
					}
					else
					{
						extents = { -rect.y, (rect.y + rect.h) };
						advance.x = segment.icon->advance(fontSize);
					}
					include(extents);
				}
				else if (line.m_text[range.begin] == U'\t')
				{
					const double space = (vertical ? primary.spaceYAdvance : primary.spaceXAdvance);
					(vertical ? advance.y : advance.x) = GetTabAdvance((space * primary.tabSize * (size / primary.baseSize)), (vertical ? pen.y : pen.x));
				}
				if (runExtents)
				{
					runExtents->push_back(extents);
				}
				const auto& style = paintAt(range.begin);
				runs.push_back({ range, glyphs.size(), 0, *segment.font, fontSize, style.color,
					(segment.icon ? *segment.icon : TextIcon{}), pen, advance, style.underline, style.strikethrough, style.backgroundColor, style.textStyle });
				pen += advance;
				continue;
			}

			// 同じ書体で文字体系だけが頻繁に変わる行では、書体の検索とロックを繰り返さない。
			const bool changedFont = (currentFont->id() != segment.font->id());
			if (changedFont)
			{
				currentFont = segment.font;
				data = m_fonts[currentFont->id()];
			}
			const auto shaped = shaper.shape(*data, i);
			if (not shaped)
			{
				return false;
			}

			bool splitRun = (vertical && changedFont);
			const Font* face = segment.font;
			uint32 fontIndex = 0;
			for (const auto& glyph : *shaped)
			{
				if (fontIndex != glyph.fontIndex)
				{
					fontIndex = glyph.fontIndex;
					face = (fontIndex ? &getFallbackFont(segment.font->id(), fontIndex) : segment.font);
				}

				// 合字や結合列には先頭の色と装飾を使う。書式の比較は区間が変わったときだけ行う。
				const size_t previousPaint = paint;
				const auto& style = paintAt(glyph.source.begin);
				if (runs.isEmpty() || (runs.back().glyphCount == 0) || (runs.back().font.id() != face->id())
					|| (runs.back().size != fontSize) || splitRun
					|| ((previousPaint != paint) && (not SamePaint(*paints[previousPaint].style, style))))
				{
					// 代替書体に切り替わっても、位置指定の縦書きと同じく列の中心を動かさない。
					const auto extents = fontExtents(((fontIndex && (not vertical)) ? getInfo(face->id()) : data->getInfo()), fontSize);
					include(extents);
					if (runExtents)
					{
						runExtents->push_back(extents);
					}
					splitRun = false;
					runs.push_back({ glyph.source, glyphs.size(), 0, *face, fontSize, style.color, {}, pen, { 0, 0 },
						style.underline, style.strikethrough, style.backgroundColor, style.textStyle });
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
		// 内部で縦書きの断片を扱うときも、ここには行内の送りを保持する。
		line.m_width = (vertical ? pen.y : pen.x);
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

	const String& TextLine::text() const& noexcept
	{
		return m_text;
	}

	const Array<TextRange>& TextLine::graphemes() const& noexcept
	{
		return m_graphemes;
	}

	const Array<TextLineRun>& TextLine::runs() const& noexcept
	{
		return m_runs;
	}

	const Array<TextLineGlyph>& TextLine::glyphs() const& noexcept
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
		return drawBaseImpl(pos, color, nullptr);
	}

	bool TextLine::drawBaseImpl(const Vec2 pos, const ColorF& color, const TextStyle* const style) const
	{
		const TextLayoutLine line{ { 0, m_text.size() }, TextLineBreak::EndOfText, { 0, 0 }, m_width,
			m_ascender, m_descender, 0, m_runs.size(), false, height() };
		return (m_valid && SIV3D_ENGINE(Font)->drawTextLines(m_runs, m_glyphs, { &line, 1 }, pos, color, { .style = style }));
	}
}
