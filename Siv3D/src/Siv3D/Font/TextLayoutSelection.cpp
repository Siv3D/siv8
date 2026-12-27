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

		// 進行方向に書記素を、直交方向に行を探す。矩形は縦横とも左・上を含み、右・下を含まない。
		struct LineAxis
		{
			bool vertical;

			[[nodiscard]]
			double along(const Vec2 v) const noexcept
			{
				return (vertical ? v.y : v.x);
			}

			[[nodiscard]]
			double length(const TextLayoutLine& line) const noexcept
			{
				return (vertical ? line.height : line.width);
			}

			[[nodiscard]]
			double crossMin(const TextLayoutLine& line) const noexcept
			{
				return (vertical ? (line.baseline.x - line.descender) : (line.baseline.y - line.ascender));
			}

			[[nodiscard]]
			double crossMax(const TextLayoutLine& line) const noexcept
			{
				return (vertical ? (line.baseline.x + line.ascender) : (line.baseline.y + line.descender));
			}

			[[nodiscard]]
			RectF rect(const TextLayoutLine& line, const double begin, const double extent) const noexcept
			{
				return (vertical ? RectF{ crossMin(line), begin, line.width, extent }
					: RectF{ begin, crossMin(line), extent, line.height });
			}

			[[nodiscard]]
			auto nearest(const std::span<const TextLayoutLine> lines, const double pos) const
			{
				if (vertical)
				{
					auto column = std::lower_bound(lines.begin(), lines.end(), pos,
						[this](const TextLayoutLine& line, const double x) { return (x < crossMin(line)); });
					if ((column == lines.end()) || ((column != lines.begin()) && ((crossMin(column[-1]) - pos) < (pos - crossMax(*column)))))
					{
						--column;
					}
					return column;
				}
				auto row = std::upper_bound(lines.begin(), lines.end(), pos,
					[this](const double y, const TextLayoutLine& line) { return (y < crossMax(line)); });
				if ((row == lines.end()) || ((row != lines.begin()) && ((pos - crossMax(row[-1])) < (crossMin(*row) - pos))))
				{
					--row;
				}
				return row;
			}
		};

		[[nodiscard]]
		double BodyAdvance(const TextLayout& layout, const TextLayoutLine& line, const LineAxis axis) noexcept
		{
			if (line.runCount == 0)
			{
				return 0;
			}
			const auto& last = layout.runs()[line.firstRun + line.runCount - 1];
			const double pen = axis.along(last.pen);
			if (line.ellipsis)
			{
				return pen;
			}

			// 負の字間では最後のペン位置より前の文字の末端が行の長さを決めることがある。
			// 通常は区間の送りを求めたときと同じ差で比較し、足し戻しによる丸めを避ける。
			const double advance = axis.along(last.advance);
			const double length = axis.length(line);
			return ((advance < (length - pen)) ? (pen + advance) : length);
		}

		[[nodiscard]]
		double LigatureCaret(const TextLayout& layout, const TextLineRun& run, const std::span<const TextLineGlyph> glyphs,
			const size_t index, const LineAxis axis)
		{
			const auto& cluster = glyphs.front();
			const auto& ranges = layout.graphemes();
			const auto first = GraphemeAt(ranges, cluster.source.begin);
			const size_t count = (GraphemeAt(ranges, (cluster.source.end - 1)) - first + 1);
			const size_t part = (GraphemeAt(ranges, index) - first);
			const double begin = axis.along(cluster.pen);
			if (part == 0)
			{
				return begin;
			}

			// 結合記号と同一クラスタにある合字では、送りのある字形を使う。
			const TextLineGlyph* base = &cluster;
			auto next = (glyphs.begin() + 1);
			while ((next != glyphs.end()) && (next->source == cluster.source))
			{
				if (axis.along(base->advance) < axis.along(next->advance))
				{
					base = &*next;
				}
				++next;
			}

			// 字間を含む次の開始位置までに収める。縦書きの字形の送り自体には字間が含まれない。
			const double end = ((next != glyphs.end()) ? axis.along(next->pen) : (axis.along(run.pen) + axis.along(run.advance)));
			const double uniform = (begin + (end - begin) * part / count);
			std::array<double, 8> local;
			Array<double> storage;
			if (local.size() < (count - 1))
			{
				storage.resize(count - 1);
			}
			std::span<double> carets{ (storage ? storage.data() : local.data()), (count - 1) };
			if (not SIV3D_ENGINE(Font)->getLigatureCarets(run.font.id(), base->glyphIndex, run.size, layout.readingDirection(), carets))
			{
				return uniform;
			}

			const double origin = (axis.along(base->pen) + axis.along(base->offset));
			double previous = begin;
			for (const double caret : carets)
			{
				const double pos = (origin + caret);
				if ((pos <= previous) || (end <= pos))
				{
					return uniform;
				}
				previous = pos;
			}
			return (origin + carets[part - 1]);
		}

		// 表示中の行の書記素境界に対するペン位置。字形の画像や外接矩形は不要。
		[[nodiscard]]
		double CaretPosition(const TextLayout& layout, const TextLayoutLine& line, const size_t index, const LineAxis axis)
		{
			const double start = axis.along(line.baseline);
			if (index == line.source.begin)
			{
				return start;
			}
			if (index == line.source.end)
			{
				return (start + BodyAdvance(layout, line, axis));
			}
			const auto runs = layout.runs().subspan(line.firstRun, line.runCount);
			const auto run = std::upper_bound(runs.begin(), runs.end(), index,
				[](const size_t pos, const TextLineRun& item) { return (pos < item.source.end); });
			if (run == runs.end())
			{
				return (start + BodyAdvance(layout, line, axis));
			}
			if ((index <= run->source.begin) || (run->glyphCount == 0))
			{
				return (start + axis.along(run->pen));
			}

			const auto glyphs = layout.glyphs().subspan(run->firstGlyph, run->glyphCount);
			const auto glyph = std::upper_bound(glyphs.begin(), glyphs.end(), index,
				[](const size_t pos, const TextLineGlyph& item) { return (pos < item.source.end); });
			if (glyph == glyphs.end())
			{
				return (start + axis.along(run->pen) + axis.along(run->advance));
			}
			if (index <= glyph->source.begin)
			{
				return (start + axis.along(glyph->pen));
			}
			return (start + LigatureCaret(layout, *run, glyphs.subspan(glyph - glyphs.begin()), index, axis));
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
			const LineAxis axis{ layout.readingDirection() == ReadingDirection::TopToBottom };
			const double cross = (axis.vertical ? pos.x : pos.y);
			const auto row = axis.nearest(lines, cross);

			// 省略記号は切断位置の空範囲。最初の省略対象を数えた時点で表示する。
			const bool limited = ((end < row->source.end) || ((end == row->source.end) && row->ellipsis));
			const size_t lastIndex = (limited ? end : row->source.end);
			const double start = axis.along(row->baseline);
			const double body = (limited ? (CaretPosition(layout, *row, end, axis) - start) : BodyAdvance(layout, *row, axis));
			const double point = axis.along(pos);
			const double offset = (point - start);
			TextHit hit;
			hit.lineIndex = (row - lines.begin());
			hit.inside = ((0 <= offset) && (offset < (limited ? body : axis.length(*row)))
				&& (axis.crossMin(*row) <= cross) && (cross < axis.crossMax(*row)));
			if (hit.inside && (not limited) && row->ellipsis && (body <= offset))
			{
				// 負の字間で直前の文字が記号の末端より先まで伸びることがある。
				const auto& marker = layout.runs()[row->firstRun + row->runCount - 1];
				hit.ellipsis = (offset < (body + axis.along(marker.advance)));
			}

			if (offset < 0)
			{
				hit.position.index = row->source.begin;
			}
			else if (body <= offset)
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
				const auto it = std::upper_bound(first, last, point, [&](const double p, const TextRange range)
				{
					return (p < CaretPosition(layout, *row, range.end, axis));
				});
				const double leading = CaretPosition(layout, *row, it->begin, axis);
				const double trailing = CaretPosition(layout, *row, it->end, axis);
				// 再配置の前から、どちらの書記素の辺を選んだかを保持する。
				hit.position = ((point < (leading + (trailing - leading) * 0.5))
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

		const LineAxis axis{ readingDirection() == ReadingDirection::TopToBottom };
		return axis.rect(*row, CaretPosition(*this, *row, position.index, axis), width);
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

		const LineAxis axis{ readingDirection() == ReadingDirection::TopToBottom };
		auto row = std::upper_bound(m_lines.begin(), m_lines.end(), selected.begin,
			[](const size_t pos, const TextLayoutLine& line) { return (pos < line.source.end); });
		for (; (row != m_lines.end()) && (row->source.begin < selected.end); ++row)
		{
			const double begin = CaretPosition(*this, *row, Max(selected.begin, row->source.begin), axis);
			const double end = CaretPosition(*this, *row, Min(selected.end, row->source.end), axis);
			if (begin < end)
			{
				dst.push_back(axis.rect(*row, begin, (end - begin)).movedBy(origin));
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
		return drawGraphemesImpl(graphemeCount, pos, color, nullptr);
	}

	bool TextLayout::drawGraphemesImpl(const size_t graphemeCount, const Vec2 pos, const ColorF& color, const TextStyle* const style) const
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
			return drawImpl(pos, color, style);
		}

		const auto prefix = ResolvePrefix(*this, ranges[graphemeCount].begin);
		return ((prefix.runCount == 0) || SIV3D_ENGINE(Font)->drawTextLines(m_runs.subspan(0, prefix.runCount),
			m_glyphs, m_lines, pos, color, { .style = style, .direction = readingDirection(), .visibleGlyphCount = prefix.glyphCount }));
	}

	bool TextLayout::drawUntil(const TextPosition until, const Vec2 pos, const ColorF& color) const
	{
		return drawGraphemes(graphemeCountBefore(until), pos, color);
	}
}
