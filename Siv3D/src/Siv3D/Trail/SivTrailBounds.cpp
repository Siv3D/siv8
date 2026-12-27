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

# include "TrailMeshBuilder.hpp"
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/LineStyle.hpp>
# include <Siv3D/ScopedCullingRect2D.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d
{
	namespace
	{
		using detail::TrailBoundsStatus;
		constexpr ColorF Ink{ 0.045, 0.06, 0.10 };

		constexpr ColorF StatusColor(const TrailBoundsStatus status) noexcept
		{
			switch (status)
			{
			case TrailBoundsStatus::Retained:      return ColorF{ 0.42, 0.84, 1.0 };
			case TrailBoundsStatus::RebuildToCull: return ColorF{ 1.0, 0.84, 0.29 };
			case TrailBoundsStatus::Culled:        return ColorF{ 1.0 };
			default:                               return ColorF{ 0.82, 0.74, 1.0 };
			}
		}

		void DrawEnvelope(const RectF& rect, const ColorF& color, const double u, const bool dashed)
		{
			if ((4 * u) < Min(rect.w, rect.h))
			{
				rect.drawFrame(4 * u, Ink);
				rect.drawFrame(2 * u, (dashed ? LinePattern::Dashed : LinePattern::Solid), color);
			}
			else if ((4 * u) < Max(rect.w, rect.h))
			{
				const Line line = ((rect.w < rect.h) ? Line{ rect.topCenter(), rect.bottomCenter() }
					: Line{ rect.middleLeft(), rect.middleRight() });
				line.draw(4 * u, Ink);
				line.draw((dashed ? LineStyle::Dashed : LineStyle::Square), 2 * u, color);
			}
			else
			{
				Circle{ rect.center(), 2 * u }.draw(Ink);
				Circle{ rect.center(), u }.draw(color);
			}
		}

		// Prefer a corner. If only an edge is visible, try the point on it closest
		// to the viewport center, without requiring an invertible transform.
		Vec2 MarkerPosition(const RectF& rect, const Mat3x2& transform, const RectF& area)
		{
			const Vec2 points[] = { rect.tl(), rect.tr(), rect.br(), rect.bl() };
			for (const Vec2 p : points)
			{
				if (area.intersects(transform.transformPoint(p)))
				{
					return p;
				}
			}

			Vec2 a = rect.bl();
			for (const Vec2 b : points)
			{
				const Vec2 start = transform.transformPoint(a);
				const Vec2 v = (transform.transformPoint(b) - start);
				const double d = v.lengthSq();
				if (0 < d)
				{
					const double t = Clamp((area.center() - start).dot(v) / d, 0.0, 1.0);
					if (area.intersects(start + v * t))
					{
						return a.lerp(b, t);
					}
				}
				a = b;
			}
			return rect.tl();
		}

		void DrawMarker(const Vec2 p, const TrailBoundsStatus status, const ColorF& color, const double u)
		{
			Circle{ p, 10 * u }.draw(Ink);
			const double stroke = (2.25 * u);
			const Vec2 x{ (5 * u), 0 }, y{ 0, (5 * u) };
			switch (status)
			{
			case TrailBoundsStatus::Retained:
				Circle{ p, 5 * u }.drawFrame(stroke, color);
				break;
			case TrailBoundsStatus::RebuildToCull:
				Triangle{ (p - y * 1.1), (p + x + y * 0.8), (p - x + y * 0.8) }.drawFrame(stroke, color);
				break;
			case TrailBoundsStatus::Culled:
				Line{ (p - x - y), (p + x + y) }.draw(stroke, color);
				Line{ (p - x + y), (p + x - y) }.draw(stroke, color);
				break;
			case TrailBoundsStatus::Unchecked:
				Line{ (p - x - y * 0.5), (p + x - y * 0.5) }.draw(stroke, color);
				Line{ (p - x + y * 0.5), (p + x + y * 0.5) }.draw(stroke, color);
				break;
			}
		}
	}

	const Trail& Trail::drawBounds(const double width, const TrailStyle& style) const
	{
		if (isEmpty() || (width <= 0.0))
		{
			return *this;
		}

		const double scale = Graphics2D::GetRMSScaling();
		if (scale <= 0.0)
		{
			return *this;
		}

		const double u = (1.0 / scale);
		const auto culling = detail::Culling2D::Current();
		const ScopedCullingRect2D disable{ none };
		const Mat3x2 transform = (Graphics2D::GetLocalTransform() * Graphics2D::GetCameraTransform());
		const RectF area = RectF{ detail::Culling2D::LogicalViewportSize() }.stretched(-10);
		detail::TrailMeshBuilder::VisitBounds(*this, width, style,
			[&](const RectF& current, const RectF& rebuilt, const TrailBoundsStatus status)
			{
				const ColorF color = StatusColor(status);
				DrawEnvelope(current, color, u, false);
				if (current != rebuilt)
				{
					DrawEnvelope(rebuilt, color, u, true);
				}
				DrawMarker(MarkerPosition(current, transform, area), status, color, u);
			}, culling);
		return *this;
	}
}
