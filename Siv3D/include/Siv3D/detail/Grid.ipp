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

namespace s3d
{
	namespace detail
	{
		[[nodiscard]]
		constexpr Size CheckedSize(const size_t width, const size_t height) noexcept
		{
			if ((static_cast<size_t>(std::numeric_limits<int32>::max()) < width)
				|| (static_cast<size_t>(std::numeric_limits<int32>::max()) < height))
			{
				return{ 0, 0 };
			}
			else
			{
				return{ static_cast<int32>(width), static_cast<int32>(height) };
			}
		}

		[[nodiscard]]
		constexpr Size CheckedSize(const Size size) noexcept
		{
			if ((size.x < 0) || (size.y < 0))
			{
				return{ 0, 0 };
			}
			else
			{
				return size;
			}
		}

		[[nodiscard]]
		constexpr bool GridDimensionAdditionExceedsLimit(const int32 current, const size_t addition) noexcept
		{
			return ((static_cast<size_t>(std::numeric_limits<int32>::max()) - current) < addition);
		}

		[[noreturn]]
		void ThrowGridAtOutOfRange();

		[[noreturn]]
		void ThrowGridWrappedAtOutOfRange();

		[[noreturn]]
		void ThrowGridClampedAtOutOfRange();

		[[noreturn]]
		void ThrowGridPopBackRowOutOfRange();

		[[noreturn]]
		void ThrowGridPopBackColumnOutOfRange();

		[[noreturn]]
		void ThrowGridInsertRowOutOfRange();

		[[noreturn]]
		void ThrowGridInsertRowsOutOfRange();

		[[noreturn]]
		void ThrowGridInsertColumnOutOfRange();
	
		[[noreturn]]
		void ThrowGridInsertColumnsOutOfRange();

		[[noreturn]]
		void ThrowGridRemoveRowOutOfRange();

		[[noreturn]]
		void ThrowGridRemoveRowsOutOfRange();

		[[noreturn]]
		void ThrowGridRemoveColumnOutOfRange();

		[[noreturn]]
		void ThrowGridRemoveColumnsOutOfRange();

		[[noreturn]]
		void ThrowGridSwapColumnsOutOfRange();

		[[noreturn]]
		void ThrowGridSwapRowsOutOfRange();

		[[noreturn]]
		void ThrowGridRotateColumnsMiddleOutOfRange();

		[[noreturn]]
		void ThrowGridRotateRowsMiddleOutOfRange();

		[[noreturn]]
		void ThrowGridSizeLimitExceeded();
		
		[[noreturn]]
		void ThrowGridValuesAtOutOfRange();

		[[noreturn]]
		void ThrowGridRegionInvalidSize();

		[[noreturn]]
		void ThrowGridSubgridOutOfRange();

		[[noreturn]]
		void ThrowGridScaleInvalid();

		[[noreturn]]
		void ThrowGridScaleLengthError();

		template <bool IncludeDiagonals, class GridType, class Fty>
		constexpr void GridEachNeighbor(GridType& grid, const Point pos, Fty& f)
		{
			SIV3D_ASSERT(grid.indexInBounds(pos));

			const int32 xBegin = Max((pos.x - 1), 0);
			const int32 yBegin = Max((pos.y - 1), 0);
			const int32 xEnd = Min((pos.x + 1), (grid.width() - 1));
			const int32 yEnd = Min((pos.y + 1), (grid.height() - 1));
			auto* const pData = grid.data();
			const size_t width = static_cast<size_t>(grid.width());

			for (int32 y = yBegin; y <= yEnd; ++y)
			{
				for (int32 x = xBegin; x <= xEnd; ++x)
				{
					if ((x == pos.x) && (y == pos.y))
					{
						continue;
					}

					if constexpr (not IncludeDiagonals)
					{
						if ((x != pos.x) && (y != pos.y))
						{
							continue;
						}
					}

					std::invoke(f, Point{ x, y }, *(pData + (static_cast<size_t>(y) * width + x)));
				}
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(Grid&& other) noexcept(std::is_nothrow_move_constructible_v<container_type>)
		: m_size{ other.m_size }
		, m_container{ std::move(other.m_container) }
	{
		other.clear();
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const size_type w, const size_type h)
		: m_size{ detail::CheckedSize(w, h) }
		, m_container(m_size.area()) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const size_type w, const size_type h, const value_type& value)
		: m_size{ detail::CheckedSize(w, h) }
		, m_container(m_size.area(), value) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const Size size)
		: m_size{ detail::CheckedSize(size) }
		, m_container(m_size.area()) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const Size size, const value_type& value)
		: m_size{ detail::CheckedSize(size) }
		, m_container(m_size.area(), value) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const size_type w, const size_type h, const container_type& data)
		: m_size{ detail::CheckedSize(w, h) }
		, m_container(data)
	{
		m_container.resize(m_size.area());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const size_type w, const size_type h, container_type&& data)
		: m_size{ detail::CheckedSize(w, h) }
		, m_container(std::move(data))
	{
		m_container.resize(m_size.area());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(Size size, const container_type& data)
		: m_size{ detail::CheckedSize(size) }
		, m_container(data)
	{
		m_container.resize(m_size.area());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(Size size, container_type&& data)
		: m_size{ detail::CheckedSize(size) }
		, m_container(std::move(data))
	{
		m_container.resize(m_size.area());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const std::initializer_list<std::initializer_list<value_type>>& set)
		: Grid(((set.size() == 0) ? 0 : std::max_element(set.begin(), set.end(),
			[](auto& lhs, auto& rhs) { return (lhs.size() < rhs.size()); })->size()), set.size())
	{
		auto dst = m_container.begin();

		for (const auto& a : set)
		{
			std::copy(a.begin(), a.end(), dst);
			dst += m_size.x;
		}
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const size_type w, const size_type h, Arg::generator_<FunctionRef<value_type()>> generator)
		: Grid(Size{ w, h }, generator) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const size_type w, const size_type h, Arg::generator_<FunctionRef<value_type(int32, int32)>> generator)
		: Grid(Size{ w, h }, generator) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const size_type w, const size_type h, Arg::generator_<FunctionRef<value_type(Point)>> generator)
		: Grid(Size{ w, h }, generator) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const Size size, Arg::generator_<FunctionRef<value_type()>> generator)
		: Grid(Generate(size, *generator)) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const Size size, Arg::generator_<FunctionRef<value_type(int32, int32)>> generator)
		: Grid(IndexedGenerate(size, *generator)) {}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::Grid(const Size size, Arg::generator_<FunctionRef<value_type(Point)>> generator)
		: Grid(IndexedGenerate(size, *generator)) {}

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::operator =(Grid&& other) noexcept(std::is_nothrow_move_assignable_v<container_type>)
	{
		if (this != std::addressof(other))
		{
			m_container = std::move(other.m_container);
			m_size = other.m_size;
			other.clear();
		}
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	assign
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::assign(const size_type w, const size_type h, const value_type& value) & SIV3D_LIFETIMEBOUND
	{
		m_size = detail::CheckedSize(w, h);
		m_container.assign(m_size.area(), value);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::assign(const Size size, const value_type& value) & SIV3D_LIFETIMEBOUND
	{
		m_size = detail::CheckedSize(size);
		m_container.assign(m_size.area(), value);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::assign(const std::initializer_list<std::initializer_list<value_type>>& set) & SIV3D_LIFETIMEBOUND
	{
		m_container.clear();

		const size_type width = ((set.size() == 0) ? 0 : std::max_element(set.begin(), set.end(),
			[](auto& lhs, auto& rhs) { return (lhs.size() < rhs.size()); })->size());
		resize(width, set.size());

		auto dst = m_container.begin();

		for (const auto& a : set)
		{
			std::copy(a.begin(), a.end(), dst);
			dst += m_size.x;
		}

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::assign(size_type w, size_type h, const value_type& value) &&
	{
		assign(w, h, value);
		return std::move(*this);
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::assign(Size size, const value_type& value) &&
	{
		assign(size, value);
		return std::move(*this);
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::assign(const std::initializer_list<std::initializer_list<value_type>>& set) &&
	{
		assign(std::forward<decltype(set)>(set));
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	get_allocator
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::allocator_type Grid<Type, Allocator>::get_allocator() const noexcept
	{
		return m_container.get_allocator();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getContainer
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr const typename Grid<Type, Allocator>::container_type& Grid<Type, Allocator>::getContainer() const& noexcept
	{
		return m_container;
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::container_type Grid<Type, Allocator>::getContainer() && noexcept
	{
		m_size.setZero();
		container_type result = std::move(m_container);
		m_container.clear();
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	at
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reference Grid<Type, Allocator>::at(const size_type y, const size_type x)&
	{
		if (not indexInBounds(y, x))
		{
			detail::ThrowGridAtOutOfRange();
		}

		return *(m_container.data() + (y * m_size.x + x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reference Grid<Type, Allocator>::at(const size_type y, const size_type x) const&
	{
		if (not indexInBounds(y, x))
		{
			detail::ThrowGridAtOutOfRange();
		}

		return *(m_container.data() + (y * m_size.x + x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::value_type Grid<Type, Allocator>::at(const size_type y, const size_type x)&&
	{
		if (not indexInBounds(y, x))
		{
			detail::ThrowGridAtOutOfRange();
		}

		return std::move(*(m_container.data() + (y * m_size.x + x)));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reference Grid<Type, Allocator>::at(const Point pos)&
	{
		if (not indexInBounds(pos))
		{
			detail::ThrowGridAtOutOfRange();
		}

		return *(m_container.data() + (static_cast<size_type>(pos.y) * m_size.x + pos.x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reference Grid<Type, Allocator>::at(const Point pos) const&
	{
		if (not indexInBounds(pos))
		{
			detail::ThrowGridAtOutOfRange();
		}

		return *(m_container.data() + (static_cast<size_type>(pos.y) * m_size.x + pos.x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::value_type Grid<Type, Allocator>::at(const Point pos)&&
	{
		if (not indexInBounds(pos))
		{
			detail::ThrowGridAtOutOfRange();
		}

		return std::move(*(m_container.data() + (static_cast<size_type>(pos.y) * m_size.x + pos.x)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	wrappedAt
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reference Grid<Type, Allocator>::wrappedAt(const Point pos)&
	{
		if ((m_size.x == 0) || (m_size.y == 0))
		{
			detail::ThrowGridWrappedAtOutOfRange();
		}

		int32 x = (pos.x % m_size.x);
		int32 y = (pos.y % m_size.y);
		if (x < 0)
		{
			x += m_size.x;
		}
		if (y < 0)
		{
			y += m_size.y;
		}

		return m_container[(static_cast<size_type>(y) * m_size.x + x)];
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reference Grid<Type, Allocator>::wrappedAt(const Point pos) const&
	{
		if ((m_size.x == 0) || (m_size.y == 0))
		{
			detail::ThrowGridWrappedAtOutOfRange();
		}

		int32 x = (pos.x % m_size.x);
		int32 y = (pos.y % m_size.y);
		if (x < 0)
		{
			x += m_size.x;
		}
		if (y < 0)
		{
			y += m_size.y;
		}

		return m_container[(static_cast<size_type>(y) * m_size.x + x)];
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::value_type Grid<Type, Allocator>::wrappedAt(const Point pos)&&
	{
		if ((m_size.x == 0) || (m_size.y == 0))
		{
			detail::ThrowGridWrappedAtOutOfRange();
		}

		int32 x = (pos.x % m_size.x);
		int32 y = (pos.y % m_size.y);
		if (x < 0)
		{
			x += m_size.x;
		}
		if (y < 0)
		{
			y += m_size.y;
		}

		return std::move(m_container[(static_cast<size_type>(y) * m_size.x + x)]);
	}

	////////////////////////////////////////////////////////////////
	//
	//	clampedAt
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reference Grid<Type, Allocator>::clampedAt(const Point pos)&
	{
		if ((m_size.x == 0) || (m_size.y == 0))
		{
			detail::ThrowGridClampedAtOutOfRange();
		}

		const int32 x = Min(Max(pos.x, 0), (m_size.x - 1));
		const int32 y = Min(Max(pos.y, 0), (m_size.y - 1));
		return m_container[(static_cast<size_type>(y) * m_size.x + x)];
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reference Grid<Type, Allocator>::clampedAt(const Point pos) const&
	{
		if ((m_size.x == 0) || (m_size.y == 0))
		{
			detail::ThrowGridClampedAtOutOfRange();
		}

		const int32 x = Min(Max(pos.x, 0), (m_size.x - 1));
		const int32 y = Min(Max(pos.y, 0), (m_size.y - 1));
		return m_container[(static_cast<size_type>(y) * m_size.x + x)];
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::value_type Grid<Type, Allocator>::clampedAt(const Point pos)&&
	{
		if ((m_size.x == 0) || (m_size.y == 0))
		{
			detail::ThrowGridClampedAtOutOfRange();
		}

		const int32 x = Min(Max(pos.x, 0), (m_size.x - 1));
		const int32 y = Min(Max(pos.y, 0), (m_size.y - 1));
		return std::move(m_container[(static_cast<size_type>(y) * m_size.x + x)]);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator []
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::pointer Grid<Type, Allocator>::operator [](const size_type y) &
	{
		SIV3D_ASSERT(y < static_cast<size_type>(m_size.y));
		return (m_container.data() + (y * m_size.x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_pointer Grid<Type, Allocator>::operator [](const size_type y) const&
	{
		SIV3D_ASSERT(y < static_cast<size_type>(m_size.y));
		return (m_container.data() + (y * m_size.x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reference Grid<Type, Allocator>::operator [](const Point pos)&
	{
		SIV3D_ASSERT(indexInBounds(pos));
		return *(m_container.data() + (static_cast<size_type>(pos.y) * m_size.x + pos.x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reference Grid<Type, Allocator>::operator [](const Point pos) const&
	{
		SIV3D_ASSERT(indexInBounds(pos));
		return *(m_container.data() + (static_cast<size_type>(pos.y) * m_size.x + pos.x));
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::value_type Grid<Type, Allocator>::operator [](const Point pos)&&
	{
		SIV3D_ASSERT(indexInBounds(pos));
		return std::move(*(m_container.data() + (static_cast<size_type>(pos.y) * m_size.x + pos.x)));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reference Grid<Type, Allocator>::operator [](const size_type y, const size_type x)&
	{
		SIV3D_ASSERT(indexInBounds(y, x));
		return *(m_container.data() + (y * m_size.x + x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reference Grid<Type, Allocator>::operator [](const size_type y, const size_type x) const&
	{
		SIV3D_ASSERT(indexInBounds(y, x));
		return *(m_container.data() + (y * m_size.x + x));
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::value_type Grid<Type, Allocator>::operator [](const size_type y, const size_type x)&&
	{
		SIV3D_ASSERT(indexInBounds(y, x));
		return std::move(*(m_container.data() + (y * m_size.x + x)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	front
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reference Grid<Type, Allocator>::front() & noexcept
	{
		return m_container.front();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reference Grid<Type, Allocator>::front() const& noexcept
	{
		return m_container.front();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::value_type Grid<Type, Allocator>::front() &&
		noexcept(std::is_nothrow_move_constructible_v<value_type>)
	{
		return std::move(m_container.front());
	}

	////////////////////////////////////////////////////////////////
	//
	//	back
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reference Grid<Type, Allocator>::back() & noexcept
	{
		return m_container.back();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reference Grid<Type, Allocator>::back() const& noexcept
	{
		return m_container.back();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::value_type Grid<Type, Allocator>::back() &&
		noexcept(std::is_nothrow_move_constructible_v<value_type>)
	{
		return std::move(m_container.back());
	}

	////////////////////////////////////////////////////////////////
	//
	//	indexInBounds
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Grid<Type, Allocator>::indexInBounds(const size_type y, const size_type x) const noexcept
	{
		return ((y < static_cast<size_type>(m_size.y)) && (x < static_cast<size_type>(m_size.x)));
	}

	template <class Type, class Allocator>
	constexpr bool Grid<Type, Allocator>::indexInBounds(const Point pos) const noexcept
	{
		return (InRange(pos.x, 0, (m_size.x - 1)) && InRange(pos.y, 0, (m_size.y - 1)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	data
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::pointer Grid<Type, Allocator>::data() & noexcept
	{
		return m_container.data();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_pointer Grid<Type, Allocator>::data() const& noexcept
	{
		return m_container.data();
	}

	////////////////////////////////////////////////////////////////
	//
	//	begin, end
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::iterator Grid<Type, Allocator>::begin() & noexcept
	{
		return m_container.begin();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::iterator Grid<Type, Allocator>::end() & noexcept
	{
		return m_container.end();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_iterator Grid<Type, Allocator>::begin() const& noexcept
	{
		return m_container.begin();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_iterator Grid<Type, Allocator>::end() const& noexcept
	{
		return m_container.end();
	}

	////////////////////////////////////////////////////////////////
	//
	//	cbegin, cend
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_iterator Grid<Type, Allocator>::cbegin() const& noexcept
	{
		return m_container.cbegin();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_iterator Grid<Type, Allocator>::cend() const& noexcept
	{
		return m_container.cend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	rbegin, rend
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reverse_iterator Grid<Type, Allocator>::rbegin() & noexcept
	{
		return m_container.rbegin();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::reverse_iterator Grid<Type, Allocator>::rend() & noexcept
	{
		return m_container.rend();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reverse_iterator Grid<Type, Allocator>::rbegin() const& noexcept
	{
		return m_container.rbegin();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reverse_iterator Grid<Type, Allocator>::rend() const& noexcept
	{
		return m_container.rend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	crbegin, crend
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reverse_iterator Grid<Type, Allocator>::crbegin() const& noexcept
	{
		return m_container.crbegin();
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::const_reverse_iterator Grid<Type, Allocator>::crend() const& noexcept
	{
		return m_container.crend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	empty
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Grid<Type, Allocator>::empty() const noexcept
	{
		return m_container.empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Grid<Type, Allocator>::isEmpty() const noexcept
	{
		return m_container.empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>::operator bool() const noexcept
	{
		return (not m_container.empty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	width, height
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr int32 Grid<Type, Allocator>::width() const noexcept
	{
		return m_size.x;
	}

	template <class Type, class Allocator>
	constexpr int32 Grid<Type, Allocator>::height() const noexcept
	{
		return m_size.y;
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Size Grid<Type, Allocator>::size() const noexcept
	{
		return m_size;
	}

	////////////////////////////////////////////////////////////////
	//
	//	elementCount
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr size_t Grid<Type, Allocator>::elementCount() const noexcept
	{
		return m_container.size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	bytesPerRow
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr uint32 Grid<Type, Allocator>::bytesPerRow() const noexcept
		requires (Concept::TriviallyCopyable<value_type>)
	{
		return static_cast<uint32>(m_size.x * sizeof(value_type));
	}

	////////////////////////////////////////////////////////////////
	//
	//	size_bytes
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr size_t Grid<Type, Allocator>::size_bytes() const noexcept
		requires (Concept::TriviallyCopyable<value_type>)
	{
		return (m_container.size() * sizeof(value_type));
	}

	////////////////////////////////////////////////////////////////
	//
	//	reserve
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::reserve(const size_type w, const size_type h)
	{
		const Size newSize = detail::CheckedSize(w, h);
		m_container.reserve(static_cast<size_type>(newSize.area()));
	}

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::reserve(const Size size)
	{
		const Size newSize = detail::CheckedSize(size);
		m_container.reserve(static_cast<size_type>(newSize.area()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	capacity
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr size_t Grid<Type, Allocator>::capacity() const noexcept
	{
		return m_container.capacity();
	}

	////////////////////////////////////////////////////////////////
	//
	//	shrink_to_fit
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::shrink_to_fit()
	{
		m_container.shrink_to_fit();
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::clear() noexcept
	{
		m_size.setZero();
		m_container.clear();
	}

	////////////////////////////////////////////////////////////////
	//
	//	release
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::release()
	{
		m_container.release();
		m_size = Size{ 0, 0 };
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::swap(Grid& other)
		noexcept(std::allocator_traits<Allocator>::propagate_on_container_swap::value || std::allocator_traits<Allocator>::is_always_equal::value)
	{
		std::ranges::swap(m_size, other.m_size);
		m_container.swap(other.m_container);
	}

	////////////////////////////////////////////////////////////////
	//
	//	row
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr std::span<typename Grid<Type, Allocator>::value_type> Grid<Type, Allocator>::row(const size_type y) & noexcept
	{
		SIV3D_ASSERT(y < static_cast<size_type>(m_size.y));
		return std::span((m_container.data() + (y * m_size.x)), m_size.x);
	}

	template <class Type, class Allocator>
	constexpr std::span<const typename Grid<Type, Allocator>::value_type> Grid<Type, Allocator>::row(const size_type y) const& noexcept
	{
		SIV3D_ASSERT(y < static_cast<size_type>(m_size.y));
		return std::span((m_container.data() + (y * m_size.x)), m_size.x);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rows
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Grid<Type, Allocator>::rows() & noexcept
	{
		return (std::views::iota(size_type{ 0 }, static_cast<size_type>(m_size.y))
			| std::views::transform([this](const size_type y) { return row(y); }));
	}

	template <class Type, class Allocator>
	constexpr auto Grid<Type, Allocator>::rows() const& noexcept
	{
		return (std::views::iota(size_type{ 0 }, static_cast<size_type>(m_size.y))
			| std::views::transform([this](const size_type y) { return row(y); }));
	}

	////////////////////////////////////////////////////////////////
	//
	//	column
	//
	////////////////////////////////////////////////////////////////

# if defined(__cpp_lib_ranges_stride)

	template <class Type, class Allocator>
	constexpr auto Grid<Type, Allocator>::column(const size_type x) & noexcept
	{
		SIV3D_ASSERT(x < static_cast<size_type>(m_size.x));
		return (m_container | std::views::drop(x) | std::views::stride(m_size.x));
	}

	template <class Type, class Allocator>
	constexpr auto Grid<Type, Allocator>::column(const size_type x) const& noexcept
	{
		SIV3D_ASSERT(x < static_cast<size_type>(m_size.x));
		return (m_container | std::views::drop(x) | std::views::stride(m_size.x));
	}

	////////////////////////////////////////////////////////////////
	//
	//	columns
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Grid<Type, Allocator>::columns() & noexcept
	{
		return (std::views::iota(size_type{ 0 }, static_cast<size_type>(m_size.x))
			| std::views::transform([this](const size_type x) { return column(x); }));
	}

	template <class Type, class Allocator>
	constexpr auto Grid<Type, Allocator>::columns() const& noexcept
	{
		return (std::views::iota(size_type{ 0 }, static_cast<size_type>(m_size.x))
			| std::views::transform([this](const size_type x) { return column(x); }));
	}

# endif

	////////////////////////////////////////////////////////////////
	//
	//	push_back_row
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::push_back_row(const value_type& value)
	{
		if (detail::GridDimensionAdditionExceedsLimit(m_size.y, 1))
		{
			detail::ThrowGridSizeLimitExceeded();
		}

		m_container.insert(m_container.end(), m_size.x, value);
		++m_size.y;
	}

	////////////////////////////////////////////////////////////////
	//
	//	pop_back_row
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::pop_back_row()
	{
		if (m_size.y == 0)
		{
			detail::ThrowGridPopBackRowOutOfRange();
		}
		
		m_container.resize(m_container.size() - m_size.x);
		--m_size.y;
	}

	////////////////////////////////////////////////////////////////
	//
	//	push_back_column
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::push_back_column(const value_type& value)
	{
		if (detail::GridDimensionAdditionExceedsLimit(m_size.x, 1))
		{
			detail::ThrowGridSizeLimitExceeded();
		}

		if (m_size.y == 0)
		{
			++m_size.x;
			return;
		}

		const size_type oldWidth = static_cast<size_type>(m_size.x);
		const size_type newWidth = (oldWidth + 1);
		const value_type valueCopy = value;

		m_container.resize(static_cast<size_type>(m_size.y) * newWidth);

		for (int32 row = (m_size.y - 1); 0 <= row; --row)
		{
			const size_type rowIndex = static_cast<size_type>(row);
			const auto srcBegin = (m_container.begin() + rowIndex * oldWidth);
			const auto srcEnd = (srcBegin + oldWidth);
			const auto dstEnd = (m_container.begin() + rowIndex * newWidth + oldWidth);
			
			std::move_backward(srcBegin, srcEnd, dstEnd);
			m_container[rowIndex * newWidth + oldWidth] = valueCopy;
		}
		
		m_size.x = static_cast<int32>(newWidth);
	}

	////////////////////////////////////////////////////////////////
	//
	//	pop_back_column
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::pop_back_column()
	{
		if (m_size.x == 0)
		{
			detail::ThrowGridPopBackColumnOutOfRange();
		}

		if (m_size.y == 0)
		{
			--m_size.x;
			return;
		}
		
		const size_type oldWidth = static_cast<size_type>(m_size.x);
		const size_type newWidth = (oldWidth - 1);

		for (int32 row = 0; row < m_size.y; ++row)
		{
			const size_type rowIndex = static_cast<size_type>(row);
			const auto srcBegin = (m_container.begin() + rowIndex * oldWidth);
			const auto srcEnd = (srcBegin + newWidth);
			const auto dstBegin = (m_container.begin() + rowIndex * newWidth);

			std::move(srcBegin, srcEnd, dstBegin);
		}

		m_container.resize(static_cast<size_type>(m_size.y) * newWidth);
		m_size.x = static_cast<int32>(newWidth);
	}

	////////////////////////////////////////////////////////////////
	//
	//	insert_row
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::insert_row(const size_type y, const value_type& value)
	{
		if (static_cast<size_type>(m_size.y) < y)
		{
			detail::ThrowGridInsertRowOutOfRange();
		}

		if (detail::GridDimensionAdditionExceedsLimit(m_size.y, 1))
		{
			detail::ThrowGridSizeLimitExceeded();
		}

		const auto it = (m_container.begin() + (y * m_size.x));

		m_container.insert(it, m_size.x, value);

		++m_size.y;
	}

	////////////////////////////////////////////////////////////////
	//
	//	insert_rows
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::insert_rows(const size_type y, const size_type count, const value_type& value)
	{
		if (static_cast<size_type>(m_size.y) < y)
		{
			detail::ThrowGridInsertRowsOutOfRange();
		}

		if (detail::GridDimensionAdditionExceedsLimit(m_size.y, count))
		{
			detail::ThrowGridSizeLimitExceeded();
		}

		const auto it = (m_container.begin() + (y * m_size.x));

		m_container.insert(it, (static_cast<size_type>(m_size.x) * count), value);
		
		m_size.y += static_cast<int32>(count);
	}

	////////////////////////////////////////////////////////////////
	//
	//	insert_column
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::insert_column(const size_type x, const value_type& value)
	{
		if (static_cast<size_type>(m_size.x) < x)
		{
			detail::ThrowGridInsertColumnOutOfRange();
		}

		if (detail::GridDimensionAdditionExceedsLimit(m_size.x, 1))
		{
			detail::ThrowGridSizeLimitExceeded();
		}
		
		if (m_size.y == 0)
		{
			++m_size.x;
			return;
		}
		
		const size_type oldWidth = static_cast<size_type>(m_size.x);
		const size_type newWidth = (oldWidth + 1);
		const value_type valueCopy = value;

		m_container.resize(static_cast<size_type>(m_size.y) * newWidth);

		for (int32 row = (m_size.y - 1); 0 <= row; --row)
		{
			const size_type rowIndex = static_cast<size_type>(row);
			const size_type oldRowStart = (rowIndex * oldWidth);
			const size_type newRowStart = (rowIndex * newWidth);

			std::move_backward((m_container.begin() + oldRowStart + x),
				(m_container.begin() + oldRowStart + oldWidth),
				(m_container.begin() + newRowStart + newWidth));

			m_container[newRowStart + x] = valueCopy;

			if (newRowStart != oldRowStart)
			{
				std::move_backward(m_container.begin() + oldRowStart,
					m_container.begin() + oldRowStart + x,
					m_container.begin() + newRowStart + x);
			}
		}

		m_size.x = static_cast<int32>(newWidth);
	}

	////////////////////////////////////////////////////////////////
	//
	//	insert_columns
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::insert_columns(const size_type x, const size_type n, const value_type& value)
	{
		if (static_cast<size_type>(m_size.x) < x)
		{
			detail::ThrowGridInsertColumnsOutOfRange();
		}

		if (n == 0)
		{
			return;
		}

		if (detail::GridDimensionAdditionExceedsLimit(m_size.x, n))
		{
			detail::ThrowGridSizeLimitExceeded();
		}

		if (m_size.y == 0)
		{
			m_size.x += static_cast<int32>(n);
			return;
		}

		const size_type oldWidth = static_cast<size_type>(m_size.x);
		const size_type newWidth = (oldWidth + n);
		const value_type valueCopy = value;

		m_container.resize(static_cast<size_type>(m_size.y) * newWidth);

		for (int32 row = (m_size.y - 1); 0 <= row; --row)
		{
			const size_type rowIndex = static_cast<size_type>(row);
			const size_type oldRowStart = (rowIndex * oldWidth);
			const size_type newRowStart = (rowIndex * newWidth);

			std::move_backward(
				(m_container.begin() + oldRowStart + x),
				(m_container.begin() + oldRowStart + oldWidth),
				(m_container.begin() + newRowStart + newWidth)
			);

			std::fill(
				(m_container.begin() + newRowStart + x),
				(m_container.begin() + newRowStart + x + n),
				valueCopy
			);

			if (newRowStart != oldRowStart)
			{
				std::move_backward(
					(m_container.begin() + oldRowStart),
					(m_container.begin() + oldRowStart + x),
					(m_container.begin() + newRowStart + x)
				);
			}
		}

		m_size.x = static_cast<int32>(newWidth);
	}

	////////////////////////////////////////////////////////////////
	//
	//	remove_row
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::remove_row(const size_type y)
	{
		if (static_cast<size_type>(m_size.y) <= y)
		{
			detail::ThrowGridRemoveRowOutOfRange();
		}

		const auto it = (m_container.begin() + (y * m_size.x));
		
		m_container.erase(it, (it + m_size.x));
		
		--m_size.y;
	}

	////////////////////////////////////////////////////////////////
	//
	//	remove_rows
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::remove_rows(const size_type y, const size_type count)
	{
		const size_type height = static_cast<size_type>(m_size.y);

		if ((height < y) || ((height - y) < count))
		{
			detail::ThrowGridRemoveRowsOutOfRange();
		}

		const auto it = (m_container.begin() + (y * m_size.x));

		m_container.erase(it, (it + static_cast<size_type>(m_size.x) * count));

		m_size.y -= static_cast<int32>(count);
	}

	////////////////////////////////////////////////////////////////
	//
	//	remove_column
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::remove_column(const size_type x)
	{
		if (static_cast<size_type>(m_size.x) <= x)
		{
			detail::ThrowGridRemoveColumnOutOfRange();
		}

		if (m_size.y == 0)
		{
			--m_size.x;
			return;
		}

		const size_type oldWidth = static_cast<size_type>(m_size.x);
		const size_type newWidth = (oldWidth - 1);

		for (int32 row = 0; row < m_size.y; ++row)
		{
			const size_type rowIndex = static_cast<size_type>(row);
			const size_type srcRowStart = (rowIndex * oldWidth);
			const size_type destRowStart = (rowIndex * newWidth);

			if (0 < x)
			{
				std::move((m_container.begin() + srcRowStart),
					(m_container.begin() + srcRowStart + x),
					(m_container.begin() + destRowStart));
			}

			if (x < newWidth)
			{
				std::move((m_container.begin() + srcRowStart + x + 1),
					(m_container.begin() + srcRowStart + oldWidth),
					(m_container.begin() + destRowStart + x));
			}
		}

		m_container.resize(static_cast<size_type>(m_size.y) * newWidth);
		m_size.x = static_cast<int32>(newWidth);
	}

	////////////////////////////////////////////////////////////////
	//
	//	remove_columns
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::remove_columns(const size_type x, const size_type n)
	{
		const size_type width = static_cast<size_type>(m_size.x);

		if ((width < x) || ((width - x) < n))
		{
			detail::ThrowGridRemoveColumnsOutOfRange();
		}

		if (n == 0)
		{
			return;
		}

		if (m_size.y == 0)
		{
			m_size.x -= static_cast<int32>(n);
			return;
		}

		const size_type oldWidth = width;
		const size_type newWidth = (oldWidth - n);

		if (newWidth == 0)
		{
			m_container.clear();
			m_size.x = 0;
			return;
		}

		for (int32 row = 0; row < m_size.y; ++row)
		{
			const size_type rowIndex = static_cast<size_type>(row);
			const size_type srcRowStart = (rowIndex * oldWidth);
			const size_type destRowStart = (rowIndex * newWidth);
			
			if (0 < x)
			{
				std::move((m_container.begin() + srcRowStart),
					(m_container.begin() + srcRowStart + x),
					(m_container.begin() + destRowStart));
			}
			
			if (x < newWidth)
			{
				std::move((m_container.begin() + srcRowStart + x + n),
					(m_container.begin() + srcRowStart + oldWidth),
					(m_container.begin() + destRowStart + x));
			}
		}

		m_container.resize(static_cast<size_type>(m_size.y) * newWidth);
		m_size.x = static_cast<int32>(newWidth);
	}

	////////////////////////////////////////////////////////////////
	//
	//	resizeWidth
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::resizeWidth(const size_type w)
	{
		resizeWidth(w, value_type{});
	}

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::resizeWidth(const size_type w, const value_type& value)
	{
		const int32 newWidth = detail::CheckedSize(w, m_size.y).x;

		if (m_size.x == newWidth)
		{
			return;
		}

		if (newWidth < m_size.x) // shrink
		{
			remove_columns(newWidth, (m_size.x - newWidth));
		}
		else if (m_size.x < newWidth) // expand
		{
			insert_columns(m_size.x, (newWidth - m_size.x), value);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	resizeHeight
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::resizeHeight(const size_type h)
	{
		resizeHeight(h, value_type{});
	}

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::resizeHeight(const size_type h, const value_type& value)
	{
		m_size = detail::CheckedSize(m_size.x, h);
		m_container.resize(m_size.area(), value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	resize
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::resize(const size_type w, const size_type h)
	{
		resize(w, h, value_type{});
	}

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::resize(const Size size)
	{
		resize(size.x, size.y, value_type{});
	}

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::resize(const size_type w, const size_type h, const value_type& value)
	{
		const int32 oldHeight = m_size.y;
		const Size newSize = detail::CheckedSize(w, h);
		const int32 newWidth = newSize.x;
		const int32 newHeight = newSize.y;

		if ((newWidth == 0) || (newHeight == 0))
		{
			m_container.clear();
			m_size.x = newWidth;
			m_size.y = newHeight;
			return;
		}

		if (m_container.isEmpty())
		{
			m_container.resize((static_cast<size_type>(newWidth) * newHeight), value);
			m_size.x = newWidth;
			m_size.y = newHeight;
			return;
		}

		if (newHeight < oldHeight)
		{
			resizeHeight(newHeight, value);
			resizeWidth(newWidth, value);
		}
		else
		{
			m_container.reserve(static_cast<size_type>(newWidth) * newHeight);
			resizeWidth(newWidth, value);
			resizeHeight(newHeight, value);
		}
	}

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::resize(const Size size, const value_type& value)
	{
		resize(size.x, size.y, value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotate90
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	void Grid<Type, Allocator>::rotate90()
	{
		constexpr size_t BlockSize = 8;
		const size_t oldWidth = m_size.x;
		const size_t oldHeight = m_size.y;

		if (oldWidth == oldHeight)
		{
			value_type* const pData = data();
			const size_t halfHeight = (oldHeight / 2);
			const size_t halfWidth = (halfHeight + oldHeight % 2);

			for (size_t b = 0; b < halfWidth; b += BlockSize)
			{
				for (size_t y = 0; y < halfHeight; ++y)
				{
					value_type* p1 = (pData + y * oldWidth + b);
					value_type* p2 = (pData + (oldHeight - b - 1) * oldWidth + y);
					value_type* p3 = (pData + (oldHeight - y) * oldWidth - b - 1);
					value_type* p4 = (pData + (b + 1) * oldWidth - y - 1);
					const size_t w = Min((halfWidth - b), BlockSize);

					for (size_t x = 0; x < w; ++x)
					{
						value_type tmp = std::move(*p1);
						*p1 = std::move(*p2);
						*p2 = std::move(*p3);
						*p3 = std::move(*p4);
						*p4 = std::move(tmp);
						++p1;
						p2 -= oldWidth;
						--p3;
						p4 += oldWidth;
					}
				}
			}
		}
		else
		{
			Grid newGrid(Size{ oldHeight, oldWidth }, container_type(m_container.size(), m_container.get_allocator()), PreserveStorageTag{});

			value_type* const pSrcBase = m_container.data();
			value_type* const pDstBase = newGrid.data();

			for (size_t b = 0; b < oldWidth; b += BlockSize)
			{
				value_type* const pDstLine = (pDstBase + b * oldHeight);
				const size_t w = Min((oldWidth - b), BlockSize);

				for (size_t y = 0; y < oldHeight; ++y)
				{
					value_type* pSrc = (pSrcBase + (y * oldWidth + b));
					value_type* pDst = (pDstLine + (oldHeight - y - 1));

					for (size_t x = 0; x < w; ++x)
					{
						*pDst = std::move(*pSrc++);
						pDst += oldHeight;
					}
				}
			}
			
			swap(newGrid);
		}
	}

	template <class Type, class Allocator>
	Grid<Type, Allocator> Grid<Type, Allocator>::rotated90() const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.rotate90();
		return result;
	}

	template <class Type, class Allocator>
	Grid<Type, Allocator> Grid<Type, Allocator>::rotated90() &&
	{
		rotate90();
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotate180
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::rotate180() noexcept(std::is_nothrow_swappable_v<value_type>)
	{
		std::reverse(m_container.begin(), m_container.end());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rotated180() const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.rotate180();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rotated180() &&
	{
		rotate180();
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotate270
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	void Grid<Type, Allocator>::rotate270()
	{
		constexpr size_t BlockSize = 8;
		const size_t oldWidth = m_size.x;
		const size_t oldHeight = m_size.y;

		if (oldWidth == oldHeight)
		{
			value_type* const pData = data();
			const size_t halfHeight = (oldHeight / 2);
			const size_t halfWidth = (halfHeight + oldHeight % 2);

			for (size_t b = 0; b < halfWidth; b += BlockSize)
			{
				for (size_t y = 0; y < halfHeight; ++y)
				{
					value_type* p1 = (pData + y * oldWidth + b);
					value_type* p2 = (pData + (oldHeight - b - 1) * oldWidth + y);
					value_type* p3 = (pData + (oldHeight - y) * oldWidth - b - 1);
					value_type* p4 = (pData + (b + 1) * oldWidth - y - 1);
					const size_t w = Min((halfWidth - b), BlockSize);

					for (size_t x = 0; x < w; ++x)
					{
						value_type tmp = std::move(*p1);
						*p1 = std::move(*p4);
						*p4 = std::move(*p3);
						*p3 = std::move(*p2);
						*p2 = std::move(tmp);
						++p1;
						p2 -= oldWidth;
						--p3;
						p4 += oldWidth;
					}
				}
			}
		}
		else
		{
			Grid newGrid(Size{ oldHeight, oldWidth }, container_type(m_container.size(), m_container.get_allocator()), PreserveStorageTag{});

			value_type* const pSrcBase = m_container.data();
			value_type* const pDstBase = newGrid.data();

			for (size_t b = 0; b < oldWidth; b += BlockSize)
			{
				value_type* const pDstLine = (pDstBase + (oldWidth - b - 1) * oldHeight);
				const size_t w = Min((oldWidth - b), BlockSize);

				for (size_t y = 0; y < oldHeight; ++y)
				{
					value_type* pSrc = (pSrcBase + (y * oldWidth + b));
					value_type* pDst = (pDstLine + y);

					for (size_t x = 0; x < w; ++x)
					{
						*pDst = std::move(*pSrc++);
						pDst -= oldHeight;
					}
				}
			}

			swap(newGrid);
		}
	}

	template <class Type, class Allocator>
	Grid<Type, Allocator> Grid<Type, Allocator>::rotated270() const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.rotate270();
		return result;
	}

	template <class Type, class Allocator>
	Grid<Type, Allocator> Grid<Type, Allocator>::rotated270() &&
	{
		rotate270();
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	mirror
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::mirror() noexcept(std::is_nothrow_swappable_v<value_type>)
	{
		auto it = m_container.begin();

		for (int32 y = 0; y < m_size.y; ++y)
		{
			std::reverse(it, (it + m_size.x));
			it += m_size.x;
		}
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::mirrored() const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.mirror();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::mirrored() &&
	{
		mirror();
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	flip
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Grid<Type, Allocator>::flip() noexcept(std::is_nothrow_swappable_v<value_type>)
	{
		for (int32 y = 0; y < (m_size.y / 2); ++y)
		{
			const size_type width = static_cast<size_type>(m_size.x);
			const auto rowTop = (m_container.begin() + (static_cast<size_type>(y) * width));
			const auto rowBottom = (m_container.begin() + (static_cast<size_type>(m_size.y - 1 - y) * width));

			std::swap_ranges(rowTop, (rowTop + m_size.x), rowBottom);
		}
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::flipped() const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.flip();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::flipped() &&
	{
		flip();
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	transpose
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	void Grid<Type, Allocator>::transpose()
	{
		constexpr size_t BlockSize = 8;

		if (m_size.x == m_size.y)
		{
			const size_t N = m_size.x;
			value_type* const pData = data();

			for (size_t i = 0; i < N; i += BlockSize)
			{
				const size_t iMax = Min((i + BlockSize), N);

				for (size_t y = i; y < iMax; ++y)
				{
					for (size_t x = i; x < y; ++x)
					{
						value_type* p1 = (pData + y * N + x);
						value_type* p2 = (pData + x * N + y);

						value_type tmp = std::move(*p1);
						*p1 = std::move(*p2);
						*p2 = std::move(tmp);
					}
				}

				for (size_t k = i + BlockSize; k < N; k += BlockSize)
				{
					const size_t kMax = Min((k + BlockSize), N);

					for (size_t y = i; y < iMax; ++y)
					{
						for (size_t x = k; x < kMax; ++x)
						{
							value_type* p1 = (pData + y * N + x);
							value_type* p2 = (pData + x * N + y);

							value_type tmp = std::move(*p1);
							*p1 = std::move(*p2);
							*p2 = std::move(tmp);
						}
					}
				}
			}
		}
		else
		{
			Grid newGrid(Size{ m_size.y, m_size.x }, container_type(m_container.size(), m_container.get_allocator()), PreserveStorageTag{});

			const size_t W = m_size.x;
			const size_t H = m_size.y;
			value_type* const pSrcBase = data();
			value_type* const pDstBase = newGrid.data();

			for (size_t b = 0; b < W; b += BlockSize)
			{
				value_type* const pDstLine = (pDstBase + b * H);
				const size_t w = Min((W - b), BlockSize);

				for (size_t y = 0; y < H; ++y)
				{
					value_type* pSrc = (pSrcBase + (y * W + b));
					value_type* pDst = (pDstLine + y);

					for (size_t x = 0; x < w; ++x)
					{
						*pDst = std::move(*pSrc++);
						pDst += H;
					}
				}
			}

			swap(newGrid);
		}
	}

	template <class Type, class Allocator>
	Grid<Type, Allocator> Grid<Type, Allocator>::transposed() const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.transpose();
		return result;
	}

	template <class Type, class Allocator>
	Grid<Type, Allocator> Grid<Type, Allocator>::transposed() &&
	{
		transpose();
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	all
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Grid<Type, Allocator>::all(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return m_container.all(std::forward<Fty>(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	any
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Grid<Type, Allocator>::any(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return m_container.any(std::forward<Fty>(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	contains
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Grid<Type, Allocator>::contains(const value_type& value) const
	{
		return m_container.contains(value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	contains_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Grid<Type, Allocator>::contains_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return m_container.contains_if(std::forward<Fty>(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	count
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr isize Grid<Type, Allocator>::count(const value_type& value) const
	{
		return m_container.count(value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	count_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr isize Grid<Type, Allocator>::count_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return m_container.count_if(std::forward<Fty>(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	each
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Grid<Type, Allocator>::each(Fty f)
		requires std::invocable<Fty&, value_type&>
	{
		m_container.each(std::forward<Fty>(f));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Grid<Type, Allocator>::each(Fty f) const
		requires std::invocable<Fty&, const value_type&>
	{
		m_container.each(std::forward<Fty>(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	each_index
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Grid<Type, Allocator>::each_index(Fty f)
		requires std::invocable<Fty&, Point, value_type&>
	{
		auto it = m_container.begin();

		for (int32 y = 0; y < m_size.y; ++y)
		{
			for (int32 x = 0; x < m_size.x; ++x)
			{
				std::invoke(f, Point{ x, y }, *it++);
			}
		}
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Grid<Type, Allocator>::each_index(Fty f) const
		requires std::invocable<Fty&, Point, const value_type&>
	{
		auto it = m_container.cbegin();

		for (int32 y = 0; y < m_size.y; ++y)
		{
			for (int32 x = 0; x < m_size.x; ++x)
			{
				std::invoke(f, Point{ x, y }, *it++);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	each_neighbor4
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Grid<Type, Allocator>::each_neighbor4(const Point pos, Fty f)
		requires std::invocable<Fty&, Point, value_type&>
	{
		detail::GridEachNeighbor<false>(*this, pos, f);
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Grid<Type, Allocator>::each_neighbor4(const Point pos, Fty f) const
		requires std::invocable<Fty&, Point, const value_type&>
	{
		detail::GridEachNeighbor<false>(*this, pos, f);
	}

	////////////////////////////////////////////////////////////////
	//
	//	each_neighbor8
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Grid<Type, Allocator>::each_neighbor8(const Point pos, Fty f)
		requires std::invocable<Fty&, Point, value_type&>
	{
		detail::GridEachNeighbor<true>(*this, pos, f);
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Grid<Type, Allocator>::each_neighbor8(const Point pos, Fty f) const
		requires std::invocable<Fty&, Point, const value_type&>
	{
		detail::GridEachNeighbor<true>(*this, pos, f);
	}

	////////////////////////////////////////////////////////////////
	//
	//	count_neighbors4, count_neighbors8
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr isize Grid<Type, Allocator>::count_neighbors4(const Point pos, const value_type& value) const
	{
		isize result = 0;
		each_neighbor4(pos, [&result, &value](const Point, const value_type& neighbor)
		{
			result += (neighbor == value);
		});
		return result;
	}

	template <class Type, class Allocator>
	constexpr isize Grid<Type, Allocator>::count_neighbors8(const Point pos, const value_type& value) const
	{
		isize result = 0;
		each_neighbor8(pos, [&result, &value](const Point, const value_type& neighbor)
		{
			result += (neighbor == value);
		});
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	count_neighbors4_if, count_neighbors8_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr isize Grid<Type, Allocator>::count_neighbors4_if(const Point pos, Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		isize result = 0;
		each_neighbor4(pos, [&result, &f](const Point, const value_type& neighbor)
		{
			result += static_cast<bool>(std::invoke(f, neighbor));
		});
		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr isize Grid<Type, Allocator>::count_neighbors8_if(const Point pos, Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		isize result = 0;
		each_neighbor8(pos, [&result, &f](const Point, const value_type& neighbor)
		{
			result += static_cast<bool>(std::invoke(f, neighbor));
		});
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	fetch
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class U>
	constexpr typename Grid<Type, Allocator>::value_type Grid<Type, Allocator>::fetch(const size_type y, const size_type x, U&& defaultValue) const
		noexcept(std::is_nothrow_constructible_v<value_type, U> && std::is_nothrow_copy_constructible_v<value_type>)
		requires std::constructible_from<value_type, U>
	{
		if (not indexInBounds(y, x))
		{
			return value_type(std::forward<U>(defaultValue));
		}

		return m_container[y * m_size.x + x];
	}

	template <class Type, class Allocator>
	template <class U>
	constexpr typename Grid<Type, Allocator>::value_type Grid<Type, Allocator>::fetch(const Point pos, U&& defaultValue) const
		noexcept(std::is_nothrow_constructible_v<value_type, U> && std::is_nothrow_copy_constructible_v<value_type>)
		requires std::constructible_from<value_type, U>
	{
		return fetch(pos.y, pos.x, std::forward<U>(defaultValue));
	}

	////////////////////////////////////////////////////////////////
	//
	//	fill
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::fill(const value_type& value) & SIV3D_LIFETIMEBOUND
	{
		m_container.fill(value);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::fill(const Point pos, const Size size, const value_type& value) & SIV3D_LIFETIMEBOUND
	{
		if ((size.x < 0) || (size.y < 0))
		{
			detail::ThrowGridRegionInvalidSize();
		}

		const int64 xBegin = std::max<int64>(pos.x, 0);
		const int64 yBegin = std::max<int64>(pos.y, 0);
		const int64 xEnd = std::min<int64>((static_cast<int64>(pos.x) + size.x), m_size.x);
		const int64 yEnd = std::min<int64>((static_cast<int64>(pos.y) + size.y), m_size.y);

		if ((xEnd <= xBegin) || (yEnd <= yBegin))
		{
			return *this;
		}

		for (int64 y = yBegin; y < yEnd; ++y)
		{
			auto first = (m_container.begin() + y * m_size.x + xBegin);
			std::fill(first, (first + (xEnd - xBegin)), value);
		}

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::fill(const value_type& value) &&
	{
		fill(value);
		return std::move(*this);
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::fill(Point pos, Size size, const value_type& value) &&
	{
		fill(pos, size, value);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	floodFill
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr isize Grid<Type, Allocator>::floodFill(const Point pos, const value_type& newValue,
		const GridConnectivity connectivity)
	{
		if (not indexInBounds(pos))
		{
			return 0;
		}

		const value_type oldValue = m_container[(static_cast<size_type>(pos.y) * m_size.x + pos.x)];
		const value_type replacement = newValue;

		if (oldValue == replacement)
		{
			return 0;
		}

		struct Span
		{
			int32 left;
			int32 right;
			int32 y;
		};

		Array<Span> work;
		isize changed = 0;
		const bool eightConnected = (connectivity == GridConnectivity::Eight);
		const auto cellAt = [this](const int32 x, const int32 y) -> decltype(auto)
			{
				return m_container[(static_cast<size_type>(y) * m_size.x + x)];
			};
		const auto discover = [&](const int32 seedX, const int32 y)
			{
				int32 left = seedX;
				int32 right = seedX;

				while ((0 < left) && (cellAt((left - 1), y) == oldValue))
				{
					--left;
				}

				while (((right + 1) < m_size.x) && (cellAt((right + 1), y) == oldValue))
				{
					++right;
				}

				work.push_back(Span{ left, right, y });

				for (int32 x = left; x <= right; ++x)
				{
					cellAt(x, y) = replacement;
				}

				changed += (static_cast<isize>(right) - left + 1);
				return right;
			};

		discover(pos.x, pos.y);

		while (not work.empty())
		{
			const Span span = work.back();
			work.pop_back();

			const int32 scanLeft = Max((span.left - static_cast<int32>(eightConnected)), 0);
			const int32 scanRight = Min((span.right + static_cast<int32>(eightConnected)), (m_size.x - 1));

			for (const int32 y : { (span.y - 1), (span.y + 1) })
			{
				if ((y < 0) || (m_size.y <= y))
				{
					continue;
				}

				for (int32 x = scanLeft; x <= scanRight; ++x)
				{
					if (cellAt(x, y) == oldValue)
					{
						x = discover(x, y);
					}
				}
			}
		}

		return changed;
	}

	////////////////////////////////////////////////////////////////
	//
	//	get_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::value_type* Grid<Type, Allocator>::get_if(Point pos) & noexcept
	{
		return get_if(static_cast<size_type>(pos.y), static_cast<size_type>(pos.x));
	}

	template <class Type, class Allocator>
	constexpr typename Grid<Type, Allocator>::value_type* Grid<Type, Allocator>::get_if(size_type y, size_type x) & noexcept
	{
		return ((y < static_cast<size_type>(height())) && (x < static_cast<size_type>(width()))) ? (data() + y * width() + x) : nullptr;
	}

	template <class Type, class Allocator>
	constexpr const typename Grid<Type, Allocator>::value_type* Grid<Type, Allocator>::get_if(Point pos) const& noexcept
	{
		return get_if(static_cast<size_type>(pos.y), static_cast<size_type>(pos.x));
	}

	template <class Type, class Allocator>
	constexpr const typename Grid<Type, Allocator>::value_type* Grid<Type, Allocator>::get_if(size_type y, size_type x) const& noexcept
	{
		return ((y < static_cast<size_type>(height())) && (x < static_cast<size_type>(width()))) ? (data() + y * width() + x) : nullptr;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isSorted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Grid<Type, Allocator>::isSorted() const
		requires Concept::LessThanComparable<value_type>
	{
		return m_container.isSorted();
	}

	////////////////////////////////////////////////////////////////
	//
	//	map
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr auto Grid<Type, Allocator>::map(Fty f) const
		requires detail::ArrayMapFunction<Fty, value_type>
	{
		using result_value_type = std::decay_t<std::invoke_result_t<Fty&, const value_type&>>;

		auto it = m_container.cbegin();
		return Grid<result_value_type>::Generate(m_size, [&f, &it]() { return std::invoke(f, *it++); });
	}

	////////////////////////////////////////////////////////////////
	//
	//	map_indexed
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr auto Grid<Type, Allocator>::map_indexed(Fty f) const
		requires std::invocable<Fty&, Point, const value_type&>
			&& std::is_object_v<std::decay_t<std::invoke_result_t<Fty&, Point, const value_type&>>>
			&& std::constructible_from<std::decay_t<std::invoke_result_t<Fty&, Point, const value_type&>>, std::invoke_result_t<Fty&, Point, const value_type&>>
			&& std::move_constructible<std::decay_t<std::invoke_result_t<Fty&, Point, const value_type&>>>
	{
		using result_value_type = std::decay_t<std::invoke_result_t<Fty&, Point, const value_type&>>;

		auto it = m_container.cbegin();
		return Grid<result_value_type>::IndexedGenerate(m_size,
			[&f, &it](const Point pos) { return std::invoke(f, pos, *it++); });
	}

	////////////////////////////////////////////////////////////////
	//
	//	none
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Grid<Type, Allocator>::none(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return m_container.none(std::forward<Fty>(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	paste
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::paste(const Point pos, const Grid& source) & SIV3D_LIFETIMEBOUND
	{
		if (this == &source)
		{
			return *this;
		}

		const int64 dstXBegin = std::max<int64>(pos.x, 0);
		const int64 dstYBegin = std::max<int64>(pos.y, 0);
		const int64 dstXEnd = std::min<int64>((static_cast<int64>(pos.x) + source.m_size.x), m_size.x);
		const int64 dstYEnd = std::min<int64>((static_cast<int64>(pos.y) + source.m_size.y), m_size.y);

		if ((dstXEnd <= dstXBegin) || (dstYEnd <= dstYBegin))
		{
			return *this;
		}

		const int64 srcXBegin = (dstXBegin - pos.x);
		const int64 srcYBegin = (dstYBegin - pos.y);
		const int64 writeWidth = (dstXEnd - dstXBegin);

		for (int64 y = 0; y < (dstYEnd - dstYBegin); ++y)
		{
			const auto srcFirst = (source.m_container.begin() + (srcYBegin + y) * source.m_size.x + srcXBegin);
			auto dstFirst = (m_container.begin() + (dstYBegin + y) * m_size.x + dstXBegin);
			std::copy_n(srcFirst, writeWidth, dstFirst);
		}

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::paste(Point pos, const Grid& source) &&
	{
		paste(pos, std::forward<decltype(source)>(source));
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	replace, replaced
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::replace(const value_type& oldValue, const value_type& newValue)&
	{
		m_container.replace(oldValue, newValue);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::replace(const value_type& oldValue, const value_type& newValue)&&
	{
		return std::move(replace(oldValue, newValue));
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::replaced(const value_type& oldValue, const value_type& newValue) const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});

		result.replace(oldValue, newValue);

		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::replaced(const value_type& oldValue, const value_type& newValue)&&
	{
		return std::move(replace(oldValue, newValue));
	}

	////////////////////////////////////////////////////////////////
	//
	//	replace_if, replaced_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::replace_if(Fty f, const value_type& newValue)&
		requires std::predicate<Fty&, const value_type&>
	{
		m_container.replace_if(std::forward<Fty>(f), newValue);
		return *this;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::replace_if(Fty f, const value_type& newValue) &&
		requires std::predicate<Fty&, const value_type&>
	{
		return std::move(replace_if(f, newValue));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::replaced_if(Fty f, const value_type& newValue) const&
		requires std::predicate<Fty&, const value_type&>
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});

		result.replace_if(std::forward<Fty>(f), newValue);

		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::replaced_if(Fty f, const value_type& newValue) &&
		requires std::predicate<Fty&, const value_type&>
	{
		return std::move(replace_if(f, newValue));
	}

	////////////////////////////////////////////////////////////////
	//
	//	reverse, reversed
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::reverse()&
	{
		m_container.reverse();
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::reverse()&&
	{
		return std::move(reverse());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::reversed() const&
	{
		Grid result(Size{ 0, 0 }, container_type(m_container.get_allocator()), PreserveStorageTag{});
		result.m_container.assign(m_container.rbegin(), m_container.rend());
		result.m_size = m_size;

		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::reversed()&&
	{
		return std::move(reverse());
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotate_columns, rotated_columns
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::rotate_columns(const size_type middle)&
	{
		if (static_cast<size_type>(m_size.x) < middle)
		{
			detail::ThrowGridRotateColumnsMiddleOutOfRange();
		}

		auto it = m_container.begin();

		for (int32 y = 0; y < m_size.y; ++y)
		{
			std::rotate(it, (it + middle), (it + m_size.x));
			it += m_size.x;
		}

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rotate_columns(const size_type middle)&&
	{
		return std::move(rotate_columns(middle));
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rotated_columns(const size_type middle) const&
	{
		if (static_cast<size_type>(m_size.x) < middle)
		{
			detail::ThrowGridRotateColumnsMiddleOutOfRange();
		}

		Grid result(m_size, container_type(m_container.size(), m_container.get_allocator()), PreserveStorageTag{});
		auto itSrc = m_container.begin();
		auto itDst = result.m_container.begin();

		for (int32 y = 0; y < m_size.y; ++y)
		{
			std::copy((itSrc + middle), (itSrc + m_size.x), itDst);
			itDst += (m_size.x - middle);
			std::copy(itSrc, (itSrc + middle), itDst);
			itDst += middle;
			itSrc += m_size.x;
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rotated_columns(const size_type middle)&&
	{
		return std::move(rotate_columns(middle));
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotate_rows, rotated_rows
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::rotate_rows(const size_type middle)&
	{
		if (static_cast<size_type>(m_size.y) < middle)
		{
			detail::ThrowGridRotateRowsMiddleOutOfRange();
		}

		const auto itMiddle = (m_container.begin() + (middle * m_size.x));

		std::rotate(m_container.begin(), itMiddle, m_container.end());
		
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rotate_rows(const size_type middle)&&
	{
		return std::move(rotate_rows(middle));
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rotated_rows(const size_type middle) const&
	{
		if (static_cast<size_type>(m_size.y) < middle)
		{
			detail::ThrowGridRotateRowsMiddleOutOfRange();
		}

		Grid result(m_size, container_type(m_container.size(), m_container.get_allocator()), PreserveStorageTag{});

		const auto itMiddle = (m_container.begin() + (middle * m_size.x));
		std::copy(itMiddle, m_container.end(), result.m_container.begin());
		std::copy(m_container.begin(), itMiddle, (result.m_container.begin() + (m_size.y - middle) * m_size.x));

		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rotated_rows(const size_type middle)&&
	{
		return std::move(rotate_rows(middle));
	}

	////////////////////////////////////////////////////////////////
	//
	//	rsort, rsorted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::rsort()&
		requires Concept::LessThanComparable<value_type>
	{
		m_container.rsort();
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rsort() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(rsort());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rsorted() const&
		requires Concept::LessThanComparable<value_type>
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.rsort();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::rsorted() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(rsort());
	}

	////////////////////////////////////////////////////////////////
	//
	//	scaled
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::scaled(const int32 n) const&
	{
		if (n <= 0)
		{
			detail::ThrowGridScaleInvalid();
		}

		if (n == 1)
		{
			return Grid(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		}

		const int64 newWidth = (static_cast<int64>(m_size.x) * n);
		const int64 newHeight = (static_cast<int64>(m_size.y) * n);
		if ((std::numeric_limits<int32>::max() < newWidth)
			|| (std::numeric_limits<int32>::max() < newHeight))
		{
			detail::ThrowGridScaleLengthError();
		}

		Grid result(Size{ 0, 0 }, container_type(m_container.get_allocator()), PreserveStorageTag{});
		result.m_size = Size{ static_cast<int32>(newWidth), static_cast<int32>(newHeight) };
		const uint64 count = (static_cast<uint64>(newWidth) * static_cast<uint64>(newHeight));
		if (result.m_container.max_size() < count)
		{
			detail::ThrowGridScaleLengthError();
		}
		if (count == 0)
		{
			return result;
		}

		result.m_container.reserve(static_cast<size_type>(count));
		for (int32 y = 0; y < m_size.y; ++y)
		{
			const auto srcRow = (m_container.begin() + (static_cast<size_type>(y) * m_size.x));
			for (int32 repeatY = 0; repeatY < n; ++repeatY)
			{
				for (int32 x = 0; x < m_size.x; ++x)
				{
					result.m_container.insert(result.m_container.end(), static_cast<size_type>(n), srcRow[x]);
				}
			}
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::scaled(const int32 n)&&
	{
		if (n <= 0)
		{
			detail::ThrowGridScaleInvalid();
		}

		if (n == 1)
		{
			return std::move(*this);
		}

		return static_cast<const Grid&>(*this).scaled(n);
	}

	////////////////////////////////////////////////////////////////
	//
	//	shift, shifted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::shift(const int32 dx, const int32 dy, const value_type& fillValue)&
	{
		if (m_container.isEmpty() || ((dx == 0) && (dy == 0)))
		{
			return *this;
		}

		if ((dx <= -m_size.x) || (m_size.x <= dx)
			|| (dy <= -m_size.y) || (m_size.y <= dy))
		{
			return fill(fillValue);
		}

		const value_type fillValueCopy(fillValue);
		const int32 shiftX = ((dx < 0) ? -dx : dx);
		const int32 shiftY = ((dy < 0) ? -dy : dy);
		const int32 moveWidth = (m_size.x - shiftX);
		const int32 moveHeight = (m_size.y - shiftY);
		const int32 srcX = ((dx < 0) ? shiftX : 0);
		const int32 srcY = ((dy < 0) ? shiftY : 0);
		const int32 dstX = ((0 < dx) ? shiftX : 0);
		const int32 dstY = ((0 < dy) ? shiftY : 0);

		const auto moveRow = [this, srcX, dstX, moveWidth](const int32 sourceY, const int32 destinationY)
		{
			auto srcBegin = (m_container.begin() + (static_cast<size_type>(sourceY) * m_size.x + srcX));
			auto dstBegin = (m_container.begin() + (static_cast<size_type>(destinationY) * m_size.x + dstX));
			if (srcBegin < dstBegin)
			{
				std::move_backward(srcBegin, (srcBegin + moveWidth), (dstBegin + moveWidth));
			}
			else
			{
				std::move(srcBegin, (srcBegin + moveWidth), dstBegin);
			}
		};

		if (0 < dy)
		{
			for (int32 y = moveHeight; 0 < y; --y)
			{
				moveRow((srcY + y - 1), (dstY + y - 1));
			}
		}
		else
		{
			for (int32 y = 0; y < moveHeight; ++y)
			{
				moveRow((srcY + y), (dstY + y));
			}
		}

		if (0 < dy)
		{
			std::fill_n(m_container.begin(), (static_cast<size_type>(shiftY) * m_size.x), fillValueCopy);
		}
		else if (dy < 0)
		{
			auto fillBegin = (m_container.begin() + (static_cast<size_type>(moveHeight) * m_size.x));
			std::fill(fillBegin, m_container.end(), fillValueCopy);
		}

		if (dx != 0)
		{
			for (int32 y = dstY; y < (dstY + moveHeight); ++y)
			{
				auto rowBegin = (m_container.begin() + (static_cast<size_type>(y) * m_size.x));
				if (0 < dx)
				{
					std::fill_n(rowBegin, shiftX, fillValueCopy);
				}
				else
				{
					std::fill((rowBegin + moveWidth), (rowBegin + m_size.x), fillValueCopy);
				}
			}
		}

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shift(const int32 dx, const int32 dy, const value_type& fillValue)&&
	{
		return std::move(shift(dx, dy, fillValue));
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shifted(const int32 dx, const int32 dy, const value_type& fillValue) const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.shift(dx, dy, fillValue);
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shifted(const int32 dx, const int32 dy, const value_type& fillValue)&&
	{
		return std::move(shift(dx, dy, fillValue));
	}

	////////////////////////////////////////////////////////////////
	//
	//	shuffle, shuffled
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::shuffle()&
	{
		Shuffle(m_container.begin(), m_container.end(), GetDefaultRNG());
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shuffle()&&
	{
		return std::move(shuffle());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shuffled() const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.shuffle();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shuffled()&&
	{
		return std::move(shuffle());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::shuffle(Concept::UniformRandomBitGenerator auto&& urbg)&
	{
		Shuffle(m_container.begin(), m_container.end(), urbg);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shuffle(Concept::UniformRandomBitGenerator auto&& urbg)&&
	{
		return std::move(shuffle(urbg));
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shuffled(Concept::UniformRandomBitGenerator auto&& urbg) const&
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.shuffle(urbg);
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::shuffled(Concept::UniformRandomBitGenerator auto&& urbg)&&
	{
		return std::move(shuffle(urbg));
	}

	////////////////////////////////////////////////////////////////
	//
	//	sort, sorted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::sort()&
		requires Concept::LessThanComparable<value_type>
	{
		m_container.sort();
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::sort() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(sort());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::sorted() const&
		requires Concept::LessThanComparable<value_type>
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.sort();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::sorted() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(sort());
	}

	////////////////////////////////////////////////////////////////
	//
	//	sort_by, sorted_by
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::sort_by(Fty f)&
		requires std::predicate<Fty&, const value_type&, const value_type&>
	{
		m_container.sort_by(std::forward<Fty>(f));
		return *this;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::sort_by(Fty f) &&
		requires std::predicate<Fty&, const value_type&, const value_type&>
	{
		return std::move(sort_by(std::forward<Fty>(f)));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::sorted_by(Fty f) const&
		requires std::predicate<Fty&, const value_type&, const value_type&>
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.sort_by(std::forward<Fty>(f));
		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::sorted_by(Fty f) &&
		requires std::predicate<Fty&, const value_type&, const value_type&>
	{
		return std::move(sort_by(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	stable_sort, stable_sorted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::stable_sort()&
		requires Concept::LessThanComparable<value_type>
	{
		m_container.stable_sort();
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::stable_sort() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(stable_sort());
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::stable_sorted() const&
		requires Concept::LessThanComparable<value_type>
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.stable_sort();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::stable_sorted() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(stable_sort());
	}

	////////////////////////////////////////////////////////////////
	//
	//	stable_sort_by, stable_sorted_by
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::stable_sort_by(Fty f)&
		requires std::predicate<Fty&, const value_type&, const value_type&>
	{
		m_container.stable_sort_by(std::forward<Fty>(f));
		return *this;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::stable_sort_by(Fty f) &&
		requires std::predicate<Fty&, const value_type&, const value_type&>
	{
		return std::move(stable_sort_by(std::forward<Fty>(f)));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::stable_sorted_by(Fty f) const&
		requires std::predicate<Fty&, const value_type&, const value_type&>
	{
		Grid result(m_size, container_type(m_container, m_container.get_allocator()), PreserveStorageTag{});
		result.stable_sort_by(std::forward<Fty>(f));
		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::stable_sorted_by(Fty f) &&
		requires std::predicate<Fty&, const value_type&, const value_type&>
	{
		return std::move(stable_sort_by(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	subgrid
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::subgrid(const Point pos, const Size size) const
	{
		if ((size.x < 0) || (size.y < 0))
		{
			detail::ThrowGridRegionInvalidSize();
		}

		if ((pos.x < 0) || (pos.y < 0)
			|| (m_size.x < pos.x) || (m_size.y < pos.y)
			|| ((m_size.x - pos.x) < size.x) || ((m_size.y - pos.y) < size.y))
		{
			detail::ThrowGridSubgridOutOfRange();
		}

		Grid result(Size{ 0, 0 }, container_type(m_container.get_allocator()), PreserveStorageTag{});
		result.m_size = size;
		result.m_container.reserve(static_cast<size_type>(size.area()));

		for (int32 y = 0; y < size.y; ++y)
		{
			const size_type offset = (static_cast<size_type>(pos.y + y) * m_size.x + pos.x);
			const auto first = (m_container.begin() + offset);
			result.m_container.insert(result.m_container.end(), first, (first + size.x));
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::subgrid(
		const int32 x, const int32 y, const int32 w, const int32 h) const
	{
		return subgrid(Point{ x, y }, Size{ w, h });
	}

	////////////////////////////////////////////////////////////////
	//
	//	sum
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Grid<Type, Allocator>::sum() const
		requires (Concept::Addable<value_type> || Concept::AddAssignable<value_type>)
	{
		return m_container.sum();
	}

	////////////////////////////////////////////////////////////////
	//
	//	sumF
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Grid<Type, Allocator>::sumF() const
		requires Concept::FloatingPoint<value_type>
	{
		return m_container.sumF();
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap_columns
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::swap_columns(const size_type a, const size_type b) &
	{
		if ((static_cast<size_type>(m_size.x) <= a) || (static_cast<size_type>(m_size.x) <= b))
		{
			detail::ThrowGridSwapColumnsOutOfRange();
		}

		size_t aBase = a;
		size_t bBase = b;

		for (int32 y = 0; y < m_size.y; ++y)
		{
			std::ranges::swap(m_container[aBase], m_container[bBase]);
			aBase += m_size.x;
			bBase += m_size.x;
		}

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::swap_columns(size_type a, size_type b) &&
	{
		swap_columns(std::forward<decltype(a)>(a), std::forward<decltype(b)>(b));
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap_rows
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator>& Grid<Type, Allocator>::swap_rows(const size_type a, const size_type b) &
	{
		if ((static_cast<size_type>(m_size.y) <= a) || (static_cast<size_type>(m_size.y) <= b))
		{
			detail::ThrowGridSwapRowsOutOfRange();
		}

		auto itA = (m_container.begin() + (a * m_size.x));
		auto itB = (m_container.begin() + (b * m_size.x));

		std::swap_ranges(itA, (itA + m_size.x), itB);

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	values_at
	//
	////////////////////////////////////////////////////////////////
	
	template <class Type, class Allocator>
	constexpr Array<Type> Grid<Type, Allocator>::values_at(const std::initializer_list<Point> indices) const
	{
		Array<value_type> result;
		result.reserve(indices.size());

		for (const Point index : indices)
		{
			if (indexInBounds(index))
			{
				result.push_back(m_container[(static_cast<size_type>(index.y) * m_size.x + index.x)]);
			}
			else
			{
				detail::ThrowGridValuesAtOutOfRange();
			}
		}

		return result;
	}
	
	////////////////////////////////////////////////////////////////
	//
	//	parallel_count_if
	//
	////////////////////////////////////////////////////////////////
	
	template <class Type, class Allocator>
	template <class Fty>
	isize Grid<Type, Allocator>::parallel_count_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
			&& detail::GridHasParallelCountIf<const container_type, Fty>
	{
		return m_container.parallel_count_if(std::forward<Fty>(f));
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::swap_rows(size_type a, size_type b) &&
	{
		swap_rows(std::forward<decltype(a)>(a), std::forward<decltype(b)>(b));
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	parallel_each
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	void Grid<Type, Allocator>::parallel_each(Fty f)
		requires std::invocable<Fty&, value_type&>
			&& detail::GridHasParallelEach<container_type, Fty>
	{
		m_container.parallel_each(std::forward<Fty>(f));
	}

	template <class Type, class Allocator>
	template <class Fty>
	void Grid<Type, Allocator>::parallel_each(Fty f) const
		requires std::invocable<Fty&, const value_type&>
			&& detail::GridHasParallelEach<const container_type, Fty>
	{
		m_container.parallel_each(std::forward<Fty>(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	parallel_map
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	auto Grid<Type, Allocator>::parallel_map(Fty f) const
		requires std::invocable<Fty&, const value_type&>
			&& detail::GridHasParallelMap<const container_type, Fty>
	{
		using result_value_type = std::decay_t<std::invoke_result_t<Fty&, const value_type&>>;
		using result_type = Grid<result_value_type>;
		return result_type(m_size, m_container.parallel_map(std::forward<Fty>(f)), typename result_type::PreserveStorageTag{});
	}

	////////////////////////////////////////////////////////////////
	//
	//	Generate
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::Generate(const Size size, FunctionRef<value_type()> generator)
	{
		Grid result;
		result.m_size = detail::CheckedSize(size);
		const size_type count = static_cast<size_type>(result.m_size.area());
		result.m_container.reserve(count);

		for (size_type i = 0; i < count; ++i)
		{
			result.m_container.push_back(generator());
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	IndexedGenerate
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::IndexedGenerate(const Size size, FunctionRef<value_type(int32, int32)> generator)
	{
		Grid result;
		result.m_size = detail::CheckedSize(size);
		const size_type count = static_cast<size_type>(result.m_size.area());
		result.m_container.reserve(count);

		for (int32 y = 0; y < result.m_size.y; ++y)
		{
			for (int32 x = 0; x < result.m_size.x; ++x)
			{
				result.m_container.push_back(generator(x, y));
			}
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr Grid<Type, Allocator> Grid<Type, Allocator>::IndexedGenerate(const Size size, FunctionRef<value_type(Point)> generator)
	{
		Grid result;
		result.m_size = detail::CheckedSize(size);
		const size_type count = static_cast<size_type>(result.m_size.area());
		result.m_container.reserve(count);

		for (int32 y = 0; y < result.m_size.y; ++y)
		{
			for (int32 x = 0; x < result.m_size.x; ++x)
			{
				result.m_container.push_back(generator(Point{ x, y }));
			}
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator >>
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr auto Grid<Type, Allocator>::operator >>(Fty f) const
		requires std::invocable<Fty&, const value_type&>
	{
		using result_value_type = std::decay_t<std::invoke_result_t<Fty&, const value_type&>>;

		if constexpr (std::is_same_v<result_value_type, void>)
		{
			each(std::forward<Fty>(f));
		}
		else
		{
			return map(std::forward<Fty>(f));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	void Formatter(FormatData& formatData, const Grid<Type, Allocator>& v)
	{
		formatData.string.push_back(U'[');

		bool isFirst = true;

		for (int32 y = 0; y < v.height(); ++y)
		{
			if (isFirst)
			{
				isFirst = false;
			}
			else
			{
				formatData.string.append(U",\n ");
			}

			Formatter(formatData, std::span<const Type>(v[y], v[y] + v.width()));
		}

		formatData.string.push_back(U']');
	}
}
