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

# include "OutlineGlyphRenderer.hpp"

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(5054)
# include "agg/agg_curves.h"
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	namespace
	{
		struct OutlineData
		{
			const FT_Outline& outline;
			Array<LineString>& rings;
			agg_fontnik::curve3_div conic;
			agg_fontnik::curve4_div cubic;
		};

		static int MoveTo(const FT_Vector* to, void* ptr)
		{
			auto& data = *static_cast<OutlineData*>(ptr);
			const size_t index = data.rings.size();
			const auto* ends = data.outline.contours;
			const size_t start = (index ? (ends[index - 1] + 1) : 0);
			auto& ring = data.rings.emplace_back(Arg::reserve = (ends[index] + 2 - start));
			ring.emplace_back((to->x / 64.0), (to->y / 64.0));
			return 0;
		}

		static int LineTo(const FT_Vector* to, void* ptr)
		{
			auto& ring = static_cast<OutlineData*>(ptr)->rings.back();
			ring.emplace_back((to->x / 64.0), (to->y / 64.0));
			return 0;
		}

		static void AppendCurve(LineString& ring, auto& curve)
		{
			// 分割結果の始点はすでに輪郭の末尾にある。
			double x, y;
			curve.vertex(&x, &y);
			while (curve.vertex(&x, &y) != agg_fontnik::path_cmd_stop)
			{
				ring.emplace_back(x, y);
			}
		}

		static int ConicTo(const FT_Vector* control, const FT_Vector* to, void* ptr)
		{
			auto& data = *static_cast<OutlineData*>(ptr);
			auto& ring = data.rings.back();
			const auto& prev = ring.back();
			data.conic.init(prev.x, prev.y,
				(control->x / 64.0), (control->y / 64.0),
				(to->x / 64.0), (to->y / 64.0));
			AppendCurve(ring, data.conic);
			return 0;
		}

		static int CubicTo(const FT_Vector* c1, const FT_Vector* c2, const FT_Vector* to, void* ptr)
		{
			auto& data = *static_cast<OutlineData*>(ptr);
			auto& ring = data.rings.back();
			const auto& prev = ring.back();
			data.cubic.init(prev.x, prev.y,
				(c1->x / 64.0), (c1->y / 64.0),
				(c2->x / 64.0), (c2->y / 64.0),
				(to->x / 64.0), (to->y / 64.0));
			AppendCurve(ring, data.cubic);
			return 0;
		}

		static void SetOutline(OutlineGlyph& glyph, FT_Face face, const CloseRing closeRing)
		{
			auto& outline = face->glyph->outline;
			if ((face->glyph->format != FT_GLYPH_FORMAT_OUTLINE) || (outline.n_contours == 0))
			{
				return;
			}

			static constexpr FT_Outline_Funcs funcs = {
				.move_to = &MoveTo,
				.line_to = &LineTo,
				.conic_to = &ConicTo,
				.cubic_to = &CubicTo,
				.shift = 0,
				.delta = 0
			};
			auto& rings = glyph.rings;
			rings.reserve(outline.n_contours);
			OutlineData data{ outline, rings, {}, {} };
			if (::FT_Outline_Decompose(&outline, &funcs, &data) != 0)
			{
				rings.clear();
				return;
			}

			const bool reverse = (::FT_Outline_Get_Orientation(&outline) == FT_ORIENTATION_POSTSCRIPT);
			Vec2 min{ Math::Inf, Math::Inf };
			Vec2 max{ -Math::Inf, -Math::Inf };
			for (auto& ring : rings)
			{
				ring.unique_consecutive();
				if (ring.size() < 2)
				{
					continue;
				}

				// 閉じた状態で反転し、どちらの向きでも元の始点を保つ。
				if (ring.front() != ring.back())
				{
					ring.push_back(ring.front());
				}
				if (reverse)
				{
					ring.reverse();
				}
				if (not closeRing)
				{
					ring.pop_back();
				}

				for (const auto& point : ring)
				{
					min.x = Min(min.x, point.x);
					min.y = Min(min.y, point.y);
					max.x = Max(max.x, point.x);
					max.y = Max(max.y, point.y);
				}
			}
			rings.erase_all_if([](const LineString& ring) { return (ring.size() < 2); });
			if (rings.isEmpty())
			{
				return;
			}

			for (auto& ring : rings)
			{
				for (auto& point : ring)
				{
					point.x -= min.x;
					point.y = (max.y - point.y);
				}
			}
			glyph.width = static_cast<float>(max.x - min.x);
			glyph.height = static_cast<float>(max.y - min.y);
		}
	}

	OutlineGlyph RenderOutlineGlyph(const ::FT_Face face, const GlyphIndex glyphIndex, const CloseRing closeRing, const FontFaceInfo& info, const ReadingDirection readingDirection)
	{
		uint32 loadFlags = ((info.hinting ? FT_LOAD_DEFAULT : FT_LOAD_NO_HINTING) | FT_LOAD_NO_BITMAP);

		if (readingDirection == ReadingDirection::TopToBottom)
		{
			loadFlags |= FT_LOAD_VERTICAL_LAYOUT;
		}

		if (::FT_Load_Glyph(face, glyphIndex, loadFlags))
		{
			return{};
		}

		if (info.options.bold)
		{
			::FT_GlyphSlot_Embolden(face->glyph);
		}

		if (info.options.italic)
		{
			::FT_GlyphSlot_Oblique(face->glyph);
		}
		
		OutlineGlyph glyph;
		glyph.glyphIndex	= glyphIndex;
		glyph.ascender		= info.ascender;
		glyph.descender		= info.descender;
		
		if (readingDirection == ReadingDirection::TopToBottom)
		{
			glyph.left		= (face->glyph->metrics.vertBearingX / 64.0f);
			glyph.top		= (face->glyph->metrics.vertBearingY / 64.0f);
			glyph.advance	= (face->glyph->metrics.vertAdvance / 64.0f);
		}
		else
		{
			glyph.left		= (face->glyph->metrics.horiBearingX / 64.0f);
			glyph.top		= (face->glyph->metrics.horiBearingY / 64.0f);
			glyph.advance	= (face->glyph->metrics.horiAdvance / 64.0f);
		}
		
		SetOutline(glyph, face, closeRing);
		return glyph;
	}
}
