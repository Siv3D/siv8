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
# include <array>
# include <limits>
# include <span>
# include <Siv3D/TextLayout.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include "IFont.hpp"

namespace s3d
{
	namespace
	{
		// 原文順の半開区間から、pos を含む最初の範囲を探す。
		[[nodiscard]]
		auto GraphemeAt(const Array<TextRange>& ranges, const size_t pos)
		{
			return std::upper_bound(ranges.begin(), ranges.end(), pos,
				[](const size_t index, const TextRange range) { return (index < range.end); });
		}

		[[nodiscard]]
		TextRange Normalize(const TextLayout& layout, const TextRange range)
		{
			const size_t begin = Min(range.begin, range.end);
			const size_t end = Min(Max(range.begin, range.end), layout.text().size());
			if (end <= begin)
			{
				return{};
			}

			const auto& ranges = layout.graphemes();
			return{ GraphemeAt(ranges, begin)->begin, GraphemeAt(ranges, (end - 1))->end };
		}

		[[nodiscard]]
		double Top(const TextLayoutLine& line) noexcept
		{
			return (line.baseline.y - line.ascender);
		}

		[[nodiscard]]
		double Bottom(const TextLayoutLine& line) noexcept
		{
			return (line.baseline.y + line.descender);
		}

		[[nodiscard]]
		double BodyAdvance(const TextLayout& layout, const TextLayoutLine& line) noexcept
		{
			if (line.runCount == 0)
			{
				return 0;
			}
			const auto& last = layout.runs()[line.firstRun + line.runCount - 1];
			if (line.ellipsis)
			{
				return last.pen.x;
			}

			// 負の字間では最後のペン位置より前の文字の右端が行幅を決めることがある。
			// 通常は区間の送りを求めたときと同じ差で比較し、足し戻しによる丸めを避ける。
			return ((last.advance.x < (line.width - last.pen.x)) ? (last.pen.x + last.advance.x) : line.width);
		}

		[[nodiscard]]
		double LigatureX(const TextLayout& layout, const TextLineRun& run, const std::span<const TextLineGlyph> glyphs,
			const size_t index)
		{
			const auto& cluster = glyphs.front();
			const auto& ranges = layout.graphemes();
			const auto first = GraphemeAt(ranges, cluster.source.begin);
			const size_t count = (GraphemeAt(ranges, (cluster.source.end - 1)) - first + 1);
			const size_t part = (GraphemeAt(ranges, index) - first);
			const double left = cluster.pen.x;
			if (part == 0)
			{
				return left;
			}

			// 結合記号と同一クラスタにある合字では、送りのある字形を使う。
			const TextLineGlyph* base = &cluster;
			double right = left;
			for (const auto& glyph : glyphs)
			{
				if (glyph.source != cluster.source)
				{
					break;
				}
				if (base->advance.x < glyph.advance.x)
				{
					base = &glyph;
				}
				right = (glyph.pen.x + glyph.advance.x);
			}

			const double uniform = (left + (right - left) * part / count);
			std::array<double, 8> local;
			Array<double> storage;
			if (local.size() < (count - 1))
			{
				storage.resize(count - 1);
			}
			std::span<double> carets{ (storage ? storage.data() : local.data()), (count - 1) };
			if (not SIV3D_ENGINE(Font)->getLigatureCarets(run.font.id(), base->glyphIndex, run.size, carets))
			{
				return uniform;
			}

			const double origin = (base->pen.x + base->offset.x);
			double previous = left;
			for (const double caret : carets)
			{
				const double x = (origin + caret);
				if ((x <= previous) || (right <= x))
				{
					return uniform;
				}
				previous = x;
			}
			return (origin + carets[part - 1]);
		}

		// 表示中の行の書記素境界に対するペン位置。字形の画像や外接矩形は不要。
		[[nodiscard]]
		double CaretX(const TextLayout& layout, const TextLayoutLine& line, const size_t index)
		{
			if (index == line.source.begin)
			{
				return line.baseline.x;
			}
			if (index == line.source.end)
			{
				return (line.baseline.x + BodyAdvance(layout, line));
			}
			const auto runs = layout.runs().subspan(line.firstRun, line.runCount);
			const auto run = std::upper_bound(runs.begin(), runs.end(), index,
				[](const size_t pos, const TextLineRun& item) { return (pos < item.source.end); });
			if (run == runs.end())
			{
				return (line.baseline.x + BodyAdvance(layout, line));
			}
			if ((index <= run->source.begin) || (run->glyphCount == 0))
			{
				return (line.baseline.x + run->pen.x);
			}

			const auto glyphs = layout.glyphs().subspan(run->firstGlyph, run->glyphCount);
			const auto glyph = std::upper_bound(glyphs.begin(), glyphs.end(), index,
				[](const size_t pos, const TextLineGlyph& item) { return (pos < item.source.end); });
			if (glyph == glyphs.end())
			{
				return (line.baseline.x + run->pen.x + run->advance.x);
			}
			if (index <= glyph->source.begin)
			{
				return (line.baseline.x + glyph->pen.x);
			}
			return (line.baseline.x + LigatureX(layout, *run, glyphs.subspan(glyph - glyphs.begin()), index));
		}

		// 表示中の区間と字形から決める。折り返しによって元の合字が解けることがある。
		struct Prefix
		{
			size_t end;
			size_t runCount;
			size_t glyphCount;
		};

		[[nodiscard]]
		Prefix ResolvePrefix(const TextLayout& layout, const size_t end)
		{
			const auto& runs = layout.runs();
			const auto last = std::lower_bound(runs.begin(), runs.end(), end,
				[](const TextLineRun& run, const size_t index) { return (run.source.begin < index); });
			const size_t runCount = (last - runs.begin());
			if (runCount == 0)
			{
				return{ end, 0, 0 };
			}

			const auto& tail = last[-1];
			if (tail.source.end <= end)
			{
				return{ end, runCount, (tail.firstGlyph + tail.glyphCount) };
			}

			// 合字の途中ではクラスタの先頭まで戻す。画像の準備、描画、入力の終端をそろえる。
			const auto glyphs = layout.glyphs().subspan(tail.firstGlyph, tail.glyphCount);
			const auto stop = std::upper_bound(glyphs.begin(), glyphs.end(), end,
				[](const size_t index, const TextLineGlyph& glyph) { return (index < glyph.source.end); });
			const size_t visible = (stop - glyphs.begin());
			return{ ((stop != glyphs.end()) ? Min(end, stop->source.begin) : end),
				(runCount - (visible == 0)), (tail.firstGlyph + visible) };
		}

		[[nodiscard]]
		Optional<TextHit> HitTest(const TextLayout& layout, const Vec2 pos, const std::span<const TextLayoutLine> lines,
			const size_t end)
		{
			auto row = std::upper_bound(lines.begin(), lines.end(), pos.y,
				[](const double y, const TextLayoutLine& line) { return (y < Bottom(line)); });
			if ((row == lines.end()) || ((row != lines.begin()) && ((pos.y - Bottom(row[-1])) < (Top(*row) - pos.y))))
			{
				--row;
			}

			// 省略記号は切断位置の空範囲。最初の省略対象を数えた時点で表示する。
			const bool limited = ((end < row->source.end) || ((end == row->source.end) && row->ellipsis));
			const size_t lastIndex = (limited ? end : row->source.end);
			const double body = (limited ? (CaretX(layout, *row, end) - row->baseline.x) : BodyAdvance(layout, *row));
			const double x = (pos.x - row->baseline.x);
			TextHit hit;
			hit.lineIndex = (row - lines.begin());
			hit.inside = ((0 <= x) && (x < (limited ? body : row->width)) && (Top(*row) <= pos.y) && (pos.y < Bottom(*row)));
			if (hit.inside && (not limited) && row->ellipsis && (body <= x))
			{
				// 負の字間で直前の文字が記号の右端より先まで伸びることがある。
				const auto& marker = layout.runs()[row->firstRun + row->runCount - 1];
				hit.ellipsis = (x < (body + marker.advance.x));
			}

			if (x < 0)
			{
				hit.position.index = row->source.begin;
			}
			else if (body <= x)
			{
				hit.position.index = lastIndex;
				if ((row->source.begin < lastIndex) && (not hit.ellipsis))
				{
					hit.position.affinity = TextAffinity::Upstream;
				}
			}
			else
			{
				const auto& ranges = layout.graphemes();
				const auto first = GraphemeAt(ranges, row->source.begin);
				const auto last = GraphemeAt(ranges, lastIndex);
				const auto it = std::upper_bound(first, last, pos.x, [&](const double px, const TextRange range)
				{
					return (px < CaretX(layout, *row, range.end));
				});
				const double left = CaretX(layout, *row, it->begin);
				const double right = CaretX(layout, *row, it->end);
				// 幅を変更する前から、どちらの書記素の辺を選んだかを保持する。
				hit.position = ((pos.x < (left + (right - left) * 0.5))
					? TextPosition{ it->begin, TextAffinity::Downstream } : TextPosition{ it->end, TextAffinity::Upstream });
				if (hit.inside)
				{
					hit.source = *it;
					const auto& styles = layout.spans();
					const auto span = std::upper_bound(styles.begin(), styles.end(), it->begin,
						[](const size_t index, const TextSpan& item) { return (index < item.source.end); });
					hit.spanIndex = static_cast<size_t>(span - styles.begin());
				}
			}

			if (not hit.spanIndex)
			{
				hit.source = { hit.position.index, hit.position.index };
			}
			return hit;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	positionAfterGraphemes / graphemeCountBefore
	//
	////////////////////////////////////////////////////////////////

	TextPosition TextLayout::positionAfterGraphemes(const size_t count) const noexcept
	{
		const auto& ranges = graphemes();
		const size_t n = Min(count, ranges.size());
		return (n ? TextPosition{ ranges[n - 1].end, TextAffinity::Upstream } : TextPosition{});
	}

	size_t TextLayout::graphemeCountBefore(const TextPosition position) const noexcept
	{
		const auto& ranges = graphemes();
		return (GraphemeAt(ranges, position.index) - ranges.begin());
	}

	////////////////////////////////////////////////////////////////
	//
	//	hitTest
	//
	////////////////////////////////////////////////////////////////

	Optional<TextHit> TextLayout::hitTest(const Vec2 pos) const
	{
		if (m_lines.isEmpty())
		{
			return none;
		}
		return HitTest(*this, pos, m_lines, std::numeric_limits<size_t>::max());
	}

	Optional<TextHit> TextLayout::hitTest(const Vec2 pos, const TextPosition until) const
	{
		const size_t requested = positionAfterGraphemes(graphemeCountBefore(until)).index;
		if (m_lines.isEmpty() || (m_lines.back().source.end < requested))
		{
			return hitTest(pos);
		}

		const size_t end = ResolvePrefix(*this, requested).end;
		// 自動改行位置までを表示した場合は前行の末尾、明示改行を表示した場合は次行の先頭。
		const auto last = std::lower_bound(m_lines.begin(), m_lines.end(), end,
			[](const TextLayoutLine& line, const size_t index) { return (line.source.end < index); });
		return HitTest(*this, pos, m_lines.subspan(0, (last - m_lines.begin() + 1)), end);
	}

	////////////////////////////////////////////////////////////////
	//
	//	caretRect
	//
	////////////////////////////////////////////////////////////////

	Optional<RectF> TextLayout::caretRect(const TextPosition position, const double width) const
	{
		if (m_lines.isEmpty() || (width <= 0) || (m_lines.back().source.end < position.index))
		{
			return none;
		}
		auto row = (std::upper_bound(m_lines.begin(), m_lines.end(), position.index,
			[](const size_t pos, const TextLayoutLine& line) { return (pos < line.source.begin); }) - 1);
		if ((position.affinity == TextAffinity::Upstream) && (row != m_lines.begin()) && (row[-1].source.end == position.index))
		{
			--row;
		}
		if ((row->source.end < position.index) || ((position.index < text().size())
			&& (GraphemeAt(graphemes(), position.index)->begin != position.index)))
		{
			return none;
		}

		return RectF{ CaretX(*this, *row, position.index), Top(*row), width, (row->ascender + row->descender) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	selectionRects
	//
	////////////////////////////////////////////////////////////////

	Array<RectF> TextLayout::selectionRects(const TextRange range) const
	{
		Array<RectF> result;
		selectionRects(range, result);
		return result;
	}

	void TextLayout::selectionRects(const TextRange range, Array<RectF>& dst) const
	{
		selectionRectsAt(range, dst, Vec2{ 0, 0 });
	}

	void TextLayout::selectionRectsAt(const TextRange range, Array<RectF>& dst, const Vec2 origin) const
	{
		dst.clear();
		const TextRange selected = Normalize(*this, range);
		if (selected.begin == selected.end)
		{
			return;
		}

		auto row = std::upper_bound(m_lines.begin(), m_lines.end(), selected.begin,
			[](const size_t pos, const TextLayoutLine& line) { return (pos < line.source.end); });
		for (; (row != m_lines.end()) && (row->source.begin < selected.end); ++row)
		{
			const double left = CaretX(*this, *row, Max(selected.begin, row->source.begin));
			const double right = CaretX(*this, *row, Min(selected.end, row->source.end));
			if (left < right)
			{
				dst.emplace_back((origin.x + left), (origin.y + Top(*row)), (right - left), (row->ascender + row->descender));
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	selectedText
	//
	////////////////////////////////////////////////////////////////

	String TextLayout::selectedText(const TextRange range) const
	{
		const TextRange selected = Normalize(*this, range);
		if (selected.begin == selected.end)
		{
			return{};
		}

		const StringView source{ text() };
		const auto& styles = spans();
		auto span = std::upper_bound(styles.begin(), styles.end(), selected.begin,
			[](const size_t pos, const TextSpan& item) { return (pos < item.source.end); });
		String result;
		result.reserve(selected.end - selected.begin);
		size_t start = selected.begin;
		for (; (span != styles.end()) && (span->source.begin < selected.end); ++span)
		{
			if (span->icon)
			{
				result.append(source.substr(start, (span->source.begin - start)));
				result.append(span->icon.altText());
				start = span->source.end;
			}
		}
		result.append(source.substr(start, (selected.end - start)));
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawGraphemes / drawUntil
	//
	////////////////////////////////////////////////////////////////

	bool TextLayout::drawGraphemes(const size_t graphemeCount, const Vec2 pos, const ColorF& color) const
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

		const auto prefix = ResolvePrefix(*this, ranges[graphemeCount].begin);
		return ((prefix.runCount == 0) || SIV3D_ENGINE(Font)->drawTextLines(m_runs.subspan(0, prefix.runCount),
			m_glyphs.subspan(0, prefix.glyphCount), m_lines, pos, color));
	}

	bool TextLayout::drawUntil(const TextPosition until, const Vec2 pos, const ColorF& color) const
	{
		return drawGraphemes(graphemeCountBefore(until), pos, color);
	}
}
