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
# include <Siv3D/BudouX.hpp>
# include <Siv3D/TextLayout.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Unicode/TextEmergencyBreak.hpp>
# include "IFont.hpp"
# include "GlyphCache/GlyphCacheCommon.hpp"

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		bool ValidLimits(const TextLayoutConstraints& limits) noexcept
		{
			return (not ((limits.width && (*limits.width < 0)) || (limits.height && (*limits.height < 0))));
		}

		enum class Boundary : uint8
		{
			Closed,
			Emergency,
			Allowed,
			Preferred,
		};

		enum class UnitKind : uint8
		{
			Normal,
			Stored,
			Continuation,
			Control,
			Tab,
			HardBreak,
		};

		// 書記素の先頭から原文全体で形成した字形へ戻る。改行とタブは幅を行ごとに決める。
		struct Unit
		{
			size_t run;
			size_t glyph;
			double advance;
			uint32 index; // 通常の字形番号。Stored のときだけ保存した字形列の先頭。
			Boundary before;
			UnitKind kind;
			bool unsafe;
		};

		struct Choice
		{
			size_t end;
			TextLineBreak reason;
		};

		[[nodiscard]]
		LineBreakMode BreakMode(const TextWrap wrap) noexcept
		{
			switch (wrap)
			{
			case TextWrap::Unicode:
				return LineBreakMode::Unicode;
			case TextWrap::JapaneseStrict:
			case TextWrap::PhraseStrict:
				return LineBreakMode::JapaneseStrict;
			default:
				return LineBreakMode::Japanese;
			}
		}
	}

	// 再配置で変化しないもの。原文上の書式区間は、描画時に一つにまとまった後も保持する。
	struct TextLayout::Prepared
	{
		Font font;
		TextLineOptions options;
		TextLine source;
		TextLine marker;
		Array<TextSpan> spans;
		Array<Unit> units;
		Array<TextLineGlyph> stored;
		Array<Vec2> verticalOffsets;
		Array<Vec2> extents;
		size_t glyphCount;
		bool compact = true;
		Vec2 primary;
		double tabWidth;
		double lineGap;
		double characterSpacing;
		double lineHeightScale;
		TextOverflow overflow;

		[[nodiscard]]
		bool vertical() const noexcept
		{
			return (options.direction == ReadingDirection::TopToBottom);
		}

		// 全文、行末で切り直す断片、省略記号は同じ設定で形成する。公開の TextLine は横書き専用。
		[[nodiscard]]
		TextLine shape(const StringView text, const std::span<const TextSpan> styles, Array<Vec2>* const bounds = nullptr) const
		{
			TextLine result;
			result.m_text = text;
			result.m_valid = SIV3D_ENGINE(Font)->layoutTextLine(result, font, styles, options, true, bounds);
			return result;
		}

		[[nodiscard]]
		size_t offset(const size_t index) const noexcept
		{
			return ((index == units.size()) ? source.text().size() : source.graphemes()[index].begin);
		}

		[[nodiscard]]
		size_t glyphOffset(const size_t index) const noexcept
		{
			return ((index == units.size()) ? glyphCount : units[index].glyph);
		}

		void prepare(const TextLayoutOptions& config)
		{
			const double scale = (*options.size / font.baseSize());
			const bool columns = vertical();
			if (columns)
			{
				const double half = (font.height() * scale * 0.5);
				primary = { half, half };
			}
			else
			{
				primary = { font.ascender() * scale, font.descender() * scale };
			}
			tabWidth = ((columns ? font.spaceYAdvance() : font.spaceXAdvance()) * font.tabSize() * scale);
			lineGap = config.lineGap;
			characterSpacing = config.characterSpacing;
			lineHeightScale = config.lineHeightScale;
			overflow = config.overflow;

			const auto mode = BreakMode(config.wrap);
			Array<LineBreak> breaks;
			if ((config.wrap == TextWrap::Phrase) || (config.wrap == TextWrap::PhraseStrict))
			{
				Array<size_t> images;
				for (const auto& span : spans)
				{
					if (span.icon)
					{
						images.push_back(span.source.begin);
					}
				}
				BudouX::JapaneseLineBreaks(source.text(), breaks, mode, images);
			}
			else
			{
				Unicode::LineBreaks(source.text(), breaks, mode);
			}

			const auto& runs = source.runs();
			const auto& glyphs = source.glyphs();
			glyphCount = glyphs.size();
			SIV3D_ASSERT(extents.size() == runs.size());
			const auto axis = (columns ? &Vec2::y : &Vec2::x);

			const auto& text = source.text();
			const auto& graphemes = source.graphemes();
			units.reserve(graphemes.size());
			size_t span = 0, run = 0, glyph = 0;
			size_t storedCount = 0;
			size_t noBreakBegin = 0;
			bool previousNoBreak = false;
			for (const TextRange range : graphemes)
			{
				while (spans[span].source.end <= range.begin)
				{
					++span;
				}
				const bool noBreak = spans[span].style.noBreak;
				Boundary before = Boundary::Closed;
				if (previousNoBreak && noBreak)
				{
					// 文節の切れ目が分割禁止区間の中なら、区間全体を次行に送る。禁則は緩めない。
					if ((breaks[range.begin] == LineBreak::Preferred) && (units[noBreakBegin].before == Boundary::Allowed))
					{
						units[noBreakBegin].before = Boundary::Preferred;
					}
				}
				else if (range.begin)
				{
					if (noBreak)
					{
						noBreakBegin = units.size();
					}
					const auto candidate = breaks[range.begin];
					if (candidate == LineBreak::Preferred)
					{
						before = Boundary::Preferred;
					}
					else if (candidate == LineBreak::Allowed)
					{
						before = Boundary::Allowed;
					}
					else if ((candidate == LineBreak::Prohibited) && Unicode::CanBreakWord(text, range.begin, mode))
					{
						before = Boundary::Emergency;
					}
				}

				while ((run < runs.size()) && (runs[run].source.end <= range.begin))
				{
					++run;
				}
				UnitKind kind = UnitKind::Normal;
				const size_t firstGlyph = glyph;
				bool unsafe = (glyph && (range.begin < glyphs[glyph - 1].source.end));
				double advance = (((run < runs.size()) && runs[run].icon) ? (runs[run].advance.*axis) : 0.0);
				while ((glyph < glyphs.size()) && (glyphs[glyph].source.begin < range.end))
				{
					const auto& g = glyphs[glyph++];
					advance += (g.advance.*axis);
					unsafe |= ((g.source.begin == range.begin) && g.unsafeToBreak);
				}
				// 1 対 1 の字形では、原文範囲と送りを再配置にも使う。縦書きの原点補正は別に保持する。
				// 画像と制御文字はそれ自体が 1 書記素の区間で、字形を持たない。
				uint32 index = GlyphIndexNotdef;
				if (firstGlyph < glyph)
				{
					const auto& g = glyphs[firstGlyph];
					if ((glyph == (firstGlyph + 1)) && (g.source == range)
						&& (columns ? (g.advance.x == 0) : ((g.advance.y == 0) && g.offset.isZero())))
					{
						index = g.glyphIndex;
					}
					else
					{
						kind = UnitKind::Stored;
						storedCount += (glyph - firstGlyph);
					}
				}
				else if (unsafe)
				{
					kind = UnitKind::Continuation; // 合字内部の書記素に字間を加えない。
				}
				else
				{
					if (breaks[range.end] == LineBreak::Mandatory)
					{
						kind = UnitKind::HardBreak;
					}
					else if ((text[range.begin] == U'\t') && (tabWidth != 0))
					{
						kind = UnitKind::Tab;
					}
					else if ((run < runs.size()) && (not runs[run].icon))
					{
						kind = UnitKind::Control;
					}
					compact &= ((run < runs.size()) && (runs[run].glyphCount == 0) && (runs[run].source == range));
				}
				previousNoBreak = (noBreak && (kind != UnitKind::HardBreak));
				units.push_back({ run, firstGlyph, advance, index, before, kind, unsafe });
			}
			// 半数を超える字形を複製する場合は、元の配列をそのまま使う。
			compact &= ((storedCount <= (glyphCount / 2)) && (storedCount <= std::numeric_limits<uint32>::max()));
			if (not compact)
			{
				return;
			}
			if (columns)
			{
				verticalOffsets.reserve(glyphCount);
				for (const auto& g : glyphs)
				{
					verticalOffsets.push_back(g.offset);
				}
			}
			if (storedCount == 0)
			{
				return;
			}
			stored.reserve(storedCount);
			for (size_t i = 0; i < units.size(); ++i)
			{
				auto& unit = units[i];
				if (unit.kind == UnitKind::Stored)
				{
					unit.index = static_cast<uint32>(stored.size());
					stored.append(glyphs.begin() + unit.glyph, glyphs.begin() + glyphOffset(i + 1));
				}
			}
		}

		[[nodiscard]]
		bool continuesLigature(const size_t index) const noexcept
		{
			return ((index < units.size()) && (units[index].kind == UnitKind::Continuation));
		}

		// 合字の送りは先頭で一度だけ足す。途中から始まる行だけ、残りの部分を形成して幅を求める。
		[[nodiscard]]
		double initialAdvance(const size_t begin, double& gap) const
		{
			if (not continuesLigature(begin))
			{
				return 0;
			}
			size_t end = (begin + 1);
			while (continuesLigature(end))
			{
				++end;
			}
			const double width = reshape({ offset(begin), offset(end) }).width();
			gap = Max(characterSpacing, -width);
			return width;
		}

		[[nodiscard]]
		double tabAdvance(const double x) const
		{
			return GetTabAdvance(tabWidth, x);
		}

		// 次のクラスタが実際に行に入るときだけ、直前のクラスタの後ろに字間を加える。
		void advanceSpaced(const Unit& unit, double& x, double& gap) const
		{
			if (unit.kind == UnitKind::Tab)
			{
				x += tabAdvance(x);
				gap = 0;
			}
			else if ((unit.kind != UnitKind::Control) && (unit.kind != UnitKind::Continuation))
			{
				x += gap;
				x += unit.advance;
				gap = Max(characterSpacing, -unit.advance);
			}
		}

		[[nodiscard]]
		double scaledDescender(const double ascender, const double descender) const noexcept
		{
			return (lineHeightScale == 1.0) ? descender : ((ascender + descender) * lineHeightScale - ascender);
		}

		// 等幅の列は位置指定版と同じ積で測る。加算の丸めで、測った幅に最後の列が入らなくなるのを避ける。
		[[nodiscard]]
		static double columnEnd(const size_t index, const double start, const double width) noexcept
		{
			return ((index * width == start) ? ((index + 1) * width) : (start + width));
		}

		[[nodiscard]]
		double crossEnd(const size_t index, const double start, const double ascender, const double descender) const noexcept
		{
			return (vertical() ? columnEnd(index, start, ((ascender + descender) * lineHeightScale))
				: (start + ascender + scaledDescender(ascender, descender)));
		}

		[[nodiscard]]
		double crossEnd(const size_t index, const TextLayoutLine& line) const noexcept
		{
			return (vertical() ? columnEnd(index, line.baseline.x, line.width) : (line.baseline.y + line.descender));
		}

		// 優先候補は行が実際にあふれたときだけ使う。明示改行と終端は常に優先する。
		[[nodiscard]]
		Choice choose(const size_t begin, const double limit, const size_t stop) const
		{
			return ((characterSpacing != 0) ? chooseLine<true>(begin, limit, stop) : chooseLine<false>(begin, limit, stop));
		}

		template <bool Spaced>
		[[nodiscard]]
		Choice chooseLine(const size_t begin, const double limit, const size_t stop) const
		{
			Choice best{ begin, TextLineBreak::Truncated };
			Boundary priority = Boundary::Closed;
			double gap = 0;
			double x = initialAdvance(begin, gap);
			for (size_t i = begin; i < units.size(); ++i)
			{
				const auto& unit = units[i];
				if (unit.kind == UnitKind::HardBreak)
				{
					return{ i, TextLineBreak::Mandatory };
				}
				if ((begin < i) && (unit.before != Boundary::Closed) && (priority <= unit.before))
				{
					priority = unit.before;
					best = { i, ((priority == Boundary::Preferred) ? TextLineBreak::Preferred
						: ((priority == Boundary::Allowed) ? TextLineBreak::Allowed : TextLineBreak::Emergency)) };
				}
				if (i == stop)
				{
					return best;
				}
				if constexpr (Spaced)
				{
					advanceSpaced(unit, x, gap);
				}
				else
				{
					x += ((unit.kind == UnitKind::Tab) ? tabAdvance(x) : unit.advance);
				}
				if (limit < x)
				{
					// 合字が収まらないときも内部の改行候補を拾い、再形成した行の幅で判定する。
					if (continuesLigature(i + 1))
					{
						continue;
					}
					if (begin < best.end)
					{
						return best;
					}
					// 前後の字形との位置調整がなくなると幅が縮む可能性がある。
					if (((i + 1) < stop) && units[i + 1].unsafe && (units[i + 1].before == Boundary::Emergency))
					{
						return{ (i + 1), TextLineBreak::Emergency };
					}
					if (overflow != TextOverflow::Allow)
					{
						return best;
					}
				}
			}
			return{ units.size(), TextLineBreak::EndOfText };
		}

		// 最終行に残せる範囲を一度走査する。送り 0 の要素が続く場合も 1 個ずつ行を作り直さない。
		[[nodiscard]]
		size_t prefix(const size_t begin, const size_t index, const double top,
			const double width, const double height, const bool ellipsis) const
		{
			const double extra = (ellipsis ? marker.width() : 0.0);
			Vec2 bounds = (ellipsis ? Vec2{ marker.ascender(), marker.descender() } : primary);
			double gap = 0;
			double x = initialAdvance(begin, gap);
			size_t best = begin;
			bool fits = true;
			for (size_t i = begin; i < units.size(); ++i)
			{
				const auto& unit = units[i];
				if (unit.kind == UnitKind::HardBreak)
				{
					return (fits ? i : best);
				}
				if (fits && (unit.before != Boundary::Closed))
				{
					best = i;
				}
				if (unit.run < extents.size())
				{
					bounds.x = Max(bounds.x, extents[unit.run].x);
					bounds.y = Max(bounds.y, extents[unit.run].y);
				}
				if (characterSpacing != 0)
				{
					advanceSpaced(unit, x, gap);
				}
				else
				{
					x += ((unit.kind == UnitKind::Tab) ? tabAdvance(x) : unit.advance);
				}
				const double right = (ellipsis ? Max(x, (x + gap + extra)) : x);
				fits = ((right <= width) || (overflow == TextOverflow::Allow) || continuesLigature(i + 1));
				// タブが来ると保留中の字間が消え、記号が収まる場合がある。
				if ((height < crossEnd(index, top, bounds.x, bounds.y)) || ((not fits) && ((gap <= 0) || (width < (x + extra)))))
				{
					return best;
				}
			}
			return (fits ? units.size() : best);
		}

		// 分割で字形が変わる行だけ、前後の文脈を行の範囲に限定して再形成する。
		[[nodiscard]]
		TextLine reshape(const TextRange range) const
		{
			RichText fragment;
			auto it = std::lower_bound(spans.begin(), spans.end(), range.begin,
				[](const TextSpan& span, const size_t pos) { return (span.source.end <= pos); });
			for (; (it != spans.end()) && (it->source.begin < range.end); ++it)
			{
				if (it->icon)
				{
					fragment.append(it->icon, it->style);
				}
				else
				{
					const size_t start = Max(it->source.begin, range.begin);
					const size_t end = Min(it->source.end, range.end);
					fragment.append(StringView{ source.text() }.substr(start, (end - start)), it->style);
				}
			}
			return shape(fragment.text(), fragment.spans());
		}

		// 元の区間を行に合わせて切り出し、ペンを行頭から積み直す。画像は位置だけを決める。
		void append(TextLayout& dst, TextLayoutLine& line, Vec2& pen, const TextLine& input,
			const size_t base, size_t unit = 0, const size_t endUnit = 0) const
		{
			const bool original = (&input == &source);
			const bool generated = (&input == &marker);
			const size_t firstRun = (original ? units[unit].run : 0);
			const size_t firstGlyph = (original ? units[unit].glyph : 0);
			const size_t lastGlyph = (original ? glyphOffset(endUnit) : input.glyphs().size());
			if (not original)
			{
				line.ascender = Max(line.ascender, input.ascender());
				line.descender = Max(line.descender, input.descender());
			}

			for (size_t i = firstRun; i < input.runs().size(); ++i)
			{
				const auto& src = input.runs()[i];
				if (original && (line.source.end <= src.source.begin))
				{
					break;
				}
				if (original)
				{
					const double shift = (vertical() ? -pen.x : pen.y);
					line.ascender = Max(line.ascender, (extents[i].x - shift));
					line.descender = Max(line.descender, (extents[i].y + shift));
				}
				const TextRange range = (generated ? TextRange{ base, base } : TextRange{
					Max(line.source.begin, (base + src.source.begin)), Min(line.source.end, (base + src.source.end)) });
				const size_t start = Max(firstGlyph, src.firstGlyph);
				const size_t end = Min(lastGlyph, (src.firstGlyph + src.glyphCount));
				const Vec2 origin = pen;
				dst.m_runs.push_back({ range, dst.m_glyphs.size(), (end - start), src.font, src.size, src.color, src.icon, origin, {},
					src.underline, src.strikethrough, src.backgroundColor, src.textStyle });
				if (src.glyphCount == 0)
				{
					if (src.icon)
					{
						pen += src.advance;
					}
					else if (input.text()[src.source.begin] == U'\t')
					{
						double& position = (vertical() ? pen.y : pen.x);
						position += tabAdvance(position);
					}
					++unit;
				}
				else if (original && compact)
				{
					for (size_t j = start; j < end; ++j)
					{
						const auto& u = units[unit];
						if (u.kind == UnitKind::Stored)
						{
							const auto& g = stored[u.index + (j - u.glyph)];
							dst.m_glyphs.push_back({ g.source, g.glyphIndex, pen, g.advance, g.offset, g.unsafeToBreak });
							pen += g.advance;
							// 結合記号を含む全字形の出力後に、合字が占める書記素の数だけ進める。
							if ((j + 1) < glyphOffset(unit + 1))
							{
								continue;
							}
							while (((unit + 1) < endUnit) && (source.graphemes()[unit + 1].begin < g.source.end))
							{
								++unit;
							}
						}
						else if (vertical())
						{
							dst.m_glyphs.push_back({ source.graphemes()[unit], u.index, pen, { 0, u.advance }, verticalOffsets[j], u.unsafe });
							pen.y += u.advance;
						}
						else
						{
							dst.m_glyphs.push_back({ source.graphemes()[unit], u.index, pen, { u.advance, 0 }, { 0, 0 }, u.unsafe });
							pen.x += u.advance;
						}
						++unit;
					}
				}
				else
				{
					for (size_t j = start; j < end; ++j)
					{
						const auto& glyph = input.glyphs()[j];
						const TextRange mapped = (generated ? range : TextRange{ base + glyph.source.begin, base + glyph.source.end });
						dst.m_glyphs.push_back({ mapped, glyph.glyphIndex, pen, glyph.advance, glyph.offset, glyph.unsafeToBreak });
						pen += glyph.advance;
					}
				}
				dst.m_runs.back().advance = (pen - origin);
			}
			SIV3D_ASSERT((not original) || (not compact) || (unit == endUnit));
		}

		// 再形成や省略でクラスタが変わるため、字間は行の字形が確定してから反映する。
		// 縦書きの字形は効果と絵文字の中央揃えに元の送りを使う。字間は次のペン位置と区間の送りに反映する。
		template <bool Vertical>
		[[nodiscard]]
		double applySpacing(TextLayout& dst, const TextLayoutLine& line) const
		{
			constexpr auto axis = (Vertical ? &Vec2::y : &Vec2::x);
			double x = 0, right = 0, left = 0;
			size_t previous = dst.m_runs.size();
			const auto startCluster = [&](const size_t index, const size_t firstGlyph)
			{
				if (previous < dst.m_runs.size())
				{
					right = Max(right, x);
					const double gap = Max(characterSpacing, (left - x));
					auto& run = dst.m_runs[previous];
					if ((not Vertical) && run.glyphCount)
					{
						dst.m_glyphs[firstGlyph - 1].advance.x += gap;
					}
					if (previous != index)
					{
						run.advance.*axis += gap;
					}
					x += gap;
					for (size_t i = previous + 1; i < index; ++i)
					{
						dst.m_runs[i].pen.*axis = x;
					}
				}
				previous = index;
				left = x;
			};

			for (size_t i = line.firstRun; i < dst.m_runs.size(); ++i)
			{
				auto& run = dst.m_runs[i];
				if (run.glyphCount)
				{
					for (size_t j = run.firstGlyph; j < (run.firstGlyph + run.glyphCount); ++j)
					{
						auto& glyph = dst.m_glyphs[j];
						if ((j == run.firstGlyph) || (dst.m_glyphs[j - 1].source != glyph.source))
						{
							startCluster(i, j);
						}
						if (j == run.firstGlyph)
						{
							run.pen.*axis = x;
						}
						glyph.pen.*axis = x;
						x += glyph.advance.*axis;
					}
					run.advance.*axis = (x - run.pen.*axis);
				}
				else
				{
					if (run.icon)
					{
						startCluster(i, run.firstGlyph);
					}
					else if (run.advance.*axis != 0)
					{
						previous = dst.m_runs.size();
						run.advance.*axis = tabAdvance(x);
					}
					run.pen.*axis = x;
					x += run.advance.*axis;
				}
				right = Max(right, x);
			}
			return right;
		}

		[[nodiscard]]
		bool compose(TextLayout& dst, const size_t begin, const Choice choice, const double top, const bool ellipsis) const
		{
			const size_t end = choice.end;
			const TextRange range{ offset(begin), offset(end) };
			TextLayoutLine line{ range, choice.reason, { 0, 0 }, 0, primary.x, primary.y, dst.m_runs.size(), 0, ellipsis };
			Vec2 pen{ 0, 0 };
			if (begin < end)
			{
				if (units[begin].unsafe || ((end < units.size()) && units[end].unsafe))
				{
					const TextLine fragment = reshape(range);
					if (not fragment)
					{
						return false;
					}
					append(dst, line, pen, fragment, range.begin);
				}
				else
				{
					append(dst, line, pen, source, 0, begin, end);
				}
			}

			if (ellipsis)
			{
				append(dst, line, pen, marker, range.end);
			}
			if (vertical())
			{
				line.width = ((line.ascender + line.descender) * lineHeightScale);
				line.height = ((characterSpacing != 0) ? applySpacing<true>(dst, line) : pen.y);
				line.descender = (line.width - line.ascender);
				// 全体の幅が決まるまでは、右端からこの列の右端までの距離を保持する。
				line.baseline.x = top;
			}
			else
			{
				line.width = ((characterSpacing != 0) ? applySpacing<false>(dst, line) : pen.x);
				line.descender = scaledDescender(line.ascender, line.descender);
				line.height = (line.ascender + line.descender);
				line.baseline.y = (top + line.ascender);
			}
			line.runCount = (dst.m_runs.size() - line.firstRun);
			dst.m_lines.push_back(line);
			return true;
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	TextLayout::TextLayout(const Font& font, const StringView text, const TextLayoutOptions& options)
	{
		Array<TextSpan> spans;
		if (text)
		{
			spans.push_back({ { 0, text.size() }, {}, {} });
		}
		init(font, text, std::move(spans), options);
	}

	TextLayout::TextLayout(const Font& font, const RichText& text, const TextLayoutOptions& options)
	{
		init(font, text.text(), text.spans(), options);
	}

	void TextLayout::init(const Font& font, const StringView text, Array<TextSpan> spans, const TextLayoutOptions& options)
	{
		const TextLayoutConstraints limits{ options.width, options.height, options.maxLines };
		if ((not font) || (options.direction == ReadingDirection::RightToLeft)
			|| (options.lineGap < 0) || (options.lineHeightScale <= 0) || (not ValidLimits(limits)))
		{
			return;
		}

		auto prepared = std::make_shared<Prepared>();
		prepared->font = font;
		prepared->options = { .size = options.size.value_or(font.baseSize()), .direction = options.direction,
			.ligatures = options.ligatures, .language = options.language };
		prepared->spans = std::move(spans);
		prepared->source = prepared->shape(text, prepared->spans, &prepared->extents);
		if (not prepared->source)
		{
			return;
		}
		if (options.overflow == TextOverflow::Ellipsis)
		{
			const TextSpan span{ { 0, 1 }, {}, {} };
			prepared->marker = prepared->shape(U"…", { &span, 1 });
			if (not prepared->marker)
			{
				return;
			}
		}
		prepared->prepare(options);
		// 「…」を描ける書体がなければ、欠字のために本文を削らない。
		if (prepared->marker && (prepared->marker.glyphs().isEmpty() || (prepared->marker.glyphs().front().glyphIndex == GlyphIndexNotdef)))
		{
			prepared->overflow = TextOverflow::Stop;
		}
		if (prepared->compact)
		{
			// 行・列の数が制限されるときは、非表示部分の容量まで引き継がない。
			if ((prepared->vertical() ? options.width : options.height) || options.maxLines)
			{
				prepared->source.m_glyphs.release();
			}
			else
			{
				m_glyphs = std::move(prepared->source.m_glyphs);
			}
		}
		m_prepared = std::move(prepared);
		if (not arrange(limits))
		{
			*this = TextLayout{};
		}
	}

	TextLayout::operator bool() const noexcept
	{
		return static_cast<bool>(m_prepared);
	}

	////////////////////////////////////////////////////////////////
	//
	//	constraints / setWidthLimit / reflow
	//
	////////////////////////////////////////////////////////////////

	ReadingDirection TextLayout::readingDirection() const noexcept
	{
		return (m_prepared ? m_prepared->options.direction : ReadingDirection::LeftToRight);
	}

	TextLayoutConstraints TextLayout::constraints() const noexcept
	{
		return m_constraints;
	}

	bool TextLayout::setWidthLimit(const Optional<double> width)
	{
		return reflow({ width, m_constraints.height, m_constraints.maxLines });
	}

	bool TextLayout::reflow(const TextLayoutConstraints& limits)
	{
		if ((not m_prepared) || (not ValidLimits(limits)))
		{
			return false;
		}
		if (m_constraints == limits)
		{
			return true;
		}
		if (not arrange(limits))
		{
			*this = TextLayout{};
			return false;
		}
		return true;
	}

	bool TextLayout::arrange(const TextLayoutConstraints& limits)
	{
		const auto& data = *m_prepared;
		const size_t count = data.units.size();
		const bool columns = data.vertical();
		const auto& crossLimit = (columns ? limits.width : limits.height);
		const double w = (columns ? limits.height : limits.width).value_or(std::numeric_limits<double>::max());
		const double h = crossLimit.value_or(std::numeric_limits<double>::max());
		const size_t maxLines = limits.maxLines.value_or(std::numeric_limits<size_t>::max());
		m_constraints = limits;
		m_lines.clear();
		m_runs.clear();
		m_glyphs.clear();
		if ((not crossLimit) && (not limits.maxLines))
		{
			m_glyphs.reserve(data.glyphCount);
		}
		m_truncated = true;
		m_width = m_height = 0;

		const auto removeLast = [&]()
		{
			const size_t first = m_lines.back().firstRun;
			if (first < m_runs.size())
			{
				m_glyphs.resize(m_runs[first].firstGlyph);
				m_runs.resize(first);
			}
			m_lines.pop_back();
		};

		size_t begin = 0, previous = 0;
		double top = 0, previousTop = 0;
		const auto canStart = [&]()
		{
			return ((m_lines.size() < maxLines) && (data.crossEnd(m_lines.size(), top, data.primary.x, data.primary.y) <= h));
		};
		while (canStart())
		{
			Choice choice = data.choose(begin, w, count);
			while (choice.reason != TextLineBreak::Truncated)
			{
				if (not data.compose(*this, begin, choice, top, false))
				{
					return false;
				}

				const auto& line = m_lines.back();
				if ((columns ? line.height : line.width) <= w)
				{
					break;
				}

				// 連結形やカーニングが解けると仮の幅より広くなる場合がある。
				const Choice earlier = data.choose(begin, w, (choice.end - 1));
				if ((earlier.reason == TextLineBreak::Truncated) && (data.overflow == TextOverflow::Allow))
				{
					break;
				}
				removeLast();
				choice = earlier;
			}

			if (choice.reason == TextLineBreak::Truncated)
			{
				break;
			}
			const auto& line = m_lines.back();
			const double bottom = data.crossEnd((m_lines.size() - 1), line);
			if (h < bottom)
			{
				removeLast();
				break;
			}
			if (choice.reason == TextLineBreak::EndOfText)
			{
				m_truncated = false;
				break;
			}
			previous = begin;
			previousTop = top;
			begin = choice.end + (choice.reason == TextLineBreak::Mandatory);
			top = (bottom + data.lineGap);
		}

		if (m_truncated)
		{
			// 最終行では単語や文節を次行に送る必要がない。禁則・分割禁止・明示改行を守って詰める。
			const auto finish = [&](const size_t start, const double y, const bool replace)
			{
				const size_t index = (m_lines.size() - replace);
				const bool marker = ((data.overflow == TextOverflow::Ellipsis) && (data.marker.width() <= w)
					&& (data.crossEnd(index, y, data.marker.ascender(), data.marker.descender()) <= h));
				if (replace)
				{
					auto& last = m_lines.back();
					const bool canExtend = ((data.overflow != TextOverflow::Allow)
						&& ((last.lineBreak == TextLineBreak::Preferred) || (last.lineBreak == TextLineBreak::Allowed)));
					last.lineBreak = TextLineBreak::Truncated;
					if ((not marker) && (not canExtend))
					{
						return true;
					}
				}

				size_t end = data.prefix(start, index, y, w, h, marker);
				if (replace)
				{
					if ((not marker) && (end <= begin))
					{
						return true;
					}
					removeLast();
				}
				// 分割で連結形やカーニングが変わった場合は、収まる境界まで戻す。
				while (marker || (start < end))
				{
					if (not data.compose(*this, start, { end, TextLineBreak::Truncated }, y, marker))
					{
						return false;
					}
					const auto& line = m_lines.back();
					if ((((columns ? line.height : line.width) <= w) || (data.overflow == TextOverflow::Allow))
						&& (data.crossEnd(index, line) <= h))
					{
						break;
					}
					removeLast();
					if (end == start)
					{
						break;
					}
					do
					{
						--end;
					} while ((start < end) && (data.units[end].before == Boundary::Closed));
				}
				return true;
			};

			// 行頭の文字や画像が幅・高さを超えても、記号だけなら収まることがある。
			if (canStart() && (not finish(begin, top, false)))
			{
				return false;
			}
			if (m_lines && (m_lines.back().lineBreak != TextLineBreak::Truncated))
			{
				if (not finish(previous, previousTop, true))
				{
					return false;
				}
			}
		}

		if (m_lines)
		{
			const double extent = data.crossEnd((m_lines.size() - 1), m_lines.back());
			if (columns)
			{
				// 実幅の確定後に基線だけを左上基準に直す。字形と区間は最初から画面座標系。
				m_width = extent;
				for (auto& line : m_lines)
				{
					line.baseline.x = ((m_width - line.ascender) - line.baseline.x);
					m_height = Max(m_height, line.height);
				}
			}
			else
			{
				m_height = extent;
				for (const auto& line : m_lines)
				{
					m_width = Max(m_width, line.width);
				}
			}
		}
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	原文と配置情報
	//
	////////////////////////////////////////////////////////////////

	const String& TextLayout::text() const& noexcept
	{
		static const String empty;
		return (m_prepared ? m_prepared->source.text() : empty);
	}

	const Array<TextSpan>& TextLayout::spans() const& noexcept
	{
		static const Array<TextSpan> empty;
		return (m_prepared ? m_prepared->spans : empty);
	}

	const Array<TextRange>& TextLayout::graphemes() const& noexcept
	{
		static const Array<TextRange> empty;
		return (m_prepared ? m_prepared->source.graphemes() : empty);
	}

	const Array<TextLayoutLine>& TextLayout::lines() const& noexcept
	{
		return m_lines;
	}

	const Array<TextLineRun>& TextLayout::runs() const& noexcept
	{
		return m_runs;
	}

	const Array<TextLineGlyph>& TextLayout::glyphs() const& noexcept
	{
		return m_glyphs;
	}

	bool TextLayout::isTruncated() const noexcept
	{
		return m_truncated;
	}

	bool TextLayout::fits() const noexcept
	{
		return (m_prepared && (not m_truncated)
			&& ((not m_constraints.width) || (m_width <= *m_constraints.width))
			&& ((not m_constraints.height) || (m_height <= *m_constraints.height)));
	}

	TextRange TextLayout::omittedRange() const noexcept
	{
		return{ (m_lines ? m_lines.back().source.end : 0), text().size() };
	}

	double TextLayout::width() const noexcept
	{
		return m_width;
	}

	double TextLayout::height() const noexcept
	{
		return m_height;
	}

	RectF TextLayout::region(const Vec2 pos) const noexcept
	{
		return{ pos, m_width, m_height };
	}

	bool TextLayout::preload() const
	{
		return (m_prepared && SIV3D_ENGINE(Font)->prepareTextRuns(m_runs, m_glyphs));
	}

	bool TextLayout::draw(const Vec2 pos, const ColorF& color) const
	{
		return drawImpl(pos, color, nullptr);
	}

	bool TextLayout::drawImpl(const Vec2 pos, const ColorF& color, const TextStyle* const style) const
	{
		return (m_prepared && SIV3D_ENGINE(Font)->drawTextLines(m_runs, m_glyphs, m_lines, pos, color,
			{ .style = style, .direction = readingDirection() }));
	}
}
