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

# include <Siv3D/PointsAndVectors.hpp>
# include <Siv3D/FormatData.hpp>
# include <Siv3D/JSON.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/IntFormatter.hpp>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/Cursor.hpp>
# include <Siv3D/Mouse.hpp>
# include <Siv3D/ImagePaintTarget.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static Color* PixelAt(const MutableImageView image, const Point pos) noexcept
		{
			if ((pos.x < 0) || (image.width() <= pos.x) || (pos.y < 0) || (image.height() <= pos.y))
			{
				return nullptr;
			}

			return &image[pos];
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	asCircle
	//
	////////////////////////////////////////////////////////////////

	Circle Point::asCircle(const double r) const noexcept
	{
		return{ *this, r };
	}

	////////////////////////////////////////////////////////////////
	//
	//	leftClicked, leftPressed, leftReleased
	//
	////////////////////////////////////////////////////////////////

	bool Point::leftClicked() const noexcept
	{
		return (MouseL.down() && mouseOver());
	}

	bool Point::leftPressed() const noexcept
	{
		return (MouseL.pressed() && mouseOver());
	}

	bool Point::leftReleased() const noexcept
	{
		return (MouseL.up() && mouseOver());
	}

	////////////////////////////////////////////////////////////////
	//
	//	rightClicked, rightPressed, rightReleased
	//
	////////////////////////////////////////////////////////////////

	bool Point::rightClicked() const noexcept
	{
		return (MouseR.down() && mouseOver());
	}

	bool Point::rightPressed() const noexcept
	{
		return (MouseR.pressed() && mouseOver());
	}

	bool Point::rightReleased() const noexcept
	{
		return (MouseR.up() && mouseOver());
	}

	////////////////////////////////////////////////////////////////
	//
	//	mouseOver
	//
	////////////////////////////////////////////////////////////////

	bool Point::mouseOver() const noexcept
	{
		return Geometry2D::Intersects(Cursor::PosF(), Rect{ *this, 1 });
	}

	////////////////////////////////////////////////////////////////
	//
	//	paint
	//
	////////////////////////////////////////////////////////////////

	const Point& Point::paint(const ImagePaintTarget dst, const Color& color) const noexcept
	{
		if (Color* pixel = PixelAt(dst.view(), *this))
		{
			*pixel = ImagePixel::Apply(dst.blendMode(), color, *pixel);
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwrite
	//
	////////////////////////////////////////////////////////////////

	const Point& Point::overwrite(const MutableImageView dst, const Color& color) const noexcept
	{
		if (Color* pixel = PixelAt(dst, *this))
		{
			*pixel = color;
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const Point& value)
	{
		constexpr size_t BufferSize = ((detail::Int32Width * 2) + 4 + 1);
		char32 buffer[BufferSize];
		char32* p = buffer;

		*(p++) = U'(';
		detail::AppendInt32(&p, value.x);
		*(p++) = U',';
		*(p++) = U' ';
		detail::AppendInt32(&p, value.y);
		*(p++) = U')';

		formatData.string.append(buffer, (p - buffer));
	}
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

fmt::format_context::iterator fmt::formatter<s3d::Point>::format(const s3d::Point& value, fmt::format_context& ctx) const
{
	if (tag.empty())
	{
		return fmt::format_to(ctx.out(), "({}, {})", value.x, value.y);
	}
	else
	{
		const std::string format
			= ("({:" + tag + "}, {:" + tag + "})");
		return fmt::vformat_to(ctx.out(), format, fmt::make_format_args(value.x, value.y));
	}
}

s3d::ParseContext::iterator fmt::formatter<s3d::Point, s3d::char32>::parse(s3d::ParseContext& ctx)
{
	return s3d::FmtHelper::GetFormatTag(tag, ctx);
}

s3d::BufferContext::iterator fmt::formatter<s3d::Point, s3d::char32>::format(const s3d::Point& value, s3d::BufferContext& ctx) const
{
	if (tag.empty())
	{
		return format_to(ctx.out(), U"({}, {})", value.x, value.y);
	}
	else
	{
		const std::u32string format
			= (U"({:" + tag + U"}, {:" + tag + U"})");
		return format_to(ctx.out(), format, value.x, value.y);
	}
}
