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

# pragma once
# include <limits>
# include "../ScopeExit.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	inline Image::Image(const Image& image)
		: m_size{ image.m_size }
		, m_pixels(Arg::reserve = PaddedCapacity(image.m_pixels.size()))
	{
		m_pixels.assign(image.m_pixels.begin(), image.m_pixels.end());
	}

	inline Image::Image(Image&& image) noexcept
		: m_size{ image.m_size }
		, m_pixels(std::move(image.m_pixels))
	{
		image.m_size.setZero();
	}

	inline Image::Image(const Concept::Integral auto size)
		: Image{ size, size } {}

	inline Image::Image(const Concept::Integral auto size, const Color color)
		: Image{ size, size, color } {}

	inline Image::Image(const Concept::Integral auto width, const Concept::Integral auto height)
		: m_size{ ValidImageSizeOrEmpty(width, height) }
		, m_pixels(Arg::reserve = PaddedCapacity(m_size.area()))
	{
		m_pixels.resize(m_size.area());
	}

	inline Image::Image(const Concept::Integral auto width, const Concept::Integral auto height, const Color color)
		: m_size{ ValidImageSizeOrEmpty(width, height) }
		, m_pixels(Arg::reserve = PaddedCapacity(m_size.area()))
	{
		m_pixels.assign(m_size.area(), color);
	}

	inline Image::Image(const Size size)
		: Image{ size.x, size.y } {}

	inline Image::Image(const Size size, const Color color)
		: Image{ size.x, size.y, color } {}

	inline Image::Image(const Concept::Integral auto size, Arg::generator_<FunctionRef<Color()>> generator)
		: Image{ size, size, generator } {}

	inline Image::Image(const Concept::Integral auto size, Arg::generator_<FunctionRef<Color(int32, int32)>> generator)
		: Image{ size, size, generator } {}

	inline Image::Image(const Concept::Integral auto size, Arg::generator_<FunctionRef<Color(Point)>> generator)
		: Image{ size, size, generator } {}

	inline Image::Image(const Concept::Integral auto size, Arg::generator0_1_<FunctionRef<Color(double, double)>> generator)
		: Image{ size, size, generator } {}

	inline Image::Image(const Concept::Integral auto size, Arg::generator0_1_<FunctionRef<Color(Vec2)>> generator)
		: Image{ size, size, generator } {}

	inline Image::Image(const Concept::Integral auto width, const Concept::Integral auto height, Arg::generator_<FunctionRef<Color()>> generator)
		: Image{ ToImageSize(width, height), generator } {}

	inline Image::Image(const Concept::Integral auto width, const Concept::Integral auto height, Arg::generator_<FunctionRef<Color(int32, int32)>> generator)
		: Image{ ToImageSize(width, height), generator } {}

	inline Image::Image(const Concept::Integral auto width, const Concept::Integral auto height, Arg::generator_<FunctionRef<Color(Point)>> generator)
		: Image{ ToImageSize(width, height), generator } {}

	inline Image::Image(const Concept::Integral auto width, const Concept::Integral auto height, Arg::generator0_1_<FunctionRef<Color(double, double)>> generator)
		: Image{ ToImageSize(width, height), generator } {}

	inline Image::Image(const Concept::Integral auto width, const Concept::Integral auto height, Arg::generator0_1_<FunctionRef<Color(Vec2)>> generator)
		: Image{ ToImageSize(width, height), generator } {}

	template <ReaderObject Reader>
	Image::Image(Reader&& reader, const PremultiplyAlpha premultiplyAlpha, const ImageFormat format)
		: Image{ std::make_unique<Reader>(std::forward<Reader>(reader)), premultiplyAlpha, format } {}

	template <class Type, class Fty>
	Image::Image(const Grid<Type>& grid, Fty converter)
		requires std::is_invocable_r_v<Color, Fty&, const Type&>
		: Image{ grid.size() }
	{
		auto it = grid.begin();
		for (auto& pixel : m_pixels)
		{
			pixel = Color(std::invoke(converter, *it++));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	inline Image& Image::operator =(const Image& other)
	{
		if (&other != this)
		{
			if (m_pixels.capacity() < other.m_pixels.size())
			{
				// Allocate before releasing the old image, without copying pixels
				// that are about to be overwritten.
				return (*this = Image{ other });
			}

			m_pixels = other.m_pixels;
			m_size = other.m_size;
		}

		return *this;
	}

	inline Image& Image::operator =(Image&& other) noexcept
	{
		if (&other != this)
		{
			m_pixels	= std::move(other.m_pixels);
			m_size		= other.m_size;
			other.m_size.setZero();
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	width, height
	//
	////////////////////////////////////////////////////////////////

	inline int32 Image::width() const noexcept
	{
		return m_size.x;
	}

	inline int32 Image::height() const noexcept
	{
		return m_size.y;
	}

	////////////////////////////////////////////////////////////////
	//
	//	bytesPerRow
	//
	////////////////////////////////////////////////////////////////

	inline uint32 Image::bytesPerRow() const noexcept
	{
		return static_cast<uint32>(m_size.x * sizeof(Color));
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	inline Size Image::size() const noexcept
	{
		return m_size;
	}

	////////////////////////////////////////////////////////////////
	//
	//	size_bytes
	//
	////////////////////////////////////////////////////////////////

	inline size_t Image::size_bytes() const noexcept
	{
		return (bytesPerRow() * m_size.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	pixelCount
	//
	////////////////////////////////////////////////////////////////

	inline size_t Image::pixelCount() const noexcept
	{
		return (m_size.x * m_size.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	inline bool Image::isEmpty() const noexcept
	{
		return m_pixels.empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	inline Image::operator bool() const noexcept
	{
		return (not m_pixels.empty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	horizontalAspectRatio
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	Float Image::horizontalAspectRatio() const noexcept
	{
		return m_size.horizontalAspectRatio<Float>();
	}

	////////////////////////////////////////////////////////////////
	//
	//	shrink_to_fit
	//
	////////////////////////////////////////////////////////////////

	inline void Image::shrink_to_fit()
	{
		const size_t count = m_pixels.size();
		const size_t padded = PaddedCapacity(count);
		if (padded < m_pixels.capacity())
		{
			// 再確保の間だけ末尾のパディングを要素に含め、成否にかかわらず画素数を戻す。
			m_pixels.resize(padded);
			const ScopeExit restore{ [this, count]() noexcept { m_pixels.resize(count); } };
			m_pixels.shrink_to_fit();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	inline void Image::clear() noexcept
	{
		m_pixels.clear();
		m_size.setZero();
	}

	////////////////////////////////////////////////////////////////
	//
	//	release
	//
	////////////////////////////////////////////////////////////////

	inline void Image::release()
	{
		m_pixels.release();
		m_size.setZero();
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	inline void Image::swap(Image& image) noexcept
	{
		m_pixels.swap(image.m_pixels);
		std::ranges::swap(m_size, image.m_size);
	}

	////////////////////////////////////////////////////////////////
	//
	//	row
	//
	////////////////////////////////////////////////////////////////

	inline std::span<Color> Image::row(const size_t y) & noexcept
	{
		SIV3D_ASSERT(y < static_cast<size_t>(m_size.y));
		return std::span((m_pixels.data() + (y * m_size.x)), m_size.x);
	}

	inline std::span<const Color> Image::row(const size_t y) const& noexcept
	{
		SIV3D_ASSERT(y < static_cast<size_t>(m_size.y));
		return std::span((m_pixels.data() + (y * m_size.x)), m_size.x);
	}

	////////////////////////////////////////////////////////////////
	//
	//	column
	//
	////////////////////////////////////////////////////////////////

# if defined(__cpp_lib_ranges_stride)

	inline auto Image::column(const size_t x) & noexcept
	{
		SIV3D_ASSERT(x < static_cast<size_t>(m_size.x));
		return (m_pixels | std::views::drop(x) | std::views::stride(m_size.x));
	}

	inline auto Image::column(const size_t x) const& noexcept
	{
		SIV3D_ASSERT(x < static_cast<size_t>(m_size.x));
		return (m_pixels | std::views::drop(x) | std::views::stride(m_size.x));
	}

# endif

	////////////////////////////////////////////////////////////////
	//
	//	cloned
	//
	////////////////////////////////////////////////////////////////

	inline Image Image::cloned() const&
	{
		return *this;
	}

	inline Image Image::cloned() && noexcept
	{
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	indexInBounds
	//
	////////////////////////////////////////////////////////////////

	inline bool Image::indexInBounds(const int64 y, const int64 x) const noexcept
	{
		return ((0 <= y) && (y < static_cast<int64>(m_size.y))
			 && (0 <= x) && (x < static_cast<int64>(m_size.x)));
	}

	inline bool Image::indexInBounds(const Point pos) const noexcept
	{
		return ((0 <= pos.y) && (pos.y < static_cast<int64>(m_size.y))
			 && (0 <= pos.x) && (pos.x < static_cast<int64>(m_size.x)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator []
	//
	////////////////////////////////////////////////////////////////

	inline Color* Image::operator [](const size_t y) &
	{
		return (m_pixels.data() + (m_size.x * y));
	}

	inline const Color* Image::operator [](const size_t y) const&
	{
		return (m_pixels.data() + (m_size.x * y));
	}

	inline Color& Image::operator [](const Point pos)&
	{
		return *(m_pixels.data() + (m_size.x * pos.y + pos.x));
	}

	inline const Color& Image::operator [](const Point pos) const&
	{
		return *(m_pixels.data() + (m_size.x * pos.y + pos.x));
	}

	inline Color Image::operator [](const Point pos)&&
	{
		return *(m_pixels.data() + (m_size.x * pos.y + pos.x));
	}

	inline Color& Image::operator [](const size_t y, const size_t x)&
	{
		return *(m_pixels.data() + (m_size.x * y + x));
	}

	inline const Color& Image::operator [](const size_t y, const size_t x) const&
	{
		return *(m_pixels.data() + (m_size.x * y + x));
	}

	inline Color Image::operator [](const size_t y, const size_t x)&&
	{
		return *(m_pixels.data() + (m_size.x * y + x));
	}

	////////////////////////////////////////////////////////////////
	//
	//	data
	//
	////////////////////////////////////////////////////////////////

	inline Color* Image::data() &
	{
		return m_pixels.data();
	}

	inline const Color* Image::data() const&
	{
		return m_pixels.data();
	}

	////////////////////////////////////////////////////////////////
	//
	//	dataAsUint8
	//
	////////////////////////////////////////////////////////////////

	inline uint8* Image::dataAsUint8() &
	{
		return static_cast<uint8*>(static_cast<void*>(m_pixels.data()));
	}

	inline const uint8* Image::dataAsUint8() const&
	{
		return static_cast<const uint8*>(static_cast<const void*>(m_pixels.data()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	begin, end
	//
	////////////////////////////////////////////////////////////////

	inline Image::iterator Image::begin() & noexcept
	{
		return m_pixels.begin();
	}

	inline Image::iterator Image::end() & noexcept
	{
		return m_pixels.end();
	}

	inline Image::const_iterator Image::begin() const& noexcept
	{
		return m_pixels.begin();
	}

	inline Image::const_iterator Image::end() const& noexcept
	{
		return m_pixels.end();
	}

	////////////////////////////////////////////////////////////////
	//
	//	cbegin, cend
	//
	////////////////////////////////////////////////////////////////

	inline Image::const_iterator Image::cbegin() const& noexcept
	{
		return m_pixels.cbegin();
	}

	inline Image::const_iterator Image::cend() const& noexcept
	{
		return m_pixels.cend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	rbegin, rend
	//
	////////////////////////////////////////////////////////////////

	inline Image::reverse_iterator Image::rbegin() & noexcept
	{
		return m_pixels.rbegin();
	}

	inline Image::reverse_iterator Image::rend() & noexcept
	{
		return m_pixels.rend();
	}

	inline Image::const_reverse_iterator Image::rbegin() const& noexcept
	{
		return m_pixels.rbegin();
	}

	inline Image::const_reverse_iterator Image::rend() const& noexcept
	{
		return m_pixels.rend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	crbegin, crend
	//
	////////////////////////////////////////////////////////////////

	inline Image::const_reverse_iterator Image::crbegin() const& noexcept
	{
		return m_pixels.crbegin();
	}

	inline Image::const_reverse_iterator Image::crend() const& noexcept
	{
		return m_pixels.crend();
	}


	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	constexpr size_t Image::PaddedCapacity(const size_t count) noexcept
	{
		return (((count + (PixelAlignment - 1)) / PixelAlignment) * PixelAlignment);
	}

	constexpr Size Image::ValidImageSizeOrEmpty(const Concept::Integral auto width, const Concept::Integral auto height) noexcept
	{
		if ((1 <= width) && (width <= MaxWidth) && (1 <= height) && (height <= MaxHeight))
		{
			return{ width, height };
		}

		return{ 0, 0 };
	}

	constexpr Size Image::ToImageSize(const Concept::Integral auto width, const Concept::Integral auto height) noexcept
	{
		// Size 版でも検査するので、int32 に収まらない型だけ変換前に検査する。
		if constexpr ((std::numeric_limits<decltype(width)>::digits > std::numeric_limits<int32>::digits)
			|| (std::numeric_limits<decltype(height)>::digits > std::numeric_limits<int32>::digits))
		{
			return ValidImageSizeOrEmpty(width, height);
		}
		else
		{
			return{ width, height };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	get_if
	//
	////////////////////////////////////////////////////////////////

	inline Color* Image::get_if(Point pos) & noexcept
	{
		return get_if(static_cast<size_t>(pos.y), static_cast<size_t>(pos.x));
	}

	inline Color* Image::get_if(size_t y, size_t x) & noexcept
	{
		return ((y < static_cast<size_t>(height())) && (x < static_cast<size_t>(width()))) ? (data() + y * width() + x) : nullptr;
	}

	inline const Color* Image::get_if(Point pos) const& noexcept
	{
		return get_if(static_cast<size_t>(pos.y), static_cast<size_t>(pos.x));
	}

	inline const Color* Image::get_if(size_t y, size_t x) const& noexcept
	{
		return ((y < static_cast<size_t>(height())) && (x < static_cast<size_t>(width()))) ? (data() + y * width() + x) : nullptr;
	}


}
