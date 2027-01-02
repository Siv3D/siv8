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

# include <Siv3D/Image.hpp>
# include <Siv3D/ImageDraw.hpp>
# include <Siv3D/ShapeMask.hpp>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/Polygon.hpp>
# include <Siv3D/Shape2D.hpp>
# include <Siv3D/LineString.hpp>
# include "../ImagePixel/SolidColorWriter.hpp"
# include "../Geometry2D/EllipseGeometry.hpp"
# include "../Geometry2D/PolygonGeometry.hpp"
# include "../Geometry2D/RectCornerGeometry.hpp"
# include "../Geometry2D/CircularShapes.hpp"
# include "../Geometry2D/DoubleHeadedArrowGeometry.hpp"
# include "../Geometry2D/CircleArcArrowGeometry.hpp"
# include "../Geometry2D/BezierTessellation.hpp"
# include "../Renderer2D/RoundRectBalloon.hpp"
# include "ShapeExtensions.hpp"
# include <numeric>

namespace s3d
{
	namespace
	{
		struct ImageDrawView
		{
			Color* data = nullptr;
			int32 width = 0;
			int32 height = 0;
			size_t stride = 0;
		};

		struct SpanI
		{
			int32 x0 = 0;
			int32 x1 = 0; // exclusive
		};


		struct PolygonEdge
		{
			int32 y0 = 0;
			int32 y1 = 0; // exclusive
			double x = 0.0;
			double dx = 0.0;
		};

		template <class PointType>
		struct PolygonContourView
		{
			const PointType* points = nullptr;
			size_t count = 0;
		};

		struct BoundsD
		{
			double minX = std::numeric_limits<double>::infinity();
			double minY = std::numeric_limits<double>::infinity();
			double maxX = -std::numeric_limits<double>::infinity();
			double maxY = -std::numeric_limits<double>::infinity();

			void include(const Vec2& p) noexcept
			{
				minX = Min(minX, p.x);
				minY = Min(minY, p.y);
				maxX = Max(maxX, p.x);
				maxY = Max(maxY, p.y);
			}

			void includeCircle(const Vec2& center, double radius) noexcept
			{
				minX = Min(minX, center.x - radius);
				minY = Min(minY, center.y - radius);
				maxX = Max(maxX, center.x + radius);
				maxY = Max(maxY, center.y + radius);
			}

			[[nodiscard]]
			bool valid() const noexcept
			{
				return (minX <= maxX) && (minY <= maxY);
			}
		};

		struct OrientedRectBasis
		{
			Vec2 center;
			Vec2 dir;
			Vec2 normal;
			double halfLength = 0.0;
			double halfThickness = 0.0;
		};

		[[nodiscard]]
		ImageDrawView MakeImageDrawView(const MutableImageView image) noexcept
		{
			return { image.data(), image.width(), image.height(), (image.bytesPerRow() / sizeof(Color)) };
		}

		[[nodiscard]]
		ImagePixel::detail::DstAlphaMode ToDstAlphaMode(ImageDraw::DstAlpha dstAlpha) noexcept
		{
			return (dstAlpha == ImageDraw::DstAlpha::AssumeOpaque)
				? ImagePixel::detail::DstAlphaMode::AssumeOpaque
				: ImagePixel::detail::DstAlphaMode::UseStored;
		}

		[[nodiscard]]
		int32 ClampInt(int32 value, int32 minValue, int32 maxValue) noexcept
		{
			return Max(minValue, Min(value, maxValue));
		}

		[[nodiscard]]
		int32 FloorToInt(double x) noexcept
		{
			return static_cast<int32>(std::floor(x));
		}

		[[nodiscard]]
		int32 CeilToInt(double x) noexcept
		{
			return static_cast<int32>(std::ceil(x));
		}

		[[nodiscard]]
		uint8 ToCoverage(double value) noexcept
		{
			if (value <= 0.0)
			{
				return 0;
			}

			if (1.0 <= value)
			{
				return 255;
			}

			return static_cast<uint8>(value * 255.0 + 0.5);
		}

		[[nodiscard]]
		uint8 IntervalCoverage1D(double shapeMin, double shapeMax, int32 pixelIndex) noexcept
		{
			const double pixelMin = static_cast<double>(pixelIndex);
			const double pixelMax = pixelMin + 1.0;

			const double overlap = Min(shapeMax, pixelMax) - Max(shapeMin, pixelMin);

			return ToCoverage(overlap);
		}

		[[nodiscard]]
		bool ClipRectI(
			int32& x0,
			int32& y0,
			int32& x1,
			int32& y1,
			int32 width,
			int32 height) noexcept
		{
			x0 = ClampInt(x0, 0, width);
			y0 = ClampInt(y0, 0, height);
			x1 = ClampInt(x1, 0, width);
			y1 = ClampInt(y1, 0, height);

			return ((x0 < x1) && (y0 < y1));
		}

		void AddSpanClipped(
			std::vector<SpanI>& spans,
			int32 x0,
			int32 x1,
			int32 width)
		{
			if ((x1 <= 0) || (width <= x0))
			{
				return;
			}

			x0 = ClampInt(x0, 0, width);
			x1 = ClampInt(x1, 0, width);

			if (x0 < x1)
			{
				spans.push_back(SpanI{ x0, x1 });
			}
		}

		std::span<SpanI> SortAndMergeSpans(const std::span<SpanI> spans)
		{
			if (spans.empty())
			{
				return spans;
			}

			std::sort(spans.begin(), spans.end(), [](const SpanI& a, const SpanI& b)
				{
					return (a.x0 < b.x0) || ((a.x0 == b.x0) && (a.x1 < b.x1));
				});

			size_t writeIndex = 0;

			for (size_t readIndex = 1; readIndex < spans.size(); ++readIndex)
			{
				SpanI& current = spans[writeIndex];
				const SpanI& next = spans[readIndex];

				if (next.x0 <= current.x1)
				{
					current.x1 = Max(current.x1, next.x1);
				}
				else
				{
					++writeIndex;
					spans[writeIndex] = next;
				}
			}

			return spans.first(writeIndex + 1);
		}

		void SortAndMergeSpans(std::vector<SpanI>& spans)
		{
			spans.resize(SortAndMergeSpans(std::span<SpanI>{ spans }).size());
		}

		void WriteMergedSpans(
			const ImagePixel::detail::SolidColorWriter& writer,
			ImageDrawView view,
			int32 y,
			std::vector<SpanI>& spans)
		{
			if (spans.empty())
			{
				return;
			}

			SortAndMergeSpans(spans);

			Color* row = view.data + static_cast<size_t>(y) * view.stride;

			for (const SpanI& span : spans)
			{
				writer.write(
					row + static_cast<size_t>(span.x0),
					static_cast<size_t>(span.x1 - span.x0)
				);
			}

			spans.clear();
		}

		void WriteSpanHalfOpenClipped(
			const ImagePixel::detail::SolidColorWriter& writer,
			ImageDrawView view,
			int32 y,
			int32 x0,
			int32 x1)
		{
			if ((y < 0) || (view.height <= y) || (x1 <= 0) || (view.width <= x0))
			{
				return;
			}

			x0 = ClampInt(x0, 0, view.width);
			x1 = ClampInt(x1, 0, view.width);

			if (x0 >= x1)
			{
				return;
			}

			Color* dst = view.data
				+ static_cast<size_t>(y) * view.stride
				+ static_cast<size_t>(x0);

			writer.write(dst, static_cast<size_t>(x1 - x0));
		}

		void WriteSpanInclusiveClipped(
			const ImagePixel::detail::SolidColorWriter& writer,
			ImageDrawView view,
			int32 y,
			int32 x0,
			int32 x1)
		{
			if ((y < 0) || (view.height <= y) || (x1 < 0) || (view.width <= x0))
			{
				return;
			}

			x0 = ClampInt(x0, 0, view.width - 1);
			x1 = ClampInt(x1, 0, view.width - 1);

			if (x0 > x1)
			{
				return;
			}

			Color* dst = view.data
				+ static_cast<size_t>(y) * view.stride
				+ static_cast<size_t>(x0);

			writer.write(dst, static_cast<size_t>(x1 - x0 + 1));
		}

		void WriteCoverageSpan(
			const ImagePixel::detail::SolidColorWriter& writer,
			Color* dst,
			const uint8* coverage,
			size_t count)
		{
			if ((dst == nullptr) || (coverage == nullptr) || (count == 0))
			{
				return;
			}

			size_t i = 0;

			while (i < count)
			{
				while ((i < count) && (coverage[i] == 0))
				{
					++i;
				}

				if (i == count)
				{
					return;
				}

				const size_t runBegin = i;

				if (coverage[i] == 255)
				{
					do
					{
						++i;
					} while ((i < count) && (coverage[i] == 255));

					writer.write(dst + runBegin, i - runBegin);
				}
				else
				{
					do
					{
						++i;
					} while ((i < count) && (coverage[i] != 0) && (coverage[i] != 255));

					writer.writeWithCoverage(dst + runBegin, coverage + runBegin, i - runBegin);
				}
			}
		}

		void WriteCoverageRow(
			const ImagePixel::detail::SolidColorWriter& writer,
			Color* dstRow,
			int32 x0,
			const std::vector<uint8>& coverage)
		{
			if ((dstRow == nullptr) || coverage.empty())
			{
				return;
			}

			WriteCoverageSpan(
				writer,
				dstRow + static_cast<size_t>(x0),
				coverage.data(),
				coverage.size()
			);
		}

		void FillRectInteger(
			ImageDrawView view,
			const Rect& rect,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			int32 x0 = rect.x;
			int32 y0 = rect.y;
			int32 x1 = rect.x + rect.w;
			int32 y1 = rect.y + rect.h;

			if (!ClipRectI(x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			const size_t width = static_cast<size_t>(x1 - x0);
			const size_t height = static_cast<size_t>(y1 - y0);

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			writer.writeRows(
				view.data + (static_cast<size_t>(y0) * view.stride) + static_cast<size_t>(x0),
				width,
				height,
				view.stride
			);
		}

		void FillRectFloat(
			ImageDrawView view,
			const RectF& rect,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			const double left = rect.x;
			const double top = rect.y;
			const double right = rect.x + rect.w;
			const double bottom = rect.y + rect.h;

			if (!(left < right) || !(top < bottom))
			{
				return;
			}

			int32 x0 = FloorToInt(left);
			int32 y0 = FloorToInt(top);
			int32 x1 = CeilToInt(right);
			int32 y1 = CeilToInt(bottom);

			if (!ClipRectI(x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			const size_t rowLength = static_cast<size_t>(x1 - x0);

			std::vector<uint8> xCoverage(rowLength);
			std::vector<uint8> rowCoverage(rowLength);

			bool xAllFull = true;

			for (size_t i = 0; i < rowLength; ++i)
			{
				const int32 x = x0 + static_cast<int32>(i);
				xCoverage[i] = IntervalCoverage1D(left, right, x);
				xAllFull &= (xCoverage[i] == 255);
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			for (int32 y = y0; y < y1; ++y)
			{
				const uint8 yCoverage = IntervalCoverage1D(top, bottom, y);

				if (yCoverage == 0)
				{
					continue;
				}

				Color* dstRow = view.data
					+ (static_cast<size_t>(y) * view.stride)
					+ static_cast<size_t>(x0);

				if ((yCoverage == 255) && xAllFull)
				{
					writer.write(dstRow, rowLength);
					continue;
				}

				if (yCoverage == 255)
				{
					WriteCoverageSpan(writer, dstRow, xCoverage.data(), rowLength);
				}
				else
				{
					for (size_t i = 0; i < rowLength; ++i)
					{
						rowCoverage[i] = ImagePixel::detail::Div255Round8(
							static_cast<uint32>(xCoverage[i]) * static_cast<uint32>(yCoverage)
						);
					}

					WriteCoverageSpan(writer, dstRow, rowCoverage.data(), rowLength);
				}
			}
		}

		void FillRectClipped(
			const ImageDrawView view,
			int32 x0,
			int32 y0,
			int32 x1,
			int32 y1,
			const ImagePixel::detail::SolidColorWriter& writer)
		{
			if (!ClipRectI(x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			writer.writeRows(
				view.data
				+ static_cast<size_t>(y0) * view.stride
				+ static_cast<size_t>(x0),
				static_cast<size_t>(x1 - x0),
				static_cast<size_t>(y1 - y0),
				view.stride
			);
		}

		void FillRectFrameInteger(
			const ImageDrawView view,
			const Rect& rect,
			const int32 innerThickness,
			const int32 outerThickness,
			const ImagePixel::BlendMode blendMode,
			const ImageDraw::DstAlpha dstAlpha,
			const Color color)
		{
			if ((innerThickness < 0) || (outerThickness < 0))
			{
				return;
			}

			if ((rect.w <= 0) || (rect.h <= 0))
			{
				return;
			}

			if ((innerThickness == 0) && (outerThickness == 0))
			{
				return;
			}

			const int32 outerLeft = rect.x - outerThickness;
			const int32 outerTop = rect.y - outerThickness;
			const int32 outerRight = rect.x + rect.w + outerThickness;
			const int32 outerBottom = rect.y + rect.h + outerThickness;

			if ((outerLeft >= outerRight) || (outerTop >= outerBottom))
			{
				return;
			}

			const int32 innerLeft = rect.x + innerThickness;
			const int32 innerTop = rect.y + innerThickness;
			const int32 innerRight = rect.x + rect.w - innerThickness;
			const int32 innerBottom = rect.y + rect.h - innerThickness;

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			// inner が消滅する場合は outer 全体を塗ります。
			if ((innerLeft >= innerRight) || (innerTop >= innerBottom))
			{
				FillRectClipped(view, outerLeft, outerTop, outerRight, outerBottom, writer);
				return;
			}

			// frame = outer - inner
			// 4 つの矩形は互いに pixel 単位で重ならないように分解します。

			// Top
			FillRectClipped(
				view,
				outerLeft,
				outerTop,
				outerRight,
				innerTop,
				writer
			);

			// Bottom
			FillRectClipped(
				view,
				outerLeft,
				innerBottom,
				outerRight,
				outerBottom,
				writer
			);

			// Left
			FillRectClipped(
				view,
				outerLeft,
				innerTop,
				innerLeft,
				innerBottom,
				writer
			);

			// Right
			FillRectClipped(
				view,
				innerRight,
				innerTop,
				outerRight,
				innerBottom,
				writer
			);
		}

		void FillRectFrameFloat(
			const ImageDrawView view,
			const RectF& rect,
			const double innerThickness,
			const double outerThickness,
			const ImagePixel::BlendMode blendMode,
			const ImageDraw::DstAlpha dstAlpha,
			const Color color)
		{
			if (!(0.0 <= innerThickness) || !(0.0 <= outerThickness))
			{
				return;
			}

			if (!(0.0 < rect.w) || !(0.0 < rect.h))
			{
				return;
			}

			if ((innerThickness == 0.0) && (outerThickness == 0.0))
			{
				return;
			}

			const double outerLeft = rect.x - outerThickness;
			const double outerTop = rect.y - outerThickness;
			const double outerRight = rect.x + rect.w + outerThickness;
			const double outerBottom = rect.y + rect.h + outerThickness;

			if (!(outerLeft < outerRight) || !(outerTop < outerBottom))
			{
				return;
			}

			const double innerLeft = rect.x + innerThickness;
			const double innerTop = rect.y + innerThickness;
			const double innerRight = rect.x + rect.w - innerThickness;
			const double innerBottom = rect.y + rect.h - innerThickness;

			const bool hasInner =
				(innerLeft < innerRight)
				&& (innerTop < innerBottom);

			// inner が消滅する場合は outer 全体を通常の RectF fill として描画します。
			if (!hasInner)
			{
				FillRectFloat(
					view,
					RectF{
						outerLeft,
						outerTop,
						outerRight - outerLeft,
						outerBottom - outerTop
					},
					blendMode,
					dstAlpha,
					color
				);

				return;
			}

			int32 x0 = FloorToInt(outerLeft);
			int32 y0 = FloorToInt(outerTop);
			int32 x1 = CeilToInt(outerRight);
			int32 y1 = CeilToInt(outerBottom);

			if (!ClipRectI(x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			const size_t rowLength = static_cast<size_t>(x1 - x0);

			std::vector<uint8> outerX(rowLength);
			std::vector<uint8> innerX(rowLength);
			std::vector<uint8> coverage(rowLength);

			for (size_t i = 0; i < rowLength; ++i)
			{
				const int32 x = x0 + static_cast<int32>(i);

				outerX[i] = IntervalCoverage1D(outerLeft, outerRight, x);
				innerX[i] = IntervalCoverage1D(innerLeft, innerRight, x);
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			for (int32 y = y0; y < y1; ++y)
			{
				const uint8 outerY = IntervalCoverage1D(outerTop, outerBottom, y);

				if (outerY == 0)
				{
					continue;
				}

				const uint8 innerY = IntervalCoverage1D(innerTop, innerBottom, y);

				for (size_t i = 0; i < rowLength; ++i)
				{
					const uint8 outerCoverage = ImagePixel::detail::Div255Round8(
						static_cast<uint32>(outerX[i]) * static_cast<uint32>(outerY)
					);

					const uint8 innerCoverage = ImagePixel::detail::Div255Round8(
						static_cast<uint32>(innerX[i]) * static_cast<uint32>(innerY)
					);

					coverage[i] = static_cast<uint8>(
						(innerCoverage < outerCoverage) ? (outerCoverage - innerCoverage) : 0
						);
				}

				Color* dstRow = view.data
					+ static_cast<size_t>(y) * view.stride
					+ static_cast<size_t>(x0);

				WriteCoverageSpan(writer, dstRow, coverage.data(), rowLength);
			}
		}

		void FillCircleNoAAFast(
			ImageDrawView view,
			const Circle& circle,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			const int32 cx = static_cast<int32>(std::floor(circle.x + 0.5));
			const int32 cy = static_cast<int32>(std::floor(circle.y + 0.5));
			const int32 radius = static_cast<int32>(std::floor(circle.r + 0.5));

			if (radius <= 0)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			int32 err = 0;
			int32 dx = radius;
			int32 dy = 0;
			int32 plus = 1;
			int32 minus = (radius << 1) - 1;

			const bool fullyInside =
				(radius <= cx)
				&& (cx < view.width - radius)
				&& (radius <= cy)
				&& (cy < view.height - radius);

			auto writeSpan = [&](int32 y, int32 x0, int32 x1)
				{
					if (fullyInside)
					{
						Color* dst = view.data
							+ static_cast<size_t>(y) * view.stride
							+ static_cast<size_t>(x0);

						writer.write(dst, static_cast<size_t>(x1 - x0 + 1));
					}
					else
					{
						WriteSpanInclusiveClipped(writer, view, y, x0, x1);
					}
				};

			while (dx >= dy)
			{
				const int32 y11 = cy - dy;
				const int32 y12 = cy + dy;
				const int32 y21 = cy - dx;
				const int32 y22 = cy + dx;

				const int32 x11 = cx - dx;
				const int32 x12 = cx + dx;
				const int32 x21 = cx - dy;
				const int32 x22 = cx + dy;

				writeSpan(y11, x11, x12);

				if (y12 != y11)
				{
					writeSpan(y12, x11, x12);
				}

				++dy;
				err += plus;
				plus += 2;

				const int32 mask = (err <= 0) - 1;

				err -= minus & mask;
				dx += mask;
				minus -= mask & 2;

				// Emit the outer rows only when their widest span is known.
				if ((mask != 0) && (y21 != y11))
				{
					writeSpan(y21, x21, x22);

					if (y22 != y21)
					{
						writeSpan(y22, x21, x22);
					}
				}
			}
		}

		[[nodiscard]]
		uint8 CoverageFromSignedDistance(double signedDistance) noexcept
		{
			return ToCoverage(0.5 - signedDistance);
		}

		[[nodiscard]]
		double CircleSignedDistance(
			double pixelCenterX,
			double pixelCenterY,
			double centerX,
			double centerY,
			double radius) noexcept
		{
			const double dx = pixelCenterX - centerX;
			const double dy = pixelCenterY - centerY;

			return (std::sqrt(dx * dx + dy * dy) - radius);
		}

		bool GetCircleSpanAtY(
			const Vec2& center,
			double radius,
			int32 y,
			int32& outX0,
			int32& outX1) noexcept
		{
			if (!(0.0 < radius))
			{
				return false;
			}

			const double py = static_cast<double>(y) + 0.5;
			const double dy = py - center.y;
			const double dy2 = dy * dy;
			const double r2 = radius * radius;

			if (r2 <= dy2)
			{
				return false;
			}

			const double dx = std::sqrt(r2 - dy2);

			outX0 = CeilToInt(center.x - dx - 0.5);
			outX1 = FloorToInt(center.x + dx - 0.5) + 1;

			return (outX0 < outX1);
		}

		void FillRoundDiskNoAA(
			ImageDrawView view,
			const Circle& circle,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			const int32 y0 = ClampInt(CeilToInt(circle.y - circle.r - 0.5), 0, view.height);
			const int32 y1 = ClampInt(FloorToInt(circle.y + circle.r - 0.5) + 1, 0, view.height);
			for (int32 y = y0; y < y1; ++y)
			{
				int32 x0 = 0;
				int32 x1 = 0;
				if (GetCircleSpanAtY(circle.center, circle.r, y, x0, x1))
				{
					WriteSpanHalfOpenClipped(writer, view, y, x0, x1);
				}
			}
		}

		[[nodiscard]]
		uint8 CircleCoverageAt(
			double pixelCenterX,
			double pixelCenterY,
			double centerX,
			double centerY,
			double radius) noexcept
		{
			return CoverageFromSignedDistance(
				CircleSignedDistance(pixelCenterX, pixelCenterY, centerX, centerY, radius)
			);
		}

		[[nodiscard]]
		double EllipseSignedDistance(
			double pixelCenterX,
			double pixelCenterY,
			double centerX,
			double centerY,
			double radiusX,
			double radiusY) noexcept
		{
			const Vec2 query{ Abs(pixelCenterX - centerX), Abs(pixelCenterY - centerY) };
			const Vec2 axes{ radiusX, radiusY };
			const Vec2 closest = detail::ClosestPointOnEllipseBoundaryInFirstQuadrant(query, axes);
			const double distance = (query - closest).length();
			return ((query / axes).lengthSq() <= 1.0) ? -distance : distance;
		}

		[[nodiscard]]
		uint8 EllipseCoverageAt(
			double pixelCenterX,
			double pixelCenterY,
			double centerX,
			double centerY,
			double radiusX,
			double radiusY) noexcept
		{
			return CoverageFromSignedDistance(
				EllipseSignedDistance(pixelCenterX, pixelCenterY, centerX, centerY, radiusX, radiusY)
			);
		}

		void WriteCircleCoverageSpan(
			const ImagePixel::detail::SolidColorWriter& writer,
			Color* dstRow,
			int32 x0,
			int32 x1,
			int32 y,
			double centerX,
			double centerY,
			double radius,
			std::vector<uint8>& coverageBuffer)
		{
			if (x0 >= x1)
			{
				return;
			}

			const size_t count = static_cast<size_t>(x1 - x0);
			coverageBuffer.resize(count);

			const double py = static_cast<double>(y) + 0.5;

			for (size_t i = 0; i < count; ++i)
			{
				const double px = static_cast<double>(x0) + static_cast<double>(i) + 0.5;
				coverageBuffer[i] = CircleCoverageAt(px, py, centerX, centerY, radius);
			}

			WriteCoverageRow(writer, dstRow, x0, coverageBuffer);
		}

		void FillCircleAA(
			ImageDrawView view,
			const Circle& circle,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			const double cx = circle.x;
			const double cy = circle.y;
			const double r = circle.r;

			if (!(0.0 < r))
			{
				return;
			}

			const double outerR = r + 0.5;
			const double outerR2 = outerR * outerR;
			const double innerR = Max(0.0, r - 0.5);
			const double innerR2 = innerR * innerR;

			int32 y0 = FloorToInt(cy - outerR - 0.5);
			int32 y1 = CeilToInt(cy + outerR - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			std::vector<uint8> coverageBuffer;

			for (int32 y = y0; y < y1; ++y)
			{
				const double py = static_cast<double>(y) + 0.5;
				const double dy = py - cy;
				const double dy2 = dy * dy;

				if (outerR2 <= dy2)
				{
					continue;
				}

				const double outerDx = std::sqrt(outerR2 - dy2);

				int32 xOuter0 = CeilToInt(cx - outerDx - 0.5);
				int32 xOuter1 = FloorToInt(cx + outerDx - 0.5) + 1;

				xOuter0 = ClampInt(xOuter0, 0, view.width);
				xOuter1 = ClampInt(xOuter1, 0, view.width);

				if (xOuter0 >= xOuter1)
				{
					continue;
				}

				int32 xFull0 = xOuter1;
				int32 xFull1 = xOuter0;

				if ((0.0 < innerR) && (dy2 < innerR2))
				{
					const double innerDx = std::sqrt(innerR2 - dy2);

					xFull0 = CeilToInt(cx - innerDx - 0.5);
					xFull1 = FloorToInt(cx + innerDx - 0.5) + 1;

					xFull0 = ClampInt(xFull0, xOuter0, xOuter1);
					xFull1 = ClampInt(xFull1, xOuter0, xOuter1);
				}

				Color* dstRow = view.data + static_cast<size_t>(y) * view.stride;

				if (xFull0 < xFull1)
				{
					WriteCircleCoverageSpan(writer, dstRow, xOuter0, xFull0, y, cx, cy, r, coverageBuffer);

					writer.write(
						dstRow + static_cast<size_t>(xFull0),
						static_cast<size_t>(xFull1 - xFull0)
					);

					WriteCircleCoverageSpan(writer, dstRow, xFull1, xOuter1, y, cx, cy, r, coverageBuffer);
				}
				else
				{
					WriteCircleCoverageSpan(writer, dstRow, xOuter0, xOuter1, y, cx, cy, r, coverageBuffer);
				}
			}
		}

		void FillCircleFrameNoAA(
			ImageDrawView view,
			const Circle& circle,
			double innerThickness,
			double outerThickness,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			if (!(0.0 <= innerThickness) || !(0.0 <= outerThickness))
			{
				return;
			}

			if (!(0.0 < circle.r))
			{
				return;
			}

			if ((innerThickness == 0.0) && (outerThickness == 0.0))
			{
				return;
			}

			const double outerR = circle.r + outerThickness;

			if (!(0.0 < outerR))
			{
				return;
			}

			const double innerR = circle.r - innerThickness;

			if (!(0.0 < innerR))
			{
				FillCircleNoAAFast(view, Circle{ circle.x, circle.y, outerR }, blendMode, dstAlpha, color);
				return;
			}

			int32 y0 = FloorToInt(circle.y - outerR - 0.5);
			int32 y1 = CeilToInt(circle.y + outerR - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			const Vec2 center{ circle.x, circle.y };

			for (int32 y = y0; y < y1; ++y)
			{
				int32 outerX0 = 0;
				int32 outerX1 = 0;

				if (!GetCircleSpanAtY(center, outerR, y, outerX0, outerX1))
				{
					continue;
				}

				outerX0 = ClampInt(outerX0, 0, view.width);
				outerX1 = ClampInt(outerX1, 0, view.width);

				if (outerX0 >= outerX1)
				{
					continue;
				}

				int32 innerX0 = 0;
				int32 innerX1 = 0;

				Color* row = view.data + static_cast<size_t>(y) * view.stride;

				if (!GetCircleSpanAtY(center, innerR, y, innerX0, innerX1))
				{
					writer.write(
						row + static_cast<size_t>(outerX0),
						static_cast<size_t>(outerX1 - outerX0)
					);

					continue;
				}

				innerX0 = ClampInt(innerX0, outerX0, outerX1);
				innerX1 = ClampInt(innerX1, outerX0, outerX1);

				if (outerX0 < innerX0)
				{
					writer.write(
						row + static_cast<size_t>(outerX0),
						static_cast<size_t>(innerX0 - outerX0)
					);
				}

				if (innerX1 < outerX1)
				{
					writer.write(
						row + static_cast<size_t>(innerX1),
						static_cast<size_t>(outerX1 - innerX1)
					);
				}
			}
		}

		void FillCircleFrameAA(
			ImageDrawView view,
			const Circle& circle,
			double innerThickness,
			double outerThickness,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			if (!(0.0 <= innerThickness) || !(0.0 <= outerThickness))
			{
				return;
			}

			if (!(0.0 < circle.r))
			{
				return;
			}

			if ((innerThickness == 0.0) && (outerThickness == 0.0))
			{
				return;
			}

			const double outerR = circle.r + outerThickness;

			if (!(0.0 < outerR))
			{
				return;
			}

			const double innerR = circle.r - innerThickness;

			if (!(0.0 < innerR))
			{
				FillCircleAA(view, Circle{ circle.x, circle.y, outerR }, blendMode, dstAlpha, color);
				return;
			}

			const double supportR = outerR + 0.5;
			const double holeR = innerR - 0.5;
			const double fullOuterR = outerR - 0.5;
			const double innerSupportR = innerR + 0.5;
			// On tiny frames, splitting the row costs more than evaluating its few pixels.
			const bool splitSpans = (8.0 < outerR);
			const bool hasSolidBand = (innerSupportR < fullOuterR);
			const Vec2 center = circle.center;

			int32 y0 = FloorToInt(circle.y - supportR - 0.5);
			int32 y1 = CeilToInt(circle.y + supportR - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			std::vector<uint8> coverage;

			for (int32 y = y0; y < y1; ++y)
			{
				int32 x0 = 0;
				int32 x1 = 0;

				if (!GetCircleSpanAtY(center, supportR, y, x0, x1))
				{
					continue;
				}

				x0 = ClampInt(x0, 0, view.width);
				x1 = ClampInt(x1, 0, view.width);

				if (x0 >= x1)
				{
					continue;
				}

				Color* row = view.data + static_cast<size_t>(y) * view.stride;
				const double dy = (y + 0.5 - circle.y);
				const double dySq = (dy * dy);
				const auto writeCoverage = [&](const int32 begin, const int32 end)
				{
					if (begin >= end) return;
					const size_t count = static_cast<size_t>(end - begin);
					coverage.resize(count);
					for (size_t i = 0; i < count; ++i)
					{
						const double dx = (static_cast<double>(begin) + static_cast<double>(i) + 0.5 - circle.x);
						const double distance = std::sqrt(dx * dx + dySq);
						// Keep the independent byte rounding of the two edge coverages.
						const uint8 outerCoverage = CoverageFromSignedDistance(distance - outerR);
						const uint8 innerCoverage = CoverageFromSignedDistance(distance - innerR);
						coverage[i] = static_cast<uint8>((innerCoverage < outerCoverage) ? (outerCoverage - innerCoverage) : 0);
					}
					WriteCoverageRow(writer, row, begin, coverage);
				};
				if (!splitSpans)
				{
					writeCoverage(x0, x1);
					continue;
				}

				int32 hole0 = x1, hole1 = x1;
				if (GetCircleSpanAtY(center, holeR, y, hole0, hole1))
				{
					hole0 = ClampInt(hole0, x0, x1);
					hole1 = ClampInt(hole1, x0, x1);
				}
				else
				{
					hole0 = hole1 = x1;
				}
				if ((hole0 == x0) && (hole1 == x1))
				{
					continue;
				}

				const auto writeOutsideHole = [&](const int32 begin, const int32 end)
				{
					writeCoverage(begin, ClampInt(hole0, begin, end));
					writeCoverage(ClampInt(hole1, begin, end), end);
				};
				const auto writeFull = [&](const int32 begin, const int32 end)
				{
					if (begin < end) writer.write(row + begin, static_cast<size_t>(end - begin));
				};

				int32 full0 = 0, full1 = 0;
				if (hasSolidBand && GetCircleSpanAtY(center, fullOuterR, y, full0, full1))
				{
					full0 = ClampInt(full0, x0, x1);
					full1 = ClampInt(full1, x0, x1);
					int32 inner0 = full1, inner1 = full1;
					if (GetCircleSpanAtY(center, innerSupportR, y, inner0, inner1))
					{
						inner0 = ClampInt(inner0, full0, full1);
						inner1 = ClampInt(inner1, full0, full1);
					}
					else
					{
						inner0 = inner1 = full1;
					}
					// Only the two one-pixel radial edge bands need distance evaluation.
					writeCoverage(x0, full0);
					writeFull(full0, inner0);
					writeOutsideHole(inner0, inner1);
					writeFull(inner1, full1);
					writeCoverage(full1, x1);
				}
				else
				{
					// Thin frames can have overlapping inner and outer AA bands.
					writeOutsideHole(x0, x1);
				}
			}
		}

		[[nodiscard]]
		bool HasNonZeroSweep(double angle) noexcept
		{
			return ((angle < 0.0) || (0.0 < angle));
		}

		[[nodiscard]]
		bool IsFullCircleSweep(double angle) noexcept
		{
			constexpr double TwoPi = 6.28318530717958647692;

			return (TwoPi <= std::abs(angle));
		}

		struct CircleSectorData
		{
			Vec2 startDir{ 1.0, 0.0 };
			Vec2 endDir{ 1.0, 0.0 };
			double sweep = 0.0;
			bool full = false;
		};

		[[nodiscard]]
		Vec2 DirectionFromSiv3DAngle(double angle) noexcept
		{
			// Siv3D image-space angle: 0 points upward, positive angles rotate clockwise.
			return Vec2{ std::sin(angle), -std::cos(angle) };
		}

		[[nodiscard]]
		CircleSectorData MakeCircleSectorData(double startAngle, double angle) noexcept
		{
			CircleSectorData sector;
			sector.full = IsFullCircleSweep(angle);
			sector.sweep = sector.full ? 6.28318530717958647692 : std::abs(angle);

			const double clockwiseStart = (0.0 <= angle) ? startAngle : (startAngle + angle);
			const double clockwiseEnd = clockwiseStart + sector.sweep;

			sector.startDir = DirectionFromSiv3DAngle(clockwiseStart);
			sector.endDir = DirectionFromSiv3DAngle(clockwiseEnd);

			return sector;
		}

		[[nodiscard]]
		double Cross(const Vec2& a, const Vec2& b) noexcept
		{
			return (a.x * b.y - a.y * b.x);
		}

		[[nodiscard]]
		bool VectorInSector(const Vec2& v, const CircleSectorData& sector) noexcept
		{
			if (sector.full)
			{
				return true;
			}

			if ((v.x == 0.0) && (v.y == 0.0))
			{
				return true;
			}

			const double c0 = Cross(sector.startDir, v);
			const double c1 = Cross(v, sector.endDir);

			constexpr double Pi = 3.14159265358979323846;

			if (sector.sweep <= Pi)
			{
				return ((0.0 <= c0) && (0.0 <= c1));
			}
			else
			{
				return ((0.0 <= c0) || (0.0 <= c1));
			}
		}

		void IncludeCircleSectorPoint(
			BoundsD& bounds,
			const Circle& circle,
			const Vec2& direction,
			double radius) noexcept
		{
			bounds.include(Vec2{
				circle.x + direction.x * radius,
				circle.y + direction.y * radius
				});
		}

		void IncludeCircleSectorOuterBounds(
			BoundsD& bounds,
			const Circle& circle,
			const CircleSectorData& sector,
			double radius) noexcept
		{
			IncludeCircleSectorPoint(bounds, circle, sector.startDir, radius);
			IncludeCircleSectorPoint(bounds, circle, sector.endDir, radius);

			const Vec2 CardinalDirections[4] = {
				Vec2{ 0.0, -1.0 },
				Vec2{ 1.0, 0.0 },
				Vec2{ 0.0, 1.0 },
				Vec2{ -1.0, 0.0 }
			};

			for (const Vec2& direction : CardinalDirections)
			{
				if (VectorInSector(direction, sector))
				{
					IncludeCircleSectorPoint(bounds, circle, direction, radius);
				}
			}
		}

		[[nodiscard]]
		bool ClipBoundsToImage(
			const BoundsD& bounds,
			int32& x0,
			int32& y0,
			int32& x1,
			int32& y1,
			int32 width,
			int32 height) noexcept
		{
			if (!bounds.valid())
			{
				return false;
			}

			// Conservative pixel coverage bounds for a shape-space AABB.
			x0 = FloorToInt(bounds.minX - 1.0);
			y0 = FloorToInt(bounds.minY - 1.0);
			x1 = CeilToInt(bounds.maxX) + 1;
			y1 = CeilToInt(bounds.maxY) + 1;

			return ClipRectI(x0, y0, x1, y1, width, height);
		}

		[[nodiscard]]
		bool GetCirclePieCoverageBounds(
			const Circle& circle,
			const CircleSectorData& sector,
			int32& x0,
			int32& y0,
			int32& x1,
			int32& y1,
			int32 width,
			int32 height) noexcept
		{
			BoundsD bounds;
			bounds.include(Vec2{ circle.x, circle.y });
			IncludeCircleSectorOuterBounds(bounds, circle, sector, circle.r);

			return ClipBoundsToImage(bounds, x0, y0, x1, y1, width, height);
		}

		[[nodiscard]]
		double DistanceSqToSegment(
			double px,
			double py,
			double ax,
			double ay,
			double bx,
			double by) noexcept
		{
			const double vx = bx - ax;
			const double vy = by - ay;
			const double wx = px - ax;
			const double wy = py - ay;
			const double len2 = vx * vx + vy * vy;

			if (len2 == 0.0)
			{
				return (wx * wx + wy * wy);
			}

			double t = (wx * vx + wy * vy) / len2;
			t = Min(1.0, Max(0.0, t));

			const double dx = px - (ax + vx * t);
			const double dy = py - (ay + vy * t);

			return (dx * dx + dy * dy);
		}

		[[nodiscard]]
		bool NearRadialCut(
			double px,
			double py,
			const Circle& circle,
			const CircleSectorData& sector,
			double innerRadius,
			double outerRadius,
			double threshold) noexcept
		{
			if (sector.full)
			{
				return false;
			}

			const double segmentStartRadius = Max(0.0, innerRadius);

			const double sx0 = circle.x + sector.startDir.x * segmentStartRadius;
			const double sy0 = circle.y + sector.startDir.y * segmentStartRadius;
			const double sx1 = circle.x + sector.startDir.x * outerRadius;
			const double sy1 = circle.y + sector.startDir.y * outerRadius;

			const double thresholdSq = threshold * threshold;

			if (DistanceSqToSegment(px, py, sx0, sy0, sx1, sy1) <= thresholdSq)
			{
				return true;
			}

			const double ex0 = circle.x + sector.endDir.x * segmentStartRadius;
			const double ey0 = circle.y + sector.endDir.y * segmentStartRadius;
			const double ex1 = circle.x + sector.endDir.x * outerRadius;
			const double ey1 = circle.y + sector.endDir.y * outerRadius;

			return (DistanceSqToSegment(px, py, ex0, ey0, ex1, ey1) <= thresholdSq);
		}

		[[nodiscard]]
		bool PointInCirclePie(
			double px,
			double py,
			const Circle& circle,
			const CircleSectorData& sector) noexcept
		{
			const double dx = px - circle.x;
			const double dy = py - circle.y;

			if ((circle.r * circle.r) < (dx * dx + dy * dy))
			{
				return false;
			}

			return VectorInSector(Vec2{ dx, dy }, sector);
		}

		uint8 CirclePieCoverageBySupersampling(
			int32 x,
			int32 y,
			const Circle& circle,
			const CircleSectorData& sector,
			int32 sampleCount) noexcept
		{
			uint32 covered = 0;
			const uint32 total = static_cast<uint32>(sampleCount * sampleCount);
			const double invSamples = (1.0 / static_cast<double>(sampleCount));

			for (int32 sy = 0; sy < sampleCount; ++sy)
			{
				const double py = static_cast<double>(y) + (static_cast<double>(sy) + 0.5) * invSamples;

				for (int32 sx = 0; sx < sampleCount; ++sx)
				{
					const double px = static_cast<double>(x) + (static_cast<double>(sx) + 0.5) * invSamples;

					covered += PointInCirclePie(px, py, circle, sector);
				}
			}

			return static_cast<uint8>((covered * 255 + (total / 2)) / total);
		}

		uint8 CirclePieCoverageAt(
			int32 x,
			int32 y,
			const Circle& circle,
			const CircleSectorData& sector,
			int32 sampleCount) noexcept
		{
			const double px = static_cast<double>(x) + 0.5;
			const double py = static_cast<double>(y) + 0.5;
			const double dx = px - circle.x;
			const double dy = py - circle.y;
			const double d2 = dx * dx + dy * dy;

			constexpr double PixelHalfDiagonal = 0.70710678118654752440;

			const double outerSafeR = circle.r + PixelHalfDiagonal;

			if ((outerSafeR * outerSafeR) < d2)
			{
				return 0;
			}

			const double innerSafeR = Max(0.0, circle.r - PixelHalfDiagonal);
			const bool nearOuterCircle = ((innerSafeR * innerSafeR) <= d2);
			const bool nearRadialCut = NearRadialCut(px, py, circle, sector, 0.0, circle.r, PixelHalfDiagonal);

			if ((sampleCount <= 1) || (!nearOuterCircle && !nearRadialCut))
			{
				return PointInCirclePie(px, py, circle, sector) ? 255 : 0;
			}

			return CirclePieCoverageBySupersampling(x, y, circle, sector, sampleCount);
		}

		void FillCirclePieByCoverage(
			ImageDrawView view,
			const Circle& circle,
			double startAngle,
			double angle,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color,
			int32 sampleCount)
		{
			if (!(0.0 < circle.r) || !HasNonZeroSweep(angle))
			{
				return;
			}

			const CircleSectorData sector = MakeCircleSectorData(startAngle, angle);

			int32 x0 = 0;
			int32 y0 = 0;
			int32 x1 = 0;
			int32 y1 = 0;

			if (!GetCirclePieCoverageBounds(circle, sector, x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			const size_t rowLength = static_cast<size_t>(x1 - x0);
			std::vector<uint8> coverage(rowLength);

			for (int32 y = y0; y < y1; ++y)
			{
				for (size_t i = 0; i < rowLength; ++i)
				{
					coverage[i] = CirclePieCoverageAt(
						x0 + static_cast<int32>(i),
						y,
						circle,
						sector,
						sampleCount
					);
				}

				Color* row = view.data + static_cast<size_t>(y) * view.stride;
				WriteCoverageRow(writer, row, x0, coverage);
			}
		}

		[[nodiscard]]
		bool GetEllipseSpanAtY(
			double centerX,
			double centerY,
			double radiusX,
			double radiusY,
			int32 y,
			int32& outX0,
			int32& outX1) noexcept
		{
			if (!(0.0 < radiusX) || !(0.0 < radiusY))
			{
				return false;
			}

			const double py = static_cast<double>(y) + 0.5;
			const double ny = (py - centerY) / radiusY;
			const double yy = ny * ny;

			if (1.0 <= yy)
			{
				return false;
			}

			const double dx = radiusX * std::sqrt(1.0 - yy);

			outX0 = CeilToInt(centerX - dx - 0.5);
			outX1 = FloorToInt(centerX + dx - 0.5) + 1;

			return (outX0 < outX1);
		}

		void FillEllipseNoAA(
			ImageDrawView view,
			const Ellipse& ellipse,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			if (!(0.0 < ellipse.a) || !(0.0 < ellipse.b))
			{
				return;
			}

			int32 y0 = FloorToInt(ellipse.y - ellipse.b - 0.5);
			int32 y1 = CeilToInt(ellipse.y + ellipse.b - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			for (int32 y = y0; y < y1; ++y)
			{
				int32 x0 = 0;
				int32 x1 = 0;

				if (!GetEllipseSpanAtY(ellipse.x, ellipse.y, ellipse.a, ellipse.b, y, x0, x1))
				{
					continue;
				}

				x0 = ClampInt(x0, 0, view.width);
				x1 = ClampInt(x1, 0, view.width);

				if (x0 >= x1)
				{
					continue;
				}

				writer.write(
					view.data
					+ static_cast<size_t>(y) * view.stride
					+ static_cast<size_t>(x0),
					static_cast<size_t>(x1 - x0)
				);
			}
		}

		void FillEllipseAA(
			ImageDrawView view,
			const Ellipse& ellipse,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color)
		{
			if (!(0.0 < ellipse.a) || !(0.0 < ellipse.b))
			{
				return;
			}

			int32 y0 = FloorToInt(ellipse.y - ellipse.b - 1.0);
			int32 y1 = CeilToInt(ellipse.y + ellipse.b + 1.0);

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			const int32 x0 = ClampInt(FloorToInt(ellipse.x - ellipse.a - 1.0), 0, view.width);
			const int32 x1 = ClampInt(CeilToInt(ellipse.x + ellipse.a + 1.0), 0, view.width);
			if (x0 >= x1)
			{
				return;
			}

			// The normalized radius is 1/min(a,b)-Lipschitz. Beyond these
			// thresholds the distance coverage is provably zero or full.
			const double band = 0.5 / Min(ellipse.a, ellipse.b);
			const double inner = Max(0.0, 1.0 - band);
			const double innerSq = inner * inner;
			const double outerSq = (1.0 + band) * (1.0 + band);
			const size_t count = static_cast<size_t>(x1 - x0);
			std::vector<uint8> coverage(count);
			for (int32 y = y0; y < y1; ++y)
			{
				const double py = static_cast<double>(y) + 0.5;
				const double ny = (py - ellipse.y) / ellipse.b;
				const double nySq = ny * ny;
				for (size_t i = 0; i < count; ++i)
				{
					const double px = static_cast<double>(x0) + static_cast<double>(i) + 0.5;
					const double nx = (px - ellipse.x) / ellipse.a;
					const double normalizedSq = nx * nx + nySq;
					coverage[i] = (normalizedSq < innerSq) ? 255
						: (outerSq < normalizedSq) ? 0
						: EllipseCoverageAt(px, py, ellipse.x, ellipse.y, ellipse.a, ellipse.b);
				}

				Color* row = view.data + static_cast<size_t>(y) * view.stride;

				WriteCoverageRow(writer, row, x0, coverage);
			}
		}

		template <bool Rotated = false>
		void FillEllipseFrameByDistance(const ImageDrawView view, const Ellipse& ellipse,
			const double innerThickness, const double outerThickness, const ImagePixel::BlendMode blendMode,
			const ImageDraw::DstAlpha dstAlpha, const Color color, const bool antialiased, const double rotation = 0.0)
		{
			if (!(0.0 <= innerThickness) || !(0.0 <= outerThickness) || !(0.0 < ellipse.a) || !(0.0 < ellipse.b)
				|| ((innerThickness == 0.0) && (outerThickness == 0.0))) return;
			const double minor = Min(ellipse.a, ellipse.b), major = Max(ellipse.a, ellipse.b);
			const bool hasInner = (innerThickness < minor);
			const double edge = (antialiased ? 0.5 : 0.0), support = (outerThickness + edge);
			const double c = (Rotated ? std::cos(rotation) : 1.0), s = (Rotated ? std::sin(rotation) : 0.0);
			const double w = (Rotated ? std::hypot(ellipse.a * c, ellipse.b * s) : ellipse.a) + support;
			const double h = (Rotated ? std::hypot(ellipse.a * s, ellipse.b * c) : ellipse.b) + support;
			BoundsD bounds; bounds.include({ellipse.x - w, ellipse.y - h}); bounds.include({ellipse.x + w, ellipse.y + h});
			int32 x0, y0, x1, y1;
			if (!ClipBoundsToImage(bounds, x0, y0, x1, y1, view.width, view.height)) return;

			// The ellipse is a linear image of the unit circle. For normalized radius rho,
			// min(a,b)*abs(rho-1) <= distance to the boundary <= max(a,b)*abs(rho-1).
			// Squared thresholds classify empty/solid pixels; only uncertain pixels solve
			// the exact closest-point problem. Strict bounds leave boundary ties to it.
			const auto square = [](double value) { return value * value; };
			const double emptyInner = square(Max(0.0, 1 - (innerThickness + edge) / minor));
			const double emptyOuter = square(1 + (outerThickness + edge) / minor);
			const double solidInsideMin = square(hasInner ? Max(0.0, 1 + (edge - innerThickness) / major) : 0.0);
			const double solidInsideMax = square(Max(0.0, Min(1.0, 1 + (outerThickness - edge) / minor)));
			const double solidOutsideMin = square(hasInner ? Max(1.0, 1 + (edge - innerThickness) / minor) : 1.0);
			const double solidOutsideMax = square(Max(0.0, 1 + (outerThickness - edge) / major));
			const ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			std::vector<uint8> coverage(static_cast<size_t>(x1 - x0));
			for (int32 y = y0; y < y1; ++y)
			{
				for (int32 x = x0; x < x1; ++x)
				{
					const double dx = (x + 0.5 - ellipse.x), dy = (y + 0.5 - ellipse.y);
					const double px = (Rotated ? c * dx + s * dy : dx), py = (Rotated ? -s * dx + c * dy : dy);
					const double rhoSq = square(px / ellipse.a) + square(py / ellipse.b);
					uint8& value = coverage[x - x0];
					if ((emptyOuter < rhoSq) || (hasInner && (rhoSq < emptyInner))) value = 0;
					else if (((solidInsideMin < rhoSq) && (rhoSq < solidInsideMax))
						|| ((solidOutsideMin < rhoSq) && (rhoSq < solidOutsideMax))) value = 255;
					else
					{
						const double sd = EllipseSignedDistance(px, py, 0, 0, ellipse.a, ellipse.b);
						if (antialiased)
						{
							const uint8 outer = CoverageFromSignedDistance(sd - outerThickness);
							const uint8 inner = (hasInner ? CoverageFromSignedDistance(sd + innerThickness) : 0);
							value = (outer - Min(outer, inner));
						}
						else value = ((sd <= outerThickness) && (!hasInner || (-innerThickness <= sd))) ? 255 : 0;
					}
				}
				WriteCoverageRow(writer, view.data + static_cast<size_t>(y) * view.stride, x0, coverage);
			}
		}

		struct RoundRectDistanceParams
		{
			double centerX = 0.0;
			double centerY = 0.0;
			double halfW = 0.0;
			double halfH = 0.0;
			double radius = 0.0;
		};

		[[nodiscard]]
		RoundRectDistanceParams MakeRoundRectDistanceParams(const RoundRect& roundRect) noexcept
		{
			const double halfW = (roundRect.w * 0.5);
			const double halfH = (roundRect.h * 0.5);
			const double radius = Max(0.0, Min(roundRect.r, Min(halfW, halfH)));

			return RoundRectDistanceParams{
				roundRect.x + halfW,
				roundRect.y + halfH,
				halfW,
				halfH,
				radius
			};
		}

		[[nodiscard]]
		double RoundRectSignedDistance(
			double px,
			double py,
			const RoundRectDistanceParams& params) noexcept
		{
			const double innerHalfW = params.halfW - params.radius;
			const double innerHalfH = params.halfH - params.radius;

			const double qx = std::abs(px - params.centerX) - innerHalfW;
			const double qy = std::abs(py - params.centerY) - innerHalfH;

			const double outsideX = Max(qx, 0.0);
			const double outsideY = Max(qy, 0.0);

			if ((outsideX == 0.0) && (outsideY == 0.0))
			{
				return Max(qx, qy) - params.radius;
			}

			return std::sqrt(outsideX * outsideX + outsideY * outsideY) - params.radius;
		}

		[[nodiscard]]
		uint8 RoundRectCoverageAt(
			double px,
			double py,
			const RoundRectDistanceParams& params) noexcept
		{
			return CoverageFromSignedDistance(
				RoundRectSignedDistance(px, py, params)
			);
		}

		[[nodiscard]]
		bool GetRoundRectSpanAtY(
			const RoundRectDistanceParams& params,
			double py,
			double signedDistanceLimit,
			int32& outX0,
			int32& outX1) noexcept
		{
			const double dy = std::abs(py - params.centerY);
			if (params.halfH + signedDistanceLimit < dy)
			{
				return false;
			}

			const double innerHalfW = params.halfW - params.radius;
			const double innerHalfH = params.halfH - params.radius;
			const double qy = dy - innerHalfH;

			double halfX = 0.0;

			if (qy <= 0.0)
			{
				halfX = params.halfW + signedDistanceLimit;
			}
			else
			{
				const double r = params.radius + signedDistanceLimit;

				if ((r < 0.0) || (r < qy))
				{
					return false;
				}

				const double dx = std::sqrt(Max(0.0, r * r - qy * qy));
				halfX = innerHalfW + dx;
			}

			if (!(0.0 <= halfX))
			{
				return false;
			}

			outX0 = CeilToInt(params.centerX - halfX - 0.5);
			outX1 = FloorToInt(params.centerX + halfX - 0.5) + 1;

			return (outX0 < outX1);
		}

		void ClipSpanToWidth(
			int32& x0,
			int32& x1,
			int32 width) noexcept
		{
			x0 = ClampInt(x0, 0, width);
			x1 = ClampInt(x1, 0, width);
		}

		void WriteRoundRectFillCoverageSpan(
			const ImagePixel::detail::SolidColorWriter& writer,
			Color* row,
			int32 x0,
			int32 x1,
			double py,
			const RoundRectDistanceParams& params,
			std::vector<uint8>& coverage)
		{
			if (x0 >= x1)
			{
				return;
			}

			const size_t count = static_cast<size_t>(x1 - x0);
			coverage.resize(count);

			double px = static_cast<double>(x0) + 0.5;

			for (size_t i = 0; i < count; ++i)
			{
				coverage[i] = RoundRectCoverageAt(px, py, params);
				px += 1.0;
			}

			WriteCoverageRow(writer, row, x0, coverage);
		}

		void WriteRoundRectFrameCoverageSpan(
			const ImagePixel::detail::SolidColorWriter& writer,
			Color* row,
			int32 x0,
			int32 x1,
			double py,
			const RoundRectDistanceParams& params,
			double innerThickness,
			double outerThickness,
			bool hasInner,
			std::vector<uint8>& coverage)
		{
			if (x0 >= x1)
			{
				return;
			}

			const size_t count = static_cast<size_t>(x1 - x0);
			coverage.resize(count);

			double px = static_cast<double>(x0) + 0.5;

			for (size_t i = 0; i < count; ++i)
			{
				const double sd = RoundRectSignedDistance(px, py, params);
				const uint8 outerCoverage = CoverageFromSignedDistance(sd - outerThickness);
				const uint8 innerCoverage = hasInner
					? CoverageFromSignedDistance(sd + innerThickness)
					: 0;

				coverage[i] = static_cast<uint8>(
					(innerCoverage < outerCoverage) ? (outerCoverage - innerCoverage) : 0
					);

				px += 1.0;
			}

			WriteCoverageRow(writer, row, x0, coverage);
		}

		void WriteRoundRectFrameRangeAA(
			const ImagePixel::detail::SolidColorWriter& writer,
			Color* row,
			int32 x0,
			int32 x1,
			double py,
			const RoundRectDistanceParams& params,
			double innerThickness,
			double outerThickness,
			bool hasInner,
			std::vector<uint8>& coverage)
		{
			if (x0 >= x1)
			{
				return;
			}

			int32 fullOuterX0 = 0;
			int32 fullOuterX1 = 0;
			const bool hasFullOuter = GetRoundRectSpanAtY(
				params,
				py,
				outerThickness - 0.5,
				fullOuterX0,
				fullOuterX1
			);

			if (hasFullOuter)
			{
				fullOuterX0 = ClampInt(fullOuterX0, x0, x1);
				fullOuterX1 = ClampInt(fullOuterX1, x0, x1);
			}

			int32 innerPartialX0 = 0;
			int32 innerPartialX1 = 0;
			const bool hasInnerPartial = hasInner
				&& GetRoundRectSpanAtY(
					params,
					py,
					-innerThickness + 0.5,
					innerPartialX0,
					innerPartialX1
				);

			if (hasInnerPartial)
			{
				innerPartialX0 = ClampInt(innerPartialX0, x0, x1);
				innerPartialX1 = ClampInt(innerPartialX1, x0, x1);
			}

			int32 innerZeroX0 = 0;
			int32 innerZeroX1 = 0;
			const bool hasInnerZero = hasInner
				&& GetRoundRectSpanAtY(
					params,
					py,
					-innerThickness - 0.5,
					innerZeroX0,
					innerZeroX1
				);

			if (hasInnerZero)
			{
				innerZeroX0 = ClampInt(innerZeroX0, x0, x1);
				innerZeroX1 = ClampInt(innerZeroX1, x0, x1);
			}

			SpanI fullSpans[2];
			size_t fullSpanCount = 0;

			if (hasFullOuter && (fullOuterX0 < fullOuterX1))
			{
				if (hasInnerPartial && (innerPartialX0 < innerPartialX1))
				{
					const int32 leftX1 = Min(fullOuterX1, innerPartialX0);

					if (fullOuterX0 < leftX1)
					{
						fullSpans[fullSpanCount++] = SpanI{ fullOuterX0, leftX1 };
					}

					const int32 rightX0 = Max(fullOuterX0, innerPartialX1);

					if (rightX0 < fullOuterX1)
					{
						fullSpans[fullSpanCount++] = SpanI{ rightX0, fullOuterX1 };
					}
				}
				else
				{
					fullSpans[fullSpanCount++] = SpanI{ fullOuterX0, fullOuterX1 };
				}
			}

			int32 cursor = x0;

			while (cursor < x1)
			{
				int32 next = x1;

				auto updateNext = [&](const int32 boundary)
					{
						if ((cursor < boundary) && (boundary < next))
						{
							next = boundary;
						}
					};

				if (hasInnerZero && (innerZeroX0 < innerZeroX1))
				{
					updateNext(innerZeroX0);
					updateNext(innerZeroX1);
				}

				for (size_t i = 0; i < fullSpanCount; ++i)
				{
					updateNext(fullSpans[i].x0);
					updateNext(fullSpans[i].x1);
				}

				const bool inInnerZero = hasInnerZero
					&& (innerZeroX0 <= cursor)
					&& (cursor < innerZeroX1);

				bool inFullSpan = false;

				for (size_t i = 0; i < fullSpanCount; ++i)
				{
					inFullSpan |= (fullSpans[i].x0 <= cursor)
						&& (cursor < fullSpans[i].x1);
				}

				if (!inInnerZero)
				{
					if (inFullSpan)
					{
						writer.write(
							row + static_cast<size_t>(cursor),
							static_cast<size_t>(next - cursor)
						);
					}
					else
					{
						WriteRoundRectFrameCoverageSpan(
							writer,
							row,
							cursor,
							next,
							py,
							params,
							innerThickness,
							outerThickness,
							hasInner,
							coverage
						);
					}
				}

				cursor = next;
			}
		}

		void FillRoundRectByDistance(
			ImageDrawView view,
			const RoundRect& roundRect,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color,
			bool antialiased)
		{
			if (!(0.0 < roundRect.w) || !(0.0 < roundRect.h))
			{
				return;
			}

			const RoundRectDistanceParams params = MakeRoundRectDistanceParams(roundRect);

			if ((params.radius == 0.0) && antialiased)
			{
				FillRectFloat(
					view,
					RectF{ roundRect.x, roundRect.y, roundRect.w, roundRect.h },
					blendMode,
					dstAlpha,
					color
				);

				return;
			}

			const double support = antialiased ? 0.5 : 0.0;

			int32 y0 = FloorToInt(roundRect.y - support - 0.5);
			int32 y1 = CeilToInt(roundRect.y + roundRect.h + support - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			std::vector<uint8> coverage;

			for (int32 y = y0; y < y1; ++y)
			{
				const double py = static_cast<double>(y) + 0.5;

				if (antialiased)
				{
					int32 supportX0 = 0;
					int32 supportX1 = 0;

					if (!GetRoundRectSpanAtY(params, py, 0.5, supportX0, supportX1))
					{
						continue;
					}

					ClipSpanToWidth(supportX0, supportX1, view.width);

					if (supportX0 >= supportX1)
					{
						continue;
					}

					int32 fullX0 = supportX1;
					int32 fullX1 = supportX0;

					if (GetRoundRectSpanAtY(params, py, -0.5, fullX0, fullX1))
					{
						fullX0 = ClampInt(fullX0, supportX0, supportX1);
						fullX1 = ClampInt(fullX1, supportX0, supportX1);
					}
					else
					{
						fullX0 = fullX1 = supportX1;
					}

					Color* row = view.data + static_cast<size_t>(y) * view.stride;

					if (supportX0 < fullX0)
					{
						WriteRoundRectFillCoverageSpan(
							writer,
							row,
							supportX0,
							fullX0,
							py,
							params,
							coverage
						);
					}

					if (fullX0 < fullX1)
					{
						writer.write(
							row + static_cast<size_t>(fullX0),
							static_cast<size_t>(fullX1 - fullX0)
						);
					}

					if (fullX1 < supportX1)
					{
						WriteRoundRectFillCoverageSpan(
							writer,
							row,
							fullX1,
							supportX1,
							py,
							params,
							coverage
						);
					}
				}
				else
				{
					int32 x0 = 0;
					int32 x1 = 0;

					if (!GetRoundRectSpanAtY(params, py, 0.0, x0, x1))
					{
						continue;
					}

					ClipSpanToWidth(x0, x1, view.width);

					if (x0 >= x1)
					{
						continue;
					}

					Color* row = view.data + static_cast<size_t>(y) * view.stride;
					writer.write(
						row + static_cast<size_t>(x0),
						static_cast<size_t>(x1 - x0)
					);
				}
			}
		}

		void FillRoundRectFrameByDistance(
			ImageDrawView view,
			const RoundRect& roundRect,
			double innerThickness,
			double outerThickness,
			ImagePixel::BlendMode blendMode,
			ImageDraw::DstAlpha dstAlpha,
			Color color,
			bool antialiased)
		{
			if (!(0.0 <= innerThickness) || !(0.0 <= outerThickness))
			{
				return;
			}

			if (!(0.0 < roundRect.w) || !(0.0 < roundRect.h))
			{
				return;
			}

			if ((innerThickness == 0.0) && (outerThickness == 0.0))
			{
				return;
			}

			const RoundRectDistanceParams params = MakeRoundRectDistanceParams(roundRect);

			if ((params.radius == 0.0) && antialiased)
			{
				FillRectFrameFloat(
					view,
					RectF{ roundRect.x, roundRect.y, roundRect.w, roundRect.h },
					innerThickness,
					outerThickness,
					blendMode,
					dstAlpha,
					color
				);

				return;
			}

			const bool hasInner = (innerThickness < Min(params.halfW, params.halfH));
			const double support = outerThickness + (antialiased ? 0.5 : 0.0);

			int32 y0 = FloorToInt(roundRect.y - support - 0.5);
			int32 y1 = CeilToInt(roundRect.y + roundRect.h + support - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			std::vector<uint8> coverage;

			for (int32 y = y0; y < y1; ++y)
			{
				const double py = static_cast<double>(y) + 0.5;

				int32 outerX0 = 0;
				int32 outerX1 = 0;

				if (!GetRoundRectSpanAtY(
					params,
					py,
					outerThickness + (antialiased ? 0.5 : 0.0),
					outerX0,
					outerX1))
				{
					continue;
				}

				ClipSpanToWidth(outerX0, outerX1, view.width);

				if (outerX0 >= outerX1)
				{
					continue;
				}

				Color* row = view.data + static_cast<size_t>(y) * view.stride;

				int32 innerZeroX0 = outerX1;
				int32 innerZeroX1 = outerX0;
				bool hasInnerZero = false;

				if (hasInner)
				{
					const double innerZeroLimit = antialiased
						? (-innerThickness - 0.5)
						: (-innerThickness);

					if (GetRoundRectSpanAtY(params, py, innerZeroLimit, innerZeroX0, innerZeroX1))
					{
						innerZeroX0 = ClampInt(innerZeroX0, outerX0, outerX1);
						innerZeroX1 = ClampInt(innerZeroX1, outerX0, outerX1);
						hasInnerZero = (innerZeroX0 < innerZeroX1);
					}
				}

				if (antialiased)
				{
					WriteRoundRectFrameRangeAA(
						writer,
						row,
						outerX0,
						outerX1,
						py,
						params,
						innerThickness,
						outerThickness,
						hasInner,
						coverage
					);
				}
				else
				{
					if (hasInnerZero)
					{
						if (outerX0 < innerZeroX0)
						{
							writer.write(
								row + static_cast<size_t>(outerX0),
								static_cast<size_t>(innerZeroX0 - outerX0)
							);
						}

						if (innerZeroX1 < outerX1)
						{
							writer.write(
								row + static_cast<size_t>(innerZeroX1),
								static_cast<size_t>(outerX1 - innerZeroX1)
							);
						}
					}
					else
					{
						writer.write(
							row + static_cast<size_t>(outerX0),
							static_cast<size_t>(outerX1 - outerX0)
						);
					}
				}
			}
		}


		template <class PointType>
		bool GetConvexPolygonSpanAtY(
			const PointType* points,
			size_t count,
			int32 y,
			int32& outX0,
			int32& outX1) noexcept
		{
			if (count < 3)
			{
				return false;
			}

			const double scanY = static_cast<double>(y) + 0.5;

			double intersections[16];
			size_t intersectionCount = 0;

			for (size_t i = 0; i < count; ++i)
			{
				const PointType& p0 = points[i];
				const PointType& p1 = points[(i + 1) % count];

				const double yA = p0.y;
				const double yB = p1.y;

				if (yA == yB)
				{
					continue;
				}

				const bool crosses =
					((yA <= scanY) && (scanY < yB))
					|| ((yB <= scanY) && (scanY < yA));

				if (!crosses)
				{
					continue;
				}

				const double t = (scanY - yA) / (yB - yA);
				const double x = p0.x + (p1.x - p0.x) * t;

				if (intersectionCount < 16)
				{
					intersections[intersectionCount++] = x;
				}
			}

			if (intersectionCount < 2)
			{
				return false;
			}

			std::sort(intersections, intersections + intersectionCount);

			const double xA = intersections[0];
			const double xB = intersections[intersectionCount - 1];

			outX0 = CeilToInt(xA - 0.5);
			outX1 = CeilToInt(xB - 0.5);

			return (outX0 < outX1);
		}

		template <class PointType>
		void FillConvexPolygonNoAA(
			ImageDrawView view,
			const PointType* points,
			size_t count,
			const ImagePixel::detail::SolidColorWriter& writer)
		{
			if ((count < 3) || (view.data == nullptr))
			{
				return;
			}

			double minY = points[0].y;
			double maxY = points[0].y;

			for (size_t i = 1; i < count; ++i)
			{
				minY = Min(minY, points[i].y);
				maxY = Max(maxY, points[i].y);
			}

			int32 y0 = FloorToInt(minY - 0.5);
			int32 y1 = CeilToInt(maxY - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			for (int32 y = y0; y < y1; ++y)
			{
				int32 x0 = 0;
				int32 x1 = 0;

				if (!GetConvexPolygonSpanAtY(points, count, y, x0, x1))
				{
					continue;
				}

				WriteSpanHalfOpenClipped(writer, view, y, x0, x1);
			}
		}

		void MakeOrientedRectPoints(
			const OrientedRectBasis& basis,
			double expandLength,
			double expandThickness,
			Vec2 out[4]) noexcept
		{
			const double hl = basis.halfLength + expandLength;
			const double ht = basis.halfThickness + expandThickness;

			const Vec2 a{
				basis.dir.x * hl,
				basis.dir.y * hl
			};

			const Vec2 b{
				basis.normal.x * ht,
				basis.normal.y * ht
			};

			out[0] = Vec2{ basis.center.x + a.x + b.x, basis.center.y + a.y + b.y };
			out[1] = Vec2{ basis.center.x - a.x + b.x, basis.center.y - a.y + b.y };
			out[2] = Vec2{ basis.center.x - a.x - b.x, basis.center.y - a.y - b.y };
			out[3] = Vec2{ basis.center.x + a.x - b.x, basis.center.y + a.y - b.y };
		}

		void IncludeOrientedRectBounds(
			BoundsD& bounds,
			const OrientedRectBasis& basis,
			double expandLength,
			double expandThickness) noexcept
		{
			Vec2 points[4];
			MakeOrientedRectPoints(basis, expandLength, expandThickness, points);

			for (const Vec2& p : points)
			{
				bounds.include(p);
			}
		}

		bool GetOrientedRectSupportSpanAtY(
			const OrientedRectBasis& basis,
			int32 y,
			int32& outX0,
			int32& outX1) noexcept
		{
			Vec2 points[4];
			MakeOrientedRectPoints(basis, 0.5, 0.5, points);

			return GetConvexPolygonSpanAtY(points, 4, y, outX0, outX1);
		}

		bool GetOrientedRectFillSpanAtY(
			const OrientedRectBasis& basis,
			int32 y,
			int32& outX0,
			int32& outX1) noexcept
		{
			Vec2 points[4];
			MakeOrientedRectPoints(basis, 0.0, 0.0, points);

			return GetConvexPolygonSpanAtY(points, 4, y, outX0, outX1);
		}

		[[nodiscard]]
		double SignedDistanceToOrientedRect(
			Vec2 p,
			const OrientedRectBasis& basis) noexcept
		{
			const double vx = p.x - basis.center.x;
			const double vy = p.y - basis.center.y;

			const double localX = vx * basis.dir.x + vy * basis.dir.y;
			const double localY = vx * basis.normal.x + vy * basis.normal.y;

			const double qx = std::abs(localX) - basis.halfLength;
			const double qy = std::abs(localY) - basis.halfThickness;

			const double outsideX = Max(qx, 0.0);
			const double outsideY = Max(qy, 0.0);
			const double outsideDistance = std::sqrt(outsideX * outsideX + outsideY * outsideY);
			const double insideDistance = Min(Max(qx, qy), 0.0);

			return outsideDistance + insideDistance;
		}

		void MaxCoverage(uint8& dst, uint8 src) noexcept
		{
			if (dst < src)
			{
				dst = src;
			}
		}

		void AddOrientedRectCoverageToRange(
			const OrientedRectBasis& basis,
			int32 y,
			int32 x0,
			uint8* coverage,
			size_t count)
		{
			if ((coverage == nullptr) || (count == 0))
			{
				return;
			}

			const double py = static_cast<double>(y) + 0.5;

			for (size_t i = 0; i < count; ++i)
			{
				const double px = static_cast<double>(x0) + static_cast<double>(i) + 0.5;

				const double sd = SignedDistanceToOrientedRect(
					Vec2{ px, py },
					basis
				);

				const uint8 c = ToCoverage(0.5 - sd);

				MaxCoverage(coverage[i], c);
			}
		}

		void AddOrientedRectCoverageToRange(
			const OrientedRectBasis& basis,
			int32 y,
			int32 x0,
			std::vector<uint8>& coverage)
		{
			AddOrientedRectCoverageToRange(
				basis,
				y,
				x0,
				coverage.data(),
				coverage.size()
			);
		}

		void AddCircleCoverageToRange(
			const Vec2& center,
			double radius,
			int32 y,
			int32 x0,
			uint8* coverage,
			size_t count)
		{
			if ((coverage == nullptr) || (count == 0))
			{
				return;
			}

			const double py = static_cast<double>(y) + 0.5;

			for (size_t i = 0; i < count; ++i)
			{
				const double px = static_cast<double>(x0) + static_cast<double>(i) + 0.5;
				const uint8 c = CircleCoverageAt(px, py, center.x, center.y, radius);

				MaxCoverage(coverage[i], c);
			}
		}

		void AddCircleCoverageToRange(
			const Vec2& center,
			double radius,
			int32 y,
			int32 x0,
			std::vector<uint8>& coverage)
		{
			AddCircleCoverageToRange(
				center,
				radius,
				y,
				x0,
				coverage.data(),
				coverage.size()
			);
		}

		[[nodiscard]]
		LineCap ZeroLengthLineCap(const LineCap startCap, const LineCap endCap) noexcept
		{
			if ((startCap == LineCap::Square) || (endCap == LineCap::Square)) return LineCap::Square;
			if ((startCap == LineCap::Round) || (endCap == LineCap::Round)) return LineCap::Round;
			return LineCap::Flat;
		}

		void ClipSpanAtLineEnd(const Vec2& point, const Vec2& outward, const int32 y, int32& x0, int32& x1) noexcept
		{
			const double dy = (y + 0.5 - point.y);
			if (0.0 < outward.x)
			{
				// Use the same half-open boundary as the line body.
				const double end = std::ceil(point.x - outward.y * dy / outward.x - 0.5);
				x1 = static_cast<int32>(Clamp(end, static_cast<double>(x0), static_cast<double>(x1)));
			}
			else if (outward.x < 0.0)
			{
				const double begin = std::ceil(point.x - outward.y * dy / outward.x - 0.5);
				x0 = static_cast<int32>(Clamp(begin, static_cast<double>(x0), static_cast<double>(x1)));
			}
			else if ((0.0 < outward.y) ? (0.0 <= dy) : (dy < 0.0))
			{
				x1 = x0;
			}
		}

		void LimitCoverageAtLineEnd(const Vec2& point, const Vec2& outward,
			const int32 y, const int32 x0, std::vector<uint8>& coverage)
		{
			const double dy = (y + 0.5 - point.y);
			for (size_t i = 0; i < coverage.size(); ++i)
			{
				const double dx = (x0 + static_cast<double>(i) + 0.5 - point.x);
				coverage[i] = Min(coverage[i], CoverageFromSignedDistance(dx * outward.x + dy * outward.y));
			}
		}

		void DrawLineNoAA(
			ImageDrawView view,
			const Vec2& from,
			const Vec2& to,
			double thickness,
			Color color,
			ImagePixel::BlendMode blendMode,
			LineCap startCap,
			LineCap endCap,
			ImageDraw::DstAlpha dstAlpha)
		{
			if (!(0.0 < thickness))
			{
				return;
			}

			const double dx = to.x - from.x;
			const double dy = to.y - from.y;
			const double length = std::sqrt(dx * dx + dy * dy);
			const double half = thickness * 0.5;

			if (!(0.0 < length))
			{
				const LineCap lineCap = ZeroLengthLineCap(startCap, endCap);
				if (lineCap == LineCap::Round)
				{
					const Circle circle{ from.x, from.y, half };
					FillRoundDiskNoAA(view, circle, blendMode, dstAlpha, color);
				}
				else if (lineCap == LineCap::Square)
				{
					const Vec2 quad[4] =
					{
						Vec2{ from.x - half, from.y - half },
						Vec2{ from.x + half, from.y - half },
						Vec2{ from.x + half, from.y + half },
						Vec2{ from.x - half, from.y + half },
					};

					ImagePixel::detail::SolidColorWriter writer{
						blendMode,
						color,
						ToDstAlphaMode(dstAlpha)
					};

					FillConvexPolygonNoAA(view, quad, 4, writer);
				}

				return;
			}

			const double ux = dx / length;
			const double uy = dy / length;
			const bool clipRound = (length < half)
				&& (((startCap == LineCap::Round) && (endCap == LineCap::Flat))
					|| ((startCap == LineCap::Flat) && (endCap == LineCap::Round)));
			const Vec2 clipPoint = (startCap == LineCap::Flat) ? from : to;
			const Vec2 clipNormal = (startCap == LineCap::Flat) ? Vec2{ -ux, -uy } : Vec2{ ux, uy };


			const double nx = -uy;
			const double ny = ux;

			Vec2 body0 = from;
			Vec2 body1 = to;

			if (startCap == LineCap::Square)
			{
				body0.x -= ux * half;
				body0.y -= uy * half;
			}
			if (endCap == LineCap::Square)
			{
				body1.x += ux * half;
				body1.y += uy * half;
			}

			const Vec2 quad[4] =
			{
				Vec2{ body0.x + nx * half, body0.y + ny * half },
				Vec2{ body0.x - nx * half, body0.y - ny * half },
				Vec2{ body1.x - nx * half, body1.y - ny * half },
				Vec2{ body1.x + nx * half, body1.y + ny * half },
			};

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			if ((startCap != LineCap::Round) && (endCap != LineCap::Round))
			{
				FillConvexPolygonNoAA(view, quad, 4, writer);
				return;
			}

			double minY = quad[0].y;
			double maxY = quad[0].y;

			for (size_t i = 1; i < 4; ++i)
			{
				minY = Min(minY, quad[i].y);
				maxY = Max(maxY, quad[i].y);
			}

			if (startCap == LineCap::Round)
			{
				minY = Min(minY, from.y - half);
				maxY = Max(maxY, from.y + half);
			}
			if (endCap == LineCap::Round)
			{
				minY = Min(minY, to.y - half);
				maxY = Max(maxY, to.y + half);
			}

			int32 y0 = FloorToInt(minY - 0.5);
			int32 y1 = CeilToInt(maxY - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			std::vector<SpanI> spans;
			spans.reserve(3);

			for (int32 y = y0; y < y1; ++y)
			{
				spans.clear();

				int32 x0 = 0;
				int32 x1 = 0;

				if (GetConvexPolygonSpanAtY(quad, 4, y, x0, x1))
				{
					AddSpanClipped(spans, x0, x1, view.width);
				}

				if ((startCap == LineCap::Round) && GetCircleSpanAtY(from, half, y, x0, x1))
				{
					if (clipRound) ClipSpanAtLineEnd(clipPoint, clipNormal, y, x0, x1);
					AddSpanClipped(spans, x0, x1, view.width);
				}

				if ((endCap == LineCap::Round) && GetCircleSpanAtY(to, half, y, x0, x1))
				{
					if (clipRound) ClipSpanAtLineEnd(clipPoint, clipNormal, y, x0, x1);
					AddSpanClipped(spans, x0, x1, view.width);
				}

				WriteMergedSpans(writer, view, y, spans);
			}
		}

		void DrawLineAA(
			ImageDrawView view,
			const Vec2& from,
			const Vec2& to,
			double thickness,
			Color color,
			ImagePixel::BlendMode blendMode,
			LineCap startCap,
			LineCap endCap,
			ImageDraw::DstAlpha dstAlpha)
		{
			if (!(0.0 < thickness))
			{
				return;
			}

			const double dx = to.x - from.x;
			const double dy = to.y - from.y;
			const double length = std::sqrt(dx * dx + dy * dy);
			const double half = thickness * 0.5;

			if (!(0.0 < length))
			{
				const LineCap lineCap = ZeroLengthLineCap(startCap, endCap);
				if (lineCap == LineCap::Flat)
				{
					return;
				}

				if (lineCap == LineCap::Round)
				{
					const Circle circle{ from.x, from.y, half };
					FillCircleAA(view, circle, blendMode, dstAlpha, color);
					return;
				}

				const OrientedRectBasis squareBasis{
					from,
					Vec2{ 1.0, 0.0 },
					Vec2{ 0.0, 1.0 },
					half,
					half
				};

				BoundsD bounds;
				IncludeOrientedRectBounds(bounds, squareBasis, 0.5, 0.5);

				int32 y0 = FloorToInt(bounds.minY - 0.5);
				int32 y1 = CeilToInt(bounds.maxY - 0.5) + 1;

				y0 = ClampInt(y0, 0, view.height);
				y1 = ClampInt(y1, 0, view.height);

				if (y0 >= y1)
				{
					return;
				}

				ImagePixel::detail::SolidColorWriter writer{
					blendMode,
					color,
					ToDstAlphaMode(dstAlpha)
				};

				std::vector<SpanI> supportSpans;
				std::vector<uint8> coverage;

				for (int32 y = y0; y < y1; ++y)
				{
					supportSpans.clear();

					int32 x0 = 0;
					int32 x1 = 0;

					if (GetOrientedRectSupportSpanAtY(squareBasis, y, x0, x1))
					{
						AddSpanClipped(supportSpans, x0, x1, view.width);
					}

					SortAndMergeSpans(supportSpans);

					Color* row = view.data + static_cast<size_t>(y) * view.stride;

					for (const SpanI& span : supportSpans)
					{
						const size_t count = static_cast<size_t>(span.x1 - span.x0);

						coverage.assign(count, 0);
						AddOrientedRectCoverageToRange(squareBasis, y, span.x0, coverage);

						WriteCoverageRow(writer, row, span.x0, coverage);
					}
				}

				return;
			}

			const double ux = dx / length;
			const double uy = dy / length;
			const bool clipRound = (length < (half + 0.5))
				&& (((startCap == LineCap::Round) && (endCap == LineCap::Flat))
					|| ((startCap == LineCap::Flat) && (endCap == LineCap::Round)));
			const Vec2 clipPoint = (startCap == LineCap::Flat) ? from : to;
			const Vec2 clipNormal = (startCap == LineCap::Flat) ? Vec2{ -ux, -uy } : Vec2{ ux, uy };


			const Vec2 dir{ ux, uy };
			const Vec2 normal{ -uy, ux };

			double halfLength = length * 0.5;
			Vec2 bodyCenter{ (from.x + to.x) * 0.5, (from.y + to.y) * 0.5 };
			const bool squareStart = (startCap == LineCap::Square);
			const bool squareEnd = (endCap == LineCap::Square);
			if (squareStart && squareEnd)
			{
				halfLength += half;
			}
			else if (squareStart || squareEnd)
			{
				halfLength += half * 0.5;
				bodyCenter += dir * (squareStart ? (-half * 0.5) : (half * 0.5));
			}

			const OrientedRectBasis body{
				bodyCenter,
				dir,
				normal,
				halfLength,
				half
			};

			BoundsD bounds;
			IncludeOrientedRectBounds(bounds, body, 0.5, 0.5);

			if (startCap == LineCap::Round) bounds.includeCircle(from, half + 0.5);
			if (endCap == LineCap::Round) bounds.includeCircle(to, half + 0.5);

			if (!bounds.valid())
			{
				return;
			}

			int32 y0 = FloorToInt(bounds.minY - 0.5);
			int32 y1 = CeilToInt(bounds.maxY - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			std::vector<SpanI> supportSpans;
			supportSpans.reserve(3);

			std::vector<uint8> coverage;

			for (int32 y = y0; y < y1; ++y)
			{
				supportSpans.clear();

				int32 x0 = 0;
				int32 x1 = 0;

				if (GetOrientedRectSupportSpanAtY(body, y, x0, x1))
				{
					AddSpanClipped(supportSpans, x0, x1, view.width);
				}

				if ((startCap == LineCap::Round) && GetCircleSpanAtY(from, half + 0.5, y, x0, x1))
				{
					AddSpanClipped(supportSpans, x0, x1, view.width);
				}
				if ((endCap == LineCap::Round) && GetCircleSpanAtY(to, half + 0.5, y, x0, x1))
				{
					AddSpanClipped(supportSpans, x0, x1, view.width);
				}

				if (supportSpans.empty())
				{
					continue;
				}

				SortAndMergeSpans(supportSpans);

				Color* row = view.data + static_cast<size_t>(y) * view.stride;

				for (const SpanI& span : supportSpans)
				{
					const size_t count = static_cast<size_t>(span.x1 - span.x0);

					coverage.assign(count, 0);

					AddOrientedRectCoverageToRange(body, y, span.x0, coverage);

					if (startCap == LineCap::Round) AddCircleCoverageToRange(from, half, y, span.x0, coverage);
					if (endCap == LineCap::Round) AddCircleCoverageToRange(to, half, y, span.x0, coverage);
					if (clipRound) LimitCoverageAtLineEnd(clipPoint, clipNormal, y, span.x0, coverage);

					WriteCoverageRow(writer, row, span.x0, coverage);
				}
			}
		}

		enum class StrokePrimitiveType : uint8
		{
			BodyRect,
			RoundDisk,
		};

		struct StrokePrimitive
		{
			StrokePrimitiveType type = StrokePrimitiveType::BodyRect;
			OrientedRectBasis rect;
			Vec2 center{ 0.0, 0.0 };
			double radius = 0.0;
			int32 y0 = 0;
			int32 y1 = 0; // exclusive
		};

		struct StrokeRowEvent
		{
			int32 y = 0;
			size_t primitiveIndex = 0;
			bool enter = true;
		};

		struct StrokeRowSpan
		{
			SpanI span;
			size_t primitiveIndex = 0;
		};

		[[nodiscard]]
		bool IsSamePoint(const Vec2& a, const Vec2& b) noexcept
		{
			return (a.x == b.x) && (a.y == b.y);
		}

		void AddStrokePrimitiveWithBounds(
			ImageDrawView view,
			std::vector<StrokePrimitive>& primitives,
			StrokePrimitive primitive,
			const BoundsD& bounds)
		{
			if (!bounds.valid() || (bounds.maxX < 0.0) || (view.width < bounds.minX))
			{
				return;
			}

			int32 y0 = FloorToInt(bounds.minY - 0.5);
			int32 y1 = CeilToInt(bounds.maxY - 0.5) + 1;

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			primitive.y0 = y0;
			primitive.y1 = y1;

			primitives.push_back(primitive);
		}

		void AddStrokeBodyPrimitive(
			ImageDrawView view,
			std::vector<StrokePrimitive>& primitives,
			const Vec2& from,
			const Vec2& to,
			const double halfThickness,
			const double extendBegin,
			const double extendEnd)
		{
			const double dx = to.x - from.x;
			const double dy = to.y - from.y;
			const double length = std::sqrt(dx * dx + dy * dy);

			if (!(0.0 < length))
			{
				return;
			}

			const Vec2 dir{ dx / length, dy / length };
			const Vec2 normal{ -dir.y, dir.x };

			const Vec2 bodyBegin{
				from.x - dir.x * extendBegin,
				from.y - dir.y * extendBegin
			};

			const Vec2 bodyEnd{
				to.x + dir.x * extendEnd,
				to.y + dir.y * extendEnd
			};

			const OrientedRectBasis basis{
				Vec2{ (bodyBegin.x + bodyEnd.x) * 0.5, (bodyBegin.y + bodyEnd.y) * 0.5 },
				dir,
				normal,
				(length + extendBegin + extendEnd) * 0.5,
				halfThickness
			};

			StrokePrimitive primitive;
			primitive.type = StrokePrimitiveType::BodyRect;
			primitive.rect = basis;

			BoundsD bounds;
			IncludeOrientedRectBounds(bounds, basis, 0.5, 0.5);

			AddStrokePrimitiveWithBounds(view, primitives, primitive, bounds);
		}

		void AddStrokeDiskPrimitive(
			ImageDrawView view,
			std::vector<StrokePrimitive>& primitives,
			const Vec2& center,
			const double radius)
		{
			if (!(0.0 < radius))
			{
				return;
			}

			StrokePrimitive primitive;
			primitive.type = StrokePrimitiveType::RoundDisk;
			primitive.center = center;
			primitive.radius = radius;

			BoundsD bounds;
			bounds.includeCircle(center, radius + 0.5);

			AddStrokePrimitiveWithBounds(view, primitives, primitive, bounds);
		}

		[[nodiscard]]
		bool BuildStrokeRowEvents(
			const std::vector<StrokePrimitive>& primitives,
			std::vector<StrokeRowEvent>& events,
			int32& outY0,
			int32& outY1)
		{
			if (primitives.empty())
			{
				return false;
			}

			outY0 = primitives.front().y0;
			outY1 = primitives.front().y1;

			events.clear();
			events.reserve(primitives.size() * 2);

			for (size_t i = 0; i < primitives.size(); ++i)
			{
				const StrokePrimitive& primitive = primitives[i];

				if (primitive.y0 >= primitive.y1)
				{
					continue;
				}

				outY0 = Min(outY0, primitive.y0);
				outY1 = Max(outY1, primitive.y1);

				events.push_back(StrokeRowEvent{ primitive.y0, i, true });
				events.push_back(StrokeRowEvent{ primitive.y1, i, false });
			}

			if (events.empty() || (outY0 >= outY1))
			{
				return false;
			}

			std::sort(events.begin(), events.end(), [](const StrokeRowEvent& a, const StrokeRowEvent& b)
				{
					if (a.y != b.y)
					{
						return (a.y < b.y);
					}

					return (static_cast<int32>(a.enter) < static_cast<int32>(b.enter));
				});

			return true;
		}

		void RemoveActiveStrokePrimitive(std::vector<size_t>& active, const size_t primitiveIndex)
		{
			const auto it = std::find(active.begin(), active.end(), primitiveIndex);

			if (it != active.end())
			{
				*it = active.back();
				active.pop_back();
			}
		}

		void ApplyStrokeRowEvents(
			const std::vector<StrokeRowEvent>& events,
			size_t& eventIndex,
			const int32 y,
			std::vector<size_t>& active)
		{
			while ((eventIndex < events.size()) && (events[eventIndex].y == y))
			{
				const StrokeRowEvent& event = events[eventIndex];

				if (event.enter)
				{
					active.push_back(event.primitiveIndex);
				}
				else
				{
					RemoveActiveStrokePrimitive(active, event.primitiveIndex);
				}

				++eventIndex;
			}
		}

		[[nodiscard]]
		bool GetStrokePrimitiveSpanAtY(
			const StrokePrimitive& primitive,
			const bool antialiasingSupport,
			const int32 y,
			int32& outX0,
			int32& outX1) noexcept
		{
			switch (primitive.type)
			{
			case StrokePrimitiveType::BodyRect:
				return antialiasingSupport
					? GetOrientedRectSupportSpanAtY(primitive.rect, y, outX0, outX1)
					: GetOrientedRectFillSpanAtY(primitive.rect, y, outX0, outX1);

			case StrokePrimitiveType::RoundDisk:
				return GetCircleSpanAtY(
					primitive.center,
					primitive.radius + (antialiasingSupport ? 0.5 : 0.0),
					y,
					outX0,
					outX1
				);
			}

			return false;
		}

		template <bool TrimCovered>
		void AddStrokePrimitiveCoverageToSpan(
			const StrokePrimitive& primitive,
			const int32 y,
			const SpanI& span,
			uint8* coverage)
		{
			// Max coverage cannot increase a full pixel. Keep short spans in the direct
			// distance loop: searching them costs more than the work it removes.
			size_t begin = 0;
			size_t end = static_cast<size_t>(span.x1 - span.x0);
			if constexpr (TrimCovered)
			{
				if (8 <= end)
				{
					while ((begin < end) && (coverage[begin] == 255)) ++begin;
					while ((begin < end) && (coverage[end - 1] == 255)) --end;
					if (begin == end) return;
				}
			}
			const int32 x0 = span.x0 + static_cast<int32>(begin);
			coverage += begin;
			const size_t count = end - begin;
			switch (primitive.type)
			{
			case StrokePrimitiveType::BodyRect:
				AddOrientedRectCoverageToRange(primitive.rect, y, x0, coverage, count);
				return;

			case StrokePrimitiveType::RoundDisk:
				AddCircleCoverageToRange(primitive.center, primitive.radius, y, x0, coverage, count);
				return;
			}
		}

		void DrawStrokePrimitivesNoAA(
			ImageDrawView view,
			const std::vector<StrokePrimitive>& primitives,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const ImageDraw::DstAlpha dstAlpha)
		{
			std::vector<StrokeRowEvent> events;
			int32 y0 = 0;
			int32 y1 = 0;

			if (!BuildStrokeRowEvents(primitives, events, y0, y1))
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			std::vector<size_t> active;
			active.reserve(primitives.size());

			std::vector<SpanI> spans;
			spans.reserve(primitives.size());

			size_t eventIndex = 0;

			for (int32 y = y0; y < y1; ++y)
			{
				ApplyStrokeRowEvents(events, eventIndex, y, active);

				if (active.empty())
				{
					continue;
				}

				spans.clear();

				for (const size_t primitiveIndex : active)
				{
					int32 x0 = 0;
					int32 x1 = 0;

					if (GetStrokePrimitiveSpanAtY(primitives[primitiveIndex], false, y, x0, x1))
					{
						AddSpanClipped(spans, x0, x1, view.width);
					}
				}

				WriteMergedSpans(writer, view, y, spans);
			}
		}

		template <bool TrimCovered>
		void DrawStrokePrimitivesAA(
			ImageDrawView view,
			const std::vector<StrokePrimitive>& primitives,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const ImageDraw::DstAlpha dstAlpha)
		{
			std::vector<StrokeRowEvent> events;
			int32 y0 = 0;
			int32 y1 = 0;

			if (!BuildStrokeRowEvents(primitives, events, y0, y1))
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			std::vector<size_t> active;
			active.reserve(primitives.size());

			std::vector<StrokeRowSpan> supportSpans;
			supportSpans.reserve(primitives.size());

			std::vector<uint8> coverage;

			size_t eventIndex = 0;

			for (int32 y = y0; y < y1; ++y)
			{
				ApplyStrokeRowEvents(events, eventIndex, y, active);

				if (active.empty())
				{
					continue;
				}

				supportSpans.clear();

				for (const size_t primitiveIndex : active)
				{
					int32 x0 = 0;
					int32 x1 = 0;

					if (GetStrokePrimitiveSpanAtY(primitives[primitiveIndex], true, y, x0, x1))
					{
						ClipSpanToWidth(x0, x1, view.width);
						if (x0 < x1)
						{
							supportSpans.push_back(StrokeRowSpan{ SpanI{ x0, x1 }, primitiveIndex });
						}
					}
				}

				if (supportSpans.empty())
				{
					continue;
				}

				std::sort(supportSpans.begin(), supportSpans.end(), [](const StrokeRowSpan& a, const StrokeRowSpan& b)
				{
					return (a.span.x0 < b.span.x0) || ((a.span.x0 == b.span.x0) && (a.span.x1 < b.span.x1));
				});

				Color* row = view.data + static_cast<size_t>(y) * view.stride;

				// Each primitive contributes to exactly one merged interval. Keep its computed
				// span so disjoint contours never re-scan one another's geometry.
				for (size_t begin = 0; begin < supportSpans.size();)
				{
					const int32 x0 = supportSpans[begin].span.x0;
					int32 x1 = supportSpans[begin].span.x1;
					size_t end = begin + 1;
					while ((end < supportSpans.size()) && (supportSpans[end].span.x0 <= x1))
					{
						x1 = Max(x1, supportSpans[end].span.x1);
						++end;
					}

					// Grow geometrically: libc++ assign alone can allocate for every
					// slightly wider row. Unlike resize + fill, clear each pixel only once.
					const size_t count = static_cast<size_t>(x1 - x0);
					if (coverage.capacity() < count)
					{
						coverage.reserve(Max(count, coverage.capacity() * 2));
					}
					coverage.assign(count, 0);
					for (size_t i = begin; i < end; ++i)
					{
						const StrokeRowSpan& item = supportSpans[i];
						AddStrokePrimitiveCoverageToSpan<TrimCovered>(primitives[item.primitiveIndex], y, item.span,
							coverage.data() + static_cast<size_t>(item.span.x0 - x0));
					}

					WriteCoverageRow(writer, row, x0, coverage);
					begin = end;
				}
			}
		}

		void DrawStrokePrimitives(
			ImageDrawView view,
			const std::vector<StrokePrimitive>& primitives,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const ImageDraw::DstAlpha dstAlpha)
		{
			if (enableAntialiasing == EnableAntialiasing::No)
			{
				DrawStrokePrimitivesNoAA(view, primitives, color, blendMode, dstAlpha);
			}
			else if (thickness < 2.0)
			{
				// Thin strokes have little full coverage to skip; avoid per-span searches.
				DrawStrokePrimitivesAA<false>(view, primitives, color, blendMode, dstAlpha);
			}
			else
			{
				DrawStrokePrimitivesAA<true>(view, primitives, color, blendMode, dstAlpha);
			}
		}

		void BuildZeroLengthOpenStrokePrimitives(
			ImageDrawView view,
			std::vector<StrokePrimitive>& primitives,
			const Vec2& point,
			const double halfThickness,
			const LineCap lineCap)
		{
			switch (lineCap)
			{
			case LineCap::Flat:
				return;

			case LineCap::Round:
				AddStrokeDiskPrimitive(view, primitives, point, halfThickness);
				return;

			case LineCap::Square:
			{
				const OrientedRectBasis basis{
					point,
					Vec2{ 1.0, 0.0 },
					Vec2{ 0.0, 1.0 },
					halfThickness,
					halfThickness
				};

				StrokePrimitive primitive;
				primitive.type = StrokePrimitiveType::BodyRect;
				primitive.rect = basis;

				BoundsD bounds;
				IncludeOrientedRectBounds(bounds, basis, 0.5, 0.5);

				AddStrokePrimitiveWithBounds(view, primitives, primitive, bounds);
			}
			return;
			}
		}

		template <class PointType>
		void CollectStrokePoints(const PointType* points, const size_t count, const Vec2& offset,
			const bool closed, std::vector<Vec2>& effectivePoints)
		{
			effectivePoints.clear();
			effectivePoints.reserve(count);
			effectivePoints.push_back(Vec2{ points[0].x + offset.x, points[0].y + offset.y });
			for (size_t i = 1; i < count; ++i)
			{
				const Vec2 p{ points[i].x + offset.x, points[i].y + offset.y };
				if (!IsSamePoint(p, effectivePoints.back()))
				{
					effectivePoints.push_back(p);
				}
			}
			if (closed && (1 < effectivePoints.size()) && IsSamePoint(effectivePoints.front(), effectivePoints.back()))
			{
				effectivePoints.pop_back();
			}
		}

		// Segment rectangles and round joins; only the two endpoint caps are selectable.
		void BuildOpenStrokePrimitives(
			ImageDrawView view,
			const std::vector<Vec2>& effectivePoints,
			const double thickness,
			const LineCap startCap,
			const LineCap endCap,
			std::vector<StrokePrimitive>& primitives)
		{
			primitives.clear();

			const double half = thickness * 0.5;

			if (effectivePoints.size() < 2)
			{
				BuildZeroLengthOpenStrokePrimitives(
					view,
					primitives,
					effectivePoints.front(),
					half,
					ZeroLengthLineCap(startCap, endCap)
				);
				return;
			}

			const size_t segmentCount = (effectivePoints.size() - 1);
			primitives.reserve(segmentCount + effectivePoints.size() + 2);

			for (size_t i = 0; i < segmentCount; ++i)
			{
				const double extendBegin = ((i == 0) && (startCap == LineCap::Square)) ? half : 0.0;
				const double extendEnd = (((i + 1) == segmentCount) && (endCap == LineCap::Square)) ? half : 0.0;

				AddStrokeBodyPrimitive(
					view,
					primitives,
					effectivePoints[i],
					effectivePoints[i + 1],
					half,
					extendBegin,
					extendEnd
				);
			}

			for (size_t i = 1; (i + 1) < effectivePoints.size(); ++i)
			{
				AddStrokeDiskPrimitive(view, primitives, effectivePoints[i], half);
			}

			if (startCap == LineCap::Round) AddStrokeDiskPrimitive(view, primitives, effectivePoints.front(), half);
			if (endCap == LineCap::Round) AddStrokeDiskPrimitive(view, primitives, effectivePoints.back(), half);
		}

		// Append one round-join contour to the shared union, including polygon holes.
		template <class PointType>
		void AppendClosedStrokePrimitives(
			ImageDrawView view,
			const PointType* points,
			const size_t count,
			const Vec2& offset,
			const double thickness,
			std::vector<StrokePrimitive>& primitives,
			std::vector<Vec2>& effectivePoints)
		{
			if ((points == nullptr) || (count < 3) || !(0.0 < thickness))
			{
				return;
			}

			CollectStrokePoints(points, count, offset, true, effectivePoints);

			if (effectivePoints.size() < 3)
			{
				return;
			}

			const double half = thickness * 0.5;
			const size_t segmentCount = effectivePoints.size();

			primitives.reserve(primitives.size() + segmentCount * 2);

			for (size_t i = 0; i < segmentCount; ++i)
			{
				const Vec2& from = effectivePoints[i];
				const Vec2& to = effectivePoints[(i + 1) % segmentCount];

				AddStrokeBodyPrimitive(
					view,
					primitives,
					from,
					to,
					half,
					0.0,
					0.0
				);
			}

			for (const Vec2& p : effectivePoints)
			{
				AddStrokeDiskPrimitive(view, primitives, p, half);
			}
		}

		[[nodiscard]]
		Vec2 AddOffset(const Vec2& p, const Vec2& offset) noexcept
		{
			return Vec2{ p.x + offset.x, p.y + offset.y };
		}

		template <class PointType>
		[[nodiscard]]
		bool GetPolygonBounds(
			const PolygonContourView<PointType>* contours,
			const size_t contourCount,
			const Vec2& offset,
			BoundsD& bounds) noexcept
		{
			bool found = false;

			for (size_t c = 0; c < contourCount; ++c)
			{
				const auto& contour = contours[c];

				if ((contour.points == nullptr) || (contour.count == 0))
				{
					continue;
				}

				for (size_t i = 0; i < contour.count; ++i)
				{
					bounds.include(AddOffset(contour.points[i], offset));
					found = true;
				}
			}

			return found && bounds.valid();
		}

		template <class PointType>
		void CollectPolygonEdges(
			const PointType* points,
			const size_t count,
			const Vec2& offset,
			std::vector<PolygonEdge>& edges)
		{
			if ((points == nullptr) || (count < 3))
			{
				return;
			}

			for (size_t i = 0; i < count; ++i)
			{
				Vec2 p0 = AddOffset(points[i], offset);
				Vec2 p1 = AddOffset(points[(i + 1) % count], offset);

				if (p0.y == p1.y)
				{
					continue;
				}

				if (p1.y < p0.y)
				{
					std::swap(p0, p1);
				}

				const int32 y0 = CeilToInt(p0.y - 0.5);
				const int32 y1 = CeilToInt(p1.y - 0.5);

				if (y0 >= y1)
				{
					continue;
				}

				const double slope = (p1.x - p0.x) / (p1.y - p0.y);
				const double firstScanY = static_cast<double>(y0) + 0.5;
				const double x = p0.x + (firstScanY - p0.y) * slope;

				edges.push_back(PolygonEdge{ y0, y1, x, slope });
			}
		}

		template <class PointType>
		void CollectPolygonEdges(
			const PolygonContourView<PointType>* contours,
			const size_t contourCount,
			const Vec2& offset,
			std::vector<PolygonEdge>& edges)
		{
			for (size_t c = 0; c < contourCount; ++c)
			{
				CollectPolygonEdges(contours[c].points, contours[c].count, offset, edges);
			}
		}

		template <class PointType>
		void FillPolygonNoAA(
			const ImageDrawView view,
			const PolygonContourView<PointType>* contours,
			const size_t contourCount,
			const Vec2& offset,
			const ImagePixel::detail::SolidColorWriter& writer)
		{
			if ((view.data == nullptr) || (contours == nullptr) || (contourCount == 0))
			{
				return;
			}

			std::vector<PolygonEdge> edges;
			edges.reserve(64);
			CollectPolygonEdges(contours, contourCount, offset, edges);

			if (edges.empty())
			{
				return;
			}

			std::sort(edges.begin(), edges.end(), [](const PolygonEdge& a, const PolygonEdge& b)
				{
					return (a.y0 < b.y0);
				});

			int32 y0 = edges.front().y0;
			int32 y1 = edges.front().y1;

			for (const PolygonEdge& e : edges)
			{
				y0 = Min(y0, e.y0);
				y1 = Max(y1, e.y1);
			}

			y0 = ClampInt(y0, 0, view.height);
			y1 = ClampInt(y1, 0, view.height);

			if (y0 >= y1)
			{
				return;
			}

			std::vector<PolygonEdge> active;
			active.reserve(16);
			size_t nextEdge = 0;

			while ((nextEdge < edges.size()) && (edges[nextEdge].y0 < y0))
			{
				PolygonEdge e = edges[nextEdge++];

				if (y0 < e.y1)
				{
					e.x += static_cast<double>(y0 - e.y0) * e.dx;
					e.y0 = y0;
					active.push_back(e);
				}
			}

			for (int32 y = y0; y < y1; ++y)
			{
				while ((nextEdge < edges.size()) && (edges[nextEdge].y0 == y))
				{
					active.push_back(edges[nextEdge++]);
				}

				size_t writeIndex = 0;
				for (size_t readIndex = 0; readIndex < active.size(); ++readIndex)
				{
					if (y < active[readIndex].y1)
					{
						active[writeIndex++] = active[readIndex];
					}
				}
				active.resize(writeIndex);

				if (active.size() >= 2)
				{
					std::sort(active.begin(), active.end(), [](const PolygonEdge& a, const PolygonEdge& b)
						{
							return (a.x < b.x);
						});

					Color* row = view.data + static_cast<size_t>(y) * view.stride;

					for (size_t i = 0; (i + 1) < active.size(); i += 2)
					{
						int32 x0 = CeilToInt(active[i].x - 0.5);
						int32 x1 = CeilToInt(active[i + 1].x - 0.5);

						if ((x1 <= 0) || (view.width <= x0))
						{
							continue;
						}

						x0 = ClampInt(x0, 0, view.width);
						x1 = ClampInt(x1, 0, view.width);

						if (x0 < x1)
						{
							writer.write(
								row + static_cast<size_t>(x0),
								static_cast<size_t>(x1 - x0)
							);
						}
					}
				}

				for (PolygonEdge& e : active)
				{
					e.x += e.dx;
				}
			}
		}

		void AddSubpixelSamples4(std::vector<uint8>& samples, const int32 begin, const int32 end)
		{
			if (begin >= end)
			{
				return;
			}
			const size_t first = static_cast<size_t>(begin / 4);
			const size_t last = static_cast<size_t>((end - 1) / 4);
			if (first == last)
			{
				samples[first] += static_cast<uint8>(end - begin);
				return;
			}
			samples[first] += static_cast<uint8>(4 - begin % 4);
			// Interior pixels each receive four samples; keep this loop contiguous
			// so it can be vectorized independently of the partial endpoint pixels.
			for (size_t i = (first + 1); i < last; ++i)
			{
				samples[i] += 4;
			}
			samples[last] += static_cast<uint8>((end - 1) % 4 + 1);
		}

		// Add one horizontal subpixel row to a 4x4 sample-count row.
		// Each interval owns its left boundary and excludes its right boundary.
		void AddSubpixelSpan4(
			std::vector<uint8>& samples, const int32 x0, const int32 x1,
			const double left, const double right)
		{
			const int32 begin = CeilToInt(4.0 * Clamp(left, static_cast<double>(x0), static_cast<double>(x1)) - 0.5) - x0 * 4;
			const int32 end = CeilToInt(4.0 * Clamp(right, static_cast<double>(x0), static_cast<double>(x1)) - 0.5) - x0 * 4;
			AddSubpixelSamples4(samples, begin, end);
		}

		// Counts are in [0, 16]; convert in place after all four subpixel rows.
		template <class ByteRange>
		void ConvertSampleCounts4x4ToCoverage(ByteRange&& values)
		{
			for (uint8& value : values)
			{
				value = static_cast<uint8>((value * 255 + 8) / 16);
			}
		}

		// Touched spans use image X coordinates; samples[0] corresponds to x0.
		// Merge them to composite each pixel once, then clear those counts for reuse.
		void WriteAndClearSampleSpans4x4(
			const ImagePixel::detail::SolidColorWriter& writer, Color* row, const int32 x0,
			const std::span<uint8> samples, const std::span<SpanI> touchedSpans)
		{
			for (const SpanI& span : SortAndMergeSpans(touchedSpans))
			{
				uint8* values = (samples.data() + span.x0 - x0);
				const size_t length = static_cast<size_t>(span.x1 - span.x0);
				ConvertSampleCounts4x4ToCoverage(std::span<uint8>{ values, length });
				WriteCoverageSpan(writer, row + span.x0, values, length);
				std::fill_n(values, length, uint8{ 0 });
			}
		}

		// One convex edge rectangle or corner polygon in a stroke union.
		// Union sample intervals before compositing, including for crossed/wide frames.
		struct ConvexStrokePiece
		{
			struct Edge
			{
				Vec2 from;
				double endY;
				double slope;
			};
			// Traversal state for one piece, used with monotonically increasing Y.
			struct SpanCursor
			{
				const Edge* first;
				const Edge* second;
				double endY = -std::numeric_limits<double>::infinity();
			};
			Edge edges[5];
			size_t count = 0;
			double minY = std::numeric_limits<double>::infinity();
			double maxY = -std::numeric_limits<double>::infinity();

			void set(const std::span<const Vec2> points, BoundsD& bounds)
			{
				for (size_t i = 0; i < points.size(); ++i)
				{
					Vec2 a = points[i], b = points[(i + 1) % points.size()];
					bounds.include(a);
					minY = Min(minY, a.y);
					maxY = Max(maxY, a.y);
					if (a.y == b.y) continue;
					if (b.y < a.y) std::swap(a, b);
					edges[count++] = { a, b.y, (b.x - a.x) / (b.y - a.y) };
				}
			}

			[[nodiscard]]
			bool spanAt(const double y, SpanCursor& cursor, double& left, double& right) const
			{
				if ((y < minY) || (maxY <= y)) return false;
				// Rows advance monotonically. A convex piece keeps the same two
				// crossing edges until the lower endpoint of either edge is reached.
				if (cursor.endY <= y)
				{
					const Edge* first = nullptr;
					for (size_t i = 0; i < count; ++i)
					{
						const Edge& e = edges[i];
						if ((e.from.y <= y) && (y < e.endY))
						{
							if (first)
							{
								cursor = { first, &e, Min(first->endY, e.endY) };
								break;
							}
							first = &e;
						}
					}
					if (cursor.endY <= y) return false;
				}
				// Evaluate from the original endpoint rather than accumulating x,
				// preserving subpixel ties even when the first rows are clipped.
				const Edge& a = *cursor.first;
				const Edge& b = *cursor.second;
				const double x0 = (a.from.x + (y - a.from.y) * a.slope);
				const double x1 = (b.from.x + (y - b.from.y) * b.slope);
				left = Min(x0, x1);
				right = Max(x0, x1);
				return (left < right);
			}
		};

		template <bool Antialias, bool Split = false>
		void DrawJoinedFramePolygons(const ImageDrawView view, const std::span<const ConvexStrokePiece> polygons,
			const BoundsD& bounds, const Color color, const ImagePixel::BlendMode blendMode, const ImageDraw::DstAlpha dstAlpha,
			const std::span<const Vec2> contour = {}, const size_t innerCount = 0)
		{
			// Clip in shape coordinates before converting unlimited miter bounds to pixels.
			const int32 x0 = FloorToInt(Clamp(bounds.minX, 0.0, static_cast<double>(view.width)));
			const int32 x1 = CeilToInt(Clamp(bounds.maxX, 0.0, static_cast<double>(view.width)));
			const int32 y0 = FloorToInt(Clamp(bounds.minY, 0.0, static_cast<double>(view.height)));
			const int32 y1 = CeilToInt(Clamp(bounds.maxY, 0.0, static_cast<double>(view.height)));
			if ((x0 >= x1) || (y0 >= y1)) return;

			constexpr int32 samples = (Antialias ? 4 : 1);
			std::vector<uint8> coverage(Antialias ? static_cast<size_t>(x1 - x0) : 0);
			const ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			ConvexStrokePiece::SpanCursor spanCursors[Split ? 16 : 8];
			for (int32 y = y0; y < y1; ++y)
			{
				constexpr size_t maxSpans = (Split ? 40 : 8); // 8 inner parts x 2 intervals + 8 outer parts x 3 intervals.
				SpanI pixelSpans[maxSpans * samples];
				size_t pixelSpanCount = 0;
				Color* row = (view.data + static_cast<size_t>(y) * view.stride);
				for (int32 sy = 0; sy < samples; ++sy)
				{
					const double py = (y + (sy + 0.5) / samples);
					SpanI spans[maxSpans];
					size_t count = 0;
					int32 crossings[4];
					size_t crossingCount = 0;
					if constexpr (Split)
					{
						for (size_t i = 0; i < contour.size(); ++i)
						{
							Vec2 from = contour[i], to = contour[(i + 1) % contour.size()];
							if (to.y < from.y) std::swap(from, to);
							if ((from.y <= py) && (py < to.y))
							{
								const double x = from.x + (to.x - from.x) * (py - from.y) / (to.y - from.y);
								crossings[crossingCount++] = CeilToInt(Clamp(x, double(x0), double(x1)) * samples - 0.5);
							}
						}
						std::sort(crossings, crossings + crossingCount);
					}
					for (size_t part = 0; part < polygons.size(); ++part)
					{
						double left, right;
						if (!polygons[part].spanAt(py, spanCursors[part], left, right)) continue;
						const int32 begin = CeilToInt(Clamp(left, static_cast<double>(x0), static_cast<double>(x1)) * samples - 0.5);
						const int32 end = CeilToInt(Clamp(right, static_cast<double>(x0), static_cast<double>(x1)) * samples - 0.5);
						if constexpr (Split)
						{
							const auto append = [&](const int32 l, const int32 r)
							{
								const int32 clippedBegin = Max(begin, l), clippedEnd = Min(end, r);
								if (clippedBegin < clippedEnd) spans[count++] = {clippedBegin, clippedEnd};
							};
							if (part < innerCount)
							{
								for (size_t k = 0; k + 1 < crossingCount; k += 2) append(crossings[k], crossings[k + 1]);
							}
							else
							{
								int32 l = x0 * samples;
								for (size_t k = 0; k + 1 < crossingCount; k += 2)
								{
									append(l, crossings[k]); l = crossings[k + 1];
								}
								append(l, x1 * samples);
							}
						}
						else if (begin < end) spans[count++] = { begin, end };
					}
					for (const SpanI& span : SortAndMergeSpans(std::span<SpanI>{ spans, count }))
					{
						if constexpr (Antialias)
						{
							AddSubpixelSamples4(coverage, span.x0 - x0 * 4, span.x1 - x0 * 4);
							pixelSpans[pixelSpanCount++] = { span.x0 / 4, (span.x1 + 3) / 4 };
						}
						else writer.write(row + span.x0, static_cast<size_t>(span.x1 - span.x0));
					}
				}
				if constexpr (Antialias)
				{
					WriteAndClearSampleSpans4x4(writer, row, x0, coverage, { pixelSpans, pixelSpanCount });
				}
			}
		}

		[[nodiscard]]
		size_t MakeJoinedFramePolygons(const std::span<const Vec2> points, const JoinStyle joinStyle,
			const double half, ConvexStrokePiece* polygons, BoundsD& bounds)
		{
			const size_t count = points.size();
			size_t polygonCount = 0;
			const auto before = [](const Vec2 a, const Vec2 b) { return (a.y < b.y) || ((a.y == b.y) && (a.x < b.x)); };
			for (size_t i = 0; i < count; ++i)
			{
				Vec2 from = points[i], to = points[(i + 1) % count];
				// Canonical directions make winding reversal use identical arithmetic.
				if (before(to, from)) std::swap(from, to);
				const Vec2 d = (to - from).normalized();
				const Vec2 side = (Vec2{ -d.y, d.x } * half);
				const Vec2 rectangle[]{ from + side, to + side, to - side, from - side };
				polygons[polygonCount++].set(rectangle, bounds);

				const Vec2 p = points[i];
				Vec2 previous = points[(i + count - 1) % count], next = points[(i + 1) % count];
				if (before(next, previous)) std::swap(previous, next);
				const Vec2 previousEdge = (previous - p), nextEdge = (next - p);
				const double cross = previousEdge.cross(nextEdge);
				if (cross == 0.0) continue; // Test before normalization can introduce a spurious turn.
				const double previousLength = previousEdge.length(), nextLength = nextEdge.length();
				const Vec2 a = (previousEdge / previousLength), b = (nextEdge / nextLength);
				const double turn = (cross / (previousLength * nextLength));
				const double sign = ((turn > 0.0) ? 1.0 : -1.0);
				const Vec2 n0 = (Vec2{ a.y, -a.x } * sign), n1 = (Vec2{ -b.y, b.x } * sign);
				const double dot = a.dot(b);
				if ((joinStyle == JoinStyle::Bevel) && ((0.5 + 1e-12) < dot))
				{
					const Vec2 bisector = -(a + b).normalized();
					const Vec2 first = ((n0 + bisector) * (half / (1.0 + n0.dot(bisector))));
					const Vec2 last = ((n1 + bisector) * (half / (1.0 + n1.dot(bisector))));
					const Vec2 corner[]{ p, p + n0 * half, p + first, p + last, p + n1 * half };
					polygons[polygonCount++].set(corner, bounds);
				}
				else
				{
					// Intersect offset lines without dividing by 1 - dot, which loses
					// precision at acute corners where unlimited miters are longest.
					const Vec2 miter = (n0 * half - a * (half * (1.0 + dot) / Abs(turn)));
					const Vec2 corner[]{ p, p + n0 * half, p + miter, p + n1 * half };
					polygons[polygonCount++].set(corner, bounds);
				}
			}
			return polygonCount;
		}

		template <size_t N>
		void DrawSmallJoinedFrame(const MutableImageView image, const Vec2 (&input)[N], const JoinStyle joinStyle,
			const double thickness, const Color color, const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing, const ImageDraw::DstAlpha dstAlpha)
		{
			static_assert((N == 3) || (N == 4));
			if (joinStyle == JoinStyle::Round)
			{
				ImageDraw::ClosedLineString(image, input, thickness, color, blendMode, enableAntialiasing, dstAlpha);
				return;
			}
			if (image.isEmpty() || !(0.0 < thickness)) return;

			Vec2 points[N];
			size_t count = 0;
			for (const Vec2& p : input)
			{
				if ((count == 0) || !IsSamePoint(points[count - 1], p)) points[count++] = p;
			}
			if ((1 < count) && IsSamePoint(points[0], points[count - 1])) --count;
			if (count < 3) return;

			ConvexStrokePiece polygons[N * 2];
			BoundsD bounds;
			const size_t polygonCount = MakeJoinedFramePolygons({points, count}, joinStyle, thickness * 0.5, polygons, bounds);
			const ImageDrawView view = MakeImageDrawView(image);
			const std::span<const ConvexStrokePiece> parts{ polygons, polygonCount };
			if (enableAntialiasing == EnableAntialiasing::Yes) DrawJoinedFramePolygons<true>(view, parts, bounds, color, blendMode, dstAlpha);
			else DrawJoinedFramePolygons<false>(view, parts, bounds, color, blendMode, dstAlpha);
		}

		// Clip a horizontal interval to normal.x * x + normal.y * y >= 0.
		// Coordinates are relative to the sector center; equality belongs to the sector.
		[[nodiscard]]
		bool ClipSectorSpan(double& left, double& right, const Vec2 normal, const double y) noexcept
		{
			if (normal.x > 0.0)
			{
				left = Max(left, (-normal.y / normal.x * y));
			}
			else if (normal.x < 0.0)
			{
				right = Min(right, (-normal.y / normal.x * y));
			}
			else if ((normal.y * y) < 0.0)
			{
				return false;
			}
			return (left <= right);
		}

		// Offset half-plane for trimmed sides: normal.dot(p) >= offset.
		[[nodiscard]]
		bool ClipOffsetSectorSpan(double& left, double& right, const Vec2 normal, const double y, const double offset) noexcept
		{
			if (normal.x > 0.0)
			{
				left = Max(left, ((offset - normal.y * y) / normal.x));
			}
			else if (normal.x < 0.0)
			{
				right = Min(right, ((offset - normal.y * y) / normal.x));
			}
			else if ((normal.y * y) < offset)
			{
				return false;
			}
			return (left <= right);
		}

		// Intersect a horizontal interval with |axis.dot(p)| <= halfExtent.
		[[nodiscard]]
		bool ClipSlabSpan(double& left, double& right, const Vec2 axis, const double y, const double halfExtent) noexcept
		{
			if (axis.x == 0.0)
			{
				return (Abs(axis.y * y) <= halfExtent);
			}
			const double a = ((-halfExtent - axis.y * y) / axis.x);
			const double b = ((halfExtent - axis.y * y) / axis.x);
			left = Max(left, Min(a, b));
			right = Min(right, Max(a, b));
			return (left <= right);
		}

		template <bool Antialias>
		void FillCappedArrowBySpans(
			const ImageDrawView view, const Vec2& from, const Vec2& to, const double length,
			const double width, const SizeF& headSize, const LineCap startCap,
			const Color color, const ImagePixel::BlendMode blendMode, const ImageDraw::DstAlpha dstAlpha)
		{
			const double half = (width * 0.5);
			const Vec2 direction = ((to - from) / length);
			const Vec2 normal{ direction.y, -direction.x };
			const double ratio = (Min(headSize.y, length) / headSize.y);
			const Vec2 base = (to - direction * (headSize.y * ratio));
			const Vec2 tail = ((startCap == LineCap::Square) ? (from - direction * half) : from);
			const Vec2 side = (normal * half);
			const Vec2 headSide = (normal * (half + headSize.x * ratio * 0.5));
			const Vec2 points[]{ tail + side, base + side, base + headSide, to,
				base - headSide, base - side, tail - side };
			BoundsD bounds;
			for (const Vec2& point : points) bounds.include(point);
			if (startCap == LineCap::Round) bounds.includeCircle(from, half);
			int32 x0, y0, x1, y1;
			if (!ClipBoundsToImage(bounds, x0, y0, x1, y1, view.width, view.height)) return;

			constexpr int32 samples = (Antialias ? 4 : 1);
			std::vector<uint8> coverage(Antialias ? static_cast<size_t>(x1 - x0) : 0);
			ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			for (int32 y = y0; y < y1; ++y)
			{
				// A seven-edge contour has at most three spans; the cap adds one.
				SpanI pixelSpans[16];
				size_t pixelSpanCount = 0;
				Color* row = view.data + static_cast<size_t>(y) * view.stride;
				for (int32 sy = 0; sy < samples; ++sy)
				{
					const double py = (y + (sy + 0.5) / samples);
					SpanI spans[4];
					size_t spanCount = 0;
					const auto add = [&](const double left, const double right)
					{
						const double l = Clamp(left, static_cast<double>(x0), static_cast<double>(x1));
						const double r = Clamp(right, static_cast<double>(x0), static_cast<double>(x1));
						const int32 begin = CeilToInt(l * samples - 0.5);
						const int32 end = CeilToInt(r * samples - 0.5);
						if (begin < end) spans[spanCount++] = { begin, end };
					};
					double intersections[7];
					size_t intersectionCount = 0;
					for (size_t i = 0, j = 6; i < 7; j = i++)
					{
						const Vec2& p = points[i];
						const Vec2& q = points[j];
						if ((p.y > py) != (q.y > py))
						{
							intersections[intersectionCount++] = ((q.x - p.x) * (py - p.y) / (q.y - p.y) + p.x);
						}
					}
					std::sort(intersections, intersections + intersectionCount);
					for (size_t i = 0; (i + 1) < intersectionCount; i += 2)
					{
						add(intersections[i], intersections[i + 1]);
					}
					if (startCap == LineCap::Round)
					{
						const double dy = (py - from.y);
						const double dxSq = (half * half - dy * dy);
						if (0.0 <= dxSq)
						{
							const double dx = std::sqrt(dxSq);
							double left = -dx, right = dx;
							// Only the outward semicircle belongs to the tail, even for very short arrows.
							if (ClipSectorSpan(left, right, -direction, dy)) add(from.x + left, from.x + right);
						}
					}
					for (const SpanI& span : SortAndMergeSpans(std::span<SpanI>{ spans, spanCount }))
					{
						if constexpr (Antialias)
						{
							AddSubpixelSamples4(coverage, span.x0 - x0 * 4, span.x1 - x0 * 4);
							pixelSpans[pixelSpanCount++] = { span.x0 / 4, (span.x1 + 3) / 4 };
						}
						else writer.write(row + span.x0, static_cast<size_t>(span.x1 - span.x0));
					}
				}
				if constexpr (Antialias)
				{
					WriteAndClearSampleSpans4x4(writer, row, x0, coverage, { pixelSpans, pixelSpanCount });
				}
			}
		}

		template <bool Antialias>
		void FillCircleArcBySpans(
			const ImageDrawView view, const Circle& circle, const CircleSectorData& sector,
			const double innerRadius, const double outerRadius, const LineCap startCap, const LineCap endCap,
			const Color color, const ImagePixel::BlendMode blendMode, const ImageDraw::DstAlpha dstAlpha)
		{
			const bool hasBody = (0.0 < sector.sweep);
			const bool major = (Math::Pi < sector.sweep);
			const double half = ((outerRadius - innerRadius) * 0.5);
			const double mid = ((outerRadius + innerRadius) * 0.5);
			const Vec2 startNormal{ -sector.startDir.y, sector.startDir.x };
			const Vec2 endNormal{ sector.endDir.y, -sector.endDir.x };
			const Vec2 directions[]{ sector.startDir, sector.endDir };
			const Vec2 outward[]{ -startNormal, -endNormal };
			const LineCap styles[]{ startCap, endCap };
			OrientedRectBasis caps[2];
			BoundsD bounds;
			if (hasBody)
			{
				IncludeCircleSectorOuterBounds(bounds, circle, sector, outerRadius);
				IncludeCircleSectorPoint(bounds, circle, sector.startDir, innerRadius);
				IncludeCircleSectorPoint(bounds, circle, sector.endDir, innerRadius);
			}
			for (int32 i = 0; i < 2; ++i)
			{
				if (styles[i] == LineCap::Flat) continue;
				const Vec2 center = (circle.center + directions[i] * mid);
				caps[i] = { center, outward[i], directions[i], half * 0.5, half };
				if (styles[i] == LineCap::Round)
				{
					bounds.includeCircle(center, half);
				}
				else
				{
					caps[i].center += (outward[i] * half * 0.5);
					IncludeOrientedRectBounds(bounds, caps[i], 0.0, 0.0);
				}
			}
			int32 x0, y0, x1, y1;
			if (!ClipBoundsToImage(bounds, x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			constexpr int32 samples = (Antialias ? 4 : 1);
			const double innerSq = (innerRadius * innerRadius), outerSq = (outerRadius * outerRadius);
			std::vector<uint8> coverage(Antialias ? static_cast<size_t>(x1 - x0) : 0);
			ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			for (int32 y = y0; y < y1; ++y)
			{
				// Four sample rows can touch up to six intervals each; skip the empty interior.
				SpanI pixelSpans[24];
				size_t pixelSpanCount = 0;
				Color* row = view.data + static_cast<size_t>(y) * view.stride;
				for (int32 sy = 0; sy < samples; ++sy)
				{
					const double py = (y + (sy + 0.5) / samples), dy = (py - circle.y);
					// Two ring intervals, each clipped to at most two sector intervals, plus two caps.
					SpanI spans[6];
					size_t count = 0;
					const auto add = [&](const double left, const double right)
					{
						const double l = Clamp(left, static_cast<double>(x0), static_cast<double>(x1));
						const double r = Clamp(right, static_cast<double>(x0), static_cast<double>(x1));
						const int32 begin = CeilToInt(l * samples - 0.5);
						const int32 end = (FloorToInt(r * samples - 0.5) + 1);
						if (begin < end) spans[count++] = { begin, end };
					};
					const auto addSector = [&](double left, double right)
					{
						double left2 = left, right2 = right;
						const bool valid = ClipSectorSpan(left, right, startNormal, dy);
						if (!major)
						{
							if (valid && ClipSectorSpan(left, right, endNormal, dy)) add(circle.x + left, circle.x + right);
						}
						else
						{
							if (valid) add(circle.x + left, circle.x + right);
							if (ClipSectorSpan(left2, right2, endNormal, dy)) add(circle.x + left2, circle.x + right2);
						}
					};
					const double dySq = (dy * dy);
					if (hasBody && (dySq <= outerSq))
					{
						const double outerDx = std::sqrt(outerSq - dySq);
						if (dySq < innerSq)
						{
							const double innerDx = std::sqrt(innerSq - dySq);
							addSector(-outerDx, -innerDx);
							addSector(innerDx, outerDx);
						}
						else addSector(-outerDx, outerDx);
					}
					for (int32 i = 0; i < 2; ++i)
					{
						if (styles[i] == LineCap::Flat) continue;
						const OrientedRectBasis& cap = caps[i];
						const double cy = (py - cap.center.y);
						if (styles[i] == LineCap::Round)
						{
							const double dxSq = (half * half - cy * cy);
							if (0.0 <= dxSq)
							{
								const double dx = std::sqrt(dxSq);
								add(cap.center.x - dx, cap.center.x + dx);
							}
						}
						else
						{
							double left = (x0 - cap.center.x), right = (x1 - cap.center.x);
							if (ClipSlabSpan(left, right, cap.dir, cy, cap.halfLength)
								&& ClipSlabSpan(left, right, cap.normal, cy, cap.halfThickness))
							{
								add(cap.center.x + left, cap.center.x + right);
							}
						}
					}
					for (const SpanI& merged : SortAndMergeSpans(std::span<SpanI>{ spans, count }))
					{
						if constexpr (Antialias)
						{
							AddSubpixelSamples4(coverage, merged.x0 - x0 * 4, merged.x1 - x0 * 4);
							pixelSpans[pixelSpanCount++] = { merged.x0 / 4, (merged.x1 + 3) / 4 };
						}
						else writer.write(row + merged.x0, static_cast<size_t>(merged.x1 - merged.x0));
					}
				}
				if constexpr (Antialias)
				{
					WriteAndClearSampleSpans4x4(writer, row, x0, coverage, { pixelSpans, pixelSpanCount });
				}
			}
		}

		template <bool Antialias>
		void FillCircleSegmentBySpans(
			const ImageDrawView view, const Circle& circle, const double arcMidpointAngle, const double height,
			const Color color, const ImagePixel::BlendMode blendMode,
			const ImageDraw::DstAlpha dstAlpha)
		{
			const Vec2 normal = DirectionFromSiv3DAngle(arcMidpointAngle);
			const double offset = (circle.r - height);
			const double chordHalfWidth = std::sqrt(height * (2.0 * circle.r - height));
			const Vec2 chordCenter = (circle.center + normal * offset);
			const Vec2 tangent{ -normal.y, normal.x };
			BoundsD bounds;
			bounds.include(chordCenter + tangent * chordHalfWidth);
			bounds.include(chordCenter - tangent * chordHalfWidth);
			for (const Vec2 direction : { Vec2{ 0, -1 }, Vec2{ 1, 0 }, Vec2{ 0, 1 }, Vec2{ -1, 0 } })
			{
				if (offset <= normal.dot(direction) * circle.r)
				{
					bounds.include(circle.center + direction * circle.r);
				}
			}
			int32 x0, y0, x1, y1;
			if (!ClipBoundsToImage(bounds, x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			constexpr int32 samples = (Antialias ? 4 : 1);
			const double radiusSq = (circle.r * circle.r);
			std::vector<uint8> coverage(Antialias ? static_cast<size_t>(x1 - x0) : 0);
			ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			for (int32 y = y0; y < y1; ++y)
			{
				std::fill(coverage.begin(), coverage.end(), uint8{ 0 });
				for (int32 sy = 0; sy < samples; ++sy)
				{
					const double dy = (y + (sy + 0.5) / samples - circle.y);
					const double widthSq = (radiusSq - dy * dy);
					if (widthSq < 0.0)
					{
						continue;
					}
					const double halfWidth = std::sqrt(widthSq);
					double left = -halfWidth, right = halfWidth;
					// Intersect the disk span with normal.dot(p - center) >= radius - height.
					if (normal.x > 0.0)
					{
						left = Max(left, ((offset - normal.y * dy) / normal.x));
					}
					else if (normal.x < 0.0)
					{
						right = Min(right, ((offset - normal.y * dy) / normal.x));
					}
					else if ((normal.y * dy) < offset)
					{
						continue;
					}
					if (right < left)
					{
						continue;
					}
					const double l = Clamp(circle.x + left, static_cast<double>(x0), static_cast<double>(x1));
					const double r = Clamp(circle.x + right, static_cast<double>(x0), static_cast<double>(x1));
					const int32 begin = CeilToInt(l * samples - 0.5);
					const int32 end = (FloorToInt(r * samples - 0.5) + 1);
					if constexpr (Antialias)
					{
						AddSubpixelSamples4(coverage, begin - x0 * 4, end - x0 * 4);
					}
					else if (begin < end)
					{
						Color* row = view.data + static_cast<size_t>(y) * view.stride;
						writer.write(row + begin, static_cast<size_t>(end - begin));
					}
				}
				if constexpr (Antialias)
				{
					ConvertSampleCounts4x4ToCoverage(coverage);
					Color* row = view.data + static_cast<size_t>(y) * view.stride;
					WriteCoverageRow(writer, row, x0, coverage);
				}
			}
		}

		void FillEllipsePieBySpans(
			const ImageDrawView view, const Ellipse& ellipse, const CircleSectorData& sector,
			const Color color, const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing, const ImageDraw::DstAlpha dstAlpha)
		{
			BoundsD bounds;
			bounds.include(ellipse.center);
			for (const Vec2 direction : { sector.startDir, sector.endDir })
			{
				const Vec2 normalized = (direction / ellipse.axes);
				bounds.include(ellipse.center + direction / normalized.length());
			}
			for (const Vec2 direction : { Vec2{ 0, -1 }, Vec2{ 1, 0 }, Vec2{ 0, 1 }, Vec2{ -1, 0 } })
			{
				if (VectorInSector(direction, sector))
				{
					bounds.include(ellipse.center + direction * ellipse.axes);
				}
			}
			int32 x0, y0, x1, y1;
			if (!ClipBoundsToImage(bounds, x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			const Vec2 startNormal{ -sector.startDir.y, sector.startDir.x };
			const Vec2 endNormal{ sector.endDir.y, -sector.endDir.x };
			const bool major = (Math::Pi < sector.sweep);
			const bool aa = (enableAntialiasing == EnableAntialiasing::Yes);
			const int32 samples = (aa ? 4 : 1);
			std::vector<uint8> coverage(aa ? static_cast<size_t>(x1 - x0) : 0);
			ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			for (int32 y = y0; y < y1; ++y)
			{
				std::fill(coverage.begin(), coverage.end(), uint8{ 0 });
				for (int32 sy = 0; sy < samples; ++sy)
				{
					const double dy = (y + (sy + 0.5) / samples - ellipse.y);
					const double ny = (dy / ellipse.b);
					if (1.0 < (ny * ny))
					{
						continue;
					}
					const double halfWidth = (ellipse.a * std::sqrt(1.0 - ny * ny));
					const auto write = [&](const double left, const double right)
					{
						// Convert closed intervals to half-open sample-index ranges after clipping.
						const double l = Clamp(ellipse.x + left, static_cast<double>(x0), static_cast<double>(x1));
						const double r = Clamp(ellipse.x + right, static_cast<double>(x0), static_cast<double>(x1));
						const int32 begin = CeilToInt(l * samples - 0.5);
						const int32 end = (FloorToInt(r * samples - 0.5) + 1);
						if (aa)
						{
							AddSubpixelSamples4(coverage, begin - x0 * 4, end - x0 * 4);
						}
						else
						{
							WriteSpanHalfOpenClipped(writer, view, y, begin, end);
						}
					};
					double left = -halfWidth, right = halfWidth;
					const bool startValid = ClipSectorSpan(left, right, startNormal, dy);
					if (!major)
					{
						if (startValid && ClipSectorSpan(left, right, endNormal, dy))
						{
							write(left, right);
						}
					}
					else
					{
						double left2 = -halfWidth, right2 = halfWidth;
						const bool endValid = ClipSectorSpan(left2, right2, endNormal, dy);
						if (startValid && endValid && (Max(left, left2) <= Min(right, right2)))
						{
							write(Min(left, left2), Max(right, right2));
						}
						else
						{
							if (startValid) write(left, right);
							if (endValid) write(left2, right2);
						}
					}
				}
				if (aa)
				{
					ConvertSampleCounts4x4ToCoverage(coverage);
					Color* row = view.data + static_cast<size_t>(y) * view.stride;
					WriteCoverageRow(writer, row, x0, coverage);
				}
			}
		}

		template <size_t N>
		void DrawSmallPolygonFrameByDistance(const ImageDrawView view, const Vec2 (&input)[N], double innerThickness,
			double outerThickness, Color color, ImagePixel::BlendMode blendMode,
			EnableAntialiasing enableAntialiasing, ImageDraw::DstAlpha dstAlpha);

		template <size_t N>
		void DrawSmallJoinedPolygonFrame(const MutableImageView image, const Vec2 (&input)[N], const JoinStyle joinStyle,
			const double innerThickness, const double outerThickness, const Color color,
			const ImagePixel::BlendMode blendMode, const EnableAntialiasing aa, const ImageDraw::DstAlpha dstAlpha)
		{
			if (joinStyle == JoinStyle::Round)
			{
				DrawSmallPolygonFrameByDistance(MakeImageDrawView(image), input, innerThickness, outerThickness, color, blendMode, aa, dstAlpha);
				return;
			}
			if (image.isEmpty() || (innerThickness < 0.0) || (outerThickness < 0.0)
				|| ((innerThickness == 0.0) && (outerThickness == 0.0))
				|| ((blendMode != ImagePixel::BlendMode::Overwrite) && (color.a == 0))) return;
			Vec2 points[N];
			const size_t count = detail::NormalizeSmallPolygonRing(input, points);
			if (count == 0) return;
			const std::span<const Vec2> contour{points, count};
			ConvexStrokePiece polygons[N * 4];
			BoundsD bounds;
			if (innerThickness == outerThickness)
			{
				const size_t polygonCount = MakeJoinedFramePolygons(contour, joinStyle, innerThickness, polygons, bounds);
				const std::span<const ConvexStrokePiece> parts{polygons, polygonCount};
				const ImageDrawView view = MakeImageDrawView(image);
				if (aa == EnableAntialiasing::Yes) DrawJoinedFramePolygons<true>(view, parts, bounds, color, blendMode, dstAlpha);
				else DrawJoinedFramePolygons<false>(view, parts, bounds, color, blendMode, dstAlpha);
				return;
			}
			const size_t innerCount = (innerThickness == 0.0) ? 0
				: MakeJoinedFramePolygons(contour, joinStyle, innerThickness, polygons, bounds);
			const size_t outerCount = (outerThickness == 0.0) ? 0
				: MakeJoinedFramePolygons(contour, joinStyle, outerThickness, polygons + innerCount, bounds);
			const std::span<const ConvexStrokePiece> parts{polygons, innerCount + outerCount};
			const ImageDrawView view = MakeImageDrawView(image);
			if (aa == EnableAntialiasing::Yes) DrawJoinedFramePolygons<true, true>(view, parts, bounds, color, blendMode, dstAlpha, contour, innerCount);
			else DrawJoinedFramePolygons<false, true>(view, parts, bounds, color, blendMode, dstAlpha, contour, innerCount);
		}

		// Triangle / Quad offsets use the original even-odd interior. Moving vertices
		// first cannot preserve concave corners, crossings, or a collapsing inner hole.
		template <size_t N>
		void DrawSmallPolygonFrameByDistance(
			const ImageDrawView view,
			const Vec2 (&input)[N],
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const ImageDraw::DstAlpha dstAlpha)
		{
			static_assert((N == 3) || (N == 4));
			if ((view.data == nullptr) || (innerThickness < 0.0) || (outerThickness < 0.0)
				|| ((innerThickness == 0.0) && (outerThickness == 0.0))
				|| ((blendMode != ImagePixel::BlendMode::Overwrite) && (color.a == 0)))
			{
				return;
			}

			Vec2 points[N];
			const size_t count = detail::NormalizeSmallPolygonRing(input, points);
			if (count == 0) return;

			struct Edge
			{
				Vec2 from, to, delta;
				double lengthSq, inverseLengthSq;
				Vec2 support[4];
			};
			Edge edges[N];
			BoundsD bounds;
			for (size_t i = 0; i < count; ++i)
			{
				Vec2 from = points[i], to = points[(i + 1) % count];
				// Canonical edge direction keeps rounding independent of contour winding.
				if ((to.y < from.y) || ((to.y == from.y) && (to.x < from.x))) std::swap(from, to);
				const Vec2 delta = to - from;
				edges[i] = { from, to, delta, delta.lengthSq(), (1.0 / delta.lengthSq()), {} };
				const double length = delta.length();
				const Vec2 dir = delta / length;
				const double radius = Max(innerThickness, outerThickness) + 0.5;
				const OrientedRectBasis basis{ (from + to) * 0.5, dir, Vec2{ -dir.y, dir.x }, length * 0.5, radius };
				MakeOrientedRectPoints(basis, radius, 0.0, edges[i].support);
				bounds.include(points[i]);
			}
			const bool aa = (enableAntialiasing == EnableAntialiasing::Yes);
			const double support = outerThickness + (aa ? 0.5 : 0.0);
			int32 x0 = FloorToInt(bounds.minX - support), x1 = CeilToInt(bounds.maxX + support);
			int32 y0 = FloorToInt(bounds.minY - support), y1 = CeilToInt(bounds.maxY + support);
			if (!ClipRectI(x0, y0, x1, y1, view.width, view.height)) return;

			const ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			std::vector<uint8> coverage(static_cast<size_t>(x1 - x0));
			for (int32 y = y0; y < y1; ++y)
			{
				const double py = y + 0.5;
				double crossings[N];
				size_t crossingCount = 0;
				for (size_t i = 0; i < count; ++i)
				{
					const Vec2 from = edges[i].from, to = edges[i].to;
					if ((from.y <= py) && (py < to.y))
					{
						crossings[crossingCount++] = from.x + (to.x - from.x) * (py - from.y) / (to.y - from.y);
					}
				}
				std::sort(crossings, crossings + crossingCount);
				// A union of conservative edge rectangles bounds the distance band.
				// Skip the empty center and merge overlaps before any color is applied.
				SpanI spans[N];
				size_t spanCount = 0;
				for (size_t i = 0; i < count; ++i)
				{
					int32 begin, end;
					if (GetConvexPolygonSpanAtY(edges[i].support, 4, y, begin, end))
					{
						begin = Max(begin, x0); end = Min(end, x1);
						if (begin < end) spans[spanCount++] = { begin, end };
					}
				}
				std::sort(spans, spans + spanCount, [](const SpanI& a, const SpanI& b) { return a.x0 < b.x0; });
				size_t crossing = 0;
				for (size_t span = 0; span < spanCount;)
				{
					const int32 begin = spans[span].x0;
					int32 end = spans[span++].x1;
					while ((span < spanCount) && (spans[span].x0 <= end)) end = Max(end, spans[span++].x1);
					for (int32 x = begin; x < end; ++x)
					{
						const Vec2 p{ x + 0.5, py };
						while ((crossing < crossingCount) && (crossings[crossing] <= p.x)) ++crossing;
						const bool inside = ((crossing % 2) != 0);
						double distanceSq = std::numeric_limits<double>::infinity();
						for (size_t i = 0; i < count; ++i)
						{
							const Edge& edge = edges[i];
							const Vec2 v = p - edge.from;
							const double along = v.dot(edge.delta);
							const double beyond = Max(Max(-along, along - edge.lengthSq), 0.0);
							const double across = v.cross(edge.delta);
							distanceSq = Min(distanceSq, (across * across + beyond * beyond) * edge.inverseLengthSq);
						}
						uint8 value;
						if (aa)
						{
							const double sd = std::sqrt(distanceSq) * (inside ? -1.0 : 1.0);
							// Equivalent to outer minus inner coverage, with an exact plateau
							// for subpixel widths instead of cancellation between two ramps.
							value = ToCoverage(Min(innerThickness + outerThickness,
								Min(outerThickness + 0.5 - sd, innerThickness + 0.5 + sd)));
						}
						else
						{
							const double width = (inside ? innerThickness : outerThickness);
							value = ((distanceSq <= width * width) ? 255 : 0);
						}
						coverage[static_cast<size_t>(x - begin)] = value;
					}
					WriteCoverageSpan(writer, view.data + static_cast<size_t>(y) * view.stride + begin,
						coverage.data(), static_cast<size_t>(end - begin));
				}
			}
		}

		template <class PointType>
		void FillPolygonAA4x4InBounds(
			const ImageDrawView view,
			const PolygonContourView<PointType>* contours,
			const size_t contourCount,
			const Vec2& offset,
			const RectF& boundingRect,
			const ImagePixel::detail::SolidColorWriter& writer)
		{
			if ((view.data == nullptr) || (contours == nullptr) || (contourCount == 0))
			{
				return;
			}

			if (!(0.0 < boundingRect.w) || !(0.0 < boundingRect.h))
			{
				return;
			}

			int32 x0 = FloorToInt(boundingRect.x);
			int32 y0 = FloorToInt(boundingRect.y);
			int32 x1 = CeilToInt(boundingRect.x + boundingRect.w);
			int32 y1 = CeilToInt(boundingRect.y + boundingRect.h);

			--x0;
			--y0;
			++x1;
			++y1;

			if (!ClipRectI(x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			const size_t rowLength = static_cast<size_t>(x1 - x0);
			std::vector<uint8> coverage(rowLength);
			std::vector<double> intersections;
			size_t edgeCount = 0;
			for (size_t c = 0; c < contourCount; ++c)
			{
				edgeCount += contours[c].count;
			}
			intersections.reserve(edgeCount);

			for (int32 y = y0; y < y1; ++y)
			{
				std::fill(coverage.begin(), coverage.end(), uint8{ 0 });
				for (int32 sy = 0; sy < 4; ++sy)
				{
					const double py = y + (sy * 2.0 + 1.0) * 0.125;
					intersections.clear();
					for (size_t c = 0; c < contourCount; ++c)
					{
						const auto& contour = contours[c];
						if ((contour.points == nullptr) || (contour.count < 3))
						{
							continue;
						}
						for (size_t i = 0, j = contour.count - 1; i < contour.count; j = i++)
						{
							const Vec2 pi = AddOffset(contour.points[i], offset);
							const Vec2 pj = AddOffset(contour.points[j], offset);
							if ((pi.y > py) != (pj.y > py))
							{
								// Keep the point-sampling expression's rounding at boundary ties.
								intersections.push_back((pj.x - pi.x) * (py - pi.y) / (pj.y - pi.y) + pi.x);
							}
						}
					}
					std::sort(intersections.begin(), intersections.end());
					for (size_t i = 0; i + 1 < intersections.size(); i += 2)
					{
						AddSubpixelSpan4(coverage, x0, x1, intersections[i], intersections[i + 1]);
					}
				}
				ConvertSampleCounts4x4ToCoverage(coverage);
				Color* row = view.data + static_cast<size_t>(y) * view.stride + static_cast<size_t>(x0);
				WriteCoverageSpan(writer, row, coverage.data(), rowLength);
			}
		}

		template <class PointType>
		void FillPolygonAA4x4(
			const ImageDrawView view,
			const PolygonContourView<PointType>* contours,
			const size_t contourCount,
			const Vec2& offset,
			const ImagePixel::detail::SolidColorWriter& writer)
		{
			BoundsD bounds;

			if (!GetPolygonBounds(contours, contourCount, offset, bounds))
			{
				return;
			}

			FillPolygonAA4x4InBounds(
				view,
				contours,
				contourCount,
				offset,
				RectF{ bounds.minX, bounds.minY, bounds.maxX - bounds.minX, bounds.maxY - bounds.minY },
				writer
			);
		}

		template <class PointType>
		void FillPolygonInternal(
			const ImageDrawView view,
			const PolygonContourView<PointType>* contours,
			const size_t contourCount,
			const Vec2& offset,
			const RectF* boundingRect,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const ImageDraw::DstAlpha dstAlpha,
			const Color color)
		{
			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			if ((contours == nullptr) || (contourCount == 0))
			{
				return;
			}

			ImagePixel::detail::SolidColorWriter writer{
				blendMode,
				color,
				ToDstAlphaMode(dstAlpha)
			};

			if (enableAntialiasing == EnableAntialiasing::Yes)
			{
				if (boundingRect)
				{
					FillPolygonAA4x4InBounds(view, contours, contourCount, offset, *boundingRect, writer);
				}
				else
				{
					FillPolygonAA4x4(view, contours, contourCount, offset, writer);
				}
			}
			else
			{
				FillPolygonNoAA(view, contours, contourCount, offset, writer);
			}
		}

		// Approximate one quadrant in local coordinates, then reflect it exactly.
		// On a convex or concave quadrant the largest chord deviation occurs where
		// its normal is parallel to the boundary normal. Split at that point.
		[[nodiscard]]
		Array<Vec2> MakeSuperEllipseFrameContour(const double a, const double b, const double n)
		{
			if (n == 1.0)
			{
				return { Vec2{ 0, -b }, Vec2{ a, 0 }, Vec2{ 0, b }, Vec2{ -a, 0 } };
			}

			Array<Vec2> points;
			points.reserve(64);
			points.push_back(Vec2{ 0, b });
			const double inverseN = (1.0 / n);
			const double normalExponent = (n / Abs(n - 1.0));
			const auto append = [&](auto&& self, const Vec2 from, const Vec2 to, const int32 depth) -> void
			{
				const Vec2 chord = (to - from);
				const double nx = (a * Abs(chord.y)), ny = (b * Abs(chord.x));
				const double ratio = std::pow((Min(nx, ny) / Max(nx, ny)), normalExponent);
				const double large = std::pow((1.0 / (1.0 + ratio)), inverseN);
				const double small = std::pow((ratio / (1.0 + ratio)), inverseN);
				const bool smallX = ((nx < ny) == (1.0 < n));
				const Vec2 middle{ (a * (smallX ? small : large)), (b * (smallX ? large : small)) };
				const double cross = chord.cross(middle - from);
				constexpr double MaxError = 0.125;
				if ((depth < 16) && ((MaxError * MaxError * chord.lengthSq()) < (cross * cross)))
				{
					self(self, from, middle, (depth + 1));
					self(self, middle, to, (depth + 1));
				}
				else
				{
					points.push_back(to);
				}
			};
			append(append, Vec2{ 0, b }, Vec2{ a, 0 }, 0);

			const size_t quarter = (points.size() - 1);
			points.resize(quarter * 4);
			for (size_t i = 0; i <= quarter; ++i)
			{
				const Vec2 p = points[i];
				points[i] = Vec2{ p.x, -p.y };
				if (i < quarter) points[quarter * 2 - i] = p;
				if (i > 0) points[quarter * 4 - i] = Vec2{ -p.x, -p.y };
				if ((0 < i) && (i < quarter)) points[quarter * 2 + i] = Vec2{ -p.x, p.y };
			}
			return points;
		}

		// A small analytic shape produces a bounded number of intervals per sample row.
		// Union before counting coverage keeps joins and overlapping parts single-covered.
		template <size_t MaxSpans, class Scan>
		void DrawSampledSpans(const ImageDrawView view, const BoundsD& bounds, const Color color,
			const ImagePixel::BlendMode blendMode, const EnableAntialiasing aa, Scan&& scan)
		{
			int32 x0, y0, x1, y1;
			if (!ClipBoundsToImage(bounds, x0, y0, x1, y1, view.width, view.height)) return;
			const int32 samples = (aa == EnableAntialiasing::Yes ? 4 : 1);
			std::vector<uint8> coverage(samples == 4 ? static_cast<size_t>(x1 - x0) : 0);
			const ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(ImageDraw::DstAlpha::UseStored) };
			for (int32 y = y0; y < y1; ++y)
			{
				SpanI pixelSpans[MaxSpans * 4];
				size_t pixelCount = 0;
				Color* row = view.data + static_cast<size_t>(y) * view.stride;
				for (int32 sy = 0; sy < samples; ++sy)
				{
					SpanI spans[MaxSpans];
					size_t count = 0;
					const auto add = [&](const double left, const double right)
					{
						const int32 begin = CeilToInt(Clamp(left, double(x0), double(x1)) * samples - 0.5);
						const int32 end = CeilToInt(Clamp(right, double(x0), double(x1)) * samples - 0.5);
						if (begin < end) spans[count++] = { begin, end };
					};
					scan(y + (sy + 0.5) / samples, add);
					for (const SpanI& span : SortAndMergeSpans(std::span<SpanI>{ spans, count }))
					{
						if (samples == 4)
						{
							AddSubpixelSamples4(coverage, span.x0 - x0 * 4, span.x1 - x0 * 4);
							pixelSpans[pixelCount++] = { span.x0 / 4, (span.x1 + 3) / 4 };
						}
						else writer.write(row + span.x0, static_cast<size_t>(span.x1 - span.x0));
					}
				}
				if (samples == 4) WriteAndClearSampleSpans4x4(writer, row, x0, coverage, { pixelSpans, pixelCount });
			}
		}

		// Convex parts and disks are rasterized as a union, with row-local active parts.
		// This avoids both geometric Boolean operations and repeated alpha composition.
		class SampledShape
		{
			struct Piece
			{
				ConvexStrokePiece polygon;
				Circle disk{ 0, 0, 0 };
				double minY, maxY;
			};
			ImageDrawView m_view;
			BoundsD m_bounds;
			std::vector<Piece> m_pieces;

			bool visible(const BoundsD& b) const
			{
				return ((0 < b.maxX) && (b.minX < m_view.width) && (0 < b.maxY) && (b.minY < m_view.height));
			}

		public:

			explicit SampledShape(const ImageDrawView view) : m_view{ view } {}

			void polygon(const std::span<const Vec2> points)
			{
				Piece piece;
				BoundsD bounds;
				piece.polygon.set(points, bounds);
				if (!visible(bounds)) return;
				piece.minY = bounds.minY; piece.maxY = bounds.maxY;
				m_bounds.include({ bounds.minX, bounds.minY });
				m_bounds.include({ bounds.maxX, bounds.maxY });
				m_pieces.push_back(std::move(piece));
			}

			void triangle(const Vec2 a, const Vec2 b, const Vec2 c)
			{
				const Vec2 points[]{ a, b, c };
				polygon(points);
			}

			void disk(const Vec2 center, const double radius)
			{
				if (radius <= 0) return;
				BoundsD bounds; bounds.includeCircle(center, radius);
				if (!visible(bounds)) return;
				Piece piece;
				piece.disk = Circle{ center, radius };
				piece.minY = bounds.minY; piece.maxY = bounds.maxY;
				m_bounds.include({ bounds.minX, bounds.minY });
				m_bounds.include({ bounds.maxX, bounds.maxY });
				m_pieces.push_back(std::move(piece));
			}

			void cap(const Vec2 center, const Vec2 outward, const double half, const LineCap style)
			{
				if (style == LineCap::Round) disk(center, half);
				else if (style == LineCap::Square)
				{
					const Vec2 across = (Vec2{ -outward.y, outward.x } * half), along = (outward * half);
					const Vec2 points[]{ center + across, center + across + along, center - across + along, center - across };
					polygon(points);
				}
			}

			void stroke(const std::span<const Vec2> points, const double thickness, const LineCap startCap, const LineCap endCap,
				const Vec2* startCut = nullptr, const Vec2* endCut = nullptr)
			{
				if (points.size() < 2) return;
				const double half = (thickness * 0.5);
				Vec2 lastDirection{ 0, 0 };
				bool first = true;
				for (size_t i = 1; i < points.size(); ++i)
				{
					const Vec2 delta = (points[i] - points[i - 1]);
					const double length = delta.length();
					if (length == 0) continue;
					const Vec2 direction = (delta / length), across = (Vec2{ -direction.y, direction.x } * half);
					Vec2 vertices[]{ points[i - 1] + across, points[i] + across, points[i] - across, points[i - 1] - across };
					if (startCut && (i == 1)) { vertices[0] = startCut[0]; vertices[3] = startCut[1]; }
					if (endCut && (i + 1 == points.size())) { vertices[1] = endCut[0]; vertices[2] = endCut[1]; }
					polygon(vertices);
					if (first) cap(points[i - 1], -direction, half, startCap);
					else disk(points[i - 1], half);
					first = false;
					lastDirection = direction;
				}
				if (!first) cap(points.back(), lastDirection, half, endCap);
			}

			void draw(const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa) const
			{
				if (m_pieces.empty()) return;
				int32 x0, y0, x1, y1;
				if (!ClipBoundsToImage(m_bounds, x0, y0, x1, y1, m_view.width, m_view.height)) return;
				const int32 samples = (aa == EnableAntialiasing::Yes ? 4 : 1);
				std::vector<size_t> order(m_pieces.size()), active;
				std::iota(order.begin(), order.end(), size_t{0});
				std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return m_pieces[a].minY < m_pieces[b].minY; });
				std::vector<ConvexStrokePiece::SpanCursor> cursors(m_pieces.size());
				std::vector<SpanI> spans, touched;
				std::vector<uint8> coverage(samples == 4 ? static_cast<size_t>(x1 - x0) : 0);
				size_t next = 0;
				const ImagePixel::detail::SolidColorWriter writer{ mode, color, ToDstAlphaMode(ImageDraw::DstAlpha::UseStored) };
				for (int32 y = y0; y < y1; ++y)
				{
					Color* row = (m_view.data + static_cast<size_t>(y) * m_view.stride);
					touched.clear();
					for (int32 sy = 0; sy < samples; ++sy)
					{
						const double py = (y + (sy + 0.5) / samples);
						std::erase_if(active, [&](size_t i) { return m_pieces[i].maxY <= py; });
						while ((next < order.size()) && (m_pieces[order[next]].minY <= py))
						{
							const size_t i = order[next++];
							if (py < m_pieces[i].maxY) active.push_back(i);
						}
						spans.clear();
						for (const size_t i : active)
						{
							const Piece& piece = m_pieces[i];
							double left, right;
							if (0 < piece.disk.r)
							{
								const double dy = (py - piece.disk.y), r = piece.disk.r;
								const double half = std::sqrt(Max(0.0, (r - dy) * (r + dy)));
								left = piece.disk.x - half; right = piece.disk.x + half;
							}
							else if (!piece.polygon.spanAt(py, cursors[i], left, right)) continue;
							const int32 begin = CeilToInt(Clamp(left, double(x0), double(x1)) * samples - 0.5);
							const int32 end = CeilToInt(Clamp(right, double(x0), double(x1)) * samples - 0.5);
							if (begin < end) spans.push_back({ begin, end });
						}
						for (const SpanI& span : SortAndMergeSpans(std::span<SpanI>{ spans }))
						{
							if (samples == 4)
							{
								AddSubpixelSamples4(coverage, span.x0 - x0 * 4, span.x1 - x0 * 4);
								touched.push_back({ span.x0 / 4, (span.x1 + 3) / 4 });
							}
							else writer.write(row + span.x0, static_cast<size_t>(span.x1 - span.x0));
						}
					}
					if (samples == 4) WriteAndClearSampleSpans4x4(writer, row, x0, coverage, touched);
				}
			}
		};

		struct ImageArrowHead
		{
			Vec2 tip;
			double width;
		};

		struct ImageArrowTerminal
		{
			Vec2 base, tip, normal, shaftNormal;
			Vec2 join[2], head[2];
			bool project = true;
		};

		Optional<ImageArrowTerminal> MakeImageArrowTerminal(const std::span<const Vec2> points, const bool start,
			const double thickness, const ImageArrowHead& head)
		{
			const auto& [tip, width] = head;
			const Vec2 base = (start ? points.front() : points.back()), delta = (tip - base);
			const double length = delta.length();
			if (length == 0) return none;
			const Vec2 direction = (delta / length), normal{ -direction.y, direction.x };
			ImageArrowTerminal result{ base, tip, normal, {}, {}, {base + normal * (width * 0.5), base - normal * (width * 0.5)}, true };
			if (points.size() == 1) return result;
			const Vec2 previous = (start ? points[1] : points[points.size() - 2]);
			const Vec2 shaft = (base - previous).normalized();
			const double cosine = shaft.dot(direction);
			if ((cosine <= 0) || (width * cosine < thickness)) return none;
			result.shaftNormal = (Vec2{ -shaft.y, shaft.x } * (thickness * 0.5));
			result.join[0] = base + normal * (thickness * 0.5 / cosine);
			result.join[1] = base - normal * (thickness * 0.5 / cosine);
			result.project = (((previous + result.shaftNormal - base).dot(direction) <= 0)
				&& ((previous - result.shaftNormal - base).dot(direction) <= 0));
			return result;
		}

		bool DrawImageArrow(const MutableImageView image, Array<Vec2>& points, const double thickness,
			const ImageArrowHead& endHead, const Optional<ImageArrowHead>& startHead, const LineCap startCap,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			points.erase(std::unique(points.begin(), points.end()), points.end());
			if (points.empty()) return false;
			auto end = MakeImageArrowTerminal(points, false, thickness, endHead);
			if (!end) return false;
			Optional<ImageArrowTerminal> start;
			if (startHead)
			{
				start = MakeImageArrowTerminal(points, true, thickness, *startHead);
				if (!start) return false;
				if ((points.size() == 2) && start->project && end->project)
				{
					const auto behind = [](const ImageArrowTerminal& a, const ImageArrowTerminal& b)
					{
						return (((b.join[0] - a.base).dot(a.tip - a.base) <= 0) && ((b.join[1] - a.base).dot(a.tip - a.base) <= 0));
					};
					if (!behind(*start, *end) || !behind(*end, *start)) start->project = end->project = false;
				}
			}
			SampledShape shape{ MakeImageDrawView(image) };
			Vec2 startCut[2];
			if (start) { startCut[0] = start->join[1]; startCut[1] = start->join[0]; }
			shape.stroke(points, thickness, startCap, LineCap::Flat,
				(start && start->project ? startCut : nullptr), (end->project ? end->join : nullptr));
			const auto head = [&](const ImageArrowTerminal& terminal)
			{
				shape.triangle(terminal.tip, terminal.head[0], terminal.head[1]);
				if ((1 < points.size()) && !terminal.project)
				{
					shape.triangle(terminal.base, terminal.base + terminal.shaftNormal, terminal.join[0]);
					shape.triangle(terminal.base, terminal.join[1], terminal.base - terminal.shaftNormal);
				}
			};
			head(*end);
			if (start) head(*start);
			else if (points.size() == 1) shape.cap(end->base, (end->base - end->tip).normalized(), thickness * 0.5, startCap);
			shape.draw(color, mode, aa);
			return true;
		}

		template <bool Double, class Bezier>
		void PaintBezierArrow(const MutableImageView image, const Bezier& curve, const LineCap cap, const double thickness,
			const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa,
			const double error, const int32 budget)
		{
			SIV3D_ASSERT(0 < error);
			SIV3D_ASSERT(1 <= budget && budget <= 4096);
			if (image.isEmpty() || (thickness <= 0) || (size.x <= 0) || (size.y <= 0)) return;
			Array<Vec2> points;
			detail::BezierTessellation::Workspace work;
			const auto flatten = [&](const Bezier& source)
			{
				const detail::BezierTessellation::Curve c{ source };
				detail::BezierTessellation::Flatten(points, work, c, c, error, static_cast<uint32>(budget));
			};
			bool drawn;
			if constexpr (Double)
			{
				const auto heads = detail::FindBezierDoubleArrowHeads(curve, size.y);
				if (!heads) return;
				flatten(curve.subcurve(heads->start.parameter, heads->end.parameter));
				points.front() = heads->start.base; points.back() = heads->end.base;
				drawn = DrawImageArrow(image, points, thickness, { heads->end.tip, thickness + size.x * heads->end.sizeScale },
					ImageArrowHead{ heads->start.tip, thickness + size.x * heads->start.sizeScale }, cap, color, mode, aa);
			}
			else
			{
				const auto head = detail::FindBezierArrowHead(curve, size.y);
				if (!head) return;
				flatten(curve.split(head->parameter).first); points.back() = head->base;
				drawn = DrawImageArrow(image, points, thickness, { head->tip, thickness + size.x * head->sizeScale }, none, cap, color, mode, aa);
			}
			if (!drawn)
			{
				flatten(curve);
				ImageDraw::LineString(image, points, thickness, color, mode, aa, cap, LineCap::Flat);
			}
		}

		template <bool Double>
		void PaintSplineArrow(const MutableImageView image, const std::span<const Bezier3> curves, const LineCap cap, const double thickness,
			const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa,
			const double error, const int32 budget)
		{
			if (image.isEmpty() || curves.empty() || (thickness <= 0) || (size.x <= 0) || (size.y <= 0)) return;
			detail::DoubleArrowHeads<detail::PathArrowHead> heads;
			if constexpr (Double)
			{
				const auto result = detail::FindSplineDoubleArrowHeads(curves, size.y);
				if (!result) return;
				heads = *result;
			}
			else
			{
				const auto result = detail::FindSplineArrowHead(curves, size.y);
				if (!result) return;
				heads = { {0, 0, curves.front().p0, curves.front().p0, 1}, *result };
			}
			Array<Vec2> points;
			detail::BezierTessellation::Workspace work;
			for (size_t i = heads.start.segment; i <= heads.end.segment; ++i)
			{
				const double from = (i == heads.start.segment ? heads.start.parameter : 0);
				const double to = (i == heads.end.segment ? heads.end.parameter : 1);
				const detail::BezierTessellation::Curve curve{ curves[i].subcurve(from, to) };
				detail::BezierTessellation::Append(points, work, curve, curve, error, static_cast<uint32>(budget));
			}
			points.front() = heads.start.base; points.back() = heads.end.base;
			Optional<ImageArrowHead> startHead;
			if constexpr (Double) startHead = ImageArrowHead{ heads.start.tip, thickness + size.x * heads.start.sizeScale };
			if (!DrawImageArrow(image, points, thickness, { heads.end.tip, thickness + size.x * heads.end.sizeScale }, startHead, cap, color, mode, aa))
			{
				detail::BezierTessellation::FlattenPath(points, work, curves, false, error, static_cast<uint32>(budget), [](const auto& c) { return c; });
				ImageDraw::LineString(image, points, thickness, color, mode, aa, cap, LineCap::Flat);
			}
		}

		void ImageArcPoints(Array<Vec2>& points, const detail::CircleArcArrow::Placement& arc, const double thickness)
		{
			points.clear(); points.push_back(arc.start);
			if (arc.shaftSweep == 0) return;
			const double step = (4 * std::asin(std::sqrt(Min(1.0, 0.125 / (2 * (arc.radius + thickness * 0.5))))));
			const int32 segments = static_cast<int32>(Clamp(std::ceil(Abs(arc.shaftSweep) / step), 1.0, 4096.0));
			points.reserve(static_cast<size_t>(segments) + 1);
			for (int32 i = 1; i < segments; ++i)
			{
				const double a = (arc.startAngle + arc.shaftSweep * i / segments);
				points.push_back(arc.center + Vec2{ std::sin(a), -std::cos(a) } * arc.radius);
			}
			points.push_back(arc.base);
		}

		template <bool Double>
		void PaintArcArrow(const MutableImageView image, const Circle& circle, const LineCap cap, const double startAngle, const double angle,
			const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (thickness <= 0) || (size.x <= 0) || (size.y <= 0)) return;
			detail::CircleArcArrow::Placement arc, shaft;
			Optional<ImageArrowHead> startHead;
			double width;
			if constexpr (Double)
			{
				const auto p = detail::CircleArcArrow::PlaceDouble(circle, startAngle, angle, size.y);
				if (!p) return;
				arc = shaft = p->arc;
				shaft.start = p->startBase; shaft.base = p->endBase;
				shaft.startAngle += p->headSweep; shaft.shaftSweep = arc.sweep - 2 * p->headSweep;
				width = thickness + size.x * p->sizeScale;
				startHead = ImageArrowHead{ arc.start, width };
			}
			else
			{
				const auto p = detail::CircleArcArrow::Place(circle, startAngle, angle, size.y);
				if (!p) return;
				arc = shaft = *p; width = thickness + size.x * p->sizeScale;
			}
			Array<Vec2> points; ImageArcPoints(points, shaft, thickness);
			if (!DrawImageArrow(image, points, thickness, { arc.tip, width }, startHead, cap, color, mode, aa))
			{
				arc.base = arc.tip; arc.shaftSweep = arc.sweep;
				ImageArcPoints(points, arc, thickness);
				ImageDraw::LineString(image, points, thickness, color, mode, aa, cap, LineCap::Flat);
			}
		}

		struct RoundedImageOutline
		{
			RectF rect;
			std::array<double, 4> radii;

			bool spanAt(const double y, double& left, double& right) const
			{
				if ((y < rect.y) || (rect.y + rect.h <= y)) return false;
				const auto inset = [](const double r, const double distance)
				{
					return (distance < r) ? (r - std::sqrt(Max(0.0, distance * (2 * r - distance)))) : 0.0;
				};
				const double top = y - rect.y, bottom = rect.y + rect.h - y;
				left = rect.x + Max(inset(radii[0], top), inset(radii[3], bottom));
				right = rect.x + rect.w - Max(inset(radii[1], top), inset(radii[2], bottom));
				return (left < right);
			}
		};

		[[nodiscard]]
		std::vector<PolygonContourView<Vec2>> MakePolygonContourViews(const Polygon& polygon)
		{
			std::vector<PolygonContourView<Vec2>> contours;

			const auto& outer = polygon.outer();
			if (outer.size() >= 3)
			{
				contours.push_back(PolygonContourView<Vec2>{ outer.data(), outer.size() });
			}

			for (const auto& inner : polygon.inners())
			{
				if (inner.size() >= 3)
				{
					contours.push_back(PolygonContourView<Vec2>{ inner.data(), inner.size() });
				}
			}

			return contours;
		}

		void FillContour(
			const ImageDrawView view,
			const Polygon& polygon,
			const Vec2& offset,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const ImageDraw::DstAlpha dstAlpha)
		{
			if (polygon.isEmpty())
			{
				return;
			}

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			std::vector<PolygonContourView<Vec2>> contours = MakePolygonContourViews(polygon);

			if (contours.empty())
			{
				return;
			}

			const RectF baseRect = polygon.boundingRect();
			const RectF offsetRect{
				baseRect.x + offset.x,
				baseRect.y + offset.y,
				baseRect.w,
				baseRect.h
			};

			FillPolygonInternal(view, contours.data(), contours.size(), offset, &offsetRect, blendMode, enableAntialiasing, dstAlpha, color);
		}

		template <class PointType>
		void FillContour(
			const ImageDrawView view,
			const std::span<const PointType> points,
			const Vec2& offset,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const ImageDraw::DstAlpha dstAlpha)
		{
			if ((view.data == nullptr) || (points.size() < 3))
			{
				return;
			}

			const PolygonContourView<PointType> contour{ points.data(), points.size() };
			FillPolygonInternal(view, &contour, 1, offset, nullptr, blendMode, enableAntialiasing, dstAlpha, color);
		}

		template <class PointType>
		void StrokeContour(
			const ImageDrawView view,
			const std::span<const PointType> points,
			const Vec2& offset,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const ImageDraw::DstAlpha dstAlpha)
		{
			if ((view.data == nullptr) || (points.size() < 3) || !(0.0 < thickness))
			{
				return;
			}

			std::vector<StrokePrimitive> primitives;
			std::vector<Vec2> effectivePoints;
			AppendClosedStrokePrimitives(view, points.data(), points.size(), offset, thickness,
				primitives, effectivePoints);
			DrawStrokePrimitives(view, primitives, thickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void StrokeContour(
			const ImageDrawView view,
			const Polygon& polygon,
			const Vec2& offset,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const ImageDraw::DstAlpha dstAlpha)
		{
			if ((view.data == nullptr) || polygon.isEmpty() || !(0.0 < thickness))
			{
				return;
			}

			size_t pointCount = polygon.outer().size();
			for (const auto& hole : polygon.inners())
			{
				pointCount += hole.size();
			}
			std::vector<StrokePrimitive> primitives;
			primitives.reserve(pointCount * 2);
			std::vector<Vec2> effectivePoints;
			const auto append = [&](const Array<Vec2>& contour)
			{
				AppendClosedStrokePrimitives(view, contour.data(), contour.size(), offset, thickness,
					primitives, effectivePoints);
			};
			append(polygon.outer());
			for (const auto& hole : polygon.inners())
			{
				append(hole);
			}
			DrawStrokePrimitives(view, primitives, thickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		// Overwrite white on transparent black so every channel receives coverage.
		template <class Geometry>
		bool RasterizeMask(const Geometry& geometry, const MutableImageView dst, const ShapeMaskOptions& options)
		{
			if (not dst)
			{
				return false;
			}

			const ImageDrawView view = MakeImageDrawView(dst);
			const Vec2 origin = options.origin.value_or(dst.size() * 0.5);
			if (options.thickness)
			{
				StrokeContour(view, geometry, origin, *options.thickness, Color{ 255 },
					ImagePixel::BlendMode::Overwrite, options.antialiasing, ImageDraw::DstAlpha::UseStored);
			}
			else
			{
				FillContour(view, geometry, origin, Color{ 255 },
					ImagePixel::BlendMode::Overwrite, options.antialiasing, ImageDraw::DstAlpha::UseStored);
			}
			return true;
		}

	}

	namespace ImageProcessing
	{
		Image ShapeMask(const Shape2D& shape, const Size size, const ShapeMaskOptions& options)
		{
			Image result{ size, Color{ 0, 0 } };
			RasterizeMask(std::span<const Float2>{ shape.vertices() }, result, options);
			return result;
		}

		bool ShapeMask(const Shape2D& shape, const MutableImageView dst, const ShapeMaskOptions& options)
		{
			dst.fill(Color{ 0, 0 });
			return RasterizeMask(std::span<const Float2>{ shape.vertices() }, dst, options);
		}

		Image ShapeMask(const Polygon& polygon, const Size size, const ShapeMaskOptions& options)
		{
			Image result{ size, Color{ 0, 0 } };
			RasterizeMask(polygon, result, options);
			return result;
		}

		bool ShapeMask(const Polygon& polygon, const MutableImageView dst, const ShapeMaskOptions& options)
		{
			dst.fill(Color{ 0, 0 });
			return RasterizeMask(polygon, dst, options);
		}

		Image ShapeMask(const std::span<const Vec2> points, const Size size, const ShapeMaskOptions& options)
		{
			Image result{ size, Color{ 0, 0 } };
			RasterizeMask(points, result, options);
			return result;
		}

		bool ShapeMask(const std::span<const Vec2> points, const MutableImageView dst, const ShapeMaskOptions& options)
		{
			dst.fill(Color{ 0, 0 });
			return RasterizeMask(points, dst, options);
		}
	}

	namespace detail::ImageShape
	{
		void Rounded(const MutableImageView image, const RectF& rect, std::array<double, 4> radii, const Color color,
			const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (rect.w <= 0) || (rect.h <= 0)) return;
			RectCornerGeometry::NormalizeCornerRadii(radii[0], radii[1], radii[2], radii[3], rect.w, rect.h);
			if ((radii[0] == radii[1]) && (radii[0] == radii[2]) && (radii[0] == radii[3]))
			{
				ImageDraw::Fill(image, RoundRect{ rect, radii[0] }, color, mode, aa);
				return;
			}
			const RoundedImageOutline outline{ rect, radii };
			BoundsD bounds; bounds.include(rect.pos); bounds.include(rect.br());
			DrawSampledSpans<1>(MakeImageDrawView(image), bounds, color, mode, aa,
				[&](const double y, auto&& add) { double l, r; if (outline.spanAt(y, l, r)) add(l, r); });
		}

		void RoundedFrame(const MutableImageView image, const RectF& rect, std::array<double, 4> radii, const double inner, const double outer,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (rect.w <= 0) || (rect.h <= 0) || (inner < 0) || (outer < 0) || (inner + outer == 0)) return;
			RectCornerGeometry::NormalizeCornerRadii(radii[0], radii[1], radii[2], radii[3], rect.w, rect.h);
			if ((radii[0] == radii[1]) && (radii[0] == radii[2]) && (radii[0] == radii[3]))
			{
				ImageDraw::RoundRectFrame(image, RoundRect{ rect, radii[0] }, inner, outer, color, mode, aa);
				return;
			}
			RoundedImageOutline outside{ rect.stretched(outer), radii }, inside{ rect.stretched(-inner), radii };
			for (size_t i = 0; i < 4; ++i) { outside.radii[i] += outer; inside.radii[i] -= inner; }
			const bool hole = ((inside.rect.w > 0) && (inside.rect.h > 0));
			if (hole) RectCornerGeometry::NormalizeCornerRadii(inside.radii[0], inside.radii[1], inside.radii[2], inside.radii[3], inside.rect.w, inside.rect.h);
			BoundsD bounds; bounds.include(outside.rect.pos); bounds.include(outside.rect.br());
			DrawSampledSpans<2>(MakeImageDrawView(image), bounds, color, mode, aa,
				[&](const double y, auto&& add)
				{
					double l, r, il, ir;
					if (!outside.spanAt(y, l, r)) return;
					if (hole && inside.spanAt(y, il, ir)) { add(l, Min(r, il)); add(Max(l, ir), r); }
					else add(l, r);
				});
		}

		void Balloon(const MutableImageView image, const RoundRect& shape, const Vec2& target, const double tailWidth,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (shape.w <= 0) || (shape.h <= 0)) return;
			const RoundRect normalized{ shape.rect, Min(Abs(shape.r), Min(shape.w, shape.h) * 0.5) };
			const auto placement = RoundRectBalloon::Place(normalized, target, tailWidth);
			if (!placement) { ImageDraw::Fill(image, normalized, color, mode, aa); return; }
			const auto& p = *placement;
			const double r = p.body.r;
			const RoundedImageOutline body{ p.body.rect, { r, r, r, r } };
			BoundsD bounds; bounds.include(p.body.rect.pos); bounds.include(p.body.rect.br());
			const Vec2 vertices[]{ p.base0, p.tip, p.base1 };
			ConvexStrokePiece triangle; triangle.set(vertices, bounds);
			ConvexStrokePiece::SpanCursor cursor;
			DrawSampledSpans<2>(MakeImageDrawView(image), bounds, color, mode, aa,
				[&](const double y, auto&& add)
				{
					double l, right;
					if (body.spanAt(y, l, right)) add(l, right);
					if (triangle.spanAt(y, cursor, l, right)) add(l, right);
				});
		}

		void BalloonFrame(const MutableImageView image, const RoundRect& shape, const Vec2& target, const double tailWidth, const double thickness,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (shape.w <= 0) || (shape.h <= 0) || (thickness <= 0)) return;
			const RoundRect normalized{ shape.rect, Min(Abs(shape.r), Min(shape.w, shape.h) * 0.5) };
			const auto placement = RoundRectBalloon::Place(normalized, target, tailWidth);
			if (!placement) { ImageDraw::RoundRectFrame(image, normalized, thickness * 0.5, thickness * 0.5, color, mode, aa); return; }
			RoundRectBalloon::Contour contour;
			RoundRectBalloon::MakeContour(contour, *placement, 1.0f);
			ImageDraw::ClosedLineString(image, contour.points(), thickness, color, mode, aa);
		}
		void Crescent(const MutableImageView image, const Circle& circle, const double openingAngle, const double width,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty()) return;
			const auto shape = detail::CircularShapes::PlaceCrescent(circle, openingAngle, width);
			if (!shape) return;
			if (shape->circleOnly) { ImageDraw::Fill(image, shape->circle, color, mode, aa); return; }
			const Vec2 cutCenter = (circle.center + shape->axis * width);
			const double r = shape->circle.r;
			BoundsD bounds; bounds.includeCircle(circle.center, r);
			DrawSampledSpans<2>(MakeImageDrawView(image), bounds, color, mode, aa,
				[&](const double y, const auto& add)
				{
					const double dy = (y - circle.y);
					if (r <= Abs(dy)) return;
					const double half = std::sqrt((r - dy) * (r + dy));
					const double left = (circle.x - half), right = (circle.x + half);
					const double cutY = (y - cutCenter.y);
					if (r <= Abs(cutY)) { add(left, right); return; }
					const double cutHalf = std::sqrt((r - cutY) * (r + cutY));
					add(left, Min(right, cutCenter.x - cutHalf));
					add(Max(left, cutCenter.x + cutHalf), right);
				});
		}

		void Teardrop(const MutableImageView image, const Circle& circle, const Vec2& tip,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty()) return;
			const auto shape = detail::CircularShapes::PlaceTeardrop(circle, tip);
			if (!shape) return;
			if (shape->circleOnly) { ImageDraw::Fill(image, shape->circle, color, mode, aa); return; }
			const double r = shape->circle.r;
			const Vec2 along = (shape->axis * (r * shape->tangentCos));
			const Vec2 across = (Vec2{ -shape->axis.y, shape->axis.x } * (r * shape->tangentSin));
			const Vec2 points[]{ circle.center + along + across, tip, circle.center + along - across };
			BoundsD bounds; bounds.includeCircle(circle.center, r);
			ConvexStrokePiece triangle; triangle.set(points, bounds);
			ConvexStrokePiece::SpanCursor cursor;
			DrawSampledSpans<2>(MakeImageDrawView(image), bounds, color, mode, aa,
				[&](const double y, const auto& add)
				{
					const double dy = (y - circle.y);
					if (Abs(dy) < r)
					{
						const double half = std::sqrt((r - dy) * (r + dy));
						add(circle.x - half, circle.x + half);
					}
					double left, right;
					if (triangle.spanAt(y, cursor, left, right)) add(left, right);
				});
		}
		void CircleArc(const MutableImageView image, const Circle& circle, const LineCap startCap, const LineCap endCap,
			const double startAngle, const double angle, const double innerThickness, const double outerThickness,
			const Color color, const ImagePixel::BlendMode blendMode, const EnableAntialiasing enableAntialiasing,
			const ImageDraw::DstAlpha dstAlpha)
		{
			if (image.isEmpty() || !(0.0 < circle.r) || !(0.0 <= innerThickness) || !(0.0 <= outerThickness)
				|| ((innerThickness == 0.0) && (outerThickness == 0.0))
				|| (((startCap == LineCap::Flat) && (endCap == LineCap::Flat)) && !HasNonZeroSweep(angle)))
			{
				return;
			}
			if (IsFullCircleSweep(angle))
			{
				ImageDraw::CircleFrame(image, circle, innerThickness, outerThickness, color, blendMode, enableAntialiasing, dstAlpha);
				return;
			}
			const double innerRadius = Max(0.0, circle.r - innerThickness), outerRadius = (circle.r + outerThickness);
			const CircleSectorData sector = MakeCircleSectorData(startAngle, angle);
			if (enableAntialiasing == EnableAntialiasing::Yes)
			{
				FillCircleArcBySpans<true>(MakeImageDrawView(image), circle, sector, innerRadius, outerRadius, (angle < 0 ? endCap : startCap), (angle < 0 ? startCap : endCap), color, blendMode, dstAlpha);
			}
			else
			{
				FillCircleArcBySpans<false>(MakeImageDrawView(image), circle, sector, innerRadius, outerRadius, (angle < 0 ? endCap : startCap), (angle < 0 ? startCap : endCap), color, blendMode, dstAlpha);
			}
		}
		void CircleTrimmedArc(const MutableImageView image, const Circle& circle, const double startAngle, const double angle,
			const double innerThickness, const double outerThickness, const double trim,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (angle == 0.0) || ((innerThickness + outerThickness) <= 0.0)) return;
			const double radius = Abs(circle.r);
			const double inner = Max(radius - innerThickness, 0.0), outer = (radius + outerThickness);
			if (outer <= inner) return;
			if ((trim <= 0.0) || IsFullCircleSweep(angle))
			{
				// Normalize the visible band before using the ordinary Image arc/frame path.
				CircleArc(image, Circle{ circle.center, outer }, LineCap::Flat, LineCap::Flat,
					startAngle, angle, (outer - inner), 0.0, color, mode, aa);
				return;
			}
			const CircleSectorData sector = MakeCircleSectorData(startAngle, angle);
			const bool major = (Math::Pi < sector.sweep);
			if ((outer <= trim) || (!major && (outer * std::sin(sector.sweep * 0.5) <= trim))) return;
			const Vec2 startNormal{ -sector.startDir.y, sector.startDir.x };
			const Vec2 endNormal{ sector.endDir.y, -sector.endDir.x };
			const double innerRadius = Max(inner, trim);
			const double innerSq = (innerRadius * innerRadius), outerSq = (outer * outer);
			BoundsD bounds;
			IncludeCircleSectorOuterBounds(bounds, circle, sector, outer);
			IncludeCircleSectorPoint(bounds, circle, sector.startDir, innerRadius);
			IncludeCircleSectorPoint(bounds, circle, sector.endDir, innerRadius);
			// Each of two ring spans intersects at most three convex angular regions.
			DrawSampledSpans<6>(MakeImageDrawView(image), bounds, color, mode, aa,
				[&](const double y, const auto& add)
				{
					const double dy = (y - circle.y), dySq = (dy * dy);
					if (outerSq <= dySq) return;
					const auto addTrimmed = [&](const double left, const double right)
					{
						double l = left, r = right;
						if (!major)
						{
							if (ClipOffsetSectorSpan(l, r, startNormal, dy, trim)
								&& ClipOffsetSectorSpan(l, r, endNormal, dy, trim)) add(circle.x + l, circle.x + r);
							return;
						}
						// Beyond a boundary ray's forward quadrant its nearest point is the
						// center. The middle region therefore joins the sides with radius trim.
						if (ClipOffsetSectorSpan(l, r, startNormal, dy, trim)
							&& ClipSectorSpan(l, r, sector.startDir, dy)) add(circle.x + l, circle.x + r);
						l = left; r = right;
						if (ClipOffsetSectorSpan(l, r, endNormal, dy, trim)
							&& ClipSectorSpan(l, r, sector.endDir, dy)) add(circle.x + l, circle.x + r);
						l = left; r = right;
						if (ClipSectorSpan(l, r, -sector.startDir, dy)
							&& ClipSectorSpan(l, r, -sector.endDir, dy)) add(circle.x + l, circle.x + r);
					};
					const double outerDx = std::sqrt(outerSq - dySq);
					if (dySq < innerSq)
					{
						const double innerDx = std::sqrt(innerSq - dySq);
						addTrimmed(-outerDx, -innerDx);
						addTrimmed(innerDx, outerDx);
					}
					else addTrimmed(-outerDx, outerDx);
				});
		}

		void EllipseRotated(const MutableImageView image, const Ellipse& ellipse, const double rotation,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (ellipse.a <= 0) || (ellipse.b <= 0)) return;
			if ((rotation == 0) || (ellipse.a == ellipse.b)) { ImageDraw::Fill(image, ellipse, color, mode, aa); return; }
			const double c = std::cos(rotation), s = std::sin(rotation);
			const double a2 = ellipse.a * ellipse.a, b2 = ellipse.b * ellipse.b;
			const double h2 = (a2 * s * s + b2 * c * c), h = std::sqrt(h2);
			const double w = std::sqrt(a2 * c * c + b2 * s * s);
			const double skew = ((a2 - b2) * c * s / h2), width = (ellipse.a * ellipse.b / h);
			BoundsD bounds; bounds.include({ellipse.x - w, ellipse.y - h}); bounds.include({ellipse.x + w, ellipse.y + h});
			DrawSampledSpans<1>(MakeImageDrawView(image), bounds, color, mode, aa,
				[&](const double y, const auto& add)
				{
					const double dy = (y - ellipse.y);
					if (h <= Abs(dy)) return;
					const double center = (ellipse.x + skew * dy);
					const double half = (width * std::sqrt((h - dy) * (h + dy) / h2));
					add(center - half, center + half);
				});
		}

		void EllipseFrameRotated(const MutableImageView image, const Ellipse& ellipse, const double rotation,
			const double innerThickness, const double outerThickness, const Color color,
			const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty()) return;
			if ((rotation == 0) || (ellipse.a == ellipse.b))
			{
				ImageDraw::EllipseFrame(image, ellipse, innerThickness, outerThickness, color, mode, aa);
				return;
			}
			FillEllipseFrameByDistance<true>(MakeImageDrawView(image), ellipse, innerThickness, outerThickness,
				mode, ImageDraw::DstAlpha::UseStored, color, (aa == EnableAntialiasing::Yes), rotation);
		}

		void EllipseArc(const MutableImageView image, const Ellipse& ellipse, LineCap startCap, LineCap endCap,
			const double startAngle, const double angle, const double innerThickness, const double outerThickness,
			const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (ellipse.a <= 0) || (ellipse.b <= 0) || (innerThickness < 0) || (outerThickness < 0)
				|| (innerThickness + outerThickness == 0)) return;
			if (ellipse.a == ellipse.b)
			{
				CircleArc(image, Circle{ ellipse.center, ellipse.a }, startCap, endCap, startAngle, angle,
					innerThickness, outerThickness, color, mode, aa);
				return;
			}
			if (IsFullCircleSweep(angle)) { ImageDraw::EllipseFrame(image, ellipse, innerThickness, outerThickness, color, mode, aa); return; }
			if ((angle == 0) && (startCap == LineCap::Flat) && (endCap == LineCap::Flat)) return;
			const double start = std::remainder(startAngle + (angle < 0 ? angle : 0), Math::TwoPi), sweep = Abs(angle);
			if (angle < 0) std::swap(startCap, endCap);
			struct Section { Vec2 inner, outer, normal; };
			const auto at = [&](const double t)
			{
				const double s = std::sin(t), c = std::cos(t);
				const Vec2 base{ ellipse.x + ellipse.a * s, ellipse.y - ellipse.b * c };
				const Vec2 raw{ ellipse.b * s, -ellipse.a * c };
				const double length = raw.length();
				const Vec2 normal = (raw / length);
				// The inward normal reaches the medial axis here; avoid folded inner offsets.
				const double inward = Min(innerThickness, length * Min(ellipse.a / ellipse.b, ellipse.b / ellipse.a));
				return Section{ base - normal * inward, base + normal * outerThickness, normal };
			};
			SampledShape shape{ MakeImageDrawView(image) };
			const auto append = [&](auto&& self, double from, double to, const Section& a, const Section& b, int32 depth) -> void
			{
				const double mid = ((from + to) * 0.5);
				const Section m = at(mid);
				constexpr double ErrorSq = (0.125 * 0.125);
				if ((depth < 10) && ((ErrorSq < m.inner.distanceFromSq(a.inner.lerp(b.inner, 0.5)))
					|| (ErrorSq < m.outer.distanceFromSq(a.outer.lerp(b.outer, 0.5)))))
				{
					self(self, from, mid, a, m, depth + 1); self(self, mid, to, m, b, depth + 1);
				}
				else
				{
					shape.triangle(a.inner, a.outer, b.inner);
					shape.triangle(a.outer, b.outer, b.inner);
				}
			};
			const Section first = at(start), last = at(start + sweep);
			if (0 < sweep)
			{
				const int32 parts = static_cast<int32>(std::ceil(sweep / Math::HalfPi));
				double previousAngle = start; Section previous = first;
				for (int32 i = 1; i <= parts; ++i)
				{
					const double next = (start + sweep * i / parts); const Section section = (i == parts ? last : at(next));
					append(append, previousAngle, next, previous, section, 0);
					previousAngle = next; previous = section;
				}
			}
			shape.cap(first.inner.lerp(first.outer, 0.5), {first.normal.y, -first.normal.x}, first.inner.distanceFrom(first.outer) * 0.5, startCap);
			shape.cap(last.inner.lerp(last.outer, 0.5), {-last.normal.y, last.normal.x}, last.inner.distanceFrom(last.outer) * 0.5, endCap);
			shape.draw(color, mode, aa);
		}
		void BezierArrow(const MutableImageView image, const Bezier2& curve, const LineCap cap, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa, const double error, const int32 budget)
		{
			PaintBezierArrow<false>(image, curve, cap, thickness, size, color, mode, aa, error, budget);
		}

		void BezierDoubleArrow(const MutableImageView image, const Bezier2& curve, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa, const double error, const int32 budget)
		{
			PaintBezierArrow<true>(image, curve, LineCap::Flat, thickness, size, color, mode, aa, error, budget);
		}

		void BezierArrow(const MutableImageView image, const Bezier3& curve, const LineCap cap, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa, const double error, const int32 budget)
		{
			PaintBezierArrow<false>(image, curve, cap, thickness, size, color, mode, aa, error, budget);
		}

		void BezierDoubleArrow(const MutableImageView image, const Bezier3& curve, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa, const double error, const int32 budget)
		{
			PaintBezierArrow<true>(image, curve, LineCap::Flat, thickness, size, color, mode, aa, error, budget);
		}

		void SplineArrow(const MutableImageView image, std::span<const Bezier3> curves, const LineCap cap, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa, const double error, const int32 budget)
		{
			PaintSplineArrow<false>(image, curves, cap, thickness, size, color, mode, aa, error, budget);
		}

		void SplineDoubleArrow(const MutableImageView image, std::span<const Bezier3> curves, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa, const double error, const int32 budget)
		{
			PaintSplineArrow<true>(image, curves, LineCap::Flat, thickness, size, color, mode, aa, error, budget);
		}

		void PolylineArrow(const MutableImageView image, std::span<const Vec2> source, const LineCap cap, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (thickness <= 0) || (size.x <= 0) || (size.y <= 0)) return;
			const auto head = detail::FindLineStringArrowHead(source, size.y);
			if (!head) return;
			Array<Vec2> points;
			detail::WriteLineStringArrowShaft(points, source, *head);
			if (!DrawImageArrow(image, points, thickness, { head->tip, thickness + size.x * head->sizeScale }, none, cap, color, mode, aa))
			{
				ImageDraw::LineString(image, source, thickness, color, mode, aa, cap, LineCap::Flat);
			}
		}

		void PolylineDoubleArrow(const MutableImageView image, std::span<const Vec2> source, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			if (image.isEmpty() || (thickness <= 0) || (size.x <= 0) || (size.y <= 0)) return;
			const auto head = detail::FindLineStringDoubleArrowHeads(source, size.y);
			if (!head) return;
			Array<Vec2> points;
			detail::WriteLineStringDoubleArrowShaft(points, source, *head);
			if (!DrawImageArrow(image, points, thickness, { head->end.tip, thickness + size.x * head->end.sizeScale },
				ImageArrowHead{ head->start.tip, thickness + size.x * head->start.sizeScale }, LineCap::Flat, color, mode, aa))
			{
				ImageDraw::LineString(image, source, thickness, color, mode, aa, LineCap::Flat, LineCap::Flat);
			}
		}

		void CircleArcArrow(const MutableImageView image, const Circle& circle, const LineCap cap, const double startAngle, const double angle, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			PaintArcArrow<false>(image, circle, cap, startAngle, angle, thickness, size, color, mode, aa);
		}

		void CircleArcDoubleArrow(const MutableImageView image, const Circle& circle, const double startAngle, const double angle, const double thickness, const SizeF& size, const Color color, const ImagePixel::BlendMode mode, const EnableAntialiasing aa)
		{
			PaintArcArrow<true>(image, circle, LineCap::Flat, startAngle, angle, thickness, size, color, mode, aa);
		}

	}

	namespace ImageDraw
	{
		void Fill(
			const MutableImageView image,
			const Rect& rect,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0) || (rect.w <= 0) || (rect.h <= 0))
			{
				return;
			}

			FillRectInteger(view, rect, blendMode, dstAlpha, color);
		}

		void Fill(
			const MutableImageView image,
			const RectF& rect,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0) || !(0.0 < rect.w) || !(0.0 < rect.h))
			{
				return;
			}

			FillRectFloat(view, rect, blendMode, dstAlpha, color);
		}

		void RectFrame(
			const MutableImageView image,
			const Rect& rect,
			const int32 innerThickness,
			const int32 outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			FillRectFrameInteger(
				view,
				rect,
				innerThickness,
				outerThickness,
				blendMode,
				dstAlpha,
				color
			);
		}

		void RectFrame(
			const MutableImageView image,
			const RectF& rect,
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			FillRectFrameFloat(
				view,
				rect,
				innerThickness,
				outerThickness,
				blendMode,
				dstAlpha,
				color
			);
		}

		void Fill(
			const MutableImageView image,
			const Circle& circle,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0) || !(0.0 < circle.r))
			{
				return;
			}

			if (enableAntialiasing == EnableAntialiasing::Yes)
			{
				FillCircleAA(view, circle, blendMode, dstAlpha, color);
			}
			else
			{
				FillCircleNoAAFast(view, circle, blendMode, dstAlpha, color);
			}
		}

		void CircleFrame(
			const MutableImageView image,
			const Circle& circle,
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			if (enableAntialiasing == EnableAntialiasing::Yes)
			{
				FillCircleFrameAA(view, circle, innerThickness, outerThickness, blendMode, dstAlpha, color);
			}
			else
			{
				FillCircleFrameNoAA(view, circle, innerThickness, outerThickness, blendMode, dstAlpha, color);
			}
		}

		void CirclePie(
			const MutableImageView image,
			const Circle& circle,
			const double startAngle,
			const double angle,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0) || !(0.0 < circle.r) || !HasNonZeroSweep(angle))
			{
				return;
			}

			if (IsFullCircleSweep(angle))
			{
				if (enableAntialiasing == EnableAntialiasing::Yes)
				{
					FillCircleAA(view, circle, blendMode, dstAlpha, color);
				}
				else
				{
					FillCircleNoAAFast(view, circle, blendMode, dstAlpha, color);
				}

				return;
			}

			const int32 sampleCount = (enableAntialiasing == EnableAntialiasing::Yes) ? 4 : 1;

			FillCirclePieByCoverage(
				view,
				circle,
				startAngle,
				angle,
				blendMode,
				dstAlpha,
				color,
				sampleCount
			);
		}

		void CircleArc(
			const MutableImageView image, const Circle& circle, const double startAngle, const double angle,
			const double innerThickness, const double outerThickness, const Color color,
			const ImagePixel::BlendMode blendMode, const EnableAntialiasing enableAntialiasing, const DstAlpha dstAlpha)
		{
			CircleArc(image, circle, LineCap::Flat, startAngle, angle, innerThickness, outerThickness,
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void CircleArc(
			const MutableImageView image, const Circle& circle, const LineCap lineCap, const double startAngle, const double angle,
			const double innerThickness, const double outerThickness, const Color color,
			const ImagePixel::BlendMode blendMode, const EnableAntialiasing enableAntialiasing, const DstAlpha dstAlpha)
		{
			detail::ImageShape::CircleArc(image, circle, lineCap, lineCap, startAngle, angle, innerThickness, outerThickness,
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void CircleSegment(
			const MutableImageView image, const Circle& circle, const double arcMidpointAngle, const double height,
			const Color color, const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing, const DstAlpha dstAlpha)
		{
			if (image.isEmpty() || !(0.0 < circle.r) || !(0.0 < height))
			{
				return;
			}
			if ((2.0 * circle.r) <= height)
			{
				Fill(image, circle, color, blendMode, enableAntialiasing, dstAlpha);
				return;
			}
			if (enableAntialiasing == EnableAntialiasing::Yes)
			{
				FillCircleSegmentBySpans<true>(MakeImageDrawView(image), circle, arcMidpointAngle, height, color, blendMode, dstAlpha);
			}
			else
			{
				FillCircleSegmentBySpans<false>(MakeImageDrawView(image), circle, arcMidpointAngle, height, color, blendMode, dstAlpha);
			}
		}

		void CircleSegmentFromAngles(
			const MutableImageView image, const Circle& circle, const double startAngle, const double angle,
			const Color color, const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing, const DstAlpha dstAlpha)
		{
			if (image.isEmpty() || !(0.0 < circle.r) || !HasNonZeroSweep(angle))
			{
				return;
			}
			if (IsFullCircleSweep(angle))
			{
				Fill(image, circle, color, blendMode, enableAntialiasing, dstAlpha);
				return;
			}
			// 1 - cos(angle / 2) loses the height of small segments through cancellation.
			const double s = std::sin(angle * 0.25);
			CircleSegment(image, circle, (startAngle + angle * 0.5), (2.0 * circle.r * s * s),
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Fill(
			const MutableImageView image,
			const Ellipse& ellipse,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			if (enableAntialiasing == EnableAntialiasing::Yes)
			{
				FillEllipseAA(view, ellipse, blendMode, dstAlpha, color);
			}
			else
			{
				FillEllipseNoAA(view, ellipse, blendMode, dstAlpha, color);
			}
		}

		void EllipsePie(
			const MutableImageView image,
			const Ellipse& ellipse,
			const double startAngle,
			const double angle,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			if (image.isEmpty() || !(0.0 < ellipse.a) || !(0.0 < ellipse.b) || !HasNonZeroSweep(angle))
			{
				return;
			}
			if (IsFullCircleSweep(angle))
			{
				Fill(image, ellipse, color, blendMode, enableAntialiasing, dstAlpha);
				return;
			}
			FillEllipsePieBySpans(MakeImageDrawView(image), ellipse, MakeCircleSectorData(startAngle, angle),
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Fill(
			const MutableImageView image,
			const SuperEllipse& superEllipse,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const double a = Abs(superEllipse.a), b = Abs(superEllipse.b);
			if ((a == 0.0) || (b == 0.0) || (superEllipse.n <= 0.0) || image.isEmpty())
			{
				return;
			}
			if (superEllipse.n == 2.0)
			{
				Fill(image, Ellipse{ superEllipse.center, a, b }, color, blendMode, enableAntialiasing, dstAlpha);
				return;
			}

			const ImageDrawView view = MakeImageDrawView(image);
			int32 x0 = FloorToInt(superEllipse.x - a), x1 = CeilToInt(superEllipse.x + a);
			int32 y0 = FloorToInt(superEllipse.y - b), y1 = CeilToInt(superEllipse.y + b);
			if (!ClipRectI(x0, y0, x1, y1, view.width, view.height))
			{
				return;
			}

			const ImagePixel::detail::SolidColorWriter writer{ blendMode, color, ToDstAlphaMode(dstAlpha) };
			const bool aa = (enableAntialiasing == EnableAntialiasing::Yes);
			const int32 sampleRows = aa ? 4 : 1;
			const double inverseN = (1.0 / superEllipse.n);
			std::vector<uint8> coverage(aa ? static_cast<size_t>(x1 - x0) : 0);
			for (int32 y = y0; y < y1; ++y)
			{
				std::fill(coverage.begin(), coverage.end(), uint8{ 0 });
				for (int32 sy = 0; sy < sampleRows; ++sy)
				{
					const double py = y + (sy + 0.5) / sampleRows;
					const double ny = Abs(py - superEllipse.y) / b;
					if (1.0 <= ny)
					{
						continue;
					}
					const double halfWidth = a * std::pow(1.0 - std::pow(ny, superEllipse.n), inverseN);
					const double left = superEllipse.x - halfWidth, right = superEllipse.x + halfWidth;
					if (aa)
					{
						AddSubpixelSpan4(coverage, x0, x1, left, right);
					}
					else
					{
						WriteSpanHalfOpenClipped(writer, view, y, CeilToInt(left - 0.5), CeilToInt(right - 0.5));
					}
				}
				if (aa)
				{
					ConvertSampleCounts4x4ToCoverage(coverage);
					WriteCoverageRow(writer, view.data + static_cast<size_t>(y) * view.stride, x0, coverage);
				}
			}
		}

		void SuperEllipseFrame(
			const MutableImageView image,
			const SuperEllipse& superEllipse,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const double a = Abs(superEllipse.a), b = Abs(superEllipse.b);
			if (image.isEmpty() || (a == 0.0) || (b == 0.0) || (superEllipse.n <= 0.0) || (thickness <= 0.0))
			{
				return;
			}
			const double margin = (thickness * 0.5 + 0.5);
			if (((superEllipse.x + a + margin) <= 0.0) || (image.width() <= (superEllipse.x - a - margin))
				|| ((superEllipse.y + b + margin) <= 0.0) || (image.height() <= (superEllipse.y - b - margin)))
			{
				return;
			}
			const Array<Vec2> points = MakeSuperEllipseFrameContour(a, b, superEllipse.n);
			ClosedLineString(image, points, superEllipse.center, thickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void EllipseFrame(
			const MutableImageView image,
			const Ellipse& ellipse,
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			FillEllipseFrameByDistance(
				view,
				ellipse,
				innerThickness,
				outerThickness,
				blendMode,
				dstAlpha,
				color,
				(enableAntialiasing == EnableAntialiasing::Yes)
			);
		}


		void Fill(
			const MutableImageView image,
			const RoundRect& roundRect,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			FillRoundRectByDistance(
				view,
				roundRect,
				blendMode,
				dstAlpha,
				color,
				(enableAntialiasing == EnableAntialiasing::Yes)
			);
		}

		void RoundRectFrame(
			const MutableImageView image,
			const RoundRect& roundRect,
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			FillRoundRectFrameByDistance(
				view,
				roundRect,
				innerThickness,
				outerThickness,
				blendMode,
				dstAlpha,
				color,
				(enableAntialiasing == EnableAntialiasing::Yes)
			);
		}


		void Fill(
			const MutableImageView image,
			const Triangle& triangle,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			const Vec2 points[3]{ triangle.p0, triangle.p1, triangle.p2 };
			const PolygonContourView<Vec2> contour{ points, 3 };

			if (enableAntialiasing == EnableAntialiasing::No)
			{
				ImagePixel::detail::SolidColorWriter writer{
					blendMode,
					color,
					ToDstAlphaMode(dstAlpha)
				};

				FillConvexPolygonNoAA(view, points, 3, writer);
				return;
			}

			FillPolygonInternal(view, &contour, 1, Vec2{ 0.0, 0.0 }, nullptr, blendMode, enableAntialiasing, dstAlpha, color);
		}

		void TriangleFrame(
			const MutableImageView image,
			const Triangle& triangle,
			const JoinStyle joinStyle,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const Vec2 points[]{ triangle.p0, triangle.p1, triangle.p2 };
			DrawSmallJoinedFrame(image, points, joinStyle, thickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void TriangleFrame(
			const MutableImageView image,
			const Triangle& triangle,
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			TriangleFrame(image, triangle, JoinStyle::Bevel, innerThickness, outerThickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void TriangleFrame(
			const MutableImageView image,
			const Triangle& triangle,
			const JoinStyle joinStyle,
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const Vec2 points[]{ triangle.p0, triangle.p1, triangle.p2 };
			DrawSmallJoinedPolygonFrame(image, points, joinStyle, innerThickness, outerThickness,
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Fill(
			const MutableImageView image,
			const Quad& quad,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0))
			{
				return;
			}

			const Vec2 points[4]{ quad.p0, quad.p1, quad.p2, quad.p3 };
			const PolygonContourView<Vec2> contour{ points, 4 };

			if ((enableAntialiasing == EnableAntialiasing::No) && quad.isConvex())
			{
				ImagePixel::detail::SolidColorWriter writer{
					blendMode,
					color,
					ToDstAlphaMode(dstAlpha)
				};

				FillConvexPolygonNoAA(view, points, 4, writer);
				return;
			}

			FillPolygonInternal(view, &contour, 1, Vec2{ 0.0, 0.0 }, nullptr, blendMode, enableAntialiasing, dstAlpha, color);
		}

		void QuadFrame(
			const MutableImageView image,
			const Quad& quad,
			const JoinStyle joinStyle,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const Vec2 points[]{ quad.p0, quad.p1, quad.p2, quad.p3 };
			DrawSmallJoinedFrame(image, points, joinStyle, thickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void QuadFrame(
			const MutableImageView image,
			const Quad& quad,
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			QuadFrame(image, quad, JoinStyle::Bevel, innerThickness, outerThickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void QuadFrame(
			const MutableImageView image,
			const Quad& quad,
			const JoinStyle joinStyle,
			const double innerThickness,
			const double outerThickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const Vec2 points[]{ quad.p0, quad.p1, quad.p2, quad.p3 };
			DrawSmallJoinedPolygonFrame(image, points, joinStyle, innerThickness, outerThickness,
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void FillPolygon(
			const MutableImageView image,
			const std::span<const Vec2> points,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			FillContour(MakeImageDrawView(image), points, Vec2{ 0, 0 },
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Fill(
			const MutableImageView image,
			const Polygon& polygon,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			Fill(image, polygon, Vec2{ 0.0, 0.0 }, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Fill(
			const MutableImageView image,
			const Polygon& polygon,
			const Vec2& offset,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			FillContour(MakeImageDrawView(image), polygon, offset,
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Fill(
			const MutableImageView image,
			const Shape2D& shape,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			Fill(image, shape, Vec2{ 0, 0 }, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Fill(
			const MutableImageView image,
			const Shape2D& shape,
			const Vec2& offset,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			FillContour(MakeImageDrawView(image), std::span<const Float2>{ shape.vertices() }, offset,
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Shape2DFrame(
			const MutableImageView image,
			const Shape2D& shape,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			Shape2DFrame(image, shape, Vec2{ 0, 0 }, thickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Shape2DFrame(
			const MutableImageView image,
			const Shape2D& shape,
			const Vec2& offset,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			StrokeContour(MakeImageDrawView(image), std::span<const Float2>{ shape.vertices() }, offset, thickness,
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void PolygonFrame(
			const MutableImageView image,
			const Polygon& polygon,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			PolygonFrame(image, polygon, Vec2{ 0, 0 }, thickness, color, blendMode, enableAntialiasing, dstAlpha);
		}

		void PolygonFrame(
			const MutableImageView image,
			const Polygon& polygon,
			const Vec2& offset,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			StrokeContour(MakeImageDrawView(image), polygon, offset, thickness,
				color, blendMode, enableAntialiasing, dstAlpha);
		}

		void Line(
			const MutableImageView image,
			const Vec2& from,
			const Vec2& to,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const LineCap lineCap,
			const DstAlpha dstAlpha)
		{
			Line(image, from, to, thickness, color, blendMode, enableAntialiasing, lineCap, lineCap, dstAlpha);
		}

		void Line(
			const MutableImageView image,
			const Vec2& from,
			const Vec2& to,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const LineCap startCap,
			const LineCap endCap,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0) || !(0.0 < thickness))
			{
				return;
			}

			if (enableAntialiasing == EnableAntialiasing::No)
			{
				DrawLineNoAA(view, from, to, thickness, color, blendMode, startCap, endCap, dstAlpha);
			}
			else
			{
				DrawLineAA(view, from, to, thickness, color, blendMode, startCap, endCap, dstAlpha);
			}
		}

		void Arrow(
			const MutableImageView image, const Vec2& from, const Vec2& to, const double width, const SizeF& headSize,
			const Color color, const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing, const LineCap startCap, const DstAlpha dstAlpha)
		{
			if (startCap == LineCap::Flat)
			{
				Fill(image, Shape2D::Arrow(from, to, width, headSize), color, blendMode, enableAntialiasing, dstAlpha);
				return;
			}
			const ImageDrawView view = MakeImageDrawView(image);
			if ((view.data == nullptr) || (width <= 0.0) || (headSize.x <= 0.0) || (headSize.y <= 0.0)) return;
			const double length = from.distanceFrom(to);
			if (length == 0.0) return;
			if (enableAntialiasing == EnableAntialiasing::Yes)
			{
				FillCappedArrowBySpans<true>(view, from, to, length, width, headSize, startCap, color, blendMode, dstAlpha);
			}
			else
			{
				FillCappedArrowBySpans<false>(view, from, to, length, width, headSize, startCap, color, blendMode, dstAlpha);
			}
		}

		void LineString(
			const MutableImageView image,
			const std::span<const Vec2> points,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const LineCap lineCap,
			const DstAlpha dstAlpha)
		{
			LineString(image, points, Vec2{ 0.0, 0.0 }, thickness, color, blendMode, enableAntialiasing, lineCap, lineCap, dstAlpha);
		}

		void LineString(
			const MutableImageView image,
			const std::span<const Vec2> points,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const LineCap startCap,
			const LineCap endCap,
			const DstAlpha dstAlpha)
		{
			LineString(image, points, Vec2{ 0.0, 0.0 }, thickness, color, blendMode, enableAntialiasing, startCap, endCap, dstAlpha);
		}

		void LineString(
			const MutableImageView image,
			const std::span<const Vec2> points,
			const Vec2& offset,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const LineCap lineCap,
			const DstAlpha dstAlpha)
		{
			LineString(image, points, offset, thickness, color, blendMode, enableAntialiasing, lineCap, lineCap, dstAlpha);
		}

		void LineString(
			const MutableImageView image,
			const std::span<const Vec2> points,
			const Vec2& offset,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const LineCap startCap,
			const LineCap endCap,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0) || (points.size() < 2) || !(0.0 < thickness))
			{
				return;
			}

			std::vector<Vec2> effectivePoints;
			CollectStrokePoints(points.data(), points.size(), offset, false, effectivePoints);

			if ((effectivePoints.size() == 2) && (startCap != endCap))
			{
				Line(image, effectivePoints.front(), effectivePoints.back(), thickness, color, blendMode, enableAntialiasing, startCap, endCap, dstAlpha);
				return;
			}

			std::vector<StrokePrimitive> primitives;
			BuildOpenStrokePrimitives(view, effectivePoints, thickness, startCap, endCap, primitives);

			DrawStrokePrimitives(
				view,
				primitives,
				thickness,
				color,
				blendMode,
				enableAntialiasing,
				dstAlpha
			);
		}

		void ClosedLineString(
			const MutableImageView image,
			const std::span<const Vec2> points,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			ClosedLineString(
				image,
				points,
				Vec2{ 0.0, 0.0 },
				thickness,
				color,
				blendMode,
				enableAntialiasing,
				dstAlpha
			);
		}

		void ClosedLineString(
			const MutableImageView image,
			const std::span<const Vec2> points,
			const Vec2& offset,
			const double thickness,
			const Color color,
			const ImagePixel::BlendMode blendMode,
			const EnableAntialiasing enableAntialiasing,
			const DstAlpha dstAlpha)
		{
			const ImageDrawView view = MakeImageDrawView(image);

			if ((view.data == nullptr) || (view.width <= 0) || (view.height <= 0) || (points.size() < 3) || !(0.0 < thickness))
			{
				return;
			}

			std::vector<StrokePrimitive> primitives;
			std::vector<Vec2> effectivePoints;
			AppendClosedStrokePrimitives(view, points.data(), points.size(), offset, thickness, primitives, effectivePoints);

			DrawStrokePrimitives(
				view,
				primitives,
				thickness,
				color,
				blendMode,
				enableAntialiasing,
				dstAlpha
			);
		}
	}
}
