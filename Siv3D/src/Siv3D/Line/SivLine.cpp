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
# include <Siv3D/FloatFormatter.hpp>
# include <Siv3D/FormatLiteral.hpp>
# include <Siv3D/LineStyle.hpp>
# include <Siv3D/Shape2D.hpp>
# include <Siv3D/ImageDraw.hpp>
# include <Siv3D/ImagePaintTarget.hpp>
# include <Siv3D/Hash.hpp>
# include <Siv3D/Polygon.hpp>
# include <Siv3D/Polygon/TriangleFan.hpp>
# include <Siv3D/Geometry2D/BoundingRect.hpp>
# include <Siv3D/ScopedRenderStates2D.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	closestPointTo
	//
	////////////////////////////////////////////////////////////////

	Line::position_type Line::closestPointTo(const position_type pos) const noexcept
	{
		Vec2 v = (end - start);
		
		const double d = v.length();

		if (d == 0.0)
		{
			return start;
		}

		v /= d;
		
		const double t = v.dot(pos - start);

		if (t < 0.0)
		{
			return start;
		}

		if (d < t)
		{
			return end;
		}

		return (start + v * t);
	}

	////////////////////////////////////////////////////////////////
	//
	//	projectPoint
	//
	////////////////////////////////////////////////////////////////

	Line::position_type Line::projectPoint(const position_type pos) const noexcept
	{
		Vec2 v = (end - start);
		
		const double d = v.length();

		if (d == 0.0)
		{
			return start;
		}

		v /= d;

		const double t = v.dot(pos - start);

		return (start + v * t);
	}

	////////////////////////////////////////////////////////////////
	//
	//	distanceFrom
	//
	////////////////////////////////////////////////////////////////

	double Line::distanceFrom(const position_type pos) const noexcept
	{
		return closestPointTo(pos).distanceFrom(pos);
	}

	////////////////////////////////////////////////////////////////
	//
	//	distanceFromSq
	//
	////////////////////////////////////////////////////////////////

	double Line::distanceFromSq(const position_type pos) const noexcept
	{
		return closestPointTo(pos).distanceFromSq(pos);
	}

	////////////////////////////////////////////////////////////////
	//
	//	distanceTo
	//
	////////////////////////////////////////////////////////////////

	double Line::distanceTo(const position_type pos) const noexcept
	{
		return distanceFrom(pos);
	}

	////////////////////////////////////////////////////////////////
	//
	//	distanceToSq
	//
	////////////////////////////////////////////////////////////////

	double Line::distanceToSq(const position_type pos) const noexcept
	{
		return distanceFromSq(pos);
	}

	////////////////////////////////////////////////////////////////
	//
	//	withThickness
	//
	////////////////////////////////////////////////////////////////

	Quad Line::withThickness(const double thickness) const
	{
		if (thickness <= 0.0)
		{
			return{ start, end, end, start };
		}

		const Vec2 nv = ((thickness * 0.5) * perpendicularUnitVector());

		return{ (start + nv), (end + nv), (end - nv), (start - nv) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeMiterBufferPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon Line::computeMiterBufferPolygon(const double distance) const
	{
		if ((distance <= 0.0) || (start == end))
		{
			return{};
		}

		const Vec2 offset = (perpendicularUnitVector() * distance);
		return Quad{ (start + offset), (end + offset), (end - offset), (start - offset) }.asPolygon();
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeRoundBufferPolygon
	//
	////////////////////////////////////////////////////////////////

	Polygon Line::computeRoundBufferPolygon(const double distance, const CurveQuality& curveQuality) const
	{
		if (distance <= 0.0)
		{
			return{};
		}

		const PointsPerCircle pointsPerCircle = curveQuality.toPointsPerCircle(distance);

		if (start == end)
		{
			return Circle{ start, distance }.asPolygon(pointsPerCircle);
		}

		const uint32 halfCount = (pointsPerCircle.value() / 2);
		const Vec2 tangent = (normalizedVector() * distance);
		const Vec2 normal{ tangent.y, -tangent.x };
		Array<Vec2> outer((halfCount + 1) * 2);
		outer[0] = (end + normal);
		outer[halfCount] = (end - normal);
		outer[halfCount + 1] = (start - normal);
		outer.back() = (start + normal);

		const double step = (Math::Pi / halfCount);

		for (uint32 i = 1; i < halfCount; ++i)
		{
			const double angle = (i * step);
			const Vec2 offset = ((normal * std::cos(angle)) + (tangent * std::sin(angle)));
			outer[i] = (end + offset);
			outer[halfCount + 1 + i] = (start - offset);
		}

		return Polygon{ outer, detail::MakeTriangleFan(outer.size()), Geometry2D::BoundingRect(outer), SkipValidation::Yes };
	}

	////////////////////////////////////////////////////////////////
	//
	//	paint
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::paint(const ImagePaintTarget dst, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paint(dst, LineCap::Round, 1.0, color, enableAntialiasing);
	}

	const Line& Line::paint(const ImagePaintTarget dst, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paint(dst, LineCap::Round, thickness, color, enableAntialiasing);
	}

	const Line& Line::paint(const ImagePaintTarget dst, const LineCap lineCap, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paint(dst, lineCap, lineCap, thickness, color, enableAntialiasing);
	}

	const Line& Line::paint(const ImagePaintTarget dst, const LineCap startCap, const LineCap endCap, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Line(dst.view(), start, end, thickness, color, dst.blendMode(), enableAntialiasing, startCap, endCap);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwrite
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::overwrite(const MutableImageView dst, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwrite(dst, LineCap::Round, 1.0, color, enableAntialiasing);
	}

	const Line& Line::overwrite(const MutableImageView dst, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwrite(dst, LineCap::Round, thickness, color, enableAntialiasing);
	}

	const Line& Line::overwrite(const MutableImageView dst, const LineCap lineCap, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwrite(dst, lineCap, lineCap, thickness, color, enableAntialiasing);
	}

	const Line& Line::overwrite(const MutableImageView dst, const LineCap startCap, const LineCap endCap, const double thickness, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Line(dst, start, end, thickness, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing, startCap, endCap);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintArrow
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::paintArrow(const ImagePaintTarget dst, const double width, const double headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paintArrow(dst, width, SizeF{ headSize, headSize }, color, enableAntialiasing);
	}

	const Line& Line::paintArrow(const ImagePaintTarget dst, const double width, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paintArrow(dst, LineCap::Flat, width, headSize, color, enableAntialiasing);
	}

	const Line& Line::paintArrow(const ImagePaintTarget dst, const LineCap startCap, const double width, const double headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paintArrow(dst, startCap, width, SizeF{ headSize, headSize }, color, enableAntialiasing);
	}

	const Line& Line::paintArrow(const ImagePaintTarget dst, const LineCap startCap, const double width, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Arrow(dst.view(), start, end, width, headSize, color, dst.blendMode(), enableAntialiasing, startCap);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteArrow
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::overwriteArrow(const MutableImageView dst, const double width, const double headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwriteArrow(dst, width, SizeF{ headSize, headSize }, color, enableAntialiasing);
	}

	const Line& Line::overwriteArrow(const MutableImageView dst, const double width, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwriteArrow(dst, LineCap::Flat, width, headSize, color, enableAntialiasing);
	}

	const Line& Line::overwriteArrow(const MutableImageView dst, const LineCap startCap, const double width, const double headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwriteArrow(dst, startCap, width, SizeF{ headSize, headSize }, color, enableAntialiasing);
	}

	const Line& Line::overwriteArrow(const MutableImageView dst, const LineCap startCap, const double width, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		ImageDraw::Arrow(dst, start, end, width, headSize, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing, startCap);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::paintDoubleHeadedArrow(const ImagePaintTarget dst, const double width, const double headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return paintDoubleHeadedArrow(dst, width, SizeF{ headSize, headSize }, color, enableAntialiasing);
	}

	const Line& Line::paintDoubleHeadedArrow(const ImagePaintTarget dst, const double width, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		Shape2D::DoubleHeadedArrow(*this, width, headSize).paint(dst, color, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::overwriteDoubleHeadedArrow(const MutableImageView dst, const double width, const double headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		return overwriteDoubleHeadedArrow(dst, width, SizeF{ headSize, headSize }, color, enableAntialiasing);
	}

	const Line& Line::overwriteDoubleHeadedArrow(const MutableImageView dst, const double width, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing) const
	{
		Shape2D::DoubleHeadedArrow(*this, width, headSize).overwrite(dst, color, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::draw(const ColorF& color) const
	{
		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Square, LineCap::Square, start, end, 1.0f, { colorF, colorF });
		return *this;
	}

	const Line& Line::draw(const ColorF& colorStart, const ColorF& colorEnd) const
	{
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Square, LineCap::Square, start, end, 1.0f, { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	const Line& Line::draw(const double thickness, const ColorF& color) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Square, LineCap::Square, start, end, static_cast<float>(thickness), { colorF, colorF });
		return *this;
	}

	const Line& Line::draw(const double thickness, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Square, LineCap::Square, start, end, static_cast<float>(thickness), { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	const Line& Line::draw(const LineCap startCap, const LineCap endCap, const double thickness, const ColorF& color) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addLine(startCap, endCap, start, end, static_cast<float>(thickness), { colorF, colorF });
		return *this;
	}

	const Line& Line::draw(const LineCap startCap, const LineCap endCap, const double thickness, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addLine(startCap, endCap, start, end, static_cast<float>(thickness), { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	const Line& Line::draw(const LineStyle& style, const double thickness, const ColorF& color) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addLine(style, start, end, static_cast<float>(thickness), { colorF, colorF });
		return *this;
	}

	const Line& Line::draw(const LineStyle& style, const double thickness, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addLine(style, start, end, static_cast<float>(thickness), { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawUncapped
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::drawUncapped(const ColorF& color) const
	{
		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Flat, LineCap::Flat, start, end, 1.0f, { colorF, colorF });
		return *this;
	}

	const Line& Line::drawUncapped(const ColorF& colorStart, const ColorF& colorEnd) const
	{
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Flat, LineCap::Flat, start, end, 1.0f, { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	const Line& Line::drawUncapped(const double thickness, const ColorF& color) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Flat, LineCap::Flat, start, end, static_cast<float>(thickness), { colorF, colorF });
		return *this;
	}

	const Line& Line::drawUncapped(const double thickness, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Flat, LineCap::Flat, start, end, static_cast<float>(thickness), { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawRounded
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::drawRounded(const ColorF& color) const
	{
		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Round, LineCap::Round, start, end, 1.0f, { colorF, colorF });
		return *this;
	}

	const Line& Line::drawRounded(const ColorF& colorStart, const ColorF& colorEnd) const
	{
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Round, LineCap::Round, start, end, 1.0f, { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	const Line& Line::drawRounded(const double thickness, const ColorF& color) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Round, LineCap::Round, start, end, static_cast<float>(thickness), { colorF, colorF });
		return *this;
	}

	const Line& Line::drawRounded(const double thickness, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addLine(LineCap::Round, LineCap::Round, start, end, static_cast<float>(thickness), { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawShadow
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::drawShadow(const double thickness, const Vec2& offset, const double blur, const double spread, const ColorF& color, const bool fill) const
	{
		return drawShadow(LineCap::Square, thickness, offset, blur, spread, color, fill);
	}

	const Line& Line::drawShadow(const LineCap cap, const double thickness, const Vec2& offset, const double blur, const double spread, const ColorF& color, const bool fill) const
	{
		const double halfWidth = (thickness * 0.5 + spread);
		if ((thickness <= 0.0) || (halfWidth <= 0.0) || ((blur <= 0.0) && (not fill)))
		{
			return *this;
		}

		// Match the endpoints used by BuildLine even when a short line collapses to a point.
		const Vec2 delta = (Float2{ end } - Float2{ start });
		const double len = delta.length();
		const double halfLength = (len * 0.5 + ((cap == LineCap::Flat) ? spread : halfWidth));
		if (halfLength <= 0.0)
		{
			return *this;
		}

		if (blur <= 0.0)
		{
			if (cap == LineCap::Round)
			{
				movedBy(offset).drawRounded((2 * halfWidth), color);
			}
			else
			{
				// Extend before translating so a nearly collapsed square keeps the body's direction.
				const Vec2 extent = (len ? (delta * (halfLength / len)) : Vec2{ halfLength, 0 });
				const Vec2 c = (center() + offset);
				Line{ (c - extent), (c + extent) }.drawUncapped((2 * halfWidth), color);
			}
			return *this;
		}

		const Float2 shadowCenter = (center() + offset);
		const Float2 halfSize{ halfLength, halfWidth };
		const float radius = ((cap == LineCap::Round) ? halfSize.y : 0.0f);
		auto& renderer = *SIV3D_ENGINE(Renderer2D);
		if ((delta.x == 0.0) || (delta.y == 0.0))
		{
			const Float2 size = ((delta.y == 0.0) ? halfSize : halfSize.yx());
			renderer.addShadow(shadowCenter, size, radius, static_cast<float>(blur), color.toFloat4(), fill);
		}
		else
		{
			const Float2 axis = (delta / ((delta.x < 0.0) ? -len : len));
			renderer.addRotatedShadow(shadowCenter, halfSize, axis, radius, static_cast<float>(blur), color.toFloat4(), fill);
		}
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawGlow
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::drawGlow(const double thickness, const double blur, const ColorF& color, const double intensity, const double spread) const
	{
		return drawGlow(LineCap::Square, thickness, blur, color, intensity, spread);
	}

	const Line& Line::drawGlow(const LineCap cap, const double thickness, const double blur, const ColorF& color, const double intensity, const double spread) const
	{
		if ((intensity <= 0.0) || (color.a <= 0.0))
		{
			return *this;
		}

		const ScopedRenderStates2D add{ BlendState::Additive };
		return drawShadow(cap, thickness, {}, blur, spread, color.withAlpha(color.a * intensity));
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawArrow
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::drawArrow(const double thickness, const double headSize, const ColorF& color) const
	{
		return drawArrow(thickness, SizeF{ headSize, headSize }, color);
	}

	const Line& Line::drawArrow(const double thickness, const double headSize, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		return drawArrow(thickness, SizeF{ headSize, headSize }, colorStart, colorEnd);
	}

	const Line& Line::drawArrow(const double thickness, const SizeF& headSize, const ColorF& color) const
	{
		return drawArrow(LineCap::Flat, thickness, headSize, color);
	}

	const Line& Line::drawArrow(const double thickness, const SizeF& headSize, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		return drawArrow(LineCap::Flat, thickness, headSize, colorStart, colorEnd);
	}

	const Line& Line::drawArrow(const LineCap startCap, const double thickness, const double headSize, const ColorF& color) const
	{
		return drawArrow(startCap, thickness, SizeF{ headSize, headSize }, color);
	}

	const Line& Line::drawArrow(const LineCap startCap, const double thickness, const double headSize, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		return drawArrow(startCap, thickness, SizeF{ headSize, headSize }, colorStart, colorEnd);
	}

	const Line& Line::drawArrow(const LineCap startCap, const double thickness, const SizeF& headSize, const ColorF& color) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		if ((headSize.x <= 0.0) || (headSize.y <= 0.0))
		{
			return *this;
		}

		const Float4 colorF = color.toFloat4();
		SIV3D_ENGINE(Renderer2D)->addArrow(startCap, start, end, static_cast<float>(thickness), headSize, { colorF, colorF });
		return *this;
	}

	const Line& Line::drawArrow(const LineCap startCap, const double thickness, const SizeF& headSize, const ColorF& colorStart, const ColorF& colorEnd) const
	{
		if (thickness <= 0.0)
		{
			return *this;
		}

		if ((headSize.x <= 0.0) || (headSize.y <= 0.0))
		{
			return *this;
		}

		SIV3D_ENGINE(Renderer2D)->addArrow(startCap, start, end, static_cast<float>(thickness), headSize, { colorStart.toFloat4(), colorEnd.toFloat4() });
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::drawDoubleHeadedArrow(const double thickness, const double headSize, const ColorF& color) const
	{
		return drawDoubleHeadedArrow(thickness, SizeF{ headSize, headSize }, color);
	}

	const Line& Line::drawDoubleHeadedArrow(const double thickness, const SizeF& headSize, const ColorF& color) const
	{
		Shape2D::DoubleHeadedArrow(start, end, thickness, headSize).draw(color);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const Line& value)
	{
		formatData.string.append(U"(("_sv);
		detail::AppendFloat(formatData.string, value.start.x);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.start.y);
		formatData.string.append(U"), ("_sv);
		detail::AppendFloat(formatData.string, value.end.x);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.end.y);
		formatData.string.append(U"))"_sv);
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	void Line::ThrowVertexAtIndexOutOfRange()
	{
		throw std::out_of_range{ "Line::vertexAtIndex() index out of range" };
	}
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

fmt::format_context::iterator fmt::formatter<s3d::Line>::format(const s3d::Line& value, fmt::format_context& ctx) const
{
	if (tag.empty())
	{
		return fmt::format_to(ctx.out(), "({}, {})", value.start, value.end);
	}
	else
	{
		const std::string format
			= ("({:" + tag + "}, {:" + tag + "})");
		return fmt::vformat_to(ctx.out(), format, fmt::make_format_args(value.start, value.end));
	}
}

s3d::ParseContext::iterator fmt::formatter<s3d::Line, s3d::char32>::parse(s3d::ParseContext& ctx)
{
	return s3d::FmtHelper::GetFormatTag(tag, ctx);
}

s3d::BufferContext::iterator fmt::formatter<s3d::Line, s3d::char32>::format(const s3d::Line& value, s3d::BufferContext& ctx) const
{
	if (tag.empty())
	{
		return format_to(ctx.out(), U"({}, {})", value.start, value.end);
	}
	else
	{
		const std::u32string format
			= (U"({:" + tag + U"}, {:" + tag + U"})");
		return format_to(ctx.out(), format, value.start, value.end);
	}
}
