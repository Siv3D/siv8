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
		, m_source{ label.resolvedSource() }
		, m_scale{ size / info.baseSize }
		, m_ascender{ info.ascender * m_scale }
		, m_height{ info.height() * m_scale * style.lineHeightScale }
		, m_spacing{ style.characterSpacing }
		, m_space{ info.spaceXAdvance }
		, m_tabSize{ info.tabSize }
		, m_count{ m_source.glyphs.size() } {}

	Array<double> DrawableTextLayout::advances() const
	{
		Array<double> result(Arg::reserve = m_count);
		measure([&](const double dx) { result.push_back(dx); });
		return result;
	}

	RectF DrawableTextLayout::columns(const FontFaceInfo& info, const Vec2 origin, DrawableTextDrawing* drawing) const
	{
		const auto& glyphs = m_source.glyphs;
		const auto& positions = m_source.positions;
		size_t column = 0;
		Vec2 pen{ 0, 0 };
		double height = 0, gap = 0;
		for (size_t i = 0; i < m_count;)
		{
			const char32 ch = character(i);
			if (IsControl(ch))
			{
				if (ch == U'\n')
				{
					++column;
					pen = { 0, 0 };
					gap = 0;
				}
				else if ((ch == U'\t') && m_tabSize)
				{
					pen.y += GetTabAdvance((info.spaceYAdvance * m_tabSize * m_scale), pen.y);
					height = Max(height, pen.y);
					gap = 0;
				}
				++i;
				continue;
			}

			// クラスタの途中や列末には字間を入れない。結合記号と基底文字は効果の上下端も共有する。
			pen.y += gap;
			const Vec2 start = pen;
			const size_t first = i;
			do
			{
				pen += (positions[i].advance * m_scale);
				++i;
			} while ((i < m_count) && (glyphs[i].pos == glyphs[first].pos));
			height = Max(height, pen.y);
			gap = Max(m_spacing, (start.y - pen.y));

			if (drawing)
			{
				Vec2 cursor = origin.movedBy((-m_height * column), 0) + start;
				for (size_t j = first; j < i; ++j)
				{
					drawing->drawVertical(glyphs[j], static_cast<int32>(j), (cursor + positions[j].offset * m_scale),
						(origin.y + start.y), (origin.y + pen.y));
					cursor += (positions[j].advance * m_scale);
				}
			}
		}

		const double right = (origin.x + info.height() * m_scale * 0.5);
		return{ Anchor::TopRight, Vec2{ right, origin.y }, ((column + 1) * m_height), height };
	}

	RectF DrawableTextLayout::process(FontData& font, const Vec2 pos, const double size, const TextStyle& style,
		const ITextEffect* effect, const bool useBasePos) const
	{
		const bool vertical = (m_label.m_readingDirection == ReadingDirection::TopToBottom);
		if (vertical && (not effect))
		{
			return columns(font.getInfo(), pos, nullptr);
		}

		const Vec2 topLeft = (useBasePos ? pos.movedBy(0, -m_ascender) : pos);
		if (not effect)
		{
			const SizeF extent = ((m_spacing == 0) ? measure([](double) {}) : visit(topLeft, Measure));
			return{ topLeft, extent };
		}

		// 表示対象を全書体で準備してから、原文に対応する添字を保って効果を適用する。
		const auto& glyphs = m_source.glyphs;
		// 効果からラベルを入れ替えても、字形の位置と全書体のアトラスは描画終了まで保持する。
		const auto source = m_label.m_source;
		const Font primary = m_label.m_font;
		const TextStyle drawStyle = style;
		DrawableTextDrawing drawing{ font, drawStyle, size, *effect, m_label.m_readingDirection, static_cast<int32>(m_count) };
		for (size_t i = 0; i < m_count; ++i)
		{
			if ((not IsControl(character(i))) && (not drawing.cache(glyphs[i])))
			{
				return{};
			}
		}
		if (not drawing.upload())
		{
			return{};
		}

		if (vertical)
		{
			return columns(font.getInfo(), pos, &drawing);
		}

		const SizeF extent = visit(topLeft, [&](const size_t i, const ResolvedGlyph& glyph, const Vec2 origin, const double baselineY)
		{
			if (not IsControl(character(i)))
			{
				drawing.draw(glyph, static_cast<int32>(i), origin, baselineY);
			}
		});
		return{ topLeft, extent };
	}
}
