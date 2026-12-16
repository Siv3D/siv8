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

# include "P2WorldDetail.hpp"
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Geometry2D/BoundingRect.hpp>
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/LineCap.hpp>
# include <Siv3D/Mat3x2.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <exception>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		RectF VisibleBounds(const Mat3x2& transform)
		{
			const auto viewport = Graphics2D::GetViewport();
			const RectF rect{ (viewport ? viewport->size : Graphics2D::GetDrawingSize()) };
			const Mat3x2 inverse = transform.inverse();
			const Vec2 corners[] = {
				inverse.transformPoint(rect.tl()), inverse.transformPoint(rect.tr()),
				inverse.transformPoint(rect.br()), inverse.transformPoint(rect.bl())
			};
			return Geometry2D::BoundingRect(corners);
		}

		[[nodiscard]]
		Vec2 Position(const b2Pos p) noexcept
		{
			return{ p.x, p.y };
		}

		[[nodiscard]]
		ColorF DebugColor(const b2HexColor color) noexcept
		{
			return Color::FromRGBA8888((static_cast<uint32>(color) << 8) | 0xFFu);
		}

		struct DrawContext
		{
			double width;
			double pointRadius;
			double normalLength;
			double axisLength;
			std::exception_ptr error{};
		};

		// Renderer errors must not unwind through Box2D's C callbacks.
		template <class F>
		void Draw(void* context, F&& f) noexcept
		{
			auto& draw = *static_cast<DrawContext*>(context);
			if (draw.error)
			{
				return;
			}

			try
			{
				f(draw);
			}
			catch (...)
			{
				draw.error = std::current_exception();
			}
		}

		// A capsule is the same rounded boundary with just two centers and semicircular ends.
		void DrawRounded(const std::span<const Vec2> points, const double radius, const double width, const ColorF& color)
		{
			const double half = (width * 0.5);
			Vec2 from = (points.front() - points.back()).rotated90(-1).withLength(radius);
			for (size_t i = 0; i < points.size(); ++i)
			{
				const Vec2 a = points[i];
				const Vec2 b = points[(i + 1) % points.size()];
				const Vec2 to = (b - a).rotated90(-1).withLength(radius);
				const double arc = ((points.size() == 2) ? Math::Pi : from.getAngle(to));
				Circle{ a, radius }.drawArc(from.getAngle(), arc, half, half, color);
				Line{ (a + to), (b + to) }.draw(LineCap::Flat, LineCap::Flat, width, color);
				from = to;
			}
		}

		void DrawPolygon(const b2WorldTransform transform, const b2Vec2* vertices, const int count,
			const float radius, const b2HexColor color, void* context) noexcept
		{
			Draw(context, [&](const DrawContext& draw)
			{
				Vec2 buffer[B2_MAX_POLYGON_VERTICES];
				const std::span<Vec2> points{ buffer, static_cast<size_t>(count) };
				for (size_t i = 0; i < points.size(); ++i)
				{
					points[i] = Position(b2TransformWorldPoint(transform, vertices[i]));
				}

				if (radius > 0)
				{
					DrawRounded(points, radius, draw.width, DebugColor(color));
				}
				else
				{
					SIV3D_ENGINE(Renderer2D)->addLineString(LineCap::Square, LineCap::Square, points, none,
						static_cast<float>(draw.width), false, CloseRing::Yes, DebugColor(color).toFloat4());
				}
			});
		}

		void DrawCircle(const b2WorldTransform transform, const b2Vec2 center, const float radius,
			const b2HexColor color, void* context) noexcept
		{
			Draw(context, [&](const DrawContext& draw)
			{
				const Vec2 p = Position(b2TransformWorldPoint(transform, center));
				const Vec2 axis{ transform.q.c, transform.q.s };
				Circle{ p, radius }.drawFrame(draw.width, DebugColor(color));
				Line{ p, (p + axis * radius) }.draw(draw.width, DebugColor(color));
			});
		}

		void DrawJointBox(const b2WorldTransform transform, const b2Vec2* vertices, const int count,
			const b2HexColor color, void* context) noexcept
		{
			DrawPolygon(transform, vertices, count, 0, color, context);
		}

		void DrawJointCircle(const b2Pos center, const float radius, const b2HexColor color, void* context) noexcept
		{
			Draw(context, [&](const DrawContext& draw)
			{
				Circle{ Position(center), radius }.drawFrame(draw.width, DebugColor(color));
			});
		}

		void DrawCapsule(const b2Pos p1, const b2Pos p2, const float radius, const b2HexColor color, void* context) noexcept
		{
			Draw(context, [&](const DrawContext& draw)
			{
				const Vec2 points[] = { Position(p1), Position(p2) };
				DrawRounded(points, radius, draw.width, DebugColor(color));
			});
		}

		template <bool ContactNormals>
		void DrawLine(const b2Pos p1, const b2Pos p2, const b2HexColor color, void* context) noexcept
		{
			Draw(context, [&](const DrawContext& draw)
			{
				const Vec2 from = Position(p1);
				Vec2 to = Position(p2);
				if (ContactNormals && (color == b2_colorDimGray))
				{
					to = (from + (to - from).withLength(draw.normalLength));
				}
				Line{ from, to }.draw(draw.width, DebugColor(color));
			});
		}

		void DrawCenter(const b2WorldTransform transform, void* context) noexcept
		{
			Draw(context, [&](const DrawContext& draw)
			{
				const Vec2 origin = Position(transform.p);
				const Vec2 axis = (Vec2{ transform.q.c, transform.q.s } * draw.axisLength);
				Line{ origin, (origin + axis) }.draw(draw.width, Palette::Red);
				Line{ origin, (origin + axis.rotated90()) }.draw(draw.width, Palette::Lime);
			});
		}

		void DrawPoint(const b2Pos p, float, const b2HexColor color, void* context) noexcept
		{
			Draw(context, [&](const DrawContext& draw)
			{
				Circle{ Position(p), draw.pointRadius }.draw(DebugColor(color));
			});
		}

		void DrawBounds(const b2AABB aabb, const b2HexColor color, void* context) noexcept
		{
			Draw(context, [&](const DrawContext& draw)
			{
				const auto lo = aabb.lowerBound;
				const auto hi = aabb.upperBound;
				RectF{ lo.x, lo.y, (hi.x - lo.x), (hi.y - lo.y) }.drawFrame(draw.width, DebugColor(color));
			});
		}
	}

	void P2World::drawDebug(const P2DebugDrawOptions& options) const
	{
		const auto& w = world();
		const Mat3x2 transform = (Graphics2D::GetLocalTransform() * Graphics2D::GetCameraTransform());
		if (transform.determinant() == 0)
		{
			return;
		}

		const RectF bounds = (options.bounds ? *options.bounds : VisibleBounds(transform));
		if ((bounds.w <= 0) || (bounds.h <= 0))
		{
			return;
		}

		const double unit = (1.0 / transform.rmsScaling());
		DrawContext context{ (options.lineWidth * unit), (options.pointSize * 0.5 * unit),
			(options.normalLength * unit), (16.0 * unit) };
		const bool lines = (0 < options.lineWidth);
		const bool points = (0 < options.pointSize);

		auto draw = b2DefaultDebugDraw();
		draw.context = &context;
		draw.drawingBounds = { detail::P2Vector(bounds.tl()), detail::P2Vector(bounds.br()) };
		draw.drawShapes = (lines && options.drawShapes);
		draw.drawBounds = (lines && options.drawBounds);
		draw.drawMass = (lines && options.drawCenters);
		draw.drawIslands = (lines && options.drawIslands);
		draw.drawChainNormals = options.drawChainNormals;
		draw.drawGraphColors = options.drawGraphColors;
		draw.drawContactNormals = (lines && options.drawContactNormals && (0 < options.normalLength));
		const bool contactPoints = (options.drawContacts || options.drawGraphColors || options.drawContactNormals);
		draw.drawContacts = (draw.drawContactNormals || (points && contactPoints));
		draw.DrawSolidPolygonFcn = DrawPolygon;
		draw.DrawSolidCircleFcn = DrawCircle;
		draw.DrawSolidCapsuleFcn = DrawCapsule;
		draw.DrawLineFcn = (draw.drawContactNormals ? DrawLine<true> : DrawLine<false>);
		draw.DrawTransformFcn = DrawCenter;
		draw.DrawBoundsFcn = DrawBounds;
		if (points)
		{
			draw.DrawPointFcn = DrawPoint;
		}

		if (lines && options.drawJoints && w.joints.count)
		{
			// Box2D 3.2 uses DimGray for both slider links and contact normals. Only
			// separate the two passes when normals need screen-space scaling.
			if (draw.drawContactNormals)
			{
				b2World_Draw(w.handle, &draw);
				const auto area = draw.drawingBounds;
				draw = b2DefaultDebugDraw();
				draw.context = &context;
				draw.drawingBounds = area;
				draw.drawShapes = false;
				draw.DrawLineFcn = DrawLine<false>;
				if (points)
				{
					draw.DrawPointFcn = DrawPoint;
				}
			}
			draw.drawJoints = true;
			draw.DrawPolygonFcn = DrawJointBox;
			draw.DrawCircleFcn = DrawJointCircle;
		}

		b2World_Draw(w.handle, &draw);
		if (context.error)
		{
			std::rethrow_exception(context.error);
		}
	}
}
