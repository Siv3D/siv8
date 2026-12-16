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
	inline P2ShapeID P2ShapeRef::id() const noexcept
	{
		return m_id;
	}

	inline uint64 P2ShapeRef::localID() const noexcept
	{
		return m_id.localID();
	}

	inline const P2ShapeRef& P2ShapeRef::draw(const ColorF& color) const&
	{
		drawShape(0.0, color, nullptr);
		return *this;
	}

	inline P2ShapeRef P2ShapeRef::draw(const ColorF& color) &&
	{
		draw(color);
		return std::move(*this);
	}

	inline const P2ShapeRef& P2ShapeRef::drawFrame(const double thickness, const ColorF& color) const&
	{
		if (0 < thickness)
		{
			drawShape(thickness, color, nullptr);
		}
		return *this;
	}

	inline P2ShapeRef P2ShapeRef::drawFrame(const double thickness, const ColorF& color) &&
	{
		drawFrame(thickness, color);
		return std::move(*this);
	}

	inline const P2ShapeRef& P2ShapeRef::drawWireframe(const double thickness, const ColorF& color) const&
	{
		if (0 < thickness)
		{
			drawShape(thickness, color, &color);
		}
		return *this;
	}

	inline P2ShapeRef P2ShapeRef::drawWireframe(const double thickness, const ColorF& color) &&
	{
		drawWireframe(thickness, color);
		return std::move(*this);
	}

	inline const P2ShapeRef& P2ShapeRef::drawWireframe(const double thickness, const ColorF& color, const ColorF& radiusColor) const&
	{
		if (0 < thickness)
		{
			drawShape(thickness, color, &radiusColor);
		}
		return *this;
	}

	inline P2ShapeRef P2ShapeRef::drawWireframe(const double thickness, const ColorF& color, const ColorF& radiusColor) &&
	{
		drawWireframe(thickness, color, radiusColor);
		return std::move(*this);
	}
}
