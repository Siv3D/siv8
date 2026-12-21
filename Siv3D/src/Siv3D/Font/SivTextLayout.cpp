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
			case TextWrap::BudouXStrict:
				return LineBreakMode::JapaneseStrict;
			default:
				return LineBreakMode::Japanese;
			}
		}

		[[nodiscard]]
		Vec2 Extents(const Font& font, const double size)
		{
			const double scale = (size / font.baseSize());
			return{ font.ascender() * scale, font.descender() * scale };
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
			primary = Extents(font, *options.size);
			tabWidth = (font.spaceXAdvance() * font.tabSize() * (*options.size / font.baseSize()));
			lineGap = config.lineGap;
			characterSpacing = config.characterSpacing;
			lineHeightScale = config.lineHeightScale;
			overflow = config.overflow;

			const auto mode = BreakMode(config.wrap);
			Array<LineBreak> breaks;
			if ((config.wrap == TextWrap::BudouX) || (config.wrap == TextWrap::BudouXStrict))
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
			extents.reserve(runs.size());
			for (const auto& run : runs)
			{
				if (run.icon)
				{
					const auto bounds = run.icon.regionBase(run.size, { 0, 0 });
					extents.push_back({ -bounds.y, (bounds.y + bounds.h) });
				}
				else
				{
					extents.push_back(run.glyphCount ? Extents(run.font, run.size) : Vec2{ 0, 0 });
				}
			}

			const auto& text = source.text();
			const auto& graphemes = source.graphemes();
			units.reserve(graphemes.size());
			size_t span = 0, run = 0, glyph = 0;
			size_t storedCount = 0;
			bool previousNoBreak = false;
			for (const TextRange range : graphemes)
			{
				while (spans[span].source.end <= range.begin)
				{
					++span;
				}
				const bool noBreak = spans[span].style.noBreak;
				Boundary before = Boundary::Closed;
				if (range.begin && (not (previousNoBreak && noBreak)))
				{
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
				previousNoBreak = noBreak;

				while ((run < runs.size()) && (runs[run].source.end <= range.begin))
				{
					++run;
				}
				UnitKind kind = UnitKind::Normal;
				const size_t firstGlyph = glyph;
				bool unsafe = (glyph && (range.begin < glyphs[glyph - 1].source.end));
				double width = (((run < runs.size()) && runs[run].icon) ? runs[run].advance.x : 0.0);
				while ((glyph < glyphs.size()) && (glyphs[glyph].source.begin < range.end))
				{
					const auto& g = glyphs[glyph++];
					width += g.advance.x;
					unsafe |= ((g.source.begin == range.begin) && g.unsafeToBreak);
				}
				// 書記素と字形が 1 対 1 で位置補正もなければ、再配置には字形番号を残せば足りる。
				// 画像と制御文字はそれ自体が 1 書記素の区間で、字形を持たない。
				uint32 index = GlyphIndexNotdef;
				if (firstGlyph < glyph)
				{
					const auto& g = glyphs[firstGlyph];
					if ((glyph == (firstGlyph + 1)) && (g.source == range) && (g.advance.y == 0) && g.offset.isZero())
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
				units.push_back({ run, firstGlyph, width, index, before, kind, unsafe });
			}
			if (storedCount == 0)
			{
				return;
			}

			// 半数を超える字形を複製する場合は、元の配列をそのまま使う。
			compact &= ((storedCount <= (glyphCount / 2)) && (storedCount <= std::numeric_limits<uint32>::max()));
			if (compact)
			{
				stored.reserve(storedCount);
			}
			for (size_t i = 0; i < units.size(); ++i)
			{
				auto& unit = units[i];
				if (compact && (unit.kind == UnitKind::Stored))
				{
					unit.index = static_cast<uint32>(stored.size());
					stored.append(glyphs.begin() + unit.glyph, glyphs.begin() + glyphOffset(i + 1));
				}

				// 合字の中で長い単語を分ける場合の仮の幅。選んだ行は必ず再形成して収まりを判定する。
				const size_t glyphEnd = units[i].glyph;
				if (glyphEnd && (graphemes[i].begin < glyphs[glyphEnd - 1].source.end))
				{
					const size_t first = (i - 1);
					while (((i + 1) < units.size()) && (graphemes[i + 1].begin < glyphs[glyphEnd - 1].source.end))
					{
						++i;
					}
					const double part = (units[first].advance / (i + 1 - first));
					for (size_t j = (first + 1); j <= i; ++j)
					{
						units[j].advance = part;
						units[first].advance -= part;
					}
				}
			}
		}

		[[nodiscard]]
		double tabAdvance(const double x) const
		{
			return GetTabAdvance(tabWidth, 1.0, 0.0, x, 1);
		}

		// 次のクラスタが実際に行に入るときだけ、直前のクラスタの後ろに字間を加える。
		void advanceSpaced(const Unit& unit, double& x, double& gap) const
		{
			if (unit.kind == UnitKind::Tab)
			{
				x += tabAdvance(x);
				gap = 0;
			}
			else if (unit.kind == UnitKind::Continuation)
			{
				x += unit.advance;
				gap = Max(characterSpacing, (gap - unit.advance));
			}
			else if (unit.kind != UnitKind::Control)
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

		[[nodiscard]]
		double bottom(const double top, const double ascender, const double descender) const noexcept
		{
			return (top + ascender + scaledDescender(ascender, descender));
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
			double x = 0, gap = 0;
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
					if (begin < best.end)
					{
						return best;
					}
					// 合字内での分割など、単独で形成すると幅が縮む可能性がある。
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
		size_t prefix(const size_t begin, const size_t end, const double top,
			const double width, const double height, const bool ellipsis) const
		{
			const double extra = (ellipsis ? marker.width() : 0.0);
			Vec2 bounds = (ellipsis ? Vec2{ marker.ascender(), marker.descender() } : primary);
			double x = 0, gap = 0;
			size_t best = begin;
			bool fits = true;
			for (size_t i = begin; i < end; ++i)
			{
				const auto& unit = units[i];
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
				fits = ((right <= width) || (overflow == TextOverflow::Allow));
				// タブが来ると保留中の字間が消え、記号が収まる場合がある。
				if ((height < bottom(top, bounds.x, bounds.y)) || ((not fits) && ((gap <= 0) || (width < (x + extra)))))
				{
					return best;
				}
			}
			return (fits ? end : best);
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
			return TextLine{ font, fragment, options };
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
					line.ascender = Max(line.ascender, (extents[i].x - pen.y));
					line.descender = Max(line.descender, (extents[i].y + pen.y));
				}
				const TextRange range = (generated ? TextRange{ base, base } : TextRange{
					Max(line.source.begin, (base + src.source.begin)), Min(line.source.end, (base + src.source.end)) });
				const size_t start = Max(firstGlyph, src.firstGlyph);
				const size_t end = Min(lastGlyph, (src.firstGlyph + src.glyphCount));
				const Vec2 origin = pen;
				dst.m_runs.push_back({ range, dst.m_glyphs.size(), (end - start), src.font, src.size, src.color, src.icon, origin, {} });
				if (src.glyphCount == 0)
				{
					if (src.icon)
					{
						pen += src.advance;
					}
					else if (input.text()[src.source.begin] == U'\t')
					{
						pen.x += tabAdvance(pen.x);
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
		// 書式の境界をまたぐ場合も直前の送りに加え、キャレットと次の字形の起点を一致させる。
		[[nodiscard]]
		double applySpacing(TextLayout& dst, const TextLayoutLine& line) const
		{
			double x = 0, right = 0, left = 0;
			size_t previous = dst.m_runs.size();
			const auto startCluster = [&](const size_t index, const size_t firstGlyph)
			{
				if (previous < dst.m_runs.size())
				{
					right = Max(right, x);
					const double gap = Max(characterSpacing, (left - x));
					auto& run = dst.m_runs[previous];
					if (run.glyphCount)
					{
						dst.m_glyphs[firstGlyph - 1].advance.x += gap;
					}
					if (previous != index)
					{
						run.advance.x += gap;
					}
					x += gap;
					for (size_t i = previous + 1; i < index; ++i)
					{
						dst.m_runs[i].pen.x = x;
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
							run.pen.x = x;
						}
						glyph.pen.x = x;
						x += glyph.advance.x;
					}
					run.advance.x = (x - run.pen.x);
				}
				else
				{
					if (run.icon)
					{
						startCluster(i, run.firstGlyph);
					}
					else if (run.advance.x != 0)
					{
						previous = dst.m_runs.size();
						run.advance.x = tabAdvance(x);
					}
					run.pen.x = x;
					x += run.advance.x;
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
			line.width = ((characterSpacing != 0) ? applySpacing(dst, line) : pen.x);
			line.descender = scaledDescender(line.ascender, line.descender);
			line.baseline.y = (top + line.ascender);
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
		if ((not font) || (options.lineGap < 0) || (options.lineHeightScale <= 0) || (not ValidLimits(limits)))
		{
			return;
		}

		auto prepared = std::make_shared<Prepared>();
		prepared->font = font;
		prepared->options = { .size = options.size.value_or(font.baseSize()), .ligatures = options.ligatures, .language = options.language };
		prepared->spans = std::move(spans);
		prepared->source.m_text = text;
		if (not SIV3D_ENGINE(Font)->layoutTextLine(prepared->source, font, prepared->spans, prepared->options, true))
		{
			return;
		}
		if (options.overflow == TextOverflow::Ellipsis)
		{
			prepared->marker = TextLine{ font, U"…", prepared->options };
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
			// 高さや行数に上限があるときは、表示しない部分の容量まで引き継がない。
			if (options.height || options.maxLines)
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
		const double w = limits.width.value_or(std::numeric_limits<double>::max());
		const double h = limits.height.value_or(std::numeric_limits<double>::max());
		const size_t maxLines = limits.maxLines.value_or(std::numeric_limits<size_t>::max());
		m_constraints = limits;
		m_lines.clear();
		m_runs.clear();
		m_glyphs.clear();
		if ((not limits.height) && (not limits.maxLines))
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
		double top = 0;
		while ((m_lines.size() < maxLines) && (data.bottom(top, data.primary.x, data.primary.y) <= h))
		{
			Choice choice = data.choose(begin, w, count);
			while (choice.reason != TextLineBreak::Truncated)
			{
				if (not data.compose(*this, begin, choice, top, false))
				{
					return false;
				}

				const auto& line = m_lines.back();
				if (line.width <= w)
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
				// 行頭に 1 要素も置けない場合。省略記号だけを置けるならこの行を使う。
				if ((data.overflow == TextOverflow::Ellipsis) && (data.marker.width() <= w)
					&& (data.bottom(top, data.marker.ascender(), data.marker.descender()) <= h))
				{
					if (not data.compose(*this, begin, choice, top, true))
					{
						return false;
					}
				}
				break;
			}
			const auto& line = m_lines.back();
			const double bottom = (line.baseline.y + line.descender);
			if (h < bottom)
			{
				removeLast();
				// 大きな書体や画像の手前に表示できる本文を残す。
				const size_t end = data.prefix(begin, choice.end, top, w, h, false);
				if ((begin < end) && (end < choice.end))
				{
					if (not data.compose(*this, begin, { end, TextLineBreak::Truncated }, top, false))
					{
						return false;
					}
					const auto& partial = m_lines.back();
					if (((partial.width <= w) || (data.overflow == TextOverflow::Allow)) && ((partial.baseline.y + partial.descender) <= h))
					{
						previous = begin;
						begin = end;
					}
					else
					{
						removeLast();
					}
				}
				break;
			}
			if (choice.reason == TextLineBreak::EndOfText)
			{
				m_truncated = false;
				break;
			}
			previous = begin;
			begin = choice.end + (choice.reason == TextLineBreak::Mandatory);
			top = (bottom + data.lineGap);
		}

		if (m_truncated && m_lines && (not m_lines.back().ellipsis))
		{
			auto& last = m_lines.back();
			last.lineBreak = TextLineBreak::Truncated;
			const double lineTop = (last.baseline.y - last.ascender);
			if ((data.overflow == TextOverflow::Ellipsis) && (data.marker.width() <= w)
				&& (data.bottom(lineTop, data.marker.ascender(), data.marker.descender()) <= h))
			{
				// 記号の幅を先に確保して最終行だけを組み直す。明示改行自体も省略範囲に含む。
				const size_t lastEnd = (begin - ((begin && (data.units[begin - 1].kind == UnitKind::HardBreak)) ? 1 : 0));
				removeLast();
				size_t end = data.prefix(previous, lastEnd, lineTop, w, h, true);
				while (true)
				{
					if (not data.compose(*this, previous, { end, TextLineBreak::Truncated }, lineTop, true))
					{
						return false;
					}
					const auto& trimmed = m_lines.back();
					if ((trimmed.width <= w) && ((trimmed.baseline.y + trimmed.descender) <= h))
					{
						break;
					}
					removeLast();
					do
					{
						--end;
					} while ((previous < end) && (data.units[end].before == Boundary::Closed));
				}
			}
		}

		for (const auto& line : m_lines)
		{
			m_width = Max(m_width, line.width);
			m_height = (line.baseline.y + line.descender);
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
		return (m_prepared && (not m_truncated) && ((not m_constraints.width) || (m_width <= *m_constraints.width)));
	}

	TextRange TextLayout::hiddenRange() const noexcept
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

	bool TextLayout::draw(const Vec2 pos, const ColorF& color) const
	{
		return (m_prepared && SIV3D_ENGINE(Font)->drawTextLines(m_runs, m_glyphs, m_lines, pos, color));
	}

	bool TextLayout::drawPrefix(const size_t graphemeCount, const Vec2 pos, const ColorF& color) const
	{
		if (not m_prepared)
		{
			return false;
		}
		if (graphemeCount == 0)
		{
			return true;
		}
		const auto& ranges = graphemes();
		if (ranges.size() <= graphemeCount)
		{
			return draw(pos, color);
		}

		// 生成した省略記号は切断位置の空範囲。最初の非表示書記素まで進んだときに含める。
		const size_t end = ranges[graphemeCount].begin;
		const auto last = std::lower_bound(m_runs.begin(), m_runs.end(), end,
			[](const TextLineRun& run, const size_t index) { return (run.source.begin < index); });
		size_t runCount = (last - m_runs.begin());
		if (runCount == 0)
		{
			return true;
		}

		// 最後の描画区間だけが途中で終わり得る。合字の一部を描いたり、未表示の字形を準備したりしない。
		const auto& tail = m_runs[runCount - 1];
		size_t glyphCount = (tail.firstGlyph + tail.glyphCount);
		if (end < tail.source.end)
		{
			const auto tailGlyphs = m_glyphs.subspan(tail.firstGlyph, tail.glyphCount);
			const auto stop = std::upper_bound(tailGlyphs.begin(), tailGlyphs.end(), end,
				[](const size_t index, const TextLineGlyph& glyph) { return (index < glyph.source.end); });
			glyphCount = tail.firstGlyph + (stop - tailGlyphs.begin());
			if (stop == tailGlyphs.begin())
			{
				--runCount;
			}
		}
		return SIV3D_ENGINE(Font)->drawTextLines(m_runs.subspan(0, runCount), m_glyphs.subspan(0, glyphCount), m_lines, pos, color);
	}
}
