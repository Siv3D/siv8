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

# pragma once
# include <Siv3D/Char.hpp>
# include <Siv3D/DrawableText.hpp>
# include <Siv3D/TextStyle.hpp>
# include "GlyphCache/GlyphCacheCommon.hpp"

namespace s3d
{
	class FontData;
	class DrawableTextDrawing;
	struct FontFaceInfo;

	// DrawableText の配置。初回に解決した字形を再利用し、改行位置とタブ幅は配置ごとに決める。
	class DrawableTextLayout
	{
	public:

		DrawableTextLayout(const DrawableText& label, const FontFaceInfo& info, double size, const TextStyle& style);

		[[nodiscard]]
		double scale() const noexcept
		{
			return m_scale;
		}

		[[nodiscard]]
		Array<double> advances() const;

		[[nodiscard]]
		TextLayoutResult process(FontData& font, Vec2 pos, double size, const TextStyle& style, const ITextEffect* effect,
			bool useBasePos, const SizeF* area);

		// 描画と図形化には同じ基線と字形の位置補正を渡す。改行以外の制御文字は空の図形にも対応する。
		SizeF visit(const Vec2 topLeft, const auto& emit) const
		{
			size_t row = 0, wrap = 0;
			double width = 0;
			Pen pen;
			for (size_t i = 0; i < m_end;)
			{
				const bool newline = (character(i) == U'\n');
				if (newline || ((wrap < m_wraps.size()) && (m_wraps[wrap] == i)))
				{
					width = Max(width, pen.right);
					++row;
					pen = {};
					if (newline)
					{
						++i;
						continue;
					}
					++wrap;
				}
				const Vec2 baseline{ topLeft.x, (topLeft.y + m_ascender + row * m_height) };
				i = advance(pen, i, baseline, emit);
			}
			return{ Max(width, pen.right), ((row + 1) * m_height) };
		}

	private:

		// 字間は次のクラスタを置くときだけ加える。行末とタブの手前には加えない。
		struct Pen
		{
			Vec2 pos{ 0, 0 };
			double gap = 0;
			double right = 0;
		};

		const DrawableText& m_label;
		const double m_scale;
		const double m_ascender;
		const double m_height;
		const double m_spacing;
		const double m_space;
		const int32 m_tabSize;
		size_t m_end;
		Array<size_t> m_wraps;

		[[nodiscard]]
		RectF columns(const FontFaceInfo& info, Vec2 origin, DrawableTextDrawing* drawing) const;

		// 字間なしの計測は位置補正とクラスタ境界を参照する必要がない。
		SizeF measure(const auto& emit) const
		{
			double x = 0, width = 0;
			size_t lineCount = 1;
			for (size_t i = 0; i < m_end; ++i)
			{
				const char32 ch = character(i);
				const double dx = ((ch == U'\t') ? tab(x) : (m_label.m_positions[i].advance.x * m_scale));
				emit(dx);
				if (ch == U'\n')
				{
					x = 0;
					++lineCount;
				}
				else
				{
					x += dx;
					width = Max(width, x);
				}
			}
			return{ width, (lineCount * m_height) };
		}

		[[nodiscard]]
		char32 character(const size_t index) const noexcept
		{
			return m_label.m_text[m_label.m_resolvedGlyphs[index].pos];
		}

		[[nodiscard]]
		double tab(const double x) const
		{
			return GetTabAdvance(m_space, m_scale, 0, x, m_tabSize);
		}

		[[nodiscard]]
		size_t advance(Pen& pen, size_t index, const Vec2 baseline, const auto& emit) const
		{
			const auto& glyphs = m_label.m_resolvedGlyphs;
			const auto ch = character(index);
			if (IsControl(ch))
			{
				emit(index, glyphs[index], (baseline + pen.pos), baseline.y);
				if ((ch == U'\t') && m_tabSize)
				{
					pen.pos.x += tab(pen.pos.x);
					pen.right = Max(pen.right, pen.pos.x);
					pen.gap = 0;
				}
				return (index + 1);
			}

			const uint32 cluster = glyphs[index].pos;
			pen.pos.x += pen.gap;
			const double left = pen.pos.x;
			do
			{
				const auto& position = m_label.m_positions[index];
				emit(index, glyphs[index], (baseline + pen.pos + position.offset * m_scale), baseline.y);
				pen.pos += (position.advance * m_scale);
				++index;
			} while ((index < m_end) && (glyphs[index].pos == cluster));
			pen.gap = Max(m_spacing, (left - pen.pos.x));
			pen.right = Max(pen.right, pen.pos.x);
			return index;
		}
	};
}
