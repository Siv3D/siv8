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

# include "DrawableTextLayout.hpp"
# include "DrawableTextDrawing.hpp"
# include "FontData.hpp"

namespace s3d
{
	namespace
	{
		constexpr auto Measure = [](size_t, const ResolvedGlyph&, Vec2, double) {};
	}

	DrawableTextLayout::DrawableTextLayout(const DrawableText& label, const FontFaceInfo& info, const double size, const TextStyle& style)
		: m_label{ label }
		, m_scale{ size / info.baseSize }
		, m_ascender{ info.ascender * m_scale }
		, m_height{ info.height() * m_scale * style.lineSpacing }
		, m_spacing{ style.characterSpacing }
		, m_space{ info.spaceXAdvance }
		, m_tabSize{ info.tabSize }
		, m_end{ Min(label.resolvedGlyphs.size(), label.m_positions.size()) } {}

	Array<double> DrawableTextLayout::advances() const
	{
		Array<double> result(Arg::reserve = m_end);
		measure([&](const double dx) { result.push_back(dx); });
		return result;
	}

	TextLayoutResult DrawableTextLayout::process(FontData& font, const Vec2 pos, const double size, const TextStyle& style,
		const ITextEffect* effect, const bool useBasePos, const SizeF* area)
	{
		const Vec2 topLeft = (useBasePos ? pos.movedBy(0, -m_ascender) : pos);
		TextLayoutResult result{ true, RectF{ topLeft, 0, 0 } };
		ResolvedGlyph period;
		Vec2 markerPos{ 0, 0 };
		double periodStep = 0;
		bool marker = false;

		if (area)
		{
			// 最低 1 行を確保し、枠に入る部分だけ調べる。描画時にも自動改行の位置だけを残す。
			size_t row = 0, begin = 0;
			double width = 0;
			for (;;)
			{
				Pen pen;
				size_t i = begin;
				while ((i < m_end) && (character(i) != U'\n'))
				{
					Pen trial = pen;
					const size_t next = advance(trial, i, {}, Measure);
					if (area->x < trial.pos.x)
					{
						break;
					}
					pen = trial;
					i = next;
				}

				if (i == m_end)
				{
					width = Max(width, pen.right);
					break;
				}
				const bool newline = (character(i) == U'\n');
				if (((row + 2) * m_height <= area->y) && (newline || (begin < i)))
				{
					width = Max(width, pen.right);
					if (effect && (not newline))
					{
						m_wraps.push_back(i);
					}
					begin = (i + newline);
					++row;
					continue;
				}

				// 行末を切り詰める場合もタブと字間を含めて最終行だけを測り直す。
				result.fits = false;
				m_end = i;
				if (const auto* dot = font.getPeriod())
				{
					const double dx = (dot->advance.x * m_scale);
					periodStep = Max(0.0, (dx + m_spacing));
					const double markerWidth = (2 * periodStep + dx);
					if (markerWidth <= area->x)
					{
						marker = true;
						period = { dot->fontIndex, dot->glyphIndex, 0 };
						pen = {};
						size_t end = begin;
						while (end < m_end)
						{
							Pen trial = pen;
							const size_t next = advance(trial, end, {}, Measure);
							if (area->x < (trial.pos.x + trial.gap + markerWidth))
							{
								break;
							}
							pen = trial;
							end = next;
						}
						m_end = end;
						pen.pos.x += pen.gap;
						markerPos = (topLeft + Vec2{ 0, (m_ascender + row * m_height) } + pen.pos + dot->offset * m_scale);
						pen.right = Max(pen.right, (pen.pos.x + markerWidth));
					}
				}
				// 折り返した先に本文も記号も入らなければ、空の自動改行を数えない。
				if ((not marker) && (m_end == begin) && begin && (character(begin - 1) != U'\n'))
				{
					--row;
				}
				width = Max(width, pen.right);
				break;
			}
			result.region.size = { width, ((row + 1) * m_height) };
		}

		if (not effect)
		{
			if (not area)
			{
				result.region.size = ((m_spacing == 0) ? measure([](double) {}) : visit(topLeft, Measure));
			}
			return result;
		}

		// 表示対象を全書体で準備してから、原文に対応する添字を保って効果を適用する。
		const auto& glyphs = m_label.resolvedGlyphs;
		DrawableTextDrawing drawing{ font, style, size, *effect, m_label.readingDirection,
			static_cast<int32>(glyphs.size() + (marker ? 3 : 0)) };
		for (size_t i = 0; i < m_end; ++i)
		{
			if ((not IsControl(character(i))) && (not drawing.cache(glyphs[i])))
			{
				return{};
			}
		}
		if ((marker && (not drawing.cache(period))) || (not drawing.upload()))
		{
			return{};
		}

		const SizeF extent = visit(topLeft, [&](const size_t i, const ResolvedGlyph& glyph, const Vec2 origin, const double baselineY)
		{
			if (not IsControl(character(i)))
			{
				drawing.draw(glyph, static_cast<int32>(i), origin, baselineY);
			}
		});
		if (marker)
		{
			for (int32 i = 0; i < 3; ++i)
			{
				drawing.draw(period, (static_cast<int32>(m_end) + i), markerPos.movedBy(periodStep * i, 0), markerPos.y);
			}
		}
		if (not area)
		{
			result.region.size = extent;
		}
		return result;
	}
}
