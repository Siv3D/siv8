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
		double BodyWidth(const TextLayout& layout, const TextLayoutLine& line) noexcept
		{
			return (line.ellipsis ? layout.runs()[line.firstRun + line.runCount - 1].pen.x
				: line.width);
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
				return (line.baseline.x + BodyWidth(layout, line));
			}
			const auto runs = layout.runs().subspan(line.firstRun, line.runCount);
			const auto run = std::upper_bound(runs.begin(), runs.end(), index,
				[](const size_t pos, const TextLineRun& item) { return (pos < item.source.end); });
			if (run == runs.end())
			{
				return (line.baseline.x + BodyWidth(layout, line));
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

		auto row = std::upper_bound(m_lines.begin(), m_lines.end(), pos.y,
			[](const double y, const TextLayoutLine& line) { return (y < Bottom(line)); });
		if ((row == m_lines.end()) || ((row != m_lines.begin()) && ((pos.y - Bottom(row[-1])) < (Top(*row) - pos.y))))
		{
			--row;
		}

		TextHit hit;
		hit.lineIndex = (row - m_lines.begin());
		const double x = (pos.x - row->baseline.x);
		hit.inside = ((0 <= x) && (x < row->width) && (Top(*row) <= pos.y) && (pos.y < Bottom(*row)));
		hit.ellipsis = (hit.inside && row->ellipsis && (BodyWidth(*this, *row) <= x));

		if (x < 0)
		{
			hit.position.index = row->source.begin;
		}
		else if (BodyWidth(*this, *row) <= x)
		{
			hit.position.index = row->source.end;
		}
		else
		{
			const auto& ranges = graphemes();
			const auto first = GraphemeAt(ranges, row->source.begin);
			const auto last = GraphemeAt(ranges, row->source.end);
			const auto it = std::upper_bound(first, last, pos.x, [&](const double px, const TextRange range)
			{
				return (px < CaretX(*this, *row, range.end));
			});
			const double left = CaretX(*this, *row, it->begin);
			const double right = CaretX(*this, *row, it->end);
			hit.position.index = ((pos.x < (left + (right - left) * 0.5)) ? it->begin : it->end);
			if (hit.inside)
			{
				hit.source = *it;
				const auto& styles = spans();
				const auto span = std::upper_bound(styles.begin(), styles.end(), it->begin,
					[](const size_t index, const TextSpan& item) { return (index < item.source.end); });
				hit.spanIndex = static_cast<size_t>(span - styles.begin());
			}
		}

		if ((hit.position.index == row->source.end) && ((row + 1) != m_lines.end())
			&& (row[1].source.begin == hit.position.index))
		{
			hit.position.affinity = TextAffinity::Upstream;
		}
		if (not hit.spanIndex)
		{
			hit.source = { hit.position.index, hit.position.index };
		}
		return hit;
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
				dst.emplace_back(left, Top(*row), (right - left), (row->ascender + row->descender));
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
}
