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
	////////////////////////////////////////////////////////////////
	//
	//	円の追加
	//
	////////////////////////////////////////////////////////////////

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addCircle(this Self& self, const double r, const P2ShapeDef& def)
	{
		return self.addCircle(Vec2::Zero(), r, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addCircle(this Self&& self, const double r, const P2ShapeDef& def)
	{
		self.addCircle(r, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addCircle(this Self& self, const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return self.addCircle(Circle{ center, r }, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addCircle(this Self&& self, const Vec2 center, const double r, const P2ShapeDef& def)
	{
		self.addCircle(center, r, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addCircle(this Self& self, const Circle& circle, const P2ShapeDef& def)
	{
		self.addShape(circle, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addCircle(this Self&& self, const Circle& circle, const P2ShapeDef& def)
	{
		self.addCircle(circle, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addCircleSensor(this Self& self, const double r, const P2ShapeDef& def)
	{
		return self.addCircleSensor(Vec2::Zero(), r, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addCircleSensor(this Self&& self, const double r, const P2ShapeDef& def)
	{
		self.addCircleSensor(r, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addCircleSensor(this Self& self, const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return self.addCircleSensor(Circle{ center, r }, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addCircleSensor(this Self&& self, const Vec2 center, const double r, const P2ShapeDef& def)
	{
		self.addCircleSensor(center, r, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addCircleSensor(this Self& self, const Circle& circle, const P2ShapeDef& def)
	{
		self.addSensor(circle, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addCircleSensor(this Self&& self, const Circle& circle, const P2ShapeDef& def)
	{
		self.addCircleSensor(circle, def);
		return std::move(self);
	}

	////////////////////////////////////////////////////////////////
	//
	//	正方形・長方形の追加
	//
	////////////////////////////////////////////////////////////////

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRect(this Self& self, const Concept::Arithmetic auto side, const P2ShapeDef& def)
	{
		return self.addRect(Vec2::Zero(), static_cast<double>(side), def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRect(this Self&& self, const Concept::Arithmetic auto side, const P2ShapeDef& def)
	{
		self.addRect(side, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRect(this Self& self, const Concept::Arithmetic auto w, const Concept::Arithmetic auto h, const P2ShapeDef& def)
	{
		return self.addRect(Vec2::Zero(), SizeF{ w, h }, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRect(this Self&& self, const Concept::Arithmetic auto w, const Concept::Arithmetic auto h, const P2ShapeDef& def)
	{
		self.addRect(w, h, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRect(this Self& self, const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return self.addRect(center, SizeF{ side, side }, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRect(this Self&& self, const Vec2 center, const double side, const P2ShapeDef& def)
	{
		self.addRect(center, side, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRect(this Self& self, const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return self.addRect(RectF{ Arg::center = center, size }, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRect(this Self&& self, const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		self.addRect(center, size, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRect(this Self& self, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		self.addShape(rect, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRect(this Self&& self, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		self.addRect(rect, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRectSensor(this Self& self, const Concept::Arithmetic auto side, const P2ShapeDef& def)
	{
		return self.addRectSensor(Vec2::Zero(), static_cast<double>(side), def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRectSensor(this Self&& self, const Concept::Arithmetic auto side, const P2ShapeDef& def)
	{
		self.addRectSensor(side, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRectSensor(this Self& self, const Concept::Arithmetic auto w, const Concept::Arithmetic auto h, const P2ShapeDef& def)
	{
		return self.addRectSensor(Vec2::Zero(), SizeF{ w, h }, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRectSensor(this Self&& self, const Concept::Arithmetic auto w, const Concept::Arithmetic auto h, const P2ShapeDef& def)
	{
		self.addRectSensor(w, h, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRectSensor(this Self& self, const Vec2 center, const double side, const P2ShapeDef& def)
	{
		return self.addRectSensor(center, SizeF{ side, side }, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRectSensor(this Self&& self, const Vec2 center, const double side, const P2ShapeDef& def)
	{
		self.addRectSensor(center, side, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRectSensor(this Self& self, const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return self.addRectSensor(RectF{ Arg::center = center, size }, def);
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRectSensor(this Self&& self, const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		self.addRectSensor(center, size, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRectSensor(this Self& self, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		self.addSensor(rect, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRectSensor(this Self&& self, const detail::P2Rectangle auto& rect, const P2ShapeDef& def)
	{
		self.addRectSensor(rect, def);
		return std::move(self);
	}

	////////////////////////////////////////////////////////////////
	//
	//	カプセル・角丸長方形・三角形・四角形・線の追加
	//
	////////////////////////////////////////////////////////////////

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addCapsule(this Self& self, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		self.addShape(capsule, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addCapsule(this Self&& self, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		self.addCapsule(capsule, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addCapsuleSensor(this Self& self, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		self.addSensor(capsule, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addCapsuleSensor(this Self&& self, const P2Capsule& capsule, const P2ShapeDef& def)
	{
		self.addCapsuleSensor(capsule, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRoundRect(this Self& self, const RoundRect& rect, const P2ShapeDef& def)
	{
		self.addShape(rect, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRoundRect(this Self&& self, const RoundRect& rect, const P2ShapeDef& def)
	{
		self.addRoundRect(rect, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addRoundRectSensor(this Self& self, const RoundRect& rect, const P2ShapeDef& def)
	{
		self.addSensor(rect, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addRoundRectSensor(this Self&& self, const RoundRect& rect, const P2ShapeDef& def)
	{
		self.addRoundRectSensor(rect, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addTriangle(this Self& self, const Triangle& triangle, const P2ShapeDef& def)
	{
		self.addShape(triangle, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addTriangle(this Self&& self, const Triangle& triangle, const P2ShapeDef& def)
	{
		self.addTriangle(triangle, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addTriangleSensor(this Self& self, const Triangle& triangle, const P2ShapeDef& def)
	{
		self.addSensor(triangle, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addTriangleSensor(this Self&& self, const Triangle& triangle, const P2ShapeDef& def)
	{
		self.addTriangleSensor(triangle, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addQuad(this Self& self, const Quad& quad, const P2ShapeDef& def)
	{
		self.addShape(quad, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addQuad(this Self&& self, const Quad& quad, const P2ShapeDef& def)
	{
		self.addQuad(quad, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addQuadSensor(this Self& self, const Quad& quad, const P2ShapeDef& def)
	{
		self.addSensor(quad, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addQuadSensor(this Self&& self, const Quad& quad, const P2ShapeDef& def)
	{
		self.addQuadSensor(quad, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addLine(this Self& self, const Line& line, const P2ShapeDef& def)
	{
		self.addShape(line, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addLine(this Self&& self, const Line& line, const P2ShapeDef& def)
	{
		self.addLine(line, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addLineSensor(this Self& self, const Line& line, const P2ShapeDef& def)
	{
		self.addSensor(line, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addLineSensor(this Self&& self, const Line& line, const P2ShapeDef& def)
	{
		self.addLineSensor(line, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addChain(this Self& self, const P2Chain& chain, const P2ShapeDef& def)
	{
		self.addShape(chain, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addChain(this Self&& self, const P2Chain& chain, const P2ShapeDef& def)
	{
		self.addChain(chain, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addChainSensor(this Self& self, const P2Chain& chain, const P2ShapeDef& def)
	{
		self.addSensor(chain, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addChainSensor(this Self&& self, const P2Chain& chain, const P2ShapeDef& def)
	{
		self.addChainSensor(chain, def);
		return std::move(self);
	}

	////////////////////////////////////////////////////////////////
	//
	//	多角形と準備済み形状の追加
	//
	////////////////////////////////////////////////////////////////

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addPolygon(this Self& self, const Polygon& polygon, const P2ShapeDef& def)
	{
		self.addShape(polygon, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addPolygon(this Self&& self, const Polygon& polygon, const P2ShapeDef& def)
	{
		self.addPolygon(polygon, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addPolygonSensor(this Self& self, const Polygon& polygon, const P2ShapeDef& def)
	{
		self.addSensor(polygon, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addPolygonSensor(this Self&& self, const Polygon& polygon, const P2ShapeDef& def)
	{
		self.addPolygonSensor(polygon, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addMultiPolygon(this Self& self, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		self.addShape(polygons, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addMultiPolygon(this Self&& self, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		self.addMultiPolygon(polygons, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addMultiPolygonSensor(this Self& self, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		self.addSensor(polygons, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addMultiPolygonSensor(this Self&& self, const MultiPolygon& polygons, const P2ShapeDef& def)
	{
		self.addMultiPolygonSensor(polygons, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addPreparedShape(this Self& self, const P2PreparedShape& prepared, const P2ShapeDef& def)
	{
		self.addShape(prepared, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addPreparedShape(this Self&& self, const P2PreparedShape& prepared, const P2ShapeDef& def)
	{
		self.addPreparedShape(prepared, def);
		return std::move(self);
	}

	template <detail::P2MutableBody Self>
	inline Self& P2BodyRef::addPreparedShapeSensor(this Self& self, const P2PreparedShape& prepared, const P2ShapeDef& def)
	{
		self.addSensor(prepared, def);
		return self;
	}

	template <detail::P2MutableBody Self>
	inline Self P2BodyRef::addPreparedShapeSensor(this Self&& self, const P2PreparedShape& prepared, const P2ShapeDef& def)
	{
		self.addPreparedShapeSensor(prepared, def);
		return std::move(self);
	}

	////////////////////////////////////////////////////////////////
	//
	//	一時的な非所有参照からの部品追加
	//
	////////////////////////////////////////////////////////////////

	template <std::same_as<P2BodyRef> Self, class Shape>
	inline P2ShapeID P2BodyRef::addShape(this Self&& self, const Shape& shape, const P2ShapeDef& def)
		requires requires { self.addShape(shape, def); }
	{
		return self.addShape(shape, def);
	}

	template <std::same_as<P2BodyRef> Self, class Shape>
	inline P2ShapeID P2BodyRef::addSensor(this Self&& self, const Shape& shape, const P2ShapeDef& def)
		requires requires { self.addSensor(shape, def); }
	{
		return self.addSensor(shape, def);
	}
}
