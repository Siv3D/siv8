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

# include <Siv3D/Polygon.hpp>
# include <Siv3D/MultiPolygon.hpp>
# include <Siv3D/LineString.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Shape2D.hpp>
# include <Siv3D/Cursor.hpp>
# include <Siv3D/Mouse.hpp>
# include <Siv3D/ImageDraw.hpp>
# include <Siv3D/ImagePaintTarget.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Mesh2D.hpp>
# include "PolygonDetail.hpp"
# include "TriangleFan.hpp"

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static size_t RemainingHoleVertices(const Polygon& polygon) noexcept
		{
			// 穴の追加では描画用の頂点配列を再構築するため、元の輪郭から数える。
			size_t count = polygon.outer().size();
			for (const auto& hole : polygon.inners())
			{
				count += hole.size();
			}

			return ((count < detail::MaxPolygonVertexCount) ? (detail::MaxPolygonVertexCount - count) : 0);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	Polygon::Polygon()
		: pImpl{ std::make_unique<PolygonDetail>() } {}

	Polygon::Polygon(const Polygon& polygon)
		: pImpl{ std::make_unique<PolygonDetail>(*polygon.pImpl) } {}

	Polygon::Polygon(Polygon&& polygon) noexcept
		: pImpl{ std::exchange(polygon.pImpl, std::make_unique<PolygonDetail>()) } {}

	Polygon::Polygon(std::initializer_list<Vec2> outer, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, Array<Array<Vec2>>{}, skipValidation) } {}

	Polygon::Polygon(const std::span<const Vec2> outer, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, Array<Array<Vec2>>{}, skipValidation) } {}

	Polygon::Polygon(std::initializer_list<Vec2> outer, const RectF& boundingRect, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, Array<Array<Vec2>>{}, boundingRect, skipValidation) } {}

	Polygon::Polygon(const std::span<const Vec2> outer, const RectF& boundingRect, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, Array<Array<Vec2>>{}, boundingRect, skipValidation) } {}

	Polygon::Polygon(std::initializer_list<Vec2> outer, Array<Array<Vec2>> holes, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, std::move(holes), skipValidation) } {}

	Polygon::Polygon(const std::span<const Vec2> outer, Array<Array<Vec2>> holes, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, std::move(holes), skipValidation) } {}

	Polygon::Polygon(std::initializer_list<Vec2> outer, Array<Array<Vec2>> holes, const RectF& boundingRect, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, std::move(holes), boundingRect, skipValidation) } {}

	Polygon::Polygon(const std::span<const Vec2> outer, Array<Array<Vec2>> holes, const RectF& boundingRect, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, std::move(holes), boundingRect, skipValidation) } {}

	Polygon::Polygon(std::initializer_list<Vec2> outer, Array<TriangleIndex> indices, const RectF& boundingRect, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, std::move(indices), boundingRect, skipValidation) } {}

	Polygon::Polygon(const std::span<const Vec2> outer, Array<TriangleIndex> indices, const RectF& boundingRect, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, std::move(indices), boundingRect, skipValidation) } {}

	Polygon::Polygon(std::initializer_list<Vec2> outer, Array<Array<Vec2>> holes, Array<Float2> vertices, Array<TriangleIndex> indices, const RectF& boundingRect, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, std::move(holes), std::move(vertices), std::move(indices), boundingRect, skipValidation) } {}

	Polygon::Polygon(const std::span<const Vec2> outer, Array<Array<Vec2>> holes, Array<Float2> vertices, Array<TriangleIndex> indices, const RectF& boundingRect, const SkipValidation skipValidation)
		: pImpl{ std::make_unique<PolygonDetail>(outer, std::move(holes), std::move(vertices), std::move(indices), boundingRect, skipValidation) } {}

	Polygon::Polygon(const Shape2D& shape)
		: pImpl{ std::make_unique<PolygonDetail>(shape.vertices(), shape.indices(), shape.boundingRect()) } {}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	Polygon::~Polygon() = default;

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	Polygon& Polygon::operator =(const Polygon& other)
	{
		if (&other != this)
		{
			*pImpl = *other.pImpl;
		}
	
		return *this;
	}

	Polygon& Polygon::operator =(Polygon&& other) noexcept
	{
		if (&other != this)
		{
			pImpl = std::exchange(other.pImpl, std::make_unique<PolygonDetail>());
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	bool Polygon::isEmpty() const noexcept
	{
		return pImpl->isEmpty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	Polygon::operator bool() const noexcept
	{
		return (not pImpl->isEmpty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasHoles
	//
	////////////////////////////////////////////////////////////////

	bool Polygon::hasHoles() const noexcept
	{
		return (not pImpl->inners().empty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	holeCount
	//
	////////////////////////////////////////////////////////////////

	size_t Polygon::holeCount() const noexcept
	{
		return pImpl->inners().size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	outer
	//
	////////////////////////////////////////////////////////////////

	const Array<Vec2>& Polygon::outer() const noexcept
	{
		return pImpl->outer();
	}

	////////////////////////////////////////////////////////////////
	//
	//	inners
	//
	////////////////////////////////////////////////////////////////

	const Array<Array<Vec2>>& Polygon::inners() const noexcept
	{
		return pImpl->inners();
	}

	////////////////////////////////////////////////////////////////
	//
	//	vertices
	//
	////////////////////////////////////////////////////////////////

	const Array<Float2>& Polygon::vertices() const noexcept
	{
		return pImpl->vertices();
	}

	////////////////////////////////////////////////////////////////
	//
	//	indices
	//
	////////////////////////////////////////////////////////////////

	const Array<TriangleIndex>& Polygon::indices() const noexcept
	{
		return pImpl->indices();
	}

	////////////////////////////////////////////////////////////////
	//
	//	boundingRect
	//
	////////////////////////////////////////////////////////////////

	const RectF& Polygon::boundingRect() const noexcept
	{
		return pImpl->boundingRect();
	}

	////////////////////////////////////////////////////////////////
	//
	//	triangleCount
	//
	////////////////////////////////////////////////////////////////

	size_t Polygon::triangleCount() const noexcept
	{
		return pImpl->indices().size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	triangle
	//
	////////////////////////////////////////////////////////////////

	Triangle Polygon::triangleAtIndex(const size_t index) const
	{
		const auto& indices = pImpl->indices();

		if (indices.size() <= index)
		{
			ThrowTriangleAtIndexOutOfRange();
		}

		const auto& [i0, i1, i2] = indices[index];
		const Float2* pVertices = pImpl->vertices().data();

		return{ pVertices[i0], pVertices[i1], pVertices[i2] };
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void Polygon::clear()
	{
		pImpl = std::make_unique<PolygonDetail>();
	}

	////////////////////////////////////////////////////////////////
	//
	//	addHole
	//
	////////////////////////////////////////////////////////////////

	bool Polygon::addHole(const RectF& rect)
	{
		return addHoleCCW({ rect.tl(), rect.bl(), rect.br(), rect.tr() });
	}

	bool Polygon::addHole(const Triangle& triangle)
	{
		return addHoleCCW({ triangle.p0, triangle.p2, triangle.p1 });
	}

	bool Polygon::addHole(const Quad& quad)
	{
		return addHoleCCW({ quad.p0, quad.p3, quad.p2, quad.p1 });
	}

	bool Polygon::addHole(const Circle& circle, const PointsPerCircle& pointsPerCircle)
	{
		if (detail::MaxPolygonVertexCount < pointsPerCircle.value())
		{
			return false;
		}

		return addHoleCCW(circle.outer(pointsPerCircle).reversed());
	}

	bool Polygon::addHole(const Circle& circle, const CurveQuality& curveQuality)
	{
		return addHoleCCW(circle.outer(curveQuality).reversed());
	}

	bool Polygon::addHole(const Ellipse& ellipse, const PointsPerCircle& pointsPerCircle)
	{
		if (detail::MaxPolygonVertexCount < pointsPerCircle.value())
		{
			return false;
		}

		return addHoleCCW(ellipse.outer(pointsPerCircle).reversed());
	}

	bool Polygon::addHole(const Ellipse& ellipse, const CurveQuality& curveQuality)
	{
		return addHoleCCW(ellipse.outer(curveQuality).reversed());
	}

	bool Polygon::addHole(const RoundRect& roundRect, const PointsPerCircle& pointsPerCircle)
	{
		// 角丸半径が 0 の場合は分割数にかかわらず 4 頂点になる。
		if ((roundRect.r != 0.0) && (detail::MaxPolygonVertexCount < pointsPerCircle.value()))
		{
			return false;
		}

		return addHoleCCW(roundRect.outer(pointsPerCircle).reversed());
	}

	bool Polygon::addHole(const RoundRect& roundRect, const CurveQuality& curveQuality)
	{
		return addHoleCCW(roundRect.outer(curveQuality).reversed());
	}

	bool Polygon::addHole(Array<Vec2> hole)
	{
		if (Geometry2D::IsClockwise(hole))
		{
			hole.reverse();
		}

		return addHoleCCW(std::move(hole));
	}

	////////////////////////////////////////////////////////////////
	//
	//	addHoles
	//
	////////////////////////////////////////////////////////////////

	bool Polygon::addHoles(Array<Array<Vec2>> holes)
	{
		if (isEmpty())
		{
			return false;
		}

		holes.erase_all_if([](const Array<Vec2>& hole) { return (hole.size() < 3); });

		if (not holes)
		{
			return false;
		}

		size_t remaining = RemainingHoleVertices(*this);
		for (const auto& hole : holes)
		{
			if (remaining < hole.size())
			{
				return false;
			}

			remaining -= hole.size();
		}

		for (auto& hole : holes)
		{
			if (Geometry2D::IsClockwise(hole))
			{
				hole.reverse();
			}
		}

		const auto& currentInners = pImpl->inners();
		Array<Array<Vec2>> inners(Arg::reserve = (currentInners.size() + holes.size()));
		{
			inners.append(currentInners);
			inners.append(std::move(holes));
		}

		if (Polygon result{ pImpl->outer(), std::move(inners), SkipValidation::No })
		{
			*this = std::move(result);
			return true;
		}
		else
		{
			return false;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	movedBy
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::movedBy(const double x, const double y) const&
	{
		return movedBy(Vec2{ x, y });
	}

	Polygon Polygon::movedBy(const double x, const double y) && noexcept
	{
		moveBy(x, y);
		return std::move(*this);
	}

	Polygon Polygon::movedBy(const Vec2 v) const&
	{
		Polygon result{ *this };
		result.moveBy(v);
		return result;
	}

	Polygon Polygon::movedBy(const Vec2 v) && noexcept
	{
		moveBy(v);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	movedBy
	//
	////////////////////////////////////////////////////////////////

	Polygon& Polygon::moveBy(const double x, const double y) noexcept
	{
		return moveBy(Vec2{ x, y });
	}

	Polygon& Polygon::moveBy(const Vec2 v) noexcept
	{
		pImpl->moveBy(v);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	withOffset
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::withOffset(const double x, const double y) const&
	{
		return withOffset(Vec2{ x, y });
	}

	Polygon Polygon::withOffset(const double x, const double y) && noexcept
	{
		moveBy(x, y);
		return std::move(*this);
	}

	Polygon Polygon::withOffset(const Vec2 v) const&
	{
		Polygon result{ *this };
		result.moveBy(v);
		return result;
	}

	Polygon Polygon::withOffset(const Vec2 v) && noexcept
	{
		moveBy(v);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	withOffsetX, withOffsetY
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::withOffsetX(const double x) const&
	{
		Polygon result{ *this };
		result.moveBy(Vec2{ x, 0.0 });
		return result;
	}

	Polygon Polygon::withOffsetX(const double x) && noexcept
	{
		moveBy(Vec2{ x, 0.0 });
		return std::move(*this);
	}

	Polygon Polygon::withOffsetY(const double y) const&
	{
		Polygon result{ *this };
		result.moveBy(Vec2{ 0.0, y });
		return result;
	}

	Polygon Polygon::withOffsetY(const double y) && noexcept
	{
		moveBy(Vec2{ 0.0, y });
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotated
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::rotated(const double angle) const&
	{
		return rotatedAt(Vec2{ 0, 0 }, angle);
	}

	Polygon Polygon::rotated(const double angle)&&
	{
		return std::move(*this).rotatedAt(Vec2{ 0, 0 }, angle);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotatedAt
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::rotatedAt(const Vec2 pos, const double angle) const&
	{
		Polygon result{ *this };
		result.rotateAt(pos, angle);
		return result;
	}

	Polygon Polygon::rotatedAt(const Vec2 pos, const double angle)&&
	{
		rotateAt(pos, angle);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotate
	//
	////////////////////////////////////////////////////////////////

	Polygon& Polygon::rotate(const double angle)
	{
		return rotateAt(Vec2{ 0, 0 }, angle);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotateAt
	//
	////////////////////////////////////////////////////////////////

	Polygon& Polygon::rotateAt(const Vec2 pos, const double angle)
	{
		pImpl->rotateAt(pos, angle);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	transformed
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::transformed(const double s, const double c, const Vec2& pos) const&
	{
		Polygon result{ *this };
		result.transform(s, c, pos);
		return result;
	}

	Polygon Polygon::transformed(const double s, const double c, const Vec2& pos)&&
	{
		transform(s, c, pos);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	transform
	//
	////////////////////////////////////////////////////////////////

	Polygon& Polygon::transform(const double s, const double c, const Vec2& pos)
	{
		pImpl->transform(s, c, pos);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	scaledFromOrigin
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::scaledFromOrigin(const double s) const&
	{
		Polygon result{ *this };
		result.scaleFromOrigin(s);
		return result;
	}

	Polygon Polygon::scaledFromOrigin(const double s)&&
	{
		scaleFromOrigin(s);
		return std::move(*this);
	}

	Polygon Polygon::scaledFromOrigin(const double sx, const double sy) const&
	{
		Polygon result{ *this };
		result.scaleFromOrigin(sx, sy);
		return result;
	}

	Polygon Polygon::scaledFromOrigin(const double sx, const double sy)&&
	{
		scaleFromOrigin(sx, sy);
		return std::move(*this);
	}

	Polygon Polygon::scaledFromOrigin(const Vec2 s) const&
	{
		Polygon result{ *this };
		result.scaleFromOrigin(s);
		return result;
	}

	Polygon Polygon::scaledFromOrigin(const Vec2 s)&&
	{
		scaleFromOrigin(s);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	scaleFromOrigin
	//
	////////////////////////////////////////////////////////////////

	Polygon& Polygon::scaleFromOrigin(const double s)
	{
		pImpl->scaleFromOrigin(s);
		return *this;
	}

	Polygon& Polygon::scaleFromOrigin(const double sx, const double sy)
	{
		pImpl->scaleFromOrigin(Vec2{ sx, sy });
		return *this;
	}

	Polygon& Polygon::scaleFromOrigin(const Vec2 s)
	{
		pImpl->scaleFromOrigin(s);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	scaledFrom
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::scaledFrom(const Vec2 pos, const double s) const&
	{
		Polygon result{ *this };
		result.scaleFrom(pos, s);
		return result;
	}

	Polygon Polygon::scaledFrom(const Vec2 pos, const double s)&&
	{
		scaleFrom(pos, s);
		return std::move(*this);
	}

	Polygon Polygon::scaledFrom(const Vec2 pos, const double sx, const double sy) const&
	{
		Polygon result{ *this };
		result.scaleFrom(pos, Vec2{ sx, sy });
		return result;
	}

	Polygon Polygon::scaledFrom(const Vec2 pos, const double sx, const double sy)&&
	{
		scaleFrom(pos, Vec2{ sx, sy });
		return std::move(*this);
	}

	Polygon Polygon::scaledFrom(const Vec2 pos, const Vec2 s) const&
	{
		Polygon result{ *this };
		result.scaleFrom(pos, s);
		return result;
	}

	Polygon Polygon::scaledFrom(const Vec2 pos, const Vec2 s)&&
	{
		scaleFrom(pos, s);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	scaleFrom
	//
	////////////////////////////////////////////////////////////////

	Polygon& Polygon::scaleFrom(const Vec2 pos, const double s)
	{
		pImpl->scaleFrom(pos, s);
		return *this;
	}

	Polygon& Polygon::scaleFrom(const Vec2 pos, const double sx, const double sy)
	{
		pImpl->scaleFrom(pos, Vec2{ sx, sy });
		return *this;
	}

	Polygon& Polygon::scaleFrom(const Vec2 pos, const Vec2 s)
	{
		pImpl->scaleFrom(pos, s);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	area
	//
	////////////////////////////////////////////////////////////////

	double Polygon::area() const noexcept
	{
		return pImpl->area();
	}

	////////////////////////////////////////////////////////////////
	//
	//	perimeter
	//
	////////////////////////////////////////////////////////////////

	double Polygon::perimeter() const noexcept
	{
		return pImpl->perimeter();
	}

	////////////////////////////////////////////////////////////////
	//
	//	centroid
	//
	////////////////////////////////////////////////////////////////

	Optional<Vec2> Polygon::centroid() const noexcept
	{
		if (const auto result = pImpl->centroid())
		{
			return result->centroid;
		}

		return none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeConvexHull
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::computeConvexHull() const
	{
		return pImpl->computeConvexHull();
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeMiterBufferPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::computeMiterBufferPolygon(const double distance) const
	{
		if (isEmpty() || (distance == 0.0))
		{
			return *this;
		}

		return pImpl->computeMiterBufferPolygon(distance);
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeRoundBufferPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::computeRoundBufferPolygon(const double distance, const CurveQuality& curveQuality) const
	{
		if (isEmpty() || (distance == 0.0))
		{
			return *this;
		}

		return pImpl->computeRoundBufferPolygon(distance, curveQuality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeMiterBufferMultiPolygon
	//
	////////////////////////////////////////////////////////////////

	MultiPolygon Polygon::computeMiterBufferMultiPolygon(const double distance) const
	{
		if (isEmpty())
		{
			return{};
		}
		if (distance == 0.0)
		{
			MultiPolygon result;
			result.push_back(*this);
			return result;
		}

		return pImpl->computeMiterBufferMultiPolygon(distance);
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeRoundBufferMultiPolygon
	//
	////////////////////////////////////////////////////////////////

	MultiPolygon Polygon::computeRoundBufferMultiPolygon(const double distance, const CurveQuality& curveQuality) const
	{
		if (isEmpty())
		{
			return{};
		}
		if (distance == 0.0)
		{
			MultiPolygon result;
			result.push_back(*this);
			return result;
		}

		return pImpl->computeRoundBufferMultiPolygon(distance, curveQuality);
	}

	////////////////////////////////////////////////////////////////
	//
	//	simplified
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::simplified(const double maxDistance) const
	{
		auto rings = pImpl->simplified(maxDistance);
		if (not rings)
		{
			return *this;
		}
		Polygon result{ rings->outer, std::move(rings->inners), SkipValidation::Yes };
		if (not result)
		{
			return *this;
		}
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	outline
	//
	////////////////////////////////////////////////////////////////

	LineString Polygon::outline(const CloseRing closeRing) const
	{
		const auto& out = outer();

		if (out.isEmpty())
		{
			return{};
		}

		if (closeRing)
		{
			LineString points;
			points.reserve(out.size() + 1);
			points.append_range(out);
			points.push_back(out.front());
			return points;
		}
		else
		{
			return LineString{ out };
		}
	}

	LineString Polygon::outline(double distanceFromOrigin, double length) const
	{
		const auto& out = outer();

		if (out.isEmpty())
		{
			return{};
		}

		if (length <= 0.0)
		{
			distanceFromOrigin += length;
			length = -length;
		}

		const size_t N = out.size();
		Array<double> lens(N);
		{
			for (size_t i = 0; i < (N - 1); ++i)
			{
				lens[i] = out[i].distanceFrom(out[i + 1]);
			}

			lens[N - 1] = out[N - 1].distanceFrom(out[0]);
		}
		const double perim = lens.sum();

		if (perim <= 0.0)
		{
			return{};
		}

		distanceFromOrigin = Math::Wrap(distanceFromOrigin, perim);
		length = Min(length, perim);
		const double distanceToTarget = (distanceFromOrigin + length);

		LineString points;
		double currentLength = 0.0;

		for (size_t n = 0; n < (N * 2); ++n)
		{
			const size_t i = (n % N);
			const double len = lens[i];
			const Vec2 pFrom = out[i];
			const Vec2 pTo = out[(N <= (i + 1)) ? (i - (N - 1)) : (i + 1)];

			if (not points)
			{
				// Start exactly at a vertex on its outgoing edge.
				if (distanceFromOrigin < (currentLength + len))
				{
					const Vec2 origin = (pFrom + (pTo - pFrom).setLength(distanceFromOrigin - currentLength));
					points << origin;

					if (distanceToTarget <= (currentLength + len))
					{
						const Vec2 target = (pFrom + (pTo - pFrom).setLength(distanceToTarget - currentLength));
						points << target;
						break;
					}

					points << pTo;
				}
			}
			else
			{
				if (distanceToTarget <= (currentLength + len))
				{
					const Vec2 target = (pFrom + (pTo - pFrom).setLength(distanceToTarget - currentLength));
					points << target;
					break;
				}

				points << pTo;
			}

			currentLength += len;
		}

		return points;
	}

	////////////////////////////////////////////////////////////////
	//
	//	append
	//
	////////////////////////////////////////////////////////////////
	
	bool Polygon::append(const RectF& other)
	{
		return pImpl->append(other);
	}

	bool Polygon::append(const Polygon& other)
	{
		return pImpl->append(other);
	}

	////////////////////////////////////////////////////////////////
	//
	//	leftClicked, leftPressed, leftReleased
	//
	////////////////////////////////////////////////////////////////

	bool Polygon::leftClicked() const noexcept
	{
		return (MouseL.down() && mouseOver());
	}

	bool Polygon::leftPressed() const noexcept
	{
		return (MouseL.pressed() && mouseOver());
	}

	bool Polygon::leftReleased() const noexcept
	{
		return (MouseL.up() && mouseOver());
	}

	////////////////////////////////////////////////////////////////
	//
	//	rightClicked, rightPressed, rightReleased
	//
	////////////////////////////////////////////////////////////////

	bool Polygon::rightClicked() const noexcept
	{
		return (MouseR.down() && mouseOver());
	}

	bool Polygon::rightPressed() const noexcept
	{
		return (MouseR.pressed() && mouseOver());
	}

	bool Polygon::rightReleased() const noexcept
	{
		return (MouseR.up() && mouseOver());
	}

	////////////////////////////////////////////////////////////////
	//
	//	mouseOver
	//
	////////////////////////////////////////////////////////////////

	bool Polygon::mouseOver() const noexcept
	{
		return Geometry2D::Intersects(Cursor::PosF(), *this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	paint
	//
	////////////////////////////////////////////////////////////////

	const Polygon& Polygon::paint(const ImagePaintTarget dst, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Fill(dst.view(), *this, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	const Polygon& Polygon::paint(const ImagePaintTarget dst, const Vec2& offset, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Fill(dst.view(), *this, offset, color, dst.blendMode(), enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwrite
	//
	////////////////////////////////////////////////////////////////

	const Polygon& Polygon::overwrite(const MutableImageView dst, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Fill(dst, *this, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	const Polygon& Polygon::overwrite(const MutableImageView dst, const Vec2& offset, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Fill(dst, *this, offset, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintFrame
	//
	////////////////////////////////////////////////////////////////

	const Polygon& Polygon::paintFrame(const ImagePaintTarget dst, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paintFrame(dst, 1.0, color, enableAntialiasing);
	}

	const Polygon& Polygon::paintFrame(const ImagePaintTarget dst, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::PolygonFrame(dst.view(), *this, thickness, color, dst.blendMode(), enableAntialiasing);

		return *this;
	}

	void Polygon::paintFrame(const ImagePaintTarget dst, const Vec2& offset, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		paintFrame(dst, offset, 1.0, color, enableAntialiasing);
	}

	void Polygon::paintFrame(const ImagePaintTarget dst, const Vec2& offset, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::PolygonFrame(dst.view(), *this, offset, thickness, color, dst.blendMode(), enableAntialiasing);
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteFrame
	//
	////////////////////////////////////////////////////////////////

	const Polygon& Polygon::overwriteFrame(const MutableImageView dst, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwriteFrame(dst, 1.0, color, enableAntialiasing);
	}

	const Polygon& Polygon::overwriteFrame(const MutableImageView dst, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::PolygonFrame(dst, *this, thickness, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
	
		return *this;
	}

	void Polygon::overwriteFrame(const MutableImageView dst, const Vec2& offset, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		overwriteFrame(dst, offset, 1.0, color, enableAntialiasing);
	}

	void Polygon::overwriteFrame(const MutableImageView dst, const Vec2& offset, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::PolygonFrame(dst, *this, offset, thickness, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing);
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	const Polygon& Polygon::draw(const ColorF& color) const
	{
		pImpl->draw(none, color);
		return *this;
	}

	void Polygon::draw(const Vec2& offset, const ColorF& color) const
	{
		pImpl->draw(Float2{ offset }, color);
	}

	const Polygon& Polygon::draw(const Brush2D& brush) const
	{
		pImpl->draw(none, brush);
		return *this;
	}

	void Polygon::draw(const Vec2& offset, const Brush2D& brush) const
	{
		pImpl->draw(Float2{ offset }, brush);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawTransformed
	//
	////////////////////////////////////////////////////////////////

	void Polygon::drawTransformed(const double angle, const Vec2& pos, const ColorF& color) const
	{
		const auto [s, c] = FastMath::SinCos(angle);
		drawTransformed(s, c, pos, color);
	}

	void Polygon::drawTransformed(const double s, const double c, const Vec2& pos, const ColorF& color) const
	{
		pImpl->drawTransformed(s, c, pos, color);
	}

	void Polygon::drawTransformed(const double angle, const Vec2& pos, const Brush2D& brush) const
	{
		const auto [s, c] = FastMath::SinCos(angle);
		drawTransformed(s, c, pos, brush);
	}

	void Polygon::drawTransformed(const double s, const double c, const Vec2& pos, const Brush2D& brush) const
	{
		pImpl->drawTransformed(s, c, pos, brush);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawFrame
	//
	////////////////////////////////////////////////////////////////

	const Polygon& Polygon::drawFrame(const double thickness, const ColorF& color) const
	{
		pImpl->drawFrame(none, thickness, color);
		return *this;
	}

	void Polygon::drawFrame(const Vec2& offset, const double thickness, const ColorF& color) const
	{
		pImpl->drawFrame(Float2{ offset }, thickness, color);
	}

	const Polygon& Polygon::drawFrame(const double thickness, const Brush2D& brush) const
	{
		pImpl->drawFrame(none, thickness, brush);
		return *this;
	}

	void Polygon::drawFrame(const Vec2& offset, const double thickness, const Brush2D& brush) const
	{
		pImpl->drawFrame(Float2{ offset }, thickness, brush);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawWireframe
	//
	////////////////////////////////////////////////////////////////

	const Polygon& Polygon::drawWireframe(const double thickness, const ColorF& color) const
	{
		pImpl->drawWireframe(none, thickness, color);
		return *this;
	}

	void Polygon::drawWireframe(const Vec2& offset, const double thickness, const ColorF& color) const
	{
		pImpl->drawWireframe(Float2{ offset }, thickness, color);
	}

	const Polygon& Polygon::drawWireframe(const double thickness, const Brush2D& brush) const
	{
		pImpl->drawWireframe(none, thickness, brush);
		return *this;
	}

	void Polygon::drawWireframe(const Vec2& offset, const double thickness, const Brush2D& brush) const
	{
		pImpl->drawWireframe(Float2{ offset }, thickness, brush);
	}

	////////////////////////////////////////////////////////////////
	//
	//	toMesh2D
	//
	////////////////////////////////////////////////////////////////

	Mesh2D Polygon::toMesh2D() const
	{
		return Mesh2D{ *this };
	}

	Mesh2D Polygon::toMesh2D(const RectF& mappingRect) const
	{
		return Mesh2D{ *this, mappingRect };
	}

	Mesh2D Polygon::toMesh2D(const Mat3x2& uvTransform) const
	{
		return Mesh2D{ *this, uvTransform };
	}

	////////////////////////////////////////////////////////////////
	//
	//	_detail
	//
	////////////////////////////////////////////////////////////////

	const Polygon::PolygonDetail* Polygon::_detail() const noexcept
	{
		return pImpl.get();
	}

	////////////////////////////////////////////////////////////////
	//
	//	Parse
	//
	////////////////////////////////////////////////////////////////

	Optional<Polygon> Polygon::Parse(const std::string_view s)
	{
		return PolygonDetail::Parse(Unicode::FromUTF8(s));
	}

	Optional<Polygon> Polygon::Parse(const StringView s)
	{
		return PolygonDetail::Parse(s);
	}

	////////////////////////////////////////////////////////////////
	//
	//	addHoleCCW
	//
	////////////////////////////////////////////////////////////////

	bool Polygon::addHoleCCW(Array<Vec2> hole)
	{
		if (isEmpty())
		{
			return false;
		}

		if ((hole.size() < 3) || (RemainingHoleVertices(*this) < hole.size()))
		{
			return false;
		}

		auto& currentInners = pImpl->inners();
		Array<Array<Vec2>> inners(Arg::reserve = (currentInners.size() + 1));
		{
			inners.append(currentInners);
			inners.push_back(std::move(hole));
		}

		if (Polygon result{ pImpl->outer(), std::move(inners), SkipValidation::No })
		{
			*this = std::move(result);
			return true;
		}
		else
		{
			return false;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Validate
	//
	////////////////////////////////////////////////////////////////

	PolygonFailureType Polygon::Validate(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes)
	{
		return PolygonDetail::Validate(outer, holes);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Correct
	//
	////////////////////////////////////////////////////////////////

	Array<Polygon> Polygon::Correct(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes)
	{
		return PolygonDetail::Correct(outer, holes);
	}

	////////////////////////////////////////////////////////////////
	//
	//	CorrectOne
	//
	////////////////////////////////////////////////////////////////

	Polygon Polygon::CorrectOne(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes)
	{
		return PolygonDetail::CorrectOne(outer, holes);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const Polygon& value)
	{
		if (value.isEmpty())
		{
			formatData.string.append(U"()");
			return;
		}

		formatData.string.append(U"((");

		bool b = false;

		for (const auto& point : value.outer())
		{
			if (std::exchange(b, true))
			{
				formatData.string.push_back(U',');
			}

			Formatter(formatData, point);
		}

		formatData.string.push_back(U')');

		if (value.inners())
		{
			formatData.string.append(U",(");

			b = false;

			for (const auto& hole : value.inners())
			{
				if (std::exchange(b, true))
				{
					formatData.string.append(U",(");
				}

				bool b2 = false;

				for (const auto& point : hole)
				{
					if (std::exchange(b2, true))
					{
						formatData.string.push_back(U',');
					}

					Formatter(formatData, point);
				}

				formatData.string.push_back(U')');
			}
		}

		formatData.string.push_back(U')');
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	void Polygon::ThrowTriangleAtIndexOutOfRange()
	{
		throw std::out_of_range{ "Polygon::triangleAtIndex() index out of range" };
	}
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

s3d::ParseContext::iterator fmt::formatter<s3d::Polygon, s3d::char32>::parse(s3d::ParseContext& ctx)
{
	return s3d::FmtHelper::GetFormatTag(tag, ctx);
}

s3d::BufferContext::iterator fmt::formatter<s3d::Polygon, s3d::char32>::format(const s3d::Polygon& value, s3d::BufferContext& ctx) const
{
	if (value.isEmpty())
	{
		return fmt::format_to(ctx.out(), U"()");
	}

	const std::u32string elementTag = (tag.empty() ? U"{}" : (U"{:" + tag + U"}"));

	auto it = fmt::format_to(ctx.out(), U"((");

	bool b = false;

	for (const auto& point : value.outer())
	{
		if (std::exchange(b, true))
		{
			it = fmt::format_to(it, U",");
		}

		it = fmt::format_to(it, elementTag, point);
	}

	it = fmt::format_to(it, U")");

	if (value.inners())
	{
		it = fmt::format_to(it, U",(");

		b = false;

		for (const auto& hole : value.inners())
		{
			if (std::exchange(b, true))
			{
				it = fmt::format_to(it, U",(");
			}

			bool b2 = false;

			for (const auto& point : hole)
			{
				if (std::exchange(b2, true))
				{
					it = fmt::format_to(it, U",");
				}

				it = fmt::format_to(it, elementTag, point);
			}

			it = fmt::format_to(it, U")");
		}
	}

	return fmt::format_to(it, U")");
}
