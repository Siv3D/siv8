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

namespace s3d
{
	namespace detail
	{
		[[nodiscard]]
		inline P2ShapeDef AsP2Sensor(const P2ShapeDef& def)
		{
			P2ShapeDef sensor = def;
			sensor.isSensor = true;
			return sensor;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	create… (種別を指定して作成)
	//
	////////////////////////////////////////////////////////////////

	inline P2Body P2World::createCircle(const P2BodyType type, const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(type, circle.center, circle.r, def);
	}

	inline P2Body P2World::createCircle(const P2BodyType type, const Vec2 origin, const Circle& circle, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, circle, def);
	}

	inline P2Body P2World::createCircleSensor(const P2BodyType type, const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return createCircle(type, center, r, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createCircleSensor(const P2BodyType type, const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(type, circle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createCircleSensor(const P2BodyType type, const Vec2 origin, const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(type, origin, circle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createRect(const P2BodyType type, const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return createRect(type, center, SizeF{ side, side }, def);
	}

	inline P2Body P2World::createRect(const P2BodyType type, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		const RectF& bounds = rect;
		return createRect(type, bounds.center(), bounds.size, def);
	}

	inline P2Body P2World::createRect(const P2BodyType type, const Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, rect, def);
	}

	inline P2Body P2World::createRectSensor(const P2BodyType type, const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return createRect(type, center, side, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createRectSensor(const P2BodyType type, const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return createRect(type, center, size, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createRectSensor(const P2BodyType type, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(type, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createRectSensor(const P2BodyType type, const Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(type, origin, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createCapsule(const P2BodyType type, const Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, capsule, def);
	}

	inline P2Body P2World::createCapsuleSensor(const P2BodyType type, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(type, capsule, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createCapsuleSensor(const P2BodyType type, const Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(type, origin, capsule, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createRoundRect(const P2BodyType type, const Vec2 origin, const RoundRect& rect, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, rect, def);
	}

	inline P2Body P2World::createRoundRectSensor(const P2BodyType type, const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(type, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createRoundRectSensor(const P2BodyType type, const Vec2 origin, const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(type, origin, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createTriangle(const P2BodyType type, const Vec2 origin, const Triangle& triangle, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, triangle, def);
	}

	inline P2Body P2World::createTriangleSensor(const P2BodyType type, const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(type, triangle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createTriangleSensor(const P2BodyType type, const Vec2 origin, const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(type, origin, triangle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createQuad(const P2BodyType type, const Vec2 origin, const Quad& quad, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, quad, def);
	}

	inline P2Body P2World::createQuadSensor(const P2BodyType type, const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(type, quad, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createQuadSensor(const P2BodyType type, const Vec2 origin, const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(type, origin, quad, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createLine(const P2BodyType type, const Vec2 origin, const Line& line, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, line, def);
	}

	inline P2Body P2World::createLineSensor(const P2BodyType type, const Line& line, const P2ShapeDef& def)
	{
		return createLine(type, line, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createLineSensor(const P2BodyType type, const Vec2 origin, const Line& line, const P2ShapeDef& def)
	{
		return createLine(type, origin, line, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createChain(const P2BodyType type, const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(type, Vec2::Zero(), chain, def);
	}

	inline P2Body P2World::createChain(const P2BodyType type, const Vec2 origin, const P2Chain& chain, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, chain, def);
	}

	inline P2Body P2World::createChainSensor(const P2BodyType type, const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(type, chain, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createChainSensor(const P2BodyType type, const Vec2 origin, const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(type, origin, chain, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createPolygon(const P2BodyType type, const Vec2 origin, const Polygon& polygon, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, polygon, def);
	}

	inline P2Body P2World::createPolygonSensor(const P2BodyType type, const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(type, polygon, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createPolygonSensor(const P2BodyType type, const Vec2 origin, const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(type, origin, polygon, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createMultiPolygon(const P2BodyType type, const Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = origin }, polygons, def);
	}

	inline P2Body P2World::createMultiPolygonSensor(const P2BodyType type, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(type, polygons, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createMultiPolygonSensor(const P2BodyType type, const Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(type, origin, polygons, detail::AsP2Sensor(def));
	}

	////////////////////////////////////////////////////////////////
	//
	//	createStatic… (静的物体)
	//
	////////////////////////////////////////////////////////////////

	inline P2Body P2World::createStaticCircle(const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return createCircle(P2Static, center, r, def);
	}

	inline P2Body P2World::createStaticCircle(const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Static, circle, def);
	}

	inline P2Body P2World::createStaticCircle(const Vec2 origin, const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Static, origin, circle, def);
	}

	inline P2Body P2World::createStaticCircleSensor(const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return createCircle(P2Static, center, r, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticCircleSensor(const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Static, circle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticCircleSensor(const Vec2 origin, const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Static, origin, circle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticRect(const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return createRect(P2Static, center, side, def);
	}

	inline P2Body P2World::createStaticRect(const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return createRect(P2Static, center, size, def);
	}

	inline P2Body P2World::createStaticRect(const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Static, rect, def);
	}

	inline P2Body P2World::createStaticRect(const Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Static, origin, rect, def);
	}

	inline P2Body P2World::createStaticRectSensor(const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return createRect(P2Static, center, side, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticRectSensor(const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return createRect(P2Static, center, size, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticRectSensor(const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Static, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticRectSensor(const Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Static, origin, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticCapsule(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Static, capsule, def);
	}

	inline P2Body P2World::createStaticCapsule(const Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Static, origin, capsule, def);
	}

	inline P2Body P2World::createStaticCapsuleSensor(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Static, capsule, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticCapsuleSensor(const Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Static, origin, capsule, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticRoundRect(const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Static, rect, def);
	}

	inline P2Body P2World::createStaticRoundRect(const Vec2 origin, const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Static, origin, rect, def);
	}

	inline P2Body P2World::createStaticRoundRectSensor(const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Static, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticRoundRectSensor(const Vec2 origin, const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Static, origin, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticTriangle(const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Static, triangle, def);
	}

	inline P2Body P2World::createStaticTriangle(const Vec2 origin, const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Static, origin, triangle, def);
	}

	inline P2Body P2World::createStaticTriangleSensor(const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Static, triangle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticTriangleSensor(const Vec2 origin, const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Static, origin, triangle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticQuad(const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Static, quad, def);
	}

	inline P2Body P2World::createStaticQuad(const Vec2 origin, const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Static, origin, quad, def);
	}

	inline P2Body P2World::createStaticQuadSensor(const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Static, quad, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticQuadSensor(const Vec2 origin, const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Static, origin, quad, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticLine(const Line& line, const P2ShapeDef& def)
	{
		return createLine(P2Static, line, def);
	}

	inline P2Body P2World::createStaticLine(const Vec2 origin, const Line& line, const P2ShapeDef& def)
	{
		return createLine(P2Static, origin, line, def);
	}

	inline P2Body P2World::createStaticLineSensor(const Line& line, const P2ShapeDef& def)
	{
		return createLine(P2Static, line, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticLineSensor(const Vec2 origin, const Line& line, const P2ShapeDef& def)
	{
		return createLine(P2Static, origin, line, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticChain(const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(P2Static, chain, def);
	}

	inline P2Body P2World::createStaticChain(const Vec2 origin, const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(P2Static, origin, chain, def);
	}

	inline P2Body P2World::createStaticChainSensor(const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(P2Static, chain, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticChainSensor(const Vec2 origin, const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(P2Static, origin, chain, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticPolygon(const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Static, polygon, def);
	}

	inline P2Body P2World::createStaticPolygon(const Vec2 origin, const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Static, origin, polygon, def);
	}

	inline P2Body P2World::createStaticPolygonSensor(const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Static, polygon, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticPolygonSensor(const Vec2 origin, const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Static, origin, polygon, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticMultiPolygon(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Static, polygons, def);
	}

	inline P2Body P2World::createStaticMultiPolygon(const Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Static, origin, polygons, def);
	}

	inline P2Body P2World::createStaticMultiPolygonSensor(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Static, polygons, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createStaticMultiPolygonSensor(const Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Static, origin, polygons, detail::AsP2Sensor(def));
	}

	////////////////////////////////////////////////////////////////
	//
	//	createKinematic… (運動学的物体)
	//
	////////////////////////////////////////////////////////////////

	inline P2Body P2World::createKinematicCircle(const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return createCircle(P2Kinematic, center, r, def);
	}

	inline P2Body P2World::createKinematicCircle(const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Kinematic, circle, def);
	}

	inline P2Body P2World::createKinematicCircle(const Vec2 origin, const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Kinematic, origin, circle, def);
	}

	inline P2Body P2World::createKinematicCircleSensor(const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return createCircle(P2Kinematic, center, r, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicCircleSensor(const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Kinematic, circle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicCircleSensor(const Vec2 origin, const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Kinematic, origin, circle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicRect(const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return createRect(P2Kinematic, center, side, def);
	}

	inline P2Body P2World::createKinematicRect(const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return createRect(P2Kinematic, center, size, def);
	}

	inline P2Body P2World::createKinematicRect(const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Kinematic, rect, def);
	}

	inline P2Body P2World::createKinematicRect(const Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Kinematic, origin, rect, def);
	}

	inline P2Body P2World::createKinematicRectSensor(const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return createRect(P2Kinematic, center, side, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicRectSensor(const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return createRect(P2Kinematic, center, size, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicRectSensor(const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Kinematic, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicRectSensor(const Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Kinematic, origin, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicCapsule(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Kinematic, capsule, def);
	}

	inline P2Body P2World::createKinematicCapsule(const Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Kinematic, origin, capsule, def);
	}

	inline P2Body P2World::createKinematicCapsuleSensor(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Kinematic, capsule, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicCapsuleSensor(const Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Kinematic, origin, capsule, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicRoundRect(const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Kinematic, rect, def);
	}

	inline P2Body P2World::createKinematicRoundRect(const Vec2 origin, const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Kinematic, origin, rect, def);
	}

	inline P2Body P2World::createKinematicRoundRectSensor(const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Kinematic, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicRoundRectSensor(const Vec2 origin, const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Kinematic, origin, rect, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicTriangle(const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Kinematic, triangle, def);
	}

	inline P2Body P2World::createKinematicTriangle(const Vec2 origin, const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Kinematic, origin, triangle, def);
	}

	inline P2Body P2World::createKinematicTriangleSensor(const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Kinematic, triangle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicTriangleSensor(const Vec2 origin, const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Kinematic, origin, triangle, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicQuad(const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Kinematic, quad, def);
	}

	inline P2Body P2World::createKinematicQuad(const Vec2 origin, const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Kinematic, origin, quad, def);
	}

	inline P2Body P2World::createKinematicQuadSensor(const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Kinematic, quad, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicQuadSensor(const Vec2 origin, const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Kinematic, origin, quad, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicLine(const Line& line, const P2ShapeDef& def)
	{
		return createLine(P2Kinematic, line, def);
	}

	inline P2Body P2World::createKinematicLine(const Vec2 origin, const Line& line, const P2ShapeDef& def)
	{
		return createLine(P2Kinematic, origin, line, def);
	}

	inline P2Body P2World::createKinematicLineSensor(const Line& line, const P2ShapeDef& def)
	{
		return createLine(P2Kinematic, line, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicLineSensor(const Vec2 origin, const Line& line, const P2ShapeDef& def)
	{
		return createLine(P2Kinematic, origin, line, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicChain(const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(P2Kinematic, chain, def);
	}

	inline P2Body P2World::createKinematicChain(const Vec2 origin, const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(P2Kinematic, origin, chain, def);
	}

	inline P2Body P2World::createKinematicChainSensor(const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(P2Kinematic, chain, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicChainSensor(const Vec2 origin, const P2Chain& chain, const P2ShapeDef& def)
	{
		return createChain(P2Kinematic, origin, chain, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicPolygon(const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Kinematic, polygon, def);
	}

	inline P2Body P2World::createKinematicPolygon(const Vec2 origin, const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Kinematic, origin, polygon, def);
	}

	inline P2Body P2World::createKinematicPolygonSensor(const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Kinematic, polygon, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicPolygonSensor(const Vec2 origin, const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Kinematic, origin, polygon, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicMultiPolygon(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Kinematic, polygons, def);
	}

	inline P2Body P2World::createKinematicMultiPolygon(const Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Kinematic, origin, polygons, def);
	}

	inline P2Body P2World::createKinematicMultiPolygonSensor(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Kinematic, polygons, detail::AsP2Sensor(def));
	}

	inline P2Body P2World::createKinematicMultiPolygonSensor(const Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Kinematic, origin, polygons, detail::AsP2Sensor(def));
	}

	////////////////////////////////////////////////////////////////
	//
	//	createDynamic… (動的物体)
	//
	////////////////////////////////////////////////////////////////

	inline P2Body P2World::createDynamicCircle(const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return createCircle(P2Dynamic, center, r, def);
	}

	inline P2Body P2World::createDynamicCircle(const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Dynamic, circle, def);
	}

	inline P2Body P2World::createDynamicCircle(const Vec2 origin, const Circle& circle, const P2ShapeDef& def)
	{
		return createCircle(P2Dynamic, origin, circle, def);
	}

	inline P2Body P2World::createDynamicRect(const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return createRect(P2Dynamic, center, side, def);
	}

	inline P2Body P2World::createDynamicRect(const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return createRect(P2Dynamic, center, size, def);
	}

	inline P2Body P2World::createDynamicRect(const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Dynamic, rect, def);
	}

	inline P2Body P2World::createDynamicRect(const Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		return createRect(P2Dynamic, origin, rect, def);
	}

	inline P2Body P2World::createDynamicCapsule(const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Dynamic, capsule, def);
	}

	inline P2Body P2World::createDynamicCapsule(const Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		return createCapsule(P2Dynamic, origin, capsule, def);
	}

	inline P2Body P2World::createDynamicRoundRect(const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Dynamic, rect, def);
	}

	inline P2Body P2World::createDynamicRoundRect(const Vec2 origin, const RoundRect& rect, const P2ShapeDef& def)
	{
		return createRoundRect(P2Dynamic, origin, rect, def);
	}

	inline P2Body P2World::createDynamicTriangle(const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Dynamic, triangle, def);
	}

	inline P2Body P2World::createDynamicTriangle(const Vec2 origin, const Triangle& triangle, const P2ShapeDef& def)
	{
		return createTriangle(P2Dynamic, origin, triangle, def);
	}

	inline P2Body P2World::createDynamicQuad(const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Dynamic, quad, def);
	}

	inline P2Body P2World::createDynamicQuad(const Vec2 origin, const Quad& quad, const P2ShapeDef& def)
	{
		return createQuad(P2Dynamic, origin, quad, def);
	}

	inline P2Body P2World::createDynamicPolygon(const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Dynamic, polygon, def);
	}

	inline P2Body P2World::createDynamicPolygon(const Vec2 origin, const Polygon& polygon, const P2ShapeDef& def)
	{
		return createPolygon(P2Dynamic, origin, polygon, def);
	}

	inline P2Body P2World::createDynamicMultiPolygon(const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Dynamic, polygons, def);
	}

	inline P2Body P2World::createDynamicMultiPolygon(const Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		return createMultiPolygon(P2Dynamic, origin, polygons, def);
	}
}
