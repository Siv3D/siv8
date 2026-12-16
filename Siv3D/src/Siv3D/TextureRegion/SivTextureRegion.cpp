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

# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/TexturedQuad.hpp>
# include <Siv3D/TexturedRoundRect.hpp>
# include <Siv3D/FloatQuad.hpp>
# include <Siv3D/Texture/TextureClipping.hpp>
# include <Siv3D/Texture/TextureCover.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	TextureRegion::TextureRegion(const Texture& _texture)
		: texture{ _texture }
		, uvRect{ 0.0f, 0.0f, 1.0f, 1.0f }
		, size{ _texture.size() } {}

	TextureRegion::TextureRegion(const Texture& _texture, const double width, const double height)
		: texture{ _texture }
		, uvRect{ 0.0f, 0.0f, 1.0f, 1.0f }
		, size{ width, height } {}

	TextureRegion::TextureRegion(const Texture& _texture, const SizeF& _size)
		: texture{ _texture }
		, uvRect{ 0.0f, 0.0f, 1.0f, 1.0f }
		, size{ _size } {}

	TextureRegion::TextureRegion(
		const Texture& _texture,
		const float l, const float t, const float r, const float b, const double width, const double height)
		: texture{ _texture }
		, uvRect{ l, t, r, b }
		, size{ width, height } {}

	TextureRegion::TextureRegion(
		const Texture& _texture,
		const float l, const float t, const float r, const float b, const SizeF& _size)
		: texture{ _texture }
		, uvRect{ l, t, r, b }
		, size{ _size } {}

	TextureRegion::TextureRegion(const Texture& _texture, const FloatRect& _uvRect, const double width, const double height)
		: texture{ _texture }
		, uvRect{ _uvRect }
		, size{ width, height } {}

	TextureRegion::TextureRegion(const Texture& _texture, const FloatRect& _uvRect, const SizeF& _size)
		: texture{ _texture }
		, uvRect{ _uvRect }
		, size{ _size } {}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	void TextureRegion::swap(TextureRegion& other) noexcept
	{
		texture.swap(other.texture);
		std::ranges::swap(uvRect, other.uvRect);
		std::ranges::swap(size, other.size);
	}

	////////////////////////////////////////////////////////////////
	//
	//	region
	//
	////////////////////////////////////////////////////////////////

	RectF TextureRegion::region(const double x, const double y) const noexcept
	{
		return{ x, y, size };
	}

	RectF TextureRegion::region(const Vec2 pos) const noexcept
	{
		return{ pos, size };
	}

	RectF TextureRegion::regionAt(const double x, const double y) const noexcept
	{
		return{ (x - size.x * 0.5), (y - size.y * 0.5), size };
	}

	RectF TextureRegion::regionAt(const Vec2 pos) const noexcept
	{
		return regionAt(pos.x, pos.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	stretched
	//
	////////////////////////////////////////////////////////////////

	TextureRegion TextureRegion::stretched(const double x, const double y) const
	{
		return stretched(y, x, y, x);
	}

	TextureRegion TextureRegion::stretched(const Vec2 _size) const
	{
		return stretched(_size.x, _size.y);
	}

	TextureRegion TextureRegion::stretched(const double top, const double right, const double bottom, const double left) const
	{
		const double width = Abs(size.x), height = Abs(size.y);
		const double newWidth = (width + (left + right));
		const double newHeight = (height + (top + bottom));
		if ((width == 0.0) || (height == 0.0) || (newWidth <= 0.0) || (newHeight <= 0.0))
		{
			return resized(0, 0);
		}

		// Signed dimensions exchange the visible edges. The UV differences already include mirroring.
		const bool flipX = (size.x < 0.0f), flipY = (size.y < 0.0f);
		const double du = ((static_cast<double>(uvRect.right) - uvRect.left) / width);
		const double dv = ((static_cast<double>(uvRect.bottom) - uvRect.top) / height);
		return{
			texture,
			static_cast<float>(uvRect.left - (du * (flipX ? right : left))),
			static_cast<float>(uvRect.top - (dv * (flipY ? bottom : top))),
			static_cast<float>(uvRect.right + (du * (flipX ? left : right))),
			static_cast<float>(uvRect.bottom + (dv * (flipY ? top : bottom))),
			(flipX ? -newWidth : newWidth), (flipY ? -newHeight : newHeight)
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	RectF TextureRegion::draw(const ColorF& diffuse) const
	{
		return draw(0.0, 0.0, diffuse);
	}

	RectF TextureRegion::draw(const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		return draw(0.0, 0.0, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF TextureRegion::draw(const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw(0.0, 0.0, *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF TextureRegion::draw(const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw(0.0, 0.0, *leftColor, *rightColor, *rightColor, *leftColor);
	}

	RectF TextureRegion::draw(const double x, const double y, const ColorF& diffuse) const
	{
		SIV3D_ENGINE(Renderer2D)->addTexturedQuad(
			texture,
			FloatQuad::FromRect(x, y, size.x, size.y),
			uvRect,
			diffuse.toFloat4()
		);

		return{ x, y, size };
	}

	RectF TextureRegion::draw(const double x, const double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		const Float4 colors[4] = { topLeftColor.toFloat4(), topRightColor.toFloat4(), bottomRightColor.toFloat4(), bottomLeftColor.toFloat4() };

		SIV3D_ENGINE(Renderer2D)->addTexturedQuad(
			texture,
			FloatQuad::FromRect(x, y, size.x, size.y),
			uvRect,
			colors
		);

		return{ x, y, size };
	}

	RectF TextureRegion::draw(const double x, const double y, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw(x, y, *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF TextureRegion::draw(const double x, const double y, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw(x, y, *leftColor, *rightColor, *rightColor, *leftColor);
	}

	RectF TextureRegion::draw(const Vec2& pos, const ColorF& diffuse) const
	{
		return draw(pos.x, pos.y, diffuse);
	}

	RectF TextureRegion::draw(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		return draw(pos.x, pos.y, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF TextureRegion::draw(const Vec2& pos, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw(pos.x, pos.y, *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF TextureRegion::draw(const Vec2& pos, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw(pos.x, pos.y, *leftColor, *rightColor, *rightColor, *leftColor);
	}

	RectF TextureRegion::draw(const Anchor anchor, const double x, const double y, const ColorF& diffuse) const
	{
		return draw(anchor, Vec2{ x, y }, diffuse);
	}

	RectF TextureRegion::draw(const Anchor anchor, const Vec2& pos, const ColorF& diffuse) const
	{
		if (anchor == Anchor::TopLeft)
		{
			return draw(pos, diffuse);
		}

		const Vec2 topLeft = RectF{ anchor, pos, size }.pos;
		return draw(topLeft, diffuse);
	}

	RectF TextureRegion::draw(const Anchor anchor, const double x, const double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		return draw(anchor, Vec2{ x, y }, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF TextureRegion::draw(const Anchor anchor, const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		if (anchor == Anchor::TopLeft)
		{
			return draw(pos, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
		}

		const Vec2 topLeft = RectF{ anchor, pos, size }.pos;
		return draw(topLeft, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF TextureRegion::draw(const Anchor anchor, const double x, const double y, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw(anchor, Vec2{ x, y }, topColor, bottomColor);
	}

	RectF TextureRegion::draw(const Anchor anchor, const Vec2& pos, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		if (anchor == Anchor::TopLeft)
		{
			return draw(pos, topColor, bottomColor);
		}

		const Vec2 topLeft = RectF{ anchor, pos, size }.pos;
		return draw(topLeft, topColor, bottomColor);
	}

	RectF TextureRegion::draw(const Anchor anchor, const double x, const double y, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw(anchor, Vec2{ x, y }, leftColor, rightColor);
	}

	RectF TextureRegion::draw(const Anchor anchor, const Vec2& pos, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		if (anchor == Anchor::TopLeft)
		{
			return draw(pos, leftColor, rightColor);
		}

		const Vec2 topLeft = RectF{ anchor, pos, size }.pos;
		return draw(topLeft, leftColor, rightColor);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawAt
	//
	////////////////////////////////////////////////////////////////

	RectF TextureRegion::drawAt(const double x, const double y, const ColorF& diffuse) const
	{
		return draw((x - size.x * 0.5), (y - size.y * 0.5), diffuse);
	}

	RectF TextureRegion::drawAt(const double x, const double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		return draw((x - size.x * 0.5), (y - size.y * 0.5), topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF TextureRegion::drawAt(const double x, const double y, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw((x - size.x * 0.5), (y - size.y * 0.5), *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF TextureRegion::drawAt(const double x, const double y, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw((x - size.x * 0.5), (y - size.y * 0.5), *leftColor, *rightColor, *rightColor, *leftColor);
	}

	RectF TextureRegion::drawAt(const Vec2& pos, const ColorF& diffuse) const
	{
		return draw((pos.x - size.x * 0.5), (pos.y - size.y * 0.5), diffuse);
	}

	RectF TextureRegion::drawAt(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		return draw((pos.x - size.x * 0.5), (pos.y - size.y * 0.5), topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF TextureRegion::drawAt(const Vec2& pos, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw((pos.x - size.x * 0.5), (pos.y - size.y * 0.5), *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF TextureRegion::drawAt(const Vec2& pos, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw((pos.x - size.x * 0.5), (pos.y - size.y * 0.5), *leftColor, *rightColor, *rightColor, *leftColor);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawCover
	//
	////////////////////////////////////////////////////////////////

	RectF TextureRegion::drawCover(const RectF& rect, const ColorF& diffuse) const
	{
		return drawCover(rect, Anchor::Center, diffuse);
	}

	RectF TextureRegion::drawCover(const RectF& rect, const Anchor anchor, const ColorF& diffuse) const
	{
		return detail::DrawTextureCover(texture, size.x, size.y, uvRect, rect, anchor, diffuse);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawClipped
	//
	////////////////////////////////////////////////////////////////

	RectF TextureRegion::drawClipped(const double x, const double y, const RectF& clipRect, const ColorF& diffuse) const
	{
		return detail::DrawTextureClipped(texture, x, y, size.x, size.y, uvRect, clipRect, diffuse);
	}

	RectF TextureRegion::drawClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse) const
	{
		return drawClipped(pos.x, pos.y, clipRect, diffuse);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawAtClipped
	//
	////////////////////////////////////////////////////////////////

	RectF TextureRegion::drawAtClipped(const double x, const double y, const RectF& clipRect, const ColorF& diffuse) const
	{
		return drawClipped((x - size.x * 0.5), (y - size.y * 0.5), clipRect, diffuse);
	}

	RectF TextureRegion::drawAtClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse) const
	{
		return drawAtClipped(pos.x, pos.y, clipRect, diffuse);
	}

	////////////////////////////////////////////////////////////////
	//
	//	mirrored
	//
	////////////////////////////////////////////////////////////////

	TextureRegion TextureRegion::mirrored() const
	{
		return{
			texture,
			uvRect.right, uvRect.top, uvRect.left, uvRect.bottom,
			size
		};
	}

	TextureRegion TextureRegion::mirrored(const bool doMirror) const
	{
		if (doMirror)
		{
			return mirrored();
		}
		else
		{
			return *this;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	flipped
	//
	////////////////////////////////////////////////////////////////

	TextureRegion TextureRegion::flipped() const
	{
		return{
			texture,
			uvRect.left, uvRect.bottom, uvRect.right, uvRect.top,
			size
		};
	}

	TextureRegion TextureRegion::flipped(const bool doFlip) const
	{
		if (doFlip)
		{
			return flipped();
		}
		else
		{
			return *this;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	scaled
	//
	////////////////////////////////////////////////////////////////
	
	TextureRegion TextureRegion::scaled(double s) const
	{
		return scaled(s, s);
	}

	TextureRegion TextureRegion::scaled(const double sx, const double sy) const
	{
		return{
			texture,
			uvRect,
			(size.x * sx), (size.y * sy)
		};
	}

	TextureRegion TextureRegion::scaled(const SizeF s) const
	{
		return scaled(s.x, s.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	resized
	//
	////////////////////////////////////////////////////////////////

	TextureRegion TextureRegion::resized(const double _size) const
	{
		if ((size.x == 0.0f) || (size.y == 0.0f))
		{
			return resized(0, 0);
		}

		return scaled(_size / Max(Abs(size.x), Abs(size.y)));
	}

	TextureRegion TextureRegion::resized(const double width, const double height) const
	{
		return{
			texture,
			uvRect,
			width, height
		};
	}

	TextureRegion TextureRegion::resized(const SizeF _size) const
	{
		return resized(_size.x, _size.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	fitted
	//
	////////////////////////////////////////////////////////////////

	TextureRegion TextureRegion::fitted(const double _size, const AllowUpscaling allowUpscaling) const
	{
		return fitted(_size, _size, allowUpscaling);
	}

	TextureRegion TextureRegion::fitted(const double width, const double height, const AllowUpscaling allowUpscaling) const
	{
		if ((size.x == 0.0f) || (size.y == 0.0f))
		{
			return resized(0, 0);
		}

		const double scale = Min((width / Abs(size.x)), (height / Abs(size.y)));
		return scaled(allowUpscaling ? scale : Min(scale, 1.0));
	}

	TextureRegion TextureRegion::fitted(const SizeF& _size, const AllowUpscaling allowUpscaling) const
	{
		return fitted(_size.x, _size.y, allowUpscaling);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator ()
	//
	////////////////////////////////////////////////////////////////

	TextureRegion TextureRegion::operator ()(const double x, const double y, const double _size) const
	{
		return operator ()(x, y, _size, _size);
	}

	TextureRegion TextureRegion::operator ()(const double x, const double y, const double w, const double h) const
	{
		if ((size.x == 0.0f) || (size.y == 0.0f))
		{
			return resized(0, 0);
		}

		const auto mapUV = [](const float from, const float to, const double offset, const float extent)
		{
			if (offset == extent) return to;
			return static_cast<float>(Math::Lerp(from, to, (offset / extent)));
		};

		return{
			texture,
			mapUV(uvRect.left, uvRect.right, x, size.x),
			mapUV(uvRect.top, uvRect.bottom, y, size.y),
			mapUV(uvRect.left, uvRect.right, (x + w), size.x),
			mapUV(uvRect.top, uvRect.bottom, (y + h), size.y),
			w, h
		};
	}

	TextureRegion TextureRegion::operator ()(const Vec2& xy, const double w, const double h) const
	{
		return operator ()(xy.x, xy.y, w, h);
	}

	TextureRegion TextureRegion::operator ()(const double x, const double y, const SizeF& _size) const
	{
		return operator ()(x, y, _size.x, _size.y);
	}

	TextureRegion TextureRegion::operator ()(const Vec2& xy, const double _size) const
	{
		return operator ()(xy.x, xy.y, _size, _size);
	}

	TextureRegion TextureRegion::operator ()(const Vec2& xy, const SizeF& _size) const
	{
		return operator ()(xy.x, xy.y, _size.x, _size.y);
	}

	TextureRegion TextureRegion::operator ()(const RectF& rect) const
	{
		return operator ()(rect.pos.x, rect.pos.y, rect.size.x, rect.size.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotated
	//
	////////////////////////////////////////////////////////////////

	TexturedQuad TextureRegion::rotated(const double angle) const
	{
		return{ 
			texture,
			uvRect,
			RectF{ size }.rotated(angle),
			(size * 0.5f)
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotatedAt
	//
	////////////////////////////////////////////////////////////////

	TexturedQuad TextureRegion::rotatedAt(const double x, const double y, const double angle) const
	{
		return{
			texture,
			uvRect,
			RectF{ size }.rotatedAt(x, y, angle),
			Float2{ x, y }
		};
	}

	TexturedQuad TextureRegion::rotatedAt(const Vec2& pos, const double angle) const
	{
		return rotatedAt(pos.x, pos.y, angle);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rounded
	//
	////////////////////////////////////////////////////////////////

	TexturedRoundRect TextureRegion::rounded(const double r) const
	{
		const double round = Min(Abs(r), (Min(Abs(size.x), Abs(size.y)) * 0.5));

		return{
			texture,
			uvRect,
			RoundRect{ 0, 0, size, round }
		};
	}
}
