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

# include <Siv3D/Image.hpp>
# include <Siv3D/Emoji.hpp>
# include <Siv3D/Icon.hpp>
# include <Siv3D/ImageDecoder.hpp>
# include <Siv3D/ImageEncoder.hpp>
# include <Siv3D/ImageFormat/PNGEncoder.hpp>
# include <algorithm>
# include "ImageRegion.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	Image::Image(const Size size, Arg::generator_<FunctionRef<Color()>> generator)
		: Image{ size }
	{
		const auto &f = *generator;

		Color* pDst = m_pixels.data();
		const Color* const pDstEnd = (pDst + m_pixels.size());

		while (pDst != pDstEnd)
		{
			*pDst++ = f();
		}
	}

	Image::Image(const Size size, Arg::generator_<FunctionRef<Color(int32, int32)>> generator)
		: Image{ size }
	{
		const auto& f = *generator;

		Color* pDst = m_pixels.data();

		for (int32 y = 0; y < m_size.y; ++y)
		{
			for (int32 x = 0; x < m_size.x; ++x)
			{
				*pDst++ = f(x, y);
			}
		}
	}

	Image::Image(const Size size, Arg::generator_<FunctionRef<Color(Point)>> generator)
		: Image{ size }
	{
		const auto& f = *generator;

		Color* pDst = m_pixels.data();

		for (int32 y = 0; y < m_size.y; ++y)
		{
			for (int32 x = 0; x < m_size.x; ++x)
			{
				*pDst++ = f(Point{ x, y });
			}
		}
	}

	Image::Image(const Size size, Arg::generator0_1_<FunctionRef<Color(double, double)>> generator)
		: Image{ size }
	{
		if (isEmpty())
		{
			return;
		}

		const auto& f = *generator;

		Color* pDst = m_pixels.data();

		const double dx = (1.0 / m_size.x);
		const double dy = (1.0 / m_size.y);
		const double offsetX = (dx * 0.5);
		const double offsetY = (dy * 0.5);

		for (int32 y = 0; y < m_size.y; ++y)
		{
			for (int32 x = 0; x < m_size.x; ++x)
			{
				*pDst++ = f((x * dx + offsetX), (y * dy + offsetY));
			}
		}
	}

	Image::Image(const Size size, Arg::generator0_1_<FunctionRef<Color(Vec2)>> generator)
		: Image{ size }
	{
		if (isEmpty())
		{
			return;
		}

		const auto& f = *generator;

		Color* pDst = m_pixels.data();

		const double dx = (1.0 / m_size.x);
		const double dy = (1.0 / m_size.y);
		const double offsetX = (dx * 0.5);
		const double offsetY = (dy * 0.5);

		for (int32 y = 0; y < m_size.y; ++y)
		{
			for (int32 x = 0; x < m_size.x; ++x)
			{
				*pDst++ = f(Vec2{ (x * dx + offsetX), (y * dy + offsetY) });
			}
		}
	}

	Image::Image(const FilePathView path, const PremultiplyAlpha premultiplyAlpha, const ImageFormat format)
	{
		*this = ImageDecoder::Decode(path, premultiplyAlpha, format);
	}

	Image::Image(std::unique_ptr<IReader> reader, const PremultiplyAlpha premultiplyAlpha, const ImageFormat format)
	{
		*this = ImageDecoder::Decode(std::move(reader), premultiplyAlpha, format);
	}

	Image::Image(const FilePathView rgb, const FilePathView alpha, const PremultiplyAlpha premultiplyAlpha)
		: Image{ rgb, PremultiplyAlpha::No }
	{
		const Image alphaImage{ alpha, PremultiplyAlpha::No };

		if (m_size != alphaImage.size())
		{
			release();
			return;
		}

		{
			const Color* pSrcAlpha = alphaImage.data();
			Color* pDst = m_pixels.data();
			const Color* const pDstEnd = (pDst + m_pixels.size());

			while (pDst != pDstEnd)
			{
				pDst->a = pSrcAlpha->r;
				++pSrcAlpha;
				++pDst;
			}
		}

		if (premultiplyAlpha == PremultiplyAlpha::Yes)
		{
			this->premultiplyAlpha();
		}
	}

	Image::Image(const Color rgb, const FilePathView alpha, const PremultiplyAlpha premultiplyAlpha)
		: Image{ alpha, PremultiplyAlpha::No }
	{
		for (auto& pixel : *this)
		{
			pixel.a = pixel.r;
			pixel.r = rgb.r;
			pixel.g = rgb.g;
			pixel.b = rgb.b;
		}

		if (premultiplyAlpha == PremultiplyAlpha::Yes)
		{
			this->premultiplyAlpha();
		}
	}

	Image::Image(const Emoji& emoji, const int32 size)
	{
		*this = Emoji::CreateImage(emoji.codePoints, size);
	}

	Image::Image(const Icon& icon, const int32 size)
	{
		*this = Icon::CreateImage(icon.codePoint, size);
	}

	Image::Image(const Grid<Color>& grid)
		: Image{ grid.size()}
	{
		const Color* pSrc = grid.data();
		const Color* const pSrcEnd = (pSrc + pixelCount());
		Color* pDst = m_pixels.data();

		while (pSrc != pSrcEnd)
		{
			*pDst++ = *pSrc++;
		}
	}

	Image::Image(const Grid<ColorF>& grid)
		: Image{ grid.size() }
	{
		const ColorF* pSrc = grid.data();
		const ColorF* const pSrcEnd = (pSrc + pixelCount());
		Color* pDst = m_pixels.data();

		while (pSrc != pSrcEnd)
		{
			*pDst++ = *pSrc++;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	fill
	//
	////////////////////////////////////////////////////////////////

	void Image::fill(const Color color) noexcept
	{
		detail::ImageRegion::Fill(m_pixels.data(), m_pixels.size(), color);
	}

	////////////////////////////////////////////////////////////////
	//
	//	resize
	//
	////////////////////////////////////////////////////////////////

	void Image::resize(const size_t width, const size_t height)
	{
		const Size newSize = ValidImageSizeOrEmpty(width, height);
		reserveForResize(newSize.area());
		m_pixels.resize(newSize.area());
		m_size = newSize;
	}

	void Image::resize(const Size size)
	{
		resize(static_cast<size_t>(size.x), static_cast<size_t>(size.y));
	}

	void Image::resize(const size_t width, const size_t height, const Color fillColor)
	{
		const Size newSize = ValidImageSizeOrEmpty(width, height);
		const size_t count = newSize.area();
		if (m_pixels.capacity() < count)
		{
			// Construct the replacement before releasing the old image. Reserving
			// first would copy old pixels that are immediately overwritten.
			*this = Image{ newSize, fillColor };
			return;
		}

		m_pixels.assign(count, fillColor);
		m_size = newSize;
	}

	void Image::resize(const Size size, const Color fillColor)
	{
		resize(static_cast<size_t>(size.x), static_cast<size_t>(size.y), fillColor);
	}

	////////////////////////////////////////////////////////////////
	//
	//	resizeHeight
	//
	////////////////////////////////////////////////////////////////

	void Image::resizeHeight(const size_t height)
	{
		resizeHeight(height, Color::Zero());
	}

	void Image::resizeHeight(const size_t height, const Color fillColor)
	{
		// 高さが変更されない場合は何もしない
		if (static_cast<size_t>(m_size.y) == height)
		{
			return;
		}

		const Size newSize = ValidImageSizeOrEmpty(m_size.x, height);
		reserveForResize(newSize.area());
		m_pixels.resize(newSize.area(), fillColor);
		m_size = newSize;
	}

	////////////////////////////////////////////////////////////////
	//
	//	reserveForResize
	//
	////////////////////////////////////////////////////////////////

	void Image::reserveForResize(const size_t count)
	{
		const size_t capacity = m_pixels.capacity();
		if (capacity < count)
		{
			// 高さを少しずつ増やす場合も、毎回の再確保と全画素のコピーを避ける。
			constexpr size_t MaxPixels = (static_cast<size_t>(MaxWidth) * MaxHeight);
			const size_t grown = std::min((capacity + (capacity / 2)), MaxPixels);
			m_pixels.reserve(PaddedCapacity(std::max(count, grown)));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	encodePNG
	//
	////////////////////////////////////////////////////////////////

	Blob Image::encodePNG(const PNGFilter filter) const
	{
		return PNGEncoder{}.encode(*this, filter);
	}

	Blob Image::encodePNG(const PNGFilter filter, const int32 compressionLevel) const
	{
		return PNGEncoder{}.encode(*this, filter, compressionLevel);
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool Image::save(const FilePathView path, const ImageFormat format) const
	{
		return ImageEncoder::Save(*this, format, path);
	}

	

	////////////////////////////////////////////////////////////////
	//
	//	overwrite
	//
	////////////////////////////////////////////////////////////////

	void Image::overwrite(Image& dst, const Point pos) const
	{
		if (this == &dst)
		{
			return;
		}

		detail::ImageRegion::Overwrite<false>(m_pixels.data(), m_size, m_size.x,
			dst.data(), dst.size(), dst.width(), pos);
	}

	void Image::overwrite(const MutableImageView dst, const Point pos) const noexcept
	{
		detail::ImageRegion::Overwrite<true>(m_pixels.data(), m_size, m_size.x,
			dst.m_data, dst.m_size, dst.m_stride, pos);
	}
}
