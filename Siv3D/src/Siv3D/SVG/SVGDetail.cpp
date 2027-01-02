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

# include <limits>
# include "SVGDetail.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	parse
	//
	////////////////////////////////////////////////////////////////

	bool SVG::SVGDetail::parse(const std::span<const Byte> source)
	{
		clear();

		if (source.empty())
		{
			return false;
		}

		m_document = lunasvg::Document::loadFromData(reinterpret_cast<const char*>(source.data()), source.size());

		return static_cast<bool>(m_document);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	bool SVG::SVGDetail::isEmpty() const noexcept
	{
		return (not m_document);
	}

	////////////////////////////////////////////////////////////////
	//
	//	width
	//
	////////////////////////////////////////////////////////////////

	double SVG::SVGDetail::width() const noexcept
	{
		if (not m_document)
		{
			return 0.0;
		}

		return m_document->width();
	}

	////////////////////////////////////////////////////////////////
	//
	//	height
	//
	////////////////////////////////////////////////////////////////

	double SVG::SVGDetail::height() const noexcept
	{
		if (not m_document)
		{
			return 0.0;
		}

		return m_document->height();
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void SVG::SVGDetail::clear()
	{
		m_document.reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	render
	//
	////////////////////////////////////////////////////////////////

	Image SVG::SVGDetail::render(const Optional<int32>& maxWidth, const Optional<int32>& maxHeight, const Color& background, const PremultiplyAlpha premultiplyAlpha) const
	{
		const SizeF original{ width(), height() };
		if ((not original.isFinite()) || (original.x <= 0) || (original.y <= 0)
			|| (maxWidth && (*maxWidth <= 0)) || (maxHeight && (*maxHeight <= 0)))
		{
			return{};
		}

		// 小数の元寸法を保ったまま、指定した枠に収まる最大のサイズを求める。
		SizeF target{ std::ceil(original.x), std::ceil(original.y) };
		if (maxWidth && ((not maxHeight) || ((*maxWidth * original.y) <= (*maxHeight * original.x))))
		{
			target.x = *maxWidth;
			target.y = Max(1.0, std::round((*maxWidth * original.y) / original.x));
		}
		else if (maxHeight)
		{
			target.x = Max(1.0, std::round((*maxHeight * original.x) / original.y));
			target.y = *maxHeight;
		}

		const SizeF scale = (target / original);
		if ((Image::MaxWidth < target.x) || (Image::MaxHeight < target.y)
			|| (std::numeric_limits<float>::max() < scale.x) || (std::numeric_limits<float>::max() < scale.y))
		{
			return{};
		}

		// LunaSVG の乗算済み BGRA の描画先として Image の領域を直接使う。
		const Color bg = background.premultiplied();
		Image image{ static_cast<int32>(target.x), static_cast<int32>(target.y), Color{ bg.b, bg.g, bg.r, bg.a } };
		lunasvg::Bitmap bitmap{ image.dataAsUint8(), image.width(), image.height(), static_cast<int32>(image.bytesPerRow()) };
		if (bitmap.isNull())
		{
			return{};
		}

		m_document->render(bitmap, lunasvg::Matrix{ static_cast<float>(scale.x), 0, 0, static_cast<float>(scale.y), 0, 0 });
		image.bgraToRGBA();

		if (not premultiplyAlpha)
		{
			image.unpremultiplyAlpha();
		}

		return image;
	}
}
