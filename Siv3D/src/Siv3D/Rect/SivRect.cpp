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
# include <Siv3D/LineString.hpp>
# include <Siv3D/FormatData.hpp>
# include <Siv3D/IntFormatter.hpp>
# include <Siv3D/FloatRect.hpp>
# include <Siv3D/Polygon.hpp>
# include <Siv3D/Mouse.hpp>
# include <Siv3D/Cursor.hpp>
# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/TexturedQuad.hpp>
# include <Siv3D/ImageDraw.hpp>
# include <Siv3D/ImagePaintTarget.hpp>
# include "../ImageDraw/ShapeExtensions.hpp"
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static double WrapLength(double length, const double perimeter) noexcept
		{
			if (length < 0.0)
			{
				length = (perimeter + std::fmod(length, perimeter));
			}
			else if (perimeter <= length)
			{
				length = std::fmod(length, perimeter);
			}

			return length;
		}

		[[nodiscard]]
		static bool IsInvalidRectFrame(const Rect& rect, const double innerThickness, const double outerThickness) noexcept
		{
			if ((rect.w < 0) || (rect.h < 0)
				|| (innerThickness < 0.0) || (outerThickness < 0.0)
				|| ((innerThickness == 0.0) && (outerThickness == 0.0)))
			{
				return true;
			}

			return false;
		}

		[[nodiscard]]
		static bool IsFilledRect(const Rect& rect, const double innerThickness) noexcept
		{
			return ((rect.w < (innerThickness * 2)) || (rect.h < (innerThickness * 2)));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	pointAtLength
	//
	////////////////////////////////////////////////////////////////

	Vec2 Rect::pointAtLength(double length) const noexcept
	{
		length = WrapLength(length, static_cast<double>(perimeter()));

		if (length <= size.x)
		{
			return{ (pos.x + length), pos.y };
		}
		else if (length <= (size.x + size.y))
		{
			return{ (pos.x + size.x), (pos.y + (length - size.x)) };
		}
		else if (length <= (size.x * 2 + size.y))
		{
			return{ (pos.x + size.x - (length - size.x - size.y)), (pos.y + size.y) };
		}
		else
		{
			return{ pos.x, (pos.y + size.y - (length - size.x * 2 - size.y)) };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	interpolatedPointAt
	//
	////////////////////////////////////////////////////////////////

	Vec2 Rect::interpolatedPointAt(double t) const noexcept
	{
		t = WrapLength(t, 1.0);

		const double length = (perimeter() * t);

		if (length <= size.x)
		{
			return{ (pos.x + length), pos.y };
		}
		else if (length <= (size.x + size.y))
		{
			return{ (pos.x + size.x), (pos.y + (length - size.x)) };
		}
		else if (length <= (size.x * 2 + size.y))
		{
			return{ (pos.x + size.x - (length - size.x - size.y)), (pos.y + size.y) };
		}
		else
		{
			return{ pos.x, (pos.y + size.y - (length - size.x * 2 - size.y)) };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	sideIndexAtLength
	//
	////////////////////////////////////////////////////////////////

	size_t Rect::sideIndexAtLength(double length) const noexcept
	{
		length = WrapLength(length, static_cast<double>(perimeter()));

		if (length <= size.x)
		{
			return 0;
		}
		else if (length <= (size.x + size.y))
		{
			return 1;
		}
		else if (length <= (size.x * 2 + size.y))
		{
			return 2;
		}
		else
		{
			return 3;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotated
	//
	////////////////////////////////////////////////////////////////

	Quad Rect::rotated(const double angle) const noexcept
	{
		const double cx = (x + w * 0.5);
		const double cy = (y + h * 0.5);
		const double x0 = -size.x * 0.5;
		const double x1 = size.x * 0.5;
		const double y0 = -size.y * 0.5;
		const double y1 = size.y * 0.5;
		const double s = std::sin(angle);
		const double c = std::cos(angle);
		const double x0c = (x0 * c);
		const double x0s = (x0 * s);
		const double x1c = (x1 * c);
		const double x1s = (x1 * s);
		const double y0c = (y0 * c);
		const double y0s = (y0 * s);
		const double y1c = (y1 * c);
		const double y1s = (y1 * s);
		return{ { (x0c - y0s + cx), (x0s + y0c + cy) },
				{ (x1c - y0s + cx), (x1s + y0c + cy) },
				{ (x1c - y1s + cx), (x1s + y1c + cy) },
				{ (x0c - y1s + cx), (x0s + y1c + cy) } };
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotatedAt
	//
	////////////////////////////////////////////////////////////////

	Quad Rect::rotatedAt(const double _x, const double _y, const double angle) const noexcept
	{
		return rotatedAt({ _x, _y }, angle);
	}

	Quad Rect::rotatedAt(const Vec2 _pos, const double angle) const noexcept
	{
		Vec2 pts[4] = { { x, y },{ (x + w), y },{ (x + w), (y + h) },{ x, (y + h) } };

		for (int32 i = 0; i < 4; ++i)
		{
			pts[i] -= _pos;
		}

		const double s = std::sin(angle);
		const double c = std::cos(angle);

		Quad quad;

		for (int32 i = 0; i < 4; ++i)
		{
			auto& p = quad.vertexAtIndex(i);
			p.x = (pts[i].x * c - pts[i].y * s + _pos.x);
			p.y = (pts[i].x * s + pts[i].y * c + _pos.y);
		}

		return quad;
	}

	////////////////////////////////////////////////////////////////
	//
	//	rounded
	//
	////////////////////////////////////////////////////////////////

	Polygon Rect::rounded(const double tl, const double tr,	const double br, const double bl) const
	{
		return RectF{ *this }.rounded(tl, tr, br, bl);
	}

	////////////////////////////////////////////////////////////////
	//
	//	chamfered
	//
	////////////////////////////////////////////////////////////////

	Polygon Rect::chamfered(const double _size) const
	{
		return RectF{ *this }.chamfered(_size);
	}

	Polygon Rect::chamfered(const double tl, const double tr, const double br, const double bl) const
	{
		return RectF{ *this }.chamfered(tl, tr, br, bl);
	}

	////////////////////////////////////////////////////////////////
	//
	//	pointed
	//
	////////////////////////////////////////////////////////////////

	Polygon Rect::pointed(const Arg::top_<double> topOffset) const
	{
		return RectF{ *this }.pointed(topOffset);
	}

	Polygon Rect::pointed(const Arg::right_<double> rightOffset) const
	{
		return RectF{ *this }.pointed(rightOffset);
	}

	Polygon Rect::pointed(const Arg::bottom_<double> bottomOffset) const
	{
		return RectF{ *this }.pointed(bottomOffset);
	}

	Polygon Rect::pointed(const Arg::left_<double> leftOffset) const
	{
		return RectF{ *this }.pointed(leftOffset);
	}

	////////////////////////////////////////////////////////////////
	//
	//	notched
	//
	////////////////////////////////////////////////////////////////

	Polygon Rect::stepped(const double s) const
	{
		return RectF{ *this }.stepped(s);
	}

	Polygon Rect::stepped(const double tl, const double tr, const double br, const double bl) const
	{
		return RectF{ *this }.stepped(tl, tr, br, bl);
	}

	////////////////////////////////////////////////////////////////
	//
	//	scooped
	//
	////////////////////////////////////////////////////////////////

	Polygon Rect::scooped(const double r) const
	{
		return RectF{ *this }.scooped(r);
	}

	Polygon Rect::scooped(const double tl, const double tr, const double br, const double bl) const
	{
		return RectF{ *this }.scooped(tl, tr, br, bl);
	}

	////////////////////////////////////////////////////////////////
	//
	//	frame
	//
	////////////////////////////////////////////////////////////////

	Polygon Rect::frame(const double thickness) const
	{
		return RectF{ *this }.frame(thickness);
	}

	Polygon Rect::frame(const double innerThickness, const double outerThickness) const
	{
		return RectF{ *this }.frame(innerThickness, outerThickness);
	}

	////////////////////////////////////////////////////////////////
	//
	//	outline
	//
	////////////////////////////////////////////////////////////////

	LineString Rect::outline(const CloseRing closeRing) const
	{
		if (closeRing)
		{
			return{ pos, tr(), br(), bl(), pos };
		}
		else
		{
			return{ pos, tr(), br(), bl() };
		}
	}

	LineString Rect::outline(const double distanceFromOrigin, const double length) const
	{
		return RectF{ *this }.outline(distanceFromOrigin, length);
	}

	////////////////////////////////////////////////////////////////
	//
	//	outer
	//
	////////////////////////////////////////////////////////////////

	Array<Point> Rect::outer() const
	{
		return{ tl(), tr(), br(), bl() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	ring
	//
	////////////////////////////////////////////////////////////////

	Array<Point> Rect::ring() const
	{
		return{ tl(), tr(), br(), bl(), tl() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	asPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon Rect::asPolygon() const
	{
		if ((w <= 0) || (h <= 0))
		{
			return{};
		}

		return Polygon{ { tl(), tr(), br(), bl() },
			{ { 0, 1, 3 }, { 3, 1, 2 }},
			*this,
			SkipValidation::Yes };
	}

	////////////////////////////////////////////////////////////////
	//
	//	leftClicked, leftPressed, leftReleased
	//
	////////////////////////////////////////////////////////////////

	bool Rect::leftClicked() const noexcept
	{
		return (MouseL.down() && mouseOver());
	}

	bool Rect::leftPressed() const noexcept
	{
		return (MouseL.pressed() && mouseOver());
	}

	bool Rect::leftReleased() const noexcept
	{
		return (MouseL.up() && mouseOver());
	}

	////////////////////////////////////////////////////////////////
	//
	//	rightClicked, rightPressed, rightReleased
	//
	////////////////////////////////////////////////////////////////

	bool Rect::rightClicked() const noexcept
	{
		return (MouseR.down() && mouseOver());
	}

	bool Rect::rightPressed() const noexcept
	{
		return (MouseR.pressed() && mouseOver());
	}

	bool Rect::rightReleased() const noexcept
	{
		return (MouseR.up() && mouseOver());
	}

	////////////////////////////////////////////////////////////////
	//
	//	mouseOver
	//
	////////////////////////////////////////////////////////////////

	bool Rect::mouseOver() const noexcept
	{
		const Vec2 cursorPos = Cursor::PosF();
		return ((pos.x <= cursorPos.x) && (cursorPos.x < (pos.x + size.x))
			&& (pos.y <= cursorPos.y) && (cursorPos.y < (pos.y + size.y)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	paint
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::paint(const ImagePaintTarget dst, const Color& color) const
	{
		ImageDraw::Fill(dst.view(), *this, color, dst.blendMode());
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwrite
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::overwrite(const MutableImageView dst, const Color& color) const
	{
		ImageDraw::Fill(dst, *this, color, ImagePixel::BlendMode::Overwrite);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintFrame
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::paintFrame(const ImagePaintTarget dst, const double thickness, const Color& color) const
	{
		return paintFrame(dst, thickness * 0.5, thickness * 0.5, color);
	}

	const Rect& Rect::paintFrame(const ImagePaintTarget dst, const int32 innerThickness, const int32 outerThickness, const Color& color) const
	{
		ImageDraw::RectFrame(dst.view(), *this, innerThickness, outerThickness, color, dst.blendMode());
		return *this;
	}

	const Rect& Rect::paintFrame(const ImagePaintTarget dst, const double innerThickness, const double outerThickness, const Color& color) const
	{
		ImageDraw::RectFrame(dst.view(), RectF{ *this }, innerThickness, outerThickness, color, dst.blendMode());
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteFrame
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::overwriteFrame(const MutableImageView dst, const double thickness, const Color& color) const
	{
		return overwriteFrame(dst, thickness * 0.5, thickness * 0.5, color);
	}

	const Rect& Rect::overwriteFrame(const MutableImageView dst, const int32 innerThickness, const int32 outerThickness, const Color& color) const
	{
		ImageDraw::RectFrame(dst, *this, innerThickness, outerThickness, color, ImagePixel::BlendMode::Overwrite);
		return *this;
	}

	const Rect& Rect::overwriteFrame(const MutableImageView dst, const double innerThickness, const double outerThickness, const Color& color) const
	{
		ImageDraw::RectFrame(dst, RectF{ *this }, innerThickness, outerThickness, color, ImagePixel::BlendMode::Overwrite);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintRounded
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::paintRounded(const ImagePaintTarget dst, const double tl, const double tr, const double br, const double bl, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		RectF{ *this }.paintRounded(dst, tl, tr, br, bl, color, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintRoundedFrame
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::paintRoundedFrame(const ImagePaintTarget dst, const double tl, const double tr, const double br, const double bl, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		RectF{ *this }.paintRoundedFrame(dst, tl, tr, br, bl, thickness, color, enableAntialiasing);
		return *this;
	}

	const Rect& Rect::paintRoundedFrame(const ImagePaintTarget dst, const double tl, const double tr, const double br, const double bl, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		RectF{ *this }.paintRoundedFrame(dst, tl, tr, br, bl, innerThickness, outerThickness, color, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteRounded
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::overwriteRounded(const MutableImageView dst, const double tl, const double tr, const double br, const double bl, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		RectF{ *this }.overwriteRounded(dst, tl, tr, br, bl, color, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteRoundedFrame
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::overwriteRoundedFrame(const MutableImageView dst, const double tl, const double tr, const double br, const double bl, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		RectF{ *this }.overwriteRoundedFrame(dst, tl, tr, br, bl, thickness, color, enableAntialiasing);
		return *this;
	}

	const Rect& Rect::overwriteRoundedFrame(const MutableImageView dst, const double tl, const double tr, const double br, const double bl, const double innerThickness, const double outerThickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		RectF{ *this }.overwriteRoundedFrame(dst, tl, tr, br, bl, innerThickness, outerThickness, color, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::draw(const ColorF& color) const
	{
		SIV3D_ENGINE(Renderer2D)->addRect(FloatRect{ x, y, (x + w), (y + h) }, color.toFloat4());
		return *this;
	}

	const Rect& Rect::draw(const std::array<ColorF, 4>& colors) const
	{
		return draw(std::span<const ColorF, 4>{ colors });
	}

	const Rect& Rect::draw(const std::span<const ColorF, 4> colors) const
	{
		const Float4 colorsF[4] = { colors[0].toFloat4(), colors[1].toFloat4(), colors[2].toFloat4(), colors[3].toFloat4() };
		SIV3D_ENGINE(Renderer2D)->addRect(FloatRect{ x, y, (x + w), (y + h) }, colorsF);
		return *this;
	}

	const Rect& Rect::draw(const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		const Float4 color0 = topColor->toFloat4();
		const Float4 color1 = bottomColor->toFloat4();
		SIV3D_ENGINE(Renderer2D)->addRect(FloatRect{ x, y, (x + w), (y + h) }, { color0, color0, color1, color1 });
		return *this;
	}

	const Rect& Rect::draw(const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		const Float4 color0 = leftColor->toFloat4();
		const Float4 color1 = rightColor->toFloat4();
		SIV3D_ENGINE(Renderer2D)->addRect(FloatRect{ x, y, (x + w), (y + h) }, { color0, color1, color1, color0 });
		return *this;
	}

	const Rect& Rect::draw(const Arg::topLeft_<ColorF> topLeftColor, const Arg::bottomRight_<ColorF> bottomRightColor) const
	{
		const Float4 color0 = topLeftColor->toFloat4();
		const Float4 color2 = bottomRightColor->toFloat4();
		const Float4 color1 = ((color0 + color2) * 0.5f);
		SIV3D_ENGINE(Renderer2D)->addRect(FloatRect{ x, y, (x + w), (y + h) }, { color0, color1, color2, color1 });
		return *this;
	}

	const Rect& Rect::draw(const Arg::topRight_<ColorF> topRightColor, const Arg::bottomLeft_<ColorF> bottomLeftColor) const
	{
		const Float4 color0 = topRightColor->toFloat4();
		const Float4 color2 = bottomLeftColor->toFloat4();
		const Float4 color1 = ((color0 + color2) * 0.5f);
		SIV3D_ENGINE(Renderer2D)->addRect(FloatRect{ x, y, (x + w), (y + h) }, { color1, color0, color1, color2 });
		return *this;
	}

	const Rect& Rect::draw(const Brush2D& brush) const
	{
		SIV3D_ENGINE(Renderer2D)->addRect(FloatRect{ x, y, (x + w), (y + h) }, brush);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawRounded
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::drawRounded(const double tl, const double tr, const double br, const double bl, const ColorF& color) const
	{
		RectF{ *this }.drawRounded(tl, tr, br, bl, color);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawRoundedFrame
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::drawRoundedFrame(const double tl, const double tr, const double br, const double bl, const double thickness, const ColorF& color) const
	{
		return drawRoundedFrame(tl, tr, br, bl, (thickness * 0.5), (thickness * 0.5), color);
	}

	const Rect& Rect::drawRoundedFrame(const double tl, const double tr, const double br, const double bl, const double innerThickness, const double outerThickness, const ColorF& color) const
	{
		RectF{ *this }.drawRoundedFrame(tl, tr, br, bl, innerThickness, outerThickness, color);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawFrame
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::drawFrame(const double thickness, const ColorF& color) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), color);
	}

	const Rect& Rect::drawFrame(const double thickness, const ColorF& innerColor, const ColorF& outerColor) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), innerColor, outerColor);
	}

	const Rect& Rect::drawFrame(const double thickness, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), topColor, bottomColor);
	}

	const Rect& Rect::drawFrame(const double thickness, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), leftColor, rightColor);
	}

	const Rect& Rect::drawFrame(const double innerThickness, const double outerThickness, const ColorF& color) const
	{
		if (IsInvalidRectFrame(*this, innerThickness, outerThickness))
		{
			return *this;
		}

		if (IsFilledRect(*this, innerThickness))
		{
			stretched(outerThickness).draw(color);
			return *this;
		}

		const Float4 color0 = color.toFloat4();

		SIV3D_ENGINE(Renderer2D)->addRectFrame(
			FloatRect{ (x + innerThickness), (y + innerThickness), (x + w - innerThickness), (y + h - innerThickness) },
			static_cast<float>(innerThickness + outerThickness),
			color0, color0, ColorFillDirection::InOut);

		return *this;
	}

	const Rect& Rect::drawFrame(double innerThickness, const double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const
	{
		if (IsInvalidRectFrame(*this, innerThickness, outerThickness))
		{
			return *this;
		}

		if (IsFilledRect(*this, innerThickness))
		{
			innerThickness = Min((w * 0.5), (h * 0.5));
		}

		SIV3D_ENGINE(Renderer2D)->addRectFrame(
			FloatRect{ (x + innerThickness), (y + innerThickness), (x + w - innerThickness), (y + h - innerThickness) },
			static_cast<float>(innerThickness + outerThickness),
			innerColor.toFloat4(), outerColor.toFloat4(), ColorFillDirection::InOut);

		return *this;
	}

	const Rect& Rect::drawFrame(const double innerThickness, const double outerThickness, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		if (IsInvalidRectFrame(*this, innerThickness, outerThickness))
		{
			return *this;
		}

		if (IsFilledRect(*this, innerThickness))
		{
			stretched(outerThickness).draw(topColor, bottomColor);
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addRectFrame(
			FloatRect{ (x + innerThickness), (y + innerThickness), (x + w - innerThickness), (y + h - innerThickness) },
			static_cast<float>(innerThickness + outerThickness),
			topColor->toFloat4(), bottomColor->toFloat4(), ColorFillDirection::TopBottom);

		return *this;
	}

	const Rect& Rect::drawFrame(const double innerThickness, const double outerThickness, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		if (IsInvalidRectFrame(*this, innerThickness, outerThickness))
		{
			return *this;
		}

		if (IsFilledRect(*this, innerThickness))
		{
			stretched(outerThickness).draw(leftColor, rightColor);
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addRectFrame(
			FloatRect{ (x + innerThickness), (y + innerThickness), (x + w - innerThickness), (y + h - innerThickness) },
			static_cast<float>(innerThickness + outerThickness),
			leftColor->toFloat4(), rightColor->toFloat4(), ColorFillDirection::LeftRight);

		return *this;
	}

	const Rect& Rect::drawFrame(const double thickness, const Brush2D& brush) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), brush);
	}

	const Rect& Rect::drawFrame(const double innerThickness, const double outerThickness, const Brush2D& brush) const
	{
		if (IsInvalidRectFrame(*this, innerThickness, outerThickness))
		{
			return *this;
		}

		if (IsFilledRect(*this, innerThickness))
		{
			stretched(outerThickness).draw(brush);
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addRectFrame(
			FloatRect{ (x + innerThickness), (y + innerThickness), (x + w - innerThickness), (y + h - innerThickness) },
			static_cast<float>(innerThickness + outerThickness),
			brush);

		return *this;
	}

	const Rect& Rect::drawFrame(const double thickness, const LinePattern linePattern, const ColorF& color) const
	{
		return drawFrame((thickness * 0.5), (thickness * 0.5), linePattern, color);
	}

	const Rect& Rect::drawFrame(const double innerThickness, const double outerThickness, const LinePattern linePattern, const ColorF& color) const
	{
		RectF{ *this }.drawFrame(innerThickness, outerThickness, linePattern, color);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawDashedFrame
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::drawDashedFrame(const double thickness, const RectangularDashStyle& style, const ColorF& color) const
	{
		return drawDashedFrame((thickness * 0.5), (thickness * 0.5), style, color);
	}

	const Rect& Rect::drawDashedFrame(const double innerThickness, const double outerThickness, const RectangularDashStyle& style, const ColorF& color) const
	{
		RectF{ *this }.drawDashedFrame(innerThickness, outerThickness, style, color);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawShadow
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::drawShadow(const Vec2& offset, const double blur, const double spread, const ColorF& color, const bool fill) const
	{
		RoundRect{ *this, 0.0 }.drawShadow(offset, blur, spread, color, fill);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawGlow
	//
	////////////////////////////////////////////////////////////////

	const Rect& Rect::drawGlow(const double blur, const ColorF& color, const double intensity, const double spread) const
	{
		RoundRect{ *this, 0.0 }.drawGlow(blur, color, intensity, spread);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator ()
	//
	////////////////////////////////////////////////////////////////

	TexturedQuad Rect::operator ()(const Texture& texture) const
	{
		return{
			texture,
			0.0f, 0.0f, 1.0f, 1.0f,
			asQuad(),
			center()
		};
	}

	TexturedQuad Rect::operator ()(const TextureRegion& textureRegion) const
	{
		return{
			textureRegion.texture,
			textureRegion.uvRect,
			asQuad(),
			center()
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const Rect& value)
	{
		constexpr size_t BufferSize = ((detail::Int32Width * 4) + 8 + 1);
		char32 buffer[BufferSize];
		char32* p = buffer;

		*(p++) = U'(';
		detail::AppendInt32(&p, value.x);
		*(p++) = U',';
		*(p++) = U' ';
		detail::AppendInt32(&p, value.y);
		*(p++) = U',';
		*(p++) = U' ';
		detail::AppendInt32(&p, value.w);
		*(p++) = U',';
		*(p++) = U' ';
		detail::AppendInt32(&p, value.h);
		*(p++) = U')';

		formatData.string.append(buffer, (p - buffer));
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	void Rect::ThrowVertexAtIndexOutOfRange()
	{
		throw std::out_of_range{ "Rect::vertexAtIndex() index out of range" };
	}

	void Rect::ThrowSideAtIndexOutOfRange()
	{
		throw std::out_of_range{ "Rect::sideAtIndex() index out of range" };
	}

	void Rect::ThrowTriangleAtIndexOutOfRange()
	{
		throw std::out_of_range{ "Rect::triangleAtIndex() index out of range" };
	}
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

fmt::format_context::iterator fmt::formatter<s3d::Rect>::format(const s3d::Rect& value, fmt::format_context& ctx) const
{
	if (tag.empty())
	{
		return fmt::format_to(ctx.out(), "({}, {}, {}, {})", value.x, value.y, value.w, value.h);
	}
	else
	{
		const std::string format
			= ("({:" + tag + "}, {:" + tag + "}, {:" + tag + "}, {:" + tag + "})");
		return fmt::vformat_to(ctx.out(), format, fmt::make_format_args(value.x, value.y, value.w, value.h));
	}
}

s3d::ParseContext::iterator fmt::formatter<s3d::Rect, s3d::char32>::parse(s3d::ParseContext& ctx)
{
	return s3d::FmtHelper::GetFormatTag(tag, ctx);
}

s3d::BufferContext::iterator fmt::formatter<s3d::Rect, s3d::char32>::format(const s3d::Rect& value, s3d::BufferContext& ctx) const
{
	if (tag.empty())
	{
		return format_to(ctx.out(), U"({}, {}, {}, {})", value.x, value.y, value.w, value.h);
	}
	else
	{
		const std::u32string format
			= (U"({:" + tag + U"}, {:" + tag + U"}, {:" + tag + U"}, {:" + tag + U"})");
		return format_to(ctx.out(), format, value.x, value.y, value.w, value.h);
	}
}
