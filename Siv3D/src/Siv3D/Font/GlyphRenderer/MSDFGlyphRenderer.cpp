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

# include "MSDFGlyphRenderer.hpp"
# include <ThirdParty/msdfgen/msdfgen.h>
# include <ThirdParty/msdfgen/ext/resolve-shape-geometry.h>

namespace s3d
{
	namespace
	{
		struct FtContext
		{
			msdfgen::Point2 position{};
			const FT_Outline* outline = nullptr;
			msdfgen::Shape* shape = nullptr;
			msdfgen::Contour* contour = nullptr;
		};

		struct GlyphBBox
		{
			double xMin = Math::Inf;
			double yMin = Math::Inf;
			double xMax = -Math::Inf;
			double yMax = -Math::Inf;
		};

		[[nodiscard]]
		inline msdfgen::Point2 ftPoint2(const FT_Vector& vector) noexcept
		{
			return msdfgen::Point2{ (vector.x / 64.0), (vector.y / 64.0) };
		}

		static int ftMoveTo(const FT_Vector* to, void* user)
		{
			FtContext* context = reinterpret_cast<FtContext*>(user);
			const auto* ends = context->outline->contours;
			const size_t i = context->shape->contours.size();
			const int32 start = (i ? (ends[i - 1] + 1) : 0);
			context->contour = &context->shape->addContour();
			// 制御点を含む点数を辺数の上限とし、配列の拡張に伴う各辺の複製を避ける。
			context->contour->edges.reserve(static_cast<size_t>(ends[i] - start + 1));
			context->position = ftPoint2(*to);
			return 0;
		}

		static int ftLineTo(const FT_Vector* to, void* user)
		{
			FtContext* context = reinterpret_cast<FtContext*>(user);
			context->contour->addEdge(new msdfgen::LinearSegment(context->position, ftPoint2(*to)));
			context->position = ftPoint2(*to);
			return 0;
		}

		static int ftConicTo(const FT_Vector* control, const FT_Vector* to, void* user)
		{
			FtContext* context = reinterpret_cast<FtContext*>(user);
			context->contour->addEdge(new msdfgen::QuadraticSegment(context->position, ftPoint2(*control), ftPoint2(*to)));
			context->position = ftPoint2(*to);
			return 0;
		}

		static int ftCubicTo(const FT_Vector* control1, const FT_Vector* control2, const FT_Vector* to, void* user)
		{
			FtContext* context = reinterpret_cast<FtContext*>(user);
			context->contour->addEdge(new msdfgen::CubicSegment(context->position, ftPoint2(*control1), ftPoint2(*control2), ftPoint2(*to)));
			context->position = ftPoint2(*to);
			return 0;
		}

		[[nodiscard]]
		static bool GetShape(FT_Face face, msdfgen::Shape& shape)
		{
			const FT_Outline_Funcs func_interface = {
				.move_to	= &ftMoveTo,
				.line_to	= &ftLineTo,
				.conic_to	= &ftConicTo,
				.cubic_to	= &ftCubicTo,
				.shift = 0,
				.delta = 0
			};

			auto& outline = face->glyph->outline;
			if (outline.n_contours == 0)
			{
				return true;
			}

			shape.contours.reserve(outline.n_contours);
			FtContext context;
			context.outline = &outline;
			context.shape = &shape;

			if (::FT_Outline_Decompose(&outline, &func_interface, &context))
			{
				return false;
			}

			resolveShapeGeometry(shape);

			shape.normalize();

			edgeColoringSimple(shape, 3.0);

			return true;
		}

		[[nodiscard]]
		static GlyphBBox GetBound(const msdfgen::Shape& shape)
		{
			double l = Math::Inf;
			double b = Math::Inf;
			double r = -Math::Inf;
			double t = -Math::Inf;
			shape.bound(l, b, r, t);

			return{
				.xMin = std::round(l),
				.yMin = std::round(b),
				.xMax = std::round(r),
				.yMax = std::round(t)
			};
		}

		[[nodiscard]]
		static Image ToImage(const msdfgen::Bitmap<float, 4>& bitmap)
		{
			const int32 imageWidth	= bitmap.width();
			const int32 imageHeight	= bitmap.height();

			Image image{ Size{ imageWidth, imageHeight } };
			Color* pDst = image.data();

			for (int32 y = (imageHeight - 1); 0 <= y; --y)
			{
				const float* pSrc = bitmap(0, y);

				for (int32 x = 0; x < imageWidth; ++x)
				{
					pDst->r = static_cast<uint8>(Clamp(int32(*pSrc++ * 0x100), 0, 255));
					pDst->g = static_cast<uint8>(Clamp(int32(*pSrc++ * 0x100), 0, 255));
					pDst->b = static_cast<uint8>(Clamp(int32(*pSrc++ * 0x100), 0, 255));
					// 飽和前の真の距離 d = 16a - 8 を [-16, +8] に再配分し、最近傍の階調に丸める。
					// 255 * (d + 16) / 24 = 170a + 85
					pDst->a = static_cast<uint8>(Clamp((*pSrc++ * 170.0f + 85.5f), 0.0f, 255.0f));
					++pDst;
				}
			}

			return image;
		}
	}

	Optional<MSDFGlyph> RenderMSDFGlyph(const ::FT_Face face, const GlyphIndex glyphIndex, const FontFaceInfo& info, int32 bufferThickness, const ReadingDirection readingDirection)
	{
		if (not LoadGlyphForImage(face, glyphIndex, info, FontMethod::MSDF, readingDirection))
		{
			return{};
		}

		bufferThickness = Max(0, bufferThickness);

		msdfgen::Shape shape;
		if (not GetShape(face, shape))
		{
			return{};
		}

		const GlyphBBox bbox = GetBound(shape);
		const bool empty = (std::isinf(bbox.xMin) || std::isinf(bbox.xMax) || std::isinf(bbox.yMin) || std::isinf(bbox.yMax));
		const int64 width = (empty ? 0 : static_cast<int64>(bbox.xMax - bbox.xMin));
		const int64 height = (empty ? 0 : static_cast<int64>(bbox.yMax - bbox.yMin));
		const int64 padding = (static_cast<int64>(bufferThickness) * 2);
		const int64 imageWidth = (width + padding);
		const int64 imageHeight = (height + padding);
		if ((Image::MaxWidth < imageWidth) || (Image::MaxHeight < imageHeight))
		{
			return none;
		}

		MSDFGlyph glyph;
		glyph.glyphIndex		= glyphIndex;
		glyph.bufferThickness	= static_cast<int16>(bufferThickness);
		glyph.ascender			= info.ascender;
		glyph.descender			= info.descender;

		// 空白や余白 0 で画素に満たない線も、字形番号と送りを保つ。
		if (empty || (imageWidth == 0) || (imageHeight == 0))
		{
			const auto& metrics = face->glyph->metrics;
			glyph.advance = ((readingDirection == ReadingDirection::TopToBottom) ? metrics.vertAdvance : metrics.horiAdvance) / 64.0f;
			return glyph;
		}

		const Vec2 offset{ (-bbox.xMin + bufferThickness), (-bbox.yMin + bufferThickness) };
		const msdfgen::Projection projection{ 1.0, msdfgen::Vector2{ offset.x, offset.y } };
		
		msdfgen::MSDFGeneratorConfig generatorConfig;
		generatorConfig.overlapSupport = false;
		generatorConfig.errorCorrection.mode = msdfgen::ErrorCorrectionConfig::EDGE_PRIORITY;
		generatorConfig.errorCorrection.distanceCheckMode = msdfgen::ErrorCorrectionConfig::ALWAYS_CHECK_DISTANCE;

		msdfgen::Bitmap<float, 4> bitmap{ static_cast<int32>(imageWidth), static_cast<int32>(imageHeight) };
		msdfgen::generateMTSDF(bitmap, shape, projection, 16.0, generatorConfig);

		glyph.width		= static_cast<float>(width);
		glyph.height	= static_cast<float>(height);

		if (readingDirection == ReadingDirection::TopToBottom)
		{
			SetVerticalGlyphMetrics(glyph, face->glyph->metrics);
		}
		else
		{
			glyph.left		= static_cast<float>(bbox.xMin);
			glyph.top		= static_cast<float>(bbox.yMax);
			glyph.advance	= (face->glyph->metrics.horiAdvance / 64.0f);
		}
		
		glyph.image			= ToImage(bitmap);
		return glyph;
	}
}
