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

# include <Siv3D/2DShapes.hpp>
# include <Siv3D/LineStyle.hpp>
# include <Siv3D/Utility.hpp>
# include <Siv3D/FormatData.hpp>
# include <Siv3D/FloatFormatter.hpp>
# include <Siv3D/Polygon.hpp>
# include <Siv3D/Polygon/TriangleFan.hpp>
# include <Siv3D/LineCap.hpp>
# include <Siv3D/Cursor.hpp>
# include <Siv3D/Mouse.hpp>
# include <Siv3D/ImageDraw.hpp>
# include <Siv3D/ImagePaintTarget.hpp>
# include "../ImageDraw/ShapeExtensions.hpp"
# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/TexturedCircle.hpp>
# include <Siv3D/Geometry2D/BoundingRect.hpp>
# include <Siv3D/ScopedRenderStates2D.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static constexpr float ClampAngle(const double angle) noexcept
		{
			return Clamp(static_cast<float>(angle), -Math::TwoPiF, Math::TwoPiF);
		}

		[[nodiscard]]
		static uint32 CalculateArcSegmentCount(const PointsPerCircle& pointsPerCircle, const double angle) noexcept
		{
			return Max(static_cast<uint32>(std::ceil(pointsPerCircle.value() * (angle / Math::TwoPi))), 1u);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	Circle::Circle(const position_type& p0, const position_type& p1, const position_type& p2) noexcept
	{
		if (p0 == p1)
		{
			*this = Circle{ p0, p2 };
			return;
		}
		else if ((p0 == p2) || (p1 == p2))
		{
			*this = Circle{ p0, p1 };
			return;
		}

		const double a02 = (2 * (p0.x - p2.x));
		const double b02 = (2 * (p0.y - p2.y));
		const double c02 = (p0.y * p0.y - p2.y * p2.y) + (p0.x * p0.x - p2.x * p2.x);
		const double a12 = (2 * (p1.x - p2.x));
		const double b12 = (2 * (p1.y - p2.y));
		const double c12 = (p1.y * p1.y - p2.y * p2.y) + (p1.x * p1.x - p2.x * p2.x);
		const double cy = (a02 * c12 - a12 * c02) / (a02 * b12 - a12 * b02);
		const double cx = ((Abs(a02) < Abs(a12)) ? ((c12 - b12 * cy) / a12) : ((c02 - b02 * cy) / a02));
		*this = Circle{ cx, cy, p0.distanceFrom(cx, cy) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	getPointByAngle
	//
	////////////////////////////////////////////////////////////////

	Circle::position_type Circle::getPointByAngle(const double angle) const noexcept
	{
		const double s = std::sin(angle);
		const double c = std::cos(angle);
		return{ ((s * r) + x), ((-c * r) + y) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	pointAtLength
	//
	////////////////////////////////////////////////////////////////

	Circle::position_type Circle::pointAtLength(const double length) const noexcept
	{
		return getPointByAngle(length / r);
	}

	////////////////////////////////////////////////////////////////
	//
	//	interpolatedPointAt
	//
	////////////////////////////////////////////////////////////////

	Circle::position_type Circle::interpolatedPointAt(const double t) const noexcept
	{
		return getPointByAngle(t * Math::TwoPi);
	}

	////////////////////////////////////////////////////////////////
	//
	//	signedDistanceTo
	//
	////////////////////////////////////////////////////////////////

	double Circle::signedDistanceTo(const double _x, const double _y) const noexcept
	{
		return signedDistanceTo(position_type{ _x, _y });
	}

	double Circle::signedDistanceTo(const position_type point) const noexcept
	{
		return (center.distanceTo(point) - Abs(r));
	}

	////////////////////////////////////////////////////////////////
	//
	//	closestPointOnCircumference
	//
	////////////////////////////////////////////////////////////////

	Circle::position_type Circle::closestPointOnCircumference(const position_type point) const noexcept
	{
		const Vec2 direction = (point - center);

		return (center + direction.normalized_or(Vec2{ 0.0, -1.0 }) * Abs(r));
	}

	////////////////////////////////////////////////////////////////
	//
	//	outer
	//
	////////////////////////////////////////////////////////////////

	Array<Vec2> Circle::outer(const PointsPerCircle& pointsPerCircle) const
	{
		if (r == 0.0)
		{
			return{};
		}

		const uint32 n = pointsPerCircle.value();

		Array<Vec2> vertices(n, center);
		{
			Vec2* pPos = vertices.data();

			const double d = (Math::TwoPi / n);

			for (uint32 i = 0; i < n; ++i)
			{
				const auto [s, c] = FastMath::SinCos(i * d);

				(pPos++)->moveBy((s * r), (-c * r));
			}
		}

		return vertices;
	}

	Array<Vec2> Circle::outer(const CurveQuality& curveQuality) const
	{
		return outer(curveQuality.toPointsPerCircle(r));
	}

	////////////////////////////////////////////////////////////////
	//
	//	asPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon Circle::asPolygon(const PointsPerCircle& pointsPerCircle) const
	{
		const double radius = Abs(r);

		if ((radius == 0.0) || (detail::MaxPolygonVertexCount < pointsPerCircle.value()))
		{
			return{};
		}

		const Circle baseCircle{ center, radius };
		const Array<Vec2> vertices = baseCircle.outer(pointsPerCircle);

		return Polygon{ vertices, detail::MakeTriangleFan(vertices.size()), baseCircle.boundingRect(), SkipValidation::Yes };
	}

	Polygon Circle::asPolygon(const CurveQuality& curveQuality) const
	{
		return asPolygon(curveQuality.toPointsPerCircle(Abs(r)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	pieAsPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon Circle::pieAsPolygon(const double startAngle, const double angle, const PointsPerCircle& pointsPerCircle) const
	{
		const double radius = Abs(r);

		if ((radius == 0.0) || (angle == 0.0))
		{
			return{};
		}

		if (Math::TwoPi <= Abs(angle))
		{
			return Circle{ center, radius }.asPolygon(pointsPerCircle);
		}

		const double clampedAngle = Clamp(angle, -Math::TwoPi, Math::TwoPi);
		const double absAngle = Abs(clampedAngle);
		const uint32 segmentCount = CalculateArcSegmentCount(pointsPerCircle, absAngle);
		if (detail::MaxPolygonVertexCount < (uint64{ segmentCount } + 2))
		{
			return{};
		}

		const uint32 arcPointCount = (segmentCount + 1);
		Array<Vec2> vertices((arcPointCount + 1), center);
		{
			const double start = (startAngle + ((clampedAngle < 0.0) ? clampedAngle : 0.0));
			const double angleDelta = (absAngle / segmentCount);
			Vec2* pDst = &vertices[1];

			for (uint32 i = 0; i < arcPointCount; ++i)
			{
				const auto [s, c] = FastMath::SinCos(start + (angleDelta * i));
				(pDst++)->moveBy((radius * s), (-radius * c));
			}
		}

		return Polygon{ vertices, detail::MakeTriangleFan(vertices.size()), Geometry2D::BoundingRect(vertices), SkipValidation::Yes };
	}

	Polygon Circle::pieAsPolygon(const double startAngle, const double angle, const CurveQuality& curveQuality) const
	{
		return pieAsPolygon(startAngle, angle, curveQuality.toPointsPerCircle(Abs(r)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	arcAsPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon Circle::arcAsPolygon(const double startAngle, const double angle, const double innerThickness, const double outerThickness, const PointsPerCircle& pointsPerCircle) const
	{
		const double radius = Abs(r);
		const double thickness = (innerThickness + outerThickness);
		const double innerRadius = Max((radius - innerThickness), 0.0);
		const double outerRadius = (radius + outerThickness);

		if ((radius == 0.0) || (angle == 0.0) || (thickness <= 0.0) || (outerRadius <= 0.0))
		{
			return{};
		}

		if (innerRadius == 0.0)
		{
			return Circle{ center, outerRadius }.pieAsPolygon(startAngle, angle, pointsPerCircle);
		}

		if (Math::TwoPi <= Abs(angle))
		{
			const uint32 pointCount = pointsPerCircle.value();
			if (detail::MaxPolygonVertexCount < (uint64{ pointCount } * 2))
			{
				return{};
			}

			const double angleDelta = (Math::TwoPi / pointCount);
			Array<Vec2> outer(pointCount, center);
			Array<Vec2> inner(pointCount, center);
			{
				Vec2* pOuter = outer.data();
				Vec2* pInner = inner.data();

				for (uint32 i = 0; i < pointCount; ++i)
				{
					const auto [s, c] = FastMath::SinCos(angleDelta * i);
					(pOuter++)->moveBy((outerRadius * s), (-outerRadius * c));
					(pInner++)->moveBy((-innerRadius * s), (-innerRadius * c));
				}
			}

			const RectF boundingRect = Geometry2D::BoundingRect(outer);
			Array<Array<Vec2>> holes(1);
			holes.front() = std::move(inner);

			return Polygon{ outer, std::move(holes), boundingRect, SkipValidation::Yes };
		}

		const double clampedAngle = Clamp(angle, -Math::TwoPi, Math::TwoPi);
		const double absAngle = Abs(clampedAngle);
		const uint32 segmentCount = CalculateArcSegmentCount(pointsPerCircle, absAngle);
		if (detail::MaxPolygonVertexCount < ((uint64{ segmentCount } + 1) * 2))
		{
			return{};
		}

		const uint32 arcPointCount = (segmentCount + 1);
		const uint32 vertexCount = (arcPointCount * 2);
		Array<Vec2> vertices(vertexCount, center);
		{
			const double start = (startAngle + ((clampedAngle < 0.0) ? clampedAngle : 0.0));
			const double angleDelta = (absAngle / segmentCount);
			Vec2* pOuter = vertices.data();
			Vec2* pInner = &vertices.back();

			for (uint32 i = 0; i < arcPointCount; ++i)
			{
				const auto [s, c] = FastMath::SinCos(start + (angleDelta * i));
				(pOuter++)->moveBy((outerRadius * s), (-outerRadius * c));
				(pInner--)->moveBy((innerRadius * s), (-innerRadius * c));
			}
		}

		Array<TriangleIndex> indices(segmentCount * 2);
		{
			TriangleIndex* pIndex = indices.data();

			for (uint32 i = 0; i < segmentCount; ++i)
			{
				const auto outer0 = static_cast<Vertex2D::IndexType>(i);
				const auto outer1 = static_cast<Vertex2D::IndexType>(i + 1);
				const auto inner0 = static_cast<Vertex2D::IndexType>(vertexCount - 1 - i);
				const auto inner1 = static_cast<Vertex2D::IndexType>(vertexCount - 2 - i);
				*pIndex++ = { outer0, outer1, inner0 };
				*pIndex++ = { inner0, outer1, inner1 };
			}
		}

		return Polygon{ vertices, std::move(indices), Geometry2D::BoundingRect(vertices), SkipValidation::Yes };
	}

	Polygon Circle::arcAsPolygon(const double startAngle, const double angle, const double innerThickness, const double outerThickness, const CurveQuality& curveQuality) const
	{
		return arcAsPolygon(startAngle, angle, innerThickness, outerThickness,
			curveQuality.toPointsPerCircle(Abs(r) + outerThickness));
	}

	////////////////////////////////////////////////////////////////
	//
	//	leftClicked, leftPressed, leftReleased
	//
	////////////////////////////////////////////////////////////////

	bool Circle::leftClicked() const noexcept
	{
		return (MouseL.down() && mouseOver());
	}

	bool Circle::leftPressed() const noexcept
	{
		return (MouseL.pressed() && mouseOver());
	}

	bool Circle::leftReleased() const noexcept
	{
		return (MouseL.up() && mouseOver());
	}

	////////////////////////////////////////////////////////////////
	//
	//	rightClicked, rightPressed, rightReleased
	//
	////////////////////////////////////////////////////////////////

	bool Circle::rightClicked() const noexcept
	{
		return (MouseR.down() && mouseOver());
	}

	bool Circle::rightPressed() const noexcept
	{
		return (MouseR.pressed() && mouseOver());
	}

	bool Circle::rightReleased() const noexcept
	{
		return (MouseR.up() && mouseOver());
	}

	////////////////////////////////////////////////////////////////
	//
	//	mouseOver
	//
	////////////////////////////////////////////////////////////////

	bool Circle::mouseOver() const noexcept
	{
		return Geometry2D::Intersects(Cursor::PosF(), *this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	paint
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paint(const ImagePaintTarget dst, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Fill(dst.view(), *this, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwrite
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwrite(const MutableImageView dst, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Fill(dst, *this, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintFrame
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintFrame(const ImagePaintTarget dst, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paintFrame(dst, (thickness * 0.5), (thickness * 0.5), color, enableAntialiasing);
	}

	const Circle& Circle::paintFrame(const ImagePaintTarget dst, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleFrame(dst.view(), *this, innerThickness, outerThickness, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteFrame
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteFrame(const MutableImageView dst, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwriteFrame(dst, (thickness * 0.5), (thickness * 0.5), color, enableAntialiasing);
	}

	const Circle& Circle::overwriteFrame(const MutableImageView dst, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleFrame(dst, *this, innerThickness, outerThickness, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintPie
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintPie(const ImagePaintTarget dst, const double startAngle, const double angle, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CirclePie(dst.view(), *this, startAngle, angle, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwritePie
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwritePie(const MutableImageView dst, const double startAngle, const double angle, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CirclePie(dst, *this, startAngle, angle, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintArc
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintArc(const ImagePaintTarget dst, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleArc(dst.view(), *this, startAngle, angle, innerThickness, outerThickness, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	const Circle& Circle::paintArc(const ImagePaintTarget dst, const LineCap lineCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleArc(dst.view(), *this, lineCap, startAngle, angle, innerThickness, outerThickness, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	const Circle& Circle::paintArc(const ImagePaintTarget dst, const LineCap startCap, const LineCap endCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::CircleArc(dst.view(), *this, startCap, endCap, startAngle, angle, innerThickness, outerThickness, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteArc
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteArc(const MutableImageView dst, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleArc(dst, *this, startAngle, angle, innerThickness, outerThickness, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	const Circle& Circle::overwriteArc(const MutableImageView dst, const LineCap lineCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleArc(dst, *this, lineCap, startAngle, angle, innerThickness, outerThickness, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	const Circle& Circle::overwriteArc(const MutableImageView dst, const LineCap startCap, const LineCap endCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::CircleArc(dst, *this, startCap, endCap, startAngle, angle, innerThickness, outerThickness, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintTrimmedArc
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintTrimmedArc(const ImagePaintTarget dst, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const double trim, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::CircleTrimmedArc(dst.view(), *this, startAngle, angle, innerThickness, outerThickness, trim, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteTrimmedArc
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteTrimmedArc(const MutableImageView dst, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const double trim, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::CircleTrimmedArc(dst, *this, startAngle, angle, innerThickness, outerThickness, trim, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintSegment
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintSegment(const ImagePaintTarget dst, const double arcMidpointAngle, const double height, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleSegment(dst.view(), *this, arcMidpointAngle, height, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteSegment
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteSegment(const MutableImageView dst, const double arcMidpointAngle, const double height, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleSegment(dst, *this, arcMidpointAngle, height, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintSegmentFromAngles
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintSegmentFromAngles(const ImagePaintTarget dst, const double startAngle, const double angle, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleSegmentFromAngles(dst.view(), *this, startAngle, angle, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteSegmentFromAngles
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteSegmentFromAngles(const MutableImageView dst, const double startAngle, const double angle, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::CircleSegmentFromAngles(dst, *this, startAngle, angle, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintCrescent
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintCrescent(const ImagePaintTarget dst, const double openingAngle, const double width, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::Crescent(dst.view(), *this, openingAngle, width, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteCrescent
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteCrescent(const MutableImageView dst, const double openingAngle, const double width, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::Crescent(dst, *this, openingAngle, width, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintTeardrop
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintTeardrop(const ImagePaintTarget dst, const Vec2& tip, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::Teardrop(dst.view(), *this, tip, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteTeardrop
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteTeardrop(const MutableImageView dst, const Vec2& tip, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::Teardrop(dst, *this, tip, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintArcArrow
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintArcArrow(const ImagePaintTarget dst, const double startAngle, const double angle, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paintArcArrow(dst, LineCap::Flat, startAngle, angle, thickness, headSize, color, enableAntialiasing);
	}

	const Circle& Circle::paintArcArrow(const ImagePaintTarget dst, const LineCap startCap, const double startAngle, const double angle, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::CircleArcArrow(dst.view(), *this, startCap, startAngle, angle, thickness, headSize, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteArcArrow
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteArcArrow(const MutableImageView dst, const double startAngle, const double angle, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwriteArcArrow(dst, LineCap::Flat, startAngle, angle, thickness, headSize, color, enableAntialiasing);
	}

	const Circle& Circle::overwriteArcArrow(const MutableImageView dst, const LineCap startCap, const double startAngle, const double angle, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::CircleArcArrow(dst, *this, startCap, startAngle, angle, thickness, headSize, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintArcDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::paintArcDoubleHeadedArrow(const ImagePaintTarget dst, const double startAngle, const double angle, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::CircleArcDoubleArrow(dst.view(), *this, startAngle, angle, thickness, headSize, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteArcDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::overwriteArcDoubleHeadedArrow(const MutableImageView dst, const double startAngle, const double angle, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		detail::ImageShape::CircleArcDoubleArrow(dst, *this, startAngle, angle, thickness, headSize, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::draw(const ColorF& color) const
	{
		const Float4 color0 = color.toFloat4();

		SIV3D_ENGINE(Renderer2D)->addCircle(
			center,
			Abs(static_cast<float>(r)),
			color0,
			color0,
			ColorFillDirection::InOut
		);

		return *this;
	}

	const Circle& Circle::draw(const ColorF& innerColor, const ColorF& outerColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircle(
			center,
			Abs(static_cast<float>(r)),
			innerColor.toFloat4(),
			outerColor.toFloat4(),
			ColorFillDirection::InOut
		);

		return *this;
	}

	const Circle& Circle::draw(const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircle(
			center,
			Abs(static_cast<float>(r)),
			topColor->toFloat4(),
			bottomColor->toFloat4(),
			ColorFillDirection::TopBottom
		);

		return *this;
	}

	const Circle& Circle::draw(const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircle(
			center,
			Abs(static_cast<float>(r)),
			leftColor->toFloat4(),
			rightColor->toFloat4(),
			ColorFillDirection::LeftRight
		);

		return *this;
	}

	const Circle& Circle::draw(const Brush2D& brush) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircle(
			center,
			Abs(static_cast<float>(r)),
			brush
		);

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawFrame
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawFrame(const double thickness, const ColorF& color) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), color);
	}

	const Circle& Circle::drawFrame(const double thickness, const ColorF& innerColor, const ColorF& outerColor) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), innerColor, outerColor);
	}

	const Circle& Circle::drawFrame(const double innerThickness, const double outerThickness, const ColorF& color) const
	{
		const Float4 color0 = color.toFloat4();

		SIV3D_ENGINE(Renderer2D)->addCircleFrame(
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(innerThickness + outerThickness),
			color0,
			color0
		);

		return *this;
	}

	const Circle& Circle::drawFrame(const double innerThickness, const double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleFrame(
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(innerThickness + outerThickness),
			innerColor.toFloat4(),
			outerColor.toFloat4()
		);

		return *this;
	}

	const Circle& Circle::drawFrame(const double thickness, const Brush2D& brush) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), brush);
	}

	const Circle& Circle::drawFrame(const double innerThickness, const double outerThickness, const Brush2D& brush) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleFrame(
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(innerThickness + outerThickness),
			brush
		);

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawDashedFrame
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawDashedFrame(const double thickness, const CircularDashStyle& style, const ColorF& color) const
	{
		return drawDashedFrame((thickness * 0.5), (thickness * 0.5), style, color, color);
	}

	const Circle& Circle::drawDashedFrame(const double thickness, const CircularDashStyle& style, const ColorF& innerColor, const ColorF& outerColor) const
	{
		return drawDashedFrame((thickness * 0.5), (thickness * 0.5), style, innerColor, outerColor);
	}

	const Circle& Circle::drawDashedFrame(const double innerThickness, const double outerThickness, const CircularDashStyle& style, const ColorF& color) const
	{
		return drawDashedFrame(innerThickness, outerThickness, style, color, color);
	}

	const Circle& Circle::drawDashedFrame(const double innerThickness, const double outerThickness, const CircularDashStyle& style, const ColorF& innerColor, const ColorF& outerColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleDashedFrame(
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(style.startAngle),
			static_cast<float>(innerThickness + outerThickness),
			static_cast<float>(style.dashRatio),
			style.dashCount,
			innerColor.toFloat4(),
			outerColor.toFloat4()
		);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawPie
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawPie(const double startAngle, const double angle, const ColorF& color) const
	{
		const Float4 color0 = color.toFloat4();

		SIV3D_ENGINE(Renderer2D)->addCirclePie(
			center,
			Abs(static_cast<float>(r)),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			color0,
			color0
		);

		return *this;
	}

	const Circle& Circle::drawPie(const double startAngle, const double angle, const ColorF& innerColor, const ColorF& outerColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCirclePie(
			center,
			Abs(static_cast<float>(r)),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			innerColor.toFloat4(),
			outerColor.toFloat4()
		);

		return *this;
	}

	const Circle& Circle::drawPie(const double startAngle, const double angle, const Brush2D& brush) const
	{
		SIV3D_ENGINE(Renderer2D)->addCirclePie(
			center,
			Abs(static_cast<float>(r)),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			brush
		);

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawArcArrow
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawArcArrow(const double startAngle, const double angle, const double thickness, const SizeF& headSize, const ColorF& color) const
	{
		return drawArcArrow(LineCap::Flat, startAngle, angle, thickness, headSize, color);
	}

	const Circle& Circle::drawArcArrow(const LineCap startCap, const double startAngle, const double angle, const double thickness, const SizeF& headSize, const ColorF& color) const
	{
		if ((thickness <= 0.0) || (headSize.x <= 0.0) || (headSize.y <= 0.0)) return *this;
		SIV3D_ENGINE(Renderer2D)->addCircleArcArrow(*this, startCap, startAngle, angle, static_cast<float>(thickness), headSize, color.toFloat4());
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawArcDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawArcDoubleHeadedArrow(const double startAngle, const double angle, const double thickness, const SizeF& headSize, const ColorF& color) const
	{
		if ((thickness <= 0.0) || (headSize.x <= 0.0) || (headSize.y <= 0.0)) return *this;
		SIV3D_ENGINE(Renderer2D)->addCircleArcDoubleHeadedArrow(*this, startAngle, angle, static_cast<float>(thickness), headSize, color.toFloat4());
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawArc
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawArc(const double startAngle, const double angle, const double innerThickness, const double outerThickness, const ColorF& color) const
	{
		const Float4 color0 = color.toFloat4();

		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			LineCap::Flat,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			color0,
			color0,
			ColorFillDirection::InOut
		);

		return *this;
	}

	const Circle& Circle::drawArc(const double startAngle, const double angle, const double innerThickness, const double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			LineCap::Flat,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			innerColor.toFloat4(),
			outerColor.toFloat4(),
			ColorFillDirection::InOut
		);

		return *this;
	}

	const Circle& Circle::drawArc(const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Arg::start_<ColorF> startColor, const Arg::end_<ColorF> endColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			LineCap::Flat,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			startColor->toFloat4(),
			endColor->toFloat4(),
			ColorFillDirection::LeftRight
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineCap lineCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const ColorF& color) const
	{
		const Float4 color0 = color.toFloat4();

		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			lineCap,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			color0,
			color0,
			ColorFillDirection::InOut
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineCap lineCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			lineCap,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			innerColor.toFloat4(),
			outerColor.toFloat4(),
			ColorFillDirection::InOut
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineCap lineCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Arg::start_<ColorF> startColor, const Arg::end_<ColorF> endColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			lineCap,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			startColor->toFloat4(),
			endColor->toFloat4(),
			ColorFillDirection::LeftRight
		);

		return *this;
	}

	const Circle& Circle::drawArc(const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Brush2D& brush) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			LineCap::Flat,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			brush
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineCap lineCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Brush2D& brush) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			lineCap,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			brush
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineCap startCap, const LineCap endCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const ColorF& color) const
	{
		const Float4 color0 = color.toFloat4();

		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			startCap, endCap,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			color0,
			color0,
			ColorFillDirection::InOut
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineCap startCap, const LineCap endCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			startCap, endCap,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			innerColor.toFloat4(),
			outerColor.toFloat4(),
			ColorFillDirection::InOut
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineCap startCap, const LineCap endCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Arg::start_<ColorF> startColor, const Arg::end_<ColorF> endColor) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			startCap, endCap,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			startColor->toFloat4(),
			endColor->toFloat4(),
			ColorFillDirection::LeftRight
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineCap startCap, const LineCap endCap, const double startAngle, const double angle, const double innerThickness, const double outerThickness, const Brush2D& brush) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleArc(
			startCap, endCap,
			center,
			static_cast<float>(Abs(r) - innerThickness),
			static_cast<float>(startAngle),
			ClampAngle(angle),
			static_cast<float>(innerThickness + outerThickness),
			brush
		);

		return *this;
	}

	const Circle& Circle::drawArc(const LineStyle& style, const double startAngle, const double angle,
		const double innerThickness, const double outerThickness, const ColorF& color) const
	{
		if (style.type == LinePattern::Solid) return drawArc(style.cap, startAngle, angle, innerThickness, outerThickness, color);
		const float radius = static_cast<float>(Abs(r));
		SIV3D_ENGINE(Renderer2D)->addArcStyled(style, center, radius, radius, static_cast<float>(startAngle), ClampAngle(angle),
			static_cast<float>(innerThickness), static_cast<float>(outerThickness), color.toFloat4());
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawTrimmedArc
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawTrimmedArc(const double startAngle, const double angle, const double innerThickness, const double outerThickness, const double trim, const ColorF& color) const
	{
		if ((innerThickness + outerThickness) <= 0.0) return *this;

		const double radius = Abs(r);
		SIV3D_ENGINE(Renderer2D)->addCircleTrimmedArc(center,
			static_cast<float>(Max((radius - innerThickness), 0.0)), static_cast<float>(radius + outerThickness),
			startAngle, angle, trim, color.toFloat4());
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawCrescent
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawCrescent(const double openingAngle, const double width, const ColorF& color) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleCrescent(*this, openingAngle, width, color.toFloat4());
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawTeardrop
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawTeardrop(const Vec2& tip, const ColorF& color) const
	{
		SIV3D_ENGINE(Renderer2D)->addCircleTeardrop(*this, tip, color.toFloat4());
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawSegment
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawSegment(const double arcMidpointAngle, const double height, const ColorF& color) const
	{
		if ((height <= 0.0) || (r <= 0.0))
		{
			return *this;
		}

		if ((r * 2.0) <= height)
		{
			return draw(color);
		}

		const float arcAngleHalf = std::acos(1.0f - (static_cast<float>(height) / static_cast<float>(r)));

		SIV3D_ENGINE(Renderer2D)->addCircleSegment(
			center,
			Abs(static_cast<float>(r)),
			static_cast<float>(arcMidpointAngle - arcAngleHalf),
			static_cast<float>(arcAngleHalf * 2.0f),
			color.toFloat4()
		);

		return *this;
	}

	const Circle& Circle::drawSegment(const double arcMidpointAngle, const double height, const Brush2D& brush) const
	{
		if ((height <= 0.0) || (r <= 0.0))
		{
			return *this;
		}

		if ((r * 2.0) <= height)
		{
			return draw(brush);
		}

		const float arcAngleHalf = std::acos(1.0f - (static_cast<float>(height) / static_cast<float>(r)));

		SIV3D_ENGINE(Renderer2D)->addCircleSegment(
			center,
			Abs(static_cast<float>(r)),
			static_cast<float>(arcMidpointAngle - arcAngleHalf),
			static_cast<float>(arcAngleHalf * 2.0f),
			brush
		);

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawSegmentFromAngles
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawSegmentFromAngles(const double startAngle, const double angle, const ColorF& color) const
	{
		if (angle == 0.0)
		{
			return *this;
		}

		// angle が 2π 以上の場合は円全体を描画する
		if (Math::TwoPi <= Abs(angle))
		{
			return draw(color);
		}

		SIV3D_ENGINE(Renderer2D)->addCircleSegment(
			center,
			Abs(static_cast<float>(r)),
			static_cast<float>(startAngle),
			static_cast<float>(angle),
			color.toFloat4()
		);

		return *this;
	}

	const Circle& Circle::drawSegmentFromAngles(const double startAngle, const double angle, const Brush2D& brush) const
	{
		if (angle == 0.0)
		{
			return *this;
		}

		// angle が 2π 以上の場合は円全体を描画する
		if (Math::TwoPi <= Abs(angle))
		{
			return draw(brush);
		}

		SIV3D_ENGINE(Renderer2D)->addCircleSegment(
			center,
			Abs(static_cast<float>(r)),
			static_cast<float>(startAngle),
			static_cast<float>(angle),
			brush
		);

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawShadow
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawShadow(const Vec2& offset, const double blur, const double spread, const ColorF& color, const bool fill) const
	{
		const double radius = (Abs(r) + spread);
		if (radius <= 0.0)
		{
			return *this;
		}

		if (0.0 < blur)
		{
			const float rf = static_cast<float>(radius);
			SIV3D_ENGINE(Renderer2D)->addShadow((center + offset), Float2{ rf, rf }, rf, static_cast<float>(blur), color.toFloat4(), fill);
		}
		else if (fill)
		{
			Circle{ (center + offset), radius }.draw(color);
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawGlow
	//
	////////////////////////////////////////////////////////////////

	const Circle& Circle::drawGlow(const double blur, const ColorF& color, const double intensity, const double spread) const
	{
		if ((intensity <= 0.0) || (color.a <= 0.0))
		{
			return *this;
		}

		const ScopedRenderStates2D add{ BlendState::Additive };
		return drawShadow({}, blur, spread, color.withAlpha(color.a * intensity));
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator ()
	//
	////////////////////////////////////////////////////////////////

	TexturedCircle Circle::operator ()(const Texture& texture) const
	{
		return{
			texture,
			0.0f, 0.0f, 1.0f, 1.0f,
			*this
		};
	}

	TexturedCircle Circle::operator ()(const TextureRegion& textureRegion) const
	{
		return{
			textureRegion.texture,
			textureRegion.uvRect,
			*this
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromPoints
	//
	////////////////////////////////////////////////////////////////

	Circle Circle::FromPoints(const position_type& p0, const position_type& p1, const position_type& p2) noexcept
	{
		return Circle{ p0, p1, p2 };
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const Circle& value)
	{
		formatData.string.push_back(U'(');
		detail::AppendFloat(formatData.string, value.x);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.y);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.r);
		formatData.string.push_back(U')');
	}
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

fmt::format_context::iterator fmt::formatter<s3d::Circle>::format(const s3d::Circle& value, fmt::format_context& ctx) const
{
	if (tag.empty())
	{
		return fmt::format_to(ctx.out(), "({}, {}, {})", value.x, value.y, value.r);
	}
	else
	{
		const std::string format
			= ("({:" + tag + "}, {:" + tag + "}, {:" + tag + "})");
		return fmt::vformat_to(ctx.out(), format, fmt::make_format_args(value.x, value.y, value.r));
	}
}

s3d::ParseContext::iterator fmt::formatter<s3d::Circle, s3d::char32>::parse(s3d::ParseContext& ctx)
{
	return s3d::FmtHelper::GetFormatTag(tag, ctx);
}

s3d::BufferContext::iterator fmt::formatter<s3d::Circle, s3d::char32>::format(const s3d::Circle& value, s3d::BufferContext& ctx) const
{
	if (tag.empty())
	{
		return format_to(ctx.out(), U"({}, {}, {})", value.x, value.y, value.r);
	}
	else
	{
		const std::u32string format
			= (U"({:" + tag + U"}, {:" + tag + U"}, {:" + tag + U"})");
		return format_to(ctx.out(), format, value.x, value.y, value.r);
	}
}
