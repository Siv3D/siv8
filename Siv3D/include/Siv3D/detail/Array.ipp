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
# include <memory>

namespace s3d
{
	namespace detail
	{
		[[noreturn]]
		void ThrowArrayEraseAtIndexOutOfRange();

		[[noreturn]]
		void ThrowArrayEraseAtUnstableIndexOutOfRange();

		[[noreturn]]
		void ThrowArrayWithoutAtIndexOutOfRange();

		[[noreturn]]
		void ThrowArraySliceIndexOutOfRange();

		[[noreturn]]
		void ThrowArrayChoiceOutOfRange();

		[[noreturn]]
		void ThrowArrayValuesAtIndexOutOfRange();

		[[noreturn]]
		void ThrowArrayRotateMiddleOutOfRange();

		// Shifting must preserve the effects of constructing the retained elements with their allocator.
		template <class Type, class Allocator>
		inline constexpr bool ArrayCanShiftInPlace = (std::same_as<Allocator, std::allocator<Type>>
			&& std::is_trivially_copyable_v<Type> && std::is_trivially_move_constructible_v<Type>
			&& std::is_trivially_move_assignable_v<Type>);

		// Moving a default-deleter unique_ptr transfers the same owned pointer in either path.
		template <class Type>
		inline constexpr bool ArrayCanShiftInPlace<std::unique_ptr<Type>, std::allocator<std::unique_ptr<Type>>> =
			(std::is_pointer_v<typename std::unique_ptr<Type>::pointer>
				&& std::is_trivially_move_constructible_v<std::default_delete<Type>>
				&& std::is_trivially_move_assignable_v<std::default_delete<Type>>);

		template <class Type, class Allocator>
		[[nodiscard]]
		constexpr auto ArrayMoveOrCopyBegin(std::vector<Type, Allocator>& source) noexcept
		{
			if constexpr (std::is_move_constructible_v<Type> || (not std::is_copy_constructible_v<Type>))
			{
				return std::make_move_iterator(source.begin());
			}
			else
			{
				return source.cbegin();
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const container_type& other)
		: m_container(other) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(container_type&& other) noexcept
		: m_container(std::move(other)) {}

	template<class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const Allocator& alloc) noexcept
		: m_container(alloc) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const size_type count, const value_type& value, const Allocator& alloc)
		: m_container(count, value, alloc) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const size_type count, const Allocator& alloc)
		: m_container(count, alloc) {}

	template <class Type, class Allocator>
	template <std::input_iterator Iterator>
	constexpr Array<Type, Allocator>::Array(Iterator first, Iterator last, const Allocator& alloc)
		: m_container(first, last, alloc) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const Array& other, const Allocator& alloc)
		: m_container(other.m_container, alloc) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(Array&& other, const Allocator& alloc)
		noexcept(std::allocator_traits<Allocator>::is_always_equal::value)
		: m_container(std::move(other.m_container), alloc) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const container_type& other, const Allocator& alloc)
		: m_container(other, alloc) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(container_type&& other, const Allocator& alloc)
		noexcept(std::allocator_traits<Allocator>::is_always_equal::value)
		: m_container(std::move(other), alloc) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const HasAsArray auto& a)
		requires detail::AsArrayOf<decltype(a), Array>
		: Array{ a.asArray() } {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(HasAsArray auto&& a)
		requires detail::AsArrayOf<decltype(a), Array>
		: Array{ std::forward<decltype(a)>(a).asArray() } {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const std::initializer_list<value_type> list, const Allocator& alloc)
		: m_container(list, alloc) {}

	template <class Type, class Allocator>
	template <Concept::ContainerCompatibleRange<Type> Range>
	constexpr Array<Type, Allocator>::Array(std::from_range_t, Range&& range, const Allocator& alloc)
		: m_container(std::from_range, std::forward<Range>(range), alloc) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const size_type size, Arg::generator_<FunctionRef<value_type()>> generator, const Allocator& alloc)
		: Array(Generate(size, *generator, alloc)) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const size_type size, Arg::generator_<FunctionRef<value_type(size_t)>> generator, const Allocator& alloc)
		: Array(IndexedGenerate(size, *generator, alloc)) {}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::Array(const Arg::reserve_<size_type> size, const Allocator& alloc)
		: m_container(alloc)
	{
		m_container.reserve(*size);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::operator =(const container_type& other)
	{
		m_container = other;
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::operator =(container_type&& other)
		noexcept(std::allocator_traits<Allocator>::propagate_on_container_move_assignment::value || std::allocator_traits<Allocator>::is_always_equal::value)
	{
		m_container = std::move(other);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::operator =(const HasAsArray auto& a)
		requires detail::AsArrayOf<decltype(a), Array>
	{
		*this = a.asArray();
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::operator =(HasAsArray auto&& a)
		requires detail::AsArrayOf<decltype(a), Array>
	{
		*this = std::forward<decltype(a)>(a).asArray();
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::operator =(const std::initializer_list<value_type> list)
	{
		m_container = list;
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	assign
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::assign(const size_type count, const value_type& value)
	{
		m_container.assign(count, value);
	}

	template <class Type, class Allocator>
	template <std::input_iterator Iterator>
	constexpr void Array<Type, Allocator>::assign(Iterator first, Iterator last)
	{
		m_container.assign(first, last);
	}

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::assign(const std::initializer_list<value_type> list)
	{
		m_container.assign(list);
	}

	////////////////////////////////////////////////////////////////
	//
	//	assign_range
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <Concept::ContainerCompatibleRange<Type> Range>
	constexpr void Array<Type, Allocator>::assign_range(Range&& range)
	{
		m_container.assign_range(std::forward<Range>(range));
	}

	////////////////////////////////////////////////////////////////
	//
	//	get_allocator
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::allocator_type Array<Type, Allocator>::get_allocator() const noexcept
	{
		return m_container.get_allocator();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getContainer
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr const typename Array<Type, Allocator>::container_type& Array<Type, Allocator>::getContainer() const& noexcept
	{
		return m_container;
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::container_type Array<Type, Allocator>::getContainer() && noexcept
	{
		return std::move(m_container);
	}

	////////////////////////////////////////////////////////////////
	//
	//	asArray
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class ElementType>
	constexpr Array<ElementType> Array<Type, Allocator>::asArray() const
		requires requires(const value_type& value) { static_cast<ElementType>(value); }
	{
		Array<ElementType> result(Arg::reserve = m_container.size());

		for (const auto& value : m_container)
		{
			result.push_back(static_cast<ElementType>(value));
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	at
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr const typename Array<Type, Allocator>::value_type& Array<Type, Allocator>::at(const size_type index) const&
	{
		return m_container.at(index);
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::value_type& Array<Type, Allocator>::at(const size_type index) &
	{
		return m_container.at(index);
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::value_type Array<Type, Allocator>::at(const size_type index) &&
	{
		return std::move(m_container.at(index));
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator []
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr const typename Array<Type, Allocator>::value_type& Array<Type, Allocator>::operator[](const size_type index) const& noexcept
	{
		return m_container[index];
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::value_type& Array<Type, Allocator>::operator[](const size_type index) & noexcept
	{
		return m_container[index];
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::value_type Array<Type, Allocator>::operator[](const size_type index) &&
		noexcept(std::is_nothrow_move_constructible_v<value_type>)
	{
		return std::move(m_container[index]);
	}

	////////////////////////////////////////////////////////////////
	//
	//	front
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::reference Array<Type, Allocator>::front()& noexcept
	{
		return m_container.front();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_reference Array<Type, Allocator>::front() const& noexcept
	{
		return m_container.front();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::value_type Array<Type, Allocator>::front()&&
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
	constexpr typename Array<Type, Allocator>::reference Array<Type, Allocator>::back()& noexcept
	{
		return m_container.back();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_reference Array<Type, Allocator>::back() const& noexcept
	{
		return m_container.back();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::value_type Array<Type, Allocator>::back() &&
		noexcept(std::is_nothrow_move_constructible_v<value_type>)
	{
		return std::move(m_container.back());
	}

	////////////////////////////////////////////////////////////////
	//
	//	data
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::value_type* Array<Type, Allocator>::data() & noexcept
	{
		return m_container.data();
	}

	template <class Type, class Allocator>
	constexpr const typename Array<Type, Allocator>::value_type* Array<Type, Allocator>::data() const& noexcept
	{
		return m_container.data();
	}

	////////////////////////////////////////////////////////////////
	//
	//	begin, end
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::begin() & noexcept
	{
		return m_container.begin();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::end() & noexcept
	{
		return m_container.end();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_iterator Array<Type, Allocator>::begin() const& noexcept
	{
		return m_container.begin();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_iterator Array<Type, Allocator>::end() const& noexcept
	{
		return m_container.end();
	}

	////////////////////////////////////////////////////////////////
	//
	//	cbegin, cend
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_iterator Array<Type, Allocator>::cbegin() const& noexcept
	{
		return m_container.cbegin();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_iterator Array<Type, Allocator>::cend() const& noexcept
	{
		return m_container.cend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	rbegin, rend
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::reverse_iterator Array<Type, Allocator>::rbegin() & noexcept
	{
		return m_container.rbegin();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::reverse_iterator Array<Type, Allocator>::rend() & noexcept
	{
		return m_container.rend();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_reverse_iterator Array<Type, Allocator>::rbegin() const& noexcept
	{
		return m_container.rbegin();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_reverse_iterator Array<Type, Allocator>::rend() const& noexcept
	{
		return m_container.rend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	crbegin, crend
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_reverse_iterator Array<Type, Allocator>::crbegin() const& noexcept
	{
		return m_container.crbegin();
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::const_reverse_iterator Array<Type, Allocator>::crend() const& noexcept
	{
		return m_container.crend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	empty
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Array<Type, Allocator>::empty() const noexcept
	{
		return m_container.empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Array<Type, Allocator>::isEmpty() const noexcept
	{
		return m_container.empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	indexInBounds
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Array<Type, Allocator>::indexInBounds(const size_type index) const noexcept
	{
		return (index < m_container.size());
	}

	////////////////////////////////////////////////////////////////
	//
	//	explicit operator bool
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>::operator bool() const noexcept
	{
		return (not m_container.empty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr size_t Array<Type, Allocator>::size() const noexcept
	{
		return m_container.size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	ssize
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr isize Array<Type, Allocator>::ssize() const noexcept
	{
		return static_cast<isize>(m_container.size());
	}

	////////////////////////////////////////////////////////////////
	//
	//	size_bytes
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr size_t Array<Type, Allocator>::size_bytes() const noexcept
		requires (Concept::TriviallyCopyable<value_type>)
	{
		return (m_container.size() * sizeof(value_type));
	}

	////////////////////////////////////////////////////////////////
	//
	//	max_size
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr size_t Array<Type, Allocator>::max_size() const noexcept
	{
		return m_container.max_size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	reserve
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::reserve(const size_type n)
	{
		m_container.reserve(n);
	}

	////////////////////////////////////////////////////////////////
	//
	//	capacity
	//
	////////////////////////////////////////////////////////////////

	template<class Type, class Allocator>
	constexpr size_t Array<Type, Allocator>::capacity() const noexcept
	{
		return m_container.capacity();
	}

	////////////////////////////////////////////////////////////////
	//
	//	shrink_to_fit
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::shrink_to_fit()
	{
		m_container.shrink_to_fit();
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::clear() noexcept
	{
		m_container.clear();
	}

	////////////////////////////////////////////////////////////////
	//
	//	release
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::release()
	{
		container_type empty(m_container.get_allocator());
		m_container.swap(empty);
	}

	////////////////////////////////////////////////////////////////
	//
	//	insert
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::insert(const const_iterator pos, const value_type& value) &
	{
		return m_container.insert(pos, value);
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::insert(const const_iterator pos, value_type&& value) &
	{
		return m_container.insert(pos, std::move(value));
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::insert(const const_iterator pos, const size_type count, const value_type& value) &
	{
		return m_container.insert(pos, count, value);
	}

	template <class Type, class Allocator>
	template <std::input_iterator Iterator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::insert(const const_iterator pos, Iterator first, Iterator last) &
	{
		return m_container.insert(pos, first, last);
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::insert(const const_iterator pos, const std::initializer_list<value_type> list) &
	{
		return m_container.insert(pos, list);
	}

	////////////////////////////////////////////////////////////////
	//
	//	insert_range
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <Concept::ContainerCompatibleRange<Type> Range>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::insert_range(const const_iterator pos, Range&& range) &
	{
		return m_container.insert_range(pos, std::forward<Range>(range));
	}

	////////////////////////////////////////////////////////////////
	//
	//	emplace
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class... Args>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::emplace(const const_iterator pos, Args&&... args) &
	{
		return m_container.emplace(pos, std::forward<Args>(args)...);
	}

	////////////////////////////////////////////////////////////////
	//
	//	append_range
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <Concept::ContainerCompatibleRange<Type> Range>
	constexpr void Array<Type, Allocator>::append_range(Range&& range)
	{
		m_container.append_range(std::forward<Range>(range));
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::erase(const_iterator pos) &
	{
		return m_container.erase(pos);
	}

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::erase(const_iterator first, const_iterator last) &
	{
		return m_container.erase(first, last);
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_at
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::erase_at(const size_type index)&
	{
		if (m_container.size() <= index)
		{
			detail::ThrowArrayEraseAtIndexOutOfRange();
		}

		erase(m_container.begin() + index);

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::erase_at(const size_type index)&&
	{
		return std::move(erase_at(index));
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_at_unstable
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::erase_at_unstable(const size_type index)&
	{
		if (m_container.size() <= index)
		{
			detail::ThrowArrayEraseAtUnstableIndexOutOfRange();
		}

		if (const size_type lastIndex = (m_container.size() - 1); 
			index != lastIndex)
		{
			std::ranges::iter_swap((m_container.begin() + index), (m_container.begin() + lastIndex));
		}

		m_container.pop_back();

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::erase_at_unstable(const size_type index)&&
	{
		return std::move(erase_at_unstable(index));
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_all
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::size_type Array<Type, Allocator>::erase_all(const value_type& value)
	{
		return std::erase(m_container, value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_all_unstable
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::size_type Array<Type, Allocator>::erase_all_unstable(const value_type& value)
	{
		size_type count = 0;

		for (size_type i = 0; i < m_container.size();)
		{
			if (m_container[i] == value)
			{
				if (const size_type lastIndex = (m_container.size() - 1);
					i != lastIndex)
				{
					std::ranges::iter_swap((m_container.begin() + i), (m_container.begin() + lastIndex));
				}

				m_container.pop_back();
				++count;
			}
			else
			{
				++i;
			}
		}

		return count;
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_first
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Array<Type, Allocator>::erase_first(const value_type& value)
	{
		if (const auto it = std::ranges::find(m_container, value);
			it != m_container.end())
		{
			m_container.erase(it);
			return true;
		}
		else
		{
			return false;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_first_unstable
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Array<Type, Allocator>::erase_first_unstable(const value_type& value)
	{
		if (const auto it = std::ranges::find(m_container, value);
			it != m_container.end())
		{
			const auto last = (m_container.end() - 1);

			if (it != last)
			{
				std::ranges::iter_swap(it, last);
			}

			m_container.pop_back();

			return true;
		}
		else
		{
			return false;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_all_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr typename Array<Type, Allocator>::size_type Array<Type, Allocator>::erase_all_if(Fty f)
		requires std::predicate<Fty&, const value_type&>
	{
		return std::erase_if(m_container, std::ref(f));
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_all_if_unstable
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr typename Array<Type, Allocator>::size_type Array<Type, Allocator>::erase_all_if_unstable(Fty f)
		requires std::predicate<Fty&, const value_type&>
	{
		size_type count = 0;

		auto pred = detail::PassFunction(std::forward<Fty>(f));

		for (size_type i = 0; i < m_container.size();)
		{
			if (pred(m_container[i]))
			{
				if (const size_type lastIndex = (m_container.size() - 1);
					i != lastIndex)
				{
					std::ranges::iter_swap(m_container.begin() + i, m_container.begin() + lastIndex);
				}

				m_container.pop_back();
				++count;
			}
			else
			{
				++i;
			}
		}

		return count;
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_first_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Array<Type, Allocator>::erase_first_if(Fty f)
		requires std::predicate<Fty&, const value_type&>
	{
		if (const auto it = std::ranges::find_if(m_container, detail::PassFunction(std::forward<Fty>(f)));
			it != m_container.end())
		{
			m_container.erase(it);
			return true;
		}
		else
		{
			return false;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase_first_if_unstable
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Array<Type, Allocator>::erase_first_if_unstable(Fty f)
		requires std::predicate<Fty&, const value_type&>
	{
		if (const auto it = std::ranges::find_if(m_container, detail::PassFunction(std::forward<Fty>(f)));
			it != m_container.end())
		{
			const auto last = (m_container.end() - 1);

			if (it != last)
			{
				std::ranges::iter_swap(it, last);
			}

			m_container.pop_back();

			return true;
		}
		else
		{
			return false;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	push_back
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::push_back(const value_type& value)
	{
		m_container.push_back(value);
	}

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::push_back(value_type&& value)
	{
		m_container.push_back(std::move(value));
	}

	////////////////////////////////////////////////////////////////
	//
	//	emplace_back
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class... Args>
	constexpr typename Array<Type, Allocator>::reference Array<Type, Allocator>::emplace_back(Args&&... args) &
	{
		return m_container.emplace_back(std::forward<Args>(args)...);
	}

	////////////////////////////////////////////////////////////////
	//
	//	pop_back
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::pop_back()
	{
		m_container.pop_back();
	}

	////////////////////////////////////////////////////////////////
	//
	//	resize
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::resize(const size_type count)
	{
		m_container.resize(count);
	}

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::resize(const size_type count, const value_type& value)
	{
		m_container.resize(count, value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::swap(Array& other)
		noexcept(std::allocator_traits<Allocator>::propagate_on_container_swap::value || std::allocator_traits<Allocator>::is_always_equal::value)
	{
		m_container.swap(other.m_container);
	}

	////////////////////////////////////////////////////////////////
	//
	//	push_front
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::push_front(const value_type& value)
	{
		m_container.insert(m_container.begin(), value);
	}

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::push_front(value_type&& value)
	{
		m_container.insert(m_container.begin(), std::move(value));
	}

	////////////////////////////////////////////////////////////////
	//
	//	emplace_front
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class... Args>
	constexpr typename Array<Type, Allocator>::reference Array<Type, Allocator>::emplace_front(Args&&... args) &
	{
		return *m_container.emplace(m_container.begin(), std::forward<Args>(args)...);
	}

	////////////////////////////////////////////////////////////////
	//
	//	pop_front
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::pop_front()
	{
		m_container.erase(m_container.begin());
	}

	////////////////////////////////////////////////////////////////
	//
	//	pop_front_N
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::pop_front_N(const size_type n)
	{
		m_container.erase(m_container.begin(), (m_container.begin() + Min(n, m_container.size())));
	}

	////////////////////////////////////////////////////////////////
	//
	//	pop_back_N
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr void Array<Type, Allocator>::pop_back_N(const size_type n)
	{
		m_container.erase((m_container.end() - Min(n, m_container.size())), m_container.end());
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator <<
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::operator <<(const value_type& value) &
	{
		m_container.push_back(value);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::operator <<(value_type&& value) &
	{
		m_container.push_back(std::move(value));
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::operator <<(const value_type& value) &&
	{
		(*this << value);
		return std::move(*this);
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::operator <<(value_type&& value) &&
	{
		(*this << std::move(value));
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	subspan
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr std::span<typename Array<Type, Allocator>::value_type> Array<Type, Allocator>::subspan(const size_type pos, const size_type count) & noexcept
	{
		return std::span{ m_container }.subspan(pos, count);
	}

	template <class Type, class Allocator>
	constexpr std::span<const typename Array<Type, Allocator>::value_type> Array<Type, Allocator>::subspan(const size_type pos, const size_type count) const& noexcept
	{
		return std::span{ m_container }.subspan(pos, count);
	}

	////////////////////////////////////////////////////////////////
	//
	//	all
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Array<Type, Allocator>::all(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::all_of(m_container, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	any
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Array<Type, Allocator>::any(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::any_of(m_container, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	append
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::append(const Array& other) &
	{
		if (std::addressof(other) == this)
		{
			Array tmp(other, m_container.get_allocator());
			m_container.insert(m_container.end(), tmp.begin(), tmp.end());
		}
		else
		{
			m_container.insert(m_container.end(), other.m_container.begin(), other.m_container.end());
		}

		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::append(Array&& other) &
	{
		if (std::addressof(other) == this)
		{
			return *this;
		}
		else
		{
			m_container.insert(m_container.end(), std::make_move_iterator(other.m_container.begin()), std::make_move_iterator(other.m_container.end()));
		}

		return *this;
	}

	template <class Type, class Allocator>
	template <std::input_iterator Iterator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::append(Iterator first, Iterator last) &
	{
		m_container.insert(m_container.end(), first, last);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::append(std::initializer_list<value_type> list) &
	{
		m_container.insert(m_container.end(), list);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::append(const size_type count, const value_type& value) &
	{
		m_container.insert(m_container.end(), count, value);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::append(const Array& other) &&
	{
		append(other);
		return std::move(*this);
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::append(Array&& other) &&
	{
		append(std::move(other));
		return std::move(*this);
	}

	template <class Type, class Allocator>
	template <std::input_iterator Iterator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::append(Iterator first, Iterator last) &&
	{
		append(first, last);
		return std::move(*this);
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::append(std::initializer_list<value_type> list) &&
	{
		append(list);
		return std::move(*this);
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::append(size_type count, const value_type& value) &&
	{
		append(count, value);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	chunk
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Array<typename Array<Type, Allocator>::value_type, Allocator>> Array<Type, Allocator>::chunk(const size_type n) const&
	{
		Array<Array<value_type, Allocator>> result;

		if (n == 0)
		{
			return result;
		}

		const size_type s = size();
		const size_type chunkCount = ((s / n) + static_cast<size_type>((s % n) != 0));
		result.reserve(chunkCount);

		for (size_type i = 0; i < chunkCount; ++i)
		{
			const size_type index = i * n;
			const size_type len = (((s - index) < n) ? (s - index) : n); // 最後だけ短く
			result.push_back(slice(index, len));
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Array<typename Array<Type, Allocator>::value_type, Allocator>> Array<Type, Allocator>::chunk(const size_type n) &&
	{
		Array<Array<value_type, Allocator>> result;

		if (n == 0)
		{
			return result;
		}

		const size_type s = size();
		const size_type chunkCount = ((s / n) + static_cast<size_type>((s % n) != 0));
		result.reserve(chunkCount);

		for (size_type i = 0; i < chunkCount; ++i)
		{
			const size_type index = i * n;
			const size_type len = (((s - index) < n) ? (s - index) : n);
			const auto first = (detail::ArrayMoveOrCopyBegin(m_container) + index);
			result.emplace_back(first, (first + len), m_container.get_allocator());
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	contains
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Array<Type, Allocator>::contains(const value_type& value) const
	{
		return (std::ranges::find(m_container, value) != m_container.end());
	}

	////////////////////////////////////////////////////////////////
	//
	//	contains_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Array<Type, Allocator>::contains_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::any_of(m_container, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	count
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr isize Array<Type, Allocator>::count(const value_type& value) const
	{
		return std::ranges::count(m_container, value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	count_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr isize Array<Type, Allocator>::count_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::count_if(m_container, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	drop
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::drop(size_type n) const&
	{
		return Array((m_container.begin() + Min(n, size())), m_container.end(), m_container.get_allocator());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::drop(size_type n) &&
	{
		m_container.erase(m_container.begin(), (m_container.begin() + Min(n, size())));
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drop_while
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::drop_while(Fty f) const&
		requires std::predicate<Fty&, const value_type&>
	{
		const auto first = std::find_if_not(m_container.begin(), m_container.end(), detail::PassFunction(std::forward<Fty>(f)));
		return Array(first, m_container.end(), m_container.get_allocator());
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::drop_while(Fty f) &&
		requires std::predicate<Fty&, const value_type&>
	{
		const auto first = std::find_if_not(m_container.begin(), m_container.end(), detail::PassFunction(std::forward<Fty>(f)));
		m_container.erase(m_container.begin(), first);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	each
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Array<Type, Allocator>::each(Fty f)
		requires std::invocable<Fty&, value_type&>
	{
		std::ranges::for_each(m_container, detail::PassFunction(std::forward<Fty>(f)));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Array<Type, Allocator>::each(Fty f) const
		requires std::invocable<Fty&, const value_type&>
	{
		std::ranges::for_each(m_container, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	each_index
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Array<Type, Allocator>::each_index(Fty f)
		requires std::invocable<Fty&, size_t, value_type&>
	{
		for (size_t i = 0; auto& elem : m_container)
		{
			std::invoke(f, i++, elem);
		}
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Array<Type, Allocator>::each_index(Fty f) const
		requires std::invocable<Fty&, size_t, const value_type&>
	{
		for (size_t i = 0; const auto& elem : m_container)
		{
			std::invoke(f, i++, elem);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	each_sindex
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Array<Type, Allocator>::each_sindex(Fty f)
		requires std::invocable<Fty&, isize, value_type&>
	{
		for (isize i = 0; auto& elem : m_container)
		{
			std::invoke(f, i++, elem);
		}
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Array<Type, Allocator>::each_sindex(Fty f) const
		requires std::invocable<Fty&, isize, const value_type&>
	{
		for (isize i = 0; const auto& elem : m_container)
		{
			std::invoke(f, i++, elem);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	fetch
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class U>
	constexpr typename Array<Type, Allocator>::value_type Array<Type, Allocator>::fetch(const size_type index, U&& defaultValue) const
		noexcept(std::is_nothrow_constructible_v<value_type, U> && std::is_nothrow_copy_constructible_v<value_type>)
		requires std::constructible_from<value_type, U>
	{
		if (m_container.size() <= index)
		{
			return value_type(std::forward<U>(defaultValue));
		}

		return m_container[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	find_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr typename Array<Type, Allocator>::value_type* Array<Type, Allocator>::find_if(Fty f) &
		requires std::predicate<Fty&, const value_type&>
	{
		const auto it = std::ranges::find_if(m_container, detail::PassFunction(std::forward<Fty>(f)));
		return (it == m_container.end()) ? nullptr : std::addressof(*it);
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr const typename Array<Type, Allocator>::value_type* Array<Type, Allocator>::find_if(Fty f) const&
		requires std::predicate<Fty&, const value_type&>
	{
		const auto it = std::ranges::find_if(m_container, detail::PassFunction(std::forward<Fty>(f)));
		return (it == m_container.end()) ? nullptr : std::addressof(*it);
	}

	////////////////////////////////////////////////////////////////
	//
	//	fill
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::fill(const value_type& value) &
	{
		std::ranges::fill(m_container, value);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::fill(const value_type& value) &&
	{
		fill(value);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	filter
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::filter(Fty f) const&
		requires std::predicate<Fty&, const value_type&>
	{
		Array result(m_container.get_allocator());
		result.reserve(m_container.size());

		for (const auto& value : m_container)
		{
			if (std::invoke(f, value))
			{
				result.push_back(value);
			}
		}

		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::filter(Fty f) &&
		requires std::predicate<Fty&, const value_type&>
	{
		std::erase_if(m_container, [&f](const value_type& value) { return (not std::invoke(f, value)); });
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	flatten
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::flatten() const&
		requires ArrayLike<value_type>
	{
		using element_type = typename value_type::value_type;

		Array<element_type> result;
		{
			size_type total = 0;

			for (const auto& inner : m_container)
			{
				total += inner.size();
			}

			result.reserve(total);
		}

		for (const auto& inner : m_container)
		{
			result.append(inner.begin(), inner.end());
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::flatten() &&
		requires ArrayLike<value_type>
	{
		using element_type = typename value_type::value_type;

		Array<element_type> result;
		size_type total = 0;
		for (const auto& inner : m_container)
		{
			total += inner.size();
		}
		result.reserve(total);

		for (auto&& inner : m_container)
		{
			result.append(std::make_move_iterator(inner.begin()), std::make_move_iterator(inner.end()));
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	fold_left
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class R, class Fty>
	constexpr auto Array<Type, Allocator>::fold_left(R init, Fty f) const
	{
		return std::ranges::fold_left(m_container, std::move(init), detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	get_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr typename Array<Type, Allocator>::value_type* Array<Type, Allocator>::get_if(size_type index) & noexcept
	{
		return (index < size()) ? std::addressof(m_container[index]) : nullptr;
	}

	template <class Type, class Allocator>
	constexpr const typename Array<Type, Allocator>::value_type* Array<Type, Allocator>::get_if(size_type index) const& noexcept
	{
		return (index < size()) ? std::addressof(m_container[index]) : nullptr;
	}

	////////////////////////////////////////////////////////////////
	//
	//	head_span
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr std::span<typename Array<Type, Allocator>::value_type> Array<Type, Allocator>::head_span(const size_type n) & noexcept
	{
		const auto k = Min(n, m_container.size());
		return std::span<value_type>{ m_container }.first(k);
	}

	template <class Type, class Allocator>
	constexpr std::span<const typename Array<Type, Allocator>::value_type> Array<Type, Allocator>::head_span(const size_type n) const& noexcept
	{
		const auto k = Min(n, m_container.size());
		return std::span<const value_type>{ m_container }.first(k);
	}

	////////////////////////////////////////////////////////////////
	//
	//	head_view
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::head_view(const size_type n) & noexcept
	{
		return std::views::take(m_container, n);
	}

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::head_view(const size_type n) const & noexcept
	{
		return std::views::take(m_container, n);
	}

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::head_view(const size_type n) && noexcept
	{
		return std::views::take(std::move(*this), n);
	}

	////////////////////////////////////////////////////////////////
	//
	//	in_groups
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Array<typename Array<Type, Allocator>::value_type, Allocator>> Array<Type, Allocator>::in_groups(const size_type group) const&
	{
		Array<Array<value_type, Allocator>> result;

		if (group == 0)
		{
			return result;
		}

		const size_type s = size();
		if (s == 0)
		{
			return result;
		}

		const size_type g = ((group < s) ? group : s); // 空グループを作らない
		result.reserve(g);

		const size_type div = s / g;
		const size_type mod = s % g;

		size_type index = 0;
		for (size_type i = 0; i < g; ++i)
		{
			const size_type length = div + (i < mod ? 1 : 0);
			result.emplace_back(slice(index, length));
			index += length;
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Array<typename Array<Type, Allocator>::value_type, Allocator>> Array<Type, Allocator>::in_groups(const size_type group) &&
	{
		Array<Array<value_type, Allocator>> result;

		if ((group == 0) || empty())
		{
			return result;
		}

		const size_type s = size();
		const size_type g = ((group < s) ? group : s);
		result.reserve(g);

		const size_type div = s / g;
		const size_type mod = s % g;

		size_type index = 0;
		for (size_type i = 0; i < g; ++i)
		{
			const size_type length = div + (i < mod ? 1 : 0);
			const auto first = (detail::ArrayMoveOrCopyBegin(m_container) + index);
			result.emplace_back(first, (first + length), m_container.get_allocator());
			index += length;
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	indexOf
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Optional<size_t> Array<Type, Allocator>::indexOf(const value_type& value) const
		noexcept(noexcept(std::declval<const value_type&>() == std::declval<const value_type&>()))
	{
		if (const auto it = std::ranges::find(m_container, value); 
			it != m_container.end())
		{
			return std::ranges::distance(m_container.begin(), it);
		}
		else
		{
			return s3d::none;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	indexOf_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Optional<size_t> Array<Type, Allocator>::indexOf_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		const auto it = std::ranges::find_if(m_container, detail::PassFunction(std::forward<Fty>(f)));
		if (it == m_container.end())
		{
			return s3d::none;
		}
		return static_cast<size_t>(it - m_container.begin());
	}

	////////////////////////////////////////////////////////////////
	//
	//	isSorted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr bool Array<Type, Allocator>::isSorted() const
		requires Concept::LessThanComparable<value_type>
	{
		return std::ranges::is_sorted(m_container, [](const value_type& a, const value_type& b) { return (a < b); });
	}

	////////////////////////////////////////////////////////////////
	//
	//	join
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	String Array<Type, Allocator>::join(const StringView sep) const
		requires Concept::Formattable<value_type>
	{
		return join(sep, U"", U"");
	}

	template <class Type, class Allocator>
	String Array<Type, Allocator>::join(const StringView sep, const StringView begin, const StringView end) const
		requires Concept::Formattable<value_type>
	{
		const size_t n = m_container.size();
		const size_t sepCount = (n > 1 ? (n - 1) : 0);

		FormatData formatData;
		formatData.string.reserve(begin.size() + end.size() + (sep.size() * sepCount));
		formatData.string.append(begin);

		auto it = m_container.begin();
		const auto itEnd = m_container.end();

		if (it != itEnd)
		{
			Formatter(formatData, *it);
			++it;

			for (; it != itEnd; ++it)
			{
				formatData.string.append(sep);
				Formatter(formatData, *it);
			}
		}

		formatData.string.append(end);
		return formatData.string;
	}

	////////////////////////////////////////////////////////////////
	//
	//	map
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr auto Array<Type, Allocator>::map(Fty f) const
		requires detail::ArrayMapFunction<Fty, value_type>
	{
		using result_value_type = std::decay_t<std::invoke_result_t<Fty&, const value_type&>>;

		Array<result_value_type> result(Arg::reserve = m_container.size());

		for (const auto& value : m_container)
		{
			result.push_back(std::invoke(f, value));
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	none
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr bool Array<Type, Allocator>::none(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::none_of(m_container, detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	partition
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::partition(Fty f) &
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::partition(m_container, detail::PassFunction(std::forward<Fty>(f))).begin();
	}

	////////////////////////////////////////////////////////////////
	//
	//	replace, replaced
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::replace(const value_type& oldValue, const value_type& newValue)&
	{
		std::ranges::replace(m_container, oldValue, newValue);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::replace(const value_type& oldValue, const value_type& newValue)&&
	{
		return std::move(replace(oldValue, newValue));
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::replaced(const value_type& oldValue, const value_type& newValue) const&
	{
		Array result(m_container.get_allocator());
		result.reserve(m_container.size());

		for (const auto& v : m_container)
		{
			result.push_back((v == oldValue) ? newValue : v);
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::replaced(const value_type& oldValue, const value_type& newValue)&&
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
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::replace_if(Fty f, const value_type& newValue)&
		requires std::predicate<Fty&, const value_type&>
	{
		for (auto& v : m_container)
		{
			if (std::invoke(f, v))
			{
				v = newValue;
			}
		}

		return *this;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::replace_if(Fty f, const value_type& newValue) &&
		requires std::predicate<Fty&, const value_type&>
	{
		return std::move(replace_if(std::forward<Fty>(f), newValue));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::replaced_if(Fty f, const value_type& newValue) const&
		requires std::predicate<Fty&, const value_type&>
	{
		Array result(m_container.get_allocator());
		result.reserve(m_container.size());

		for (const auto& v : m_container)
		{
			result.push_back(std::invoke(f, v) ? newValue : v);
		}

		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::replaced_if(Fty f, const value_type& newValue) &&
		requires std::predicate<Fty&, const value_type&>
	{
		return std::move(replace_if(std::forward<Fty>(f), newValue));
	}

	////////////////////////////////////////////////////////////////
	//
	//	reverse, reversed
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::reverse()&
	{
		std::ranges::reverse(m_container);
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::reverse()&&
	{
		return std::move(reverse());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::reversed() const&
	{
		return Array(m_container.rbegin(), m_container.rend(), m_container.get_allocator());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::reversed()&&
	{
		std::ranges::reverse(m_container);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	reverse_each
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Array<Type, Allocator>::reverse_each(Fty f)
		requires std::invocable<Fty&, value_type&>
	{
		std::ranges::for_each(m_container.rbegin(), m_container.rend(), detail::PassFunction(std::forward<Fty>(f)));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr void Array<Type, Allocator>::reverse_each(Fty f) const
		requires std::invocable<Fty&, const value_type&>
	{
		std::ranges::for_each(m_container.rbegin(), m_container.rend(), detail::PassFunction(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	reverse_view
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::reverse_view() &
	{
		return std::views::reverse(m_container);
	}

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::reverse_view() const &
	{
		return std::views::reverse(m_container);
	}

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::reverse_view() &&
	{
		return std::views::reverse(std::move(*this));
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotate, rotated
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::rotate(const size_type middle)&
	{
		if (m_container.size() < middle)
		{
			detail::ThrowArrayRotateMiddleOutOfRange();
		}

		std::rotate(m_container.begin(), (m_container.begin() + middle), m_container.end());
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::rotate(const size_type middle)&&
	{
		return std::move(rotate(middle));
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::rotated(const size_type middle) const&
	{
		if (m_container.size() < middle)
		{
			detail::ThrowArrayRotateMiddleOutOfRange();
		}

		Array result(m_container.get_allocator());
		result.reserve(m_container.size());

		result.insert(result.end(), (m_container.begin() + middle), m_container.end());

		result.insert(result.end(), m_container.begin(), (m_container.begin() + middle));

		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::rotated(const size_type middle)&&
	{
		return std::move(rotate(middle));
	}

	////////////////////////////////////////////////////////////////
	//
	//	rsort, rsorted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::rsort()&
		requires Concept::LessThanComparable<value_type>
	{
		std::ranges::sort(m_container, [](const Type& a, const Type& b) { return b < a; });
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::rsort() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(rsort());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::rsorted() const&
		requires Concept::LessThanComparable<value_type>
	{
		Array result(*this, m_container.get_allocator());
		result.rsort();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::rsorted() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(rsort());
	}

	////////////////////////////////////////////////////////////////
	//
	//	slice
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::slice(const size_type index, const size_type length) const&
	{
		if (m_container.size() < index)
		{
			detail::ThrowArraySliceIndexOutOfRange();
		}

		const size_type maxLength = (m_container.size() - index);

		if (maxLength < length)
		{
			detail::ThrowArraySliceIndexOutOfRange();
		}

		return Array((m_container.begin() + index), (m_container.begin() + index + length), m_container.get_allocator());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::slice(const size_type index, const size_type length)&&
	{
		if (m_container.size() < index)
		{
			detail::ThrowArraySliceIndexOutOfRange();
		}

		const size_type maxLength = (m_container.size() - index);

		if (maxLength < length)
		{
			detail::ThrowArraySliceIndexOutOfRange();
		}

		if constexpr (detail::ArrayCanShiftInPlace<value_type, Allocator>)
		{
			m_container.erase((m_container.begin() + index + length), m_container.end());
			m_container.erase(m_container.begin(), (m_container.begin() + index));
			return std::move(*this);
		}
		else
		{
			const auto first = (detail::ArrayMoveOrCopyBegin(m_container) + index);
			return Array(first, (first + length), m_container.get_allocator());
		}
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::slice(size_type index) const&
	{
		if (size() < index)
		{
			detail::ThrowArraySliceIndexOutOfRange();
		}
		return slice(index, (size() - index));
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::slice(size_type index) &&
	{
		if (size() < index)
		{
			detail::ThrowArraySliceIndexOutOfRange();
		}
		return std::move(*this).slice(index, (size() - index));
	}

	////////////////////////////////////////////////////////////////
	//
	//	sort, sorted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::sort()&
		requires Concept::LessThanComparable<value_type>
	{
		std::ranges::sort(m_container, [](const value_type& a, const value_type& b) { return (a < b); });
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sort() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(sort());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sorted() const&
		requires Concept::LessThanComparable<value_type>
	{
		Array result(*this, m_container.get_allocator());
		result.sort();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sorted() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(sort());
	}

	////////////////////////////////////////////////////////////////
	//
	//	sort_and_unique, sorted_and_uniqued
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::sort_and_unique() &
		requires Concept::LessThanComparable<value_type> && std::equality_comparable<value_type>
	{
		std::ranges::sort(m_container, [](const value_type& a, const value_type& b) { return (a < b); });
		auto result = std::ranges::unique(m_container);
		m_container.erase(result.begin(), result.end());
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sort_and_unique() &&
		requires Concept::LessThanComparable<value_type> && std::equality_comparable<value_type>
	{
		return std::move(sort_and_unique());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sorted_and_uniqued() const&
		requires Concept::LessThanComparable<value_type> && std::equality_comparable<value_type>
	{
		Array result(*this, m_container.get_allocator());
		result.sort_and_unique();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sorted_and_uniqued() &&
		requires Concept::LessThanComparable<value_type> && std::equality_comparable<value_type>
	{
		return std::move(sort_and_unique());
	}

	////////////////////////////////////////////////////////////////
	//
	//	sort_by, sorted_by
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::sort_by(Fty f)&
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		std::ranges::sort(m_container, detail::PassFunction(std::forward<Fty>(f)));
		return *this;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sort_by(Fty f) &&
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		return std::move(sort_by(std::forward<Fty>(f)));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sorted_by(Fty f) const&
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		Array result(*this, m_container.get_allocator());
		result.sort_by(std::forward<Fty>(f));
		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::sorted_by(Fty f) &&
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		return std::move(sort_by(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	stable_partition
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr typename Array<Type, Allocator>::iterator Array<Type, Allocator>::stable_partition(Fty f) &
		requires std::predicate<Fty&, const value_type&>
	{
		return std::ranges::stable_partition(m_container, detail::PassFunction(std::forward<Fty>(f))).begin();
	}

	////////////////////////////////////////////////////////////////
	//
	//	stable_sort, stable_sorted
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::stable_sort()&
		requires Concept::LessThanComparable<value_type>
	{
		std::ranges::stable_sort(m_container, [](const value_type& a, const value_type& b) { return (a < b); });
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_sort() &&
		requires Concept::LessThanComparable<value_type>
	{
		return std::move(stable_sort());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_sorted() const&
		requires Concept::LessThanComparable<value_type>
	{
		Array result(*this, m_container.get_allocator());
		result.stable_sort();
		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_sorted() &&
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
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::stable_sort_by(Fty f)&
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		std::ranges::stable_sort(m_container, detail::PassFunction(std::forward<Fty>(f)));
		return *this;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_sort_by(Fty f) &&
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		return std::move(stable_sort_by(std::forward<Fty>(f)));
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_sorted_by(Fty f) const&
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		Array result(*this, m_container.get_allocator());
		result.stable_sort_by(std::forward<Fty>(f));
		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::stable_sorted_by(Fty f) &&
		requires std::strict_weak_order<Fty&, const value_type&, const value_type&>
	{
		return std::move(stable_sort_by(std::forward<Fty>(f)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	sum
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class ResultType>
	constexpr auto Array<Type, Allocator>::sum() const
		requires (std::default_initializable<ResultType>&& requires (ResultType& r, const value_type& v) { r += v; })
	{
		ResultType result{};

		for (const auto& elem : m_container)
		{
			result += elem;
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	sumF
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::sumF() const
		requires Concept::FloatingPoint<value_type>
	{
		KahanSummation<Type> sum;

		for (const auto& elem : m_container)
		{
			sum += elem;
		}

		return sum.value();
	}

	////////////////////////////////////////////////////////////////
	//
	//	tail
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::tail(const size_type n) const&
	{
		const auto k = Min(n, m_container.size());
		return Array((m_container.end() - k), m_container.end(), m_container.get_allocator());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::tail(const size_type n) &&
	{
		const auto k = Min(n, m_container.size());
		return std::move(*this).slice((m_container.size() - k), k);
	}

	////////////////////////////////////////////////////////////////
	//
	//	tail_span
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr std::span<typename Array<Type, Allocator>::value_type> Array<Type, Allocator>::tail_span(const size_type n) & noexcept
	{
		const auto k = Min(n, m_container.size());
		return std::span<value_type>{ m_container }.last(k);
	}

	template <class Type, class Allocator>
	constexpr std::span<const typename Array<Type, Allocator>::value_type> Array<Type, Allocator>::tail_span(const size_type n) const& noexcept
	{
		const auto k = Min(n, m_container.size());
		return std::span<const value_type>{ m_container }.last(k);
	}

	////////////////////////////////////////////////////////////////
	//
	//	tail_view
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::tail_view(const size_type n) & noexcept
	{
		const auto dropCount = (n < size()) ? (size() - n) : 0;
		return std::views::drop(m_container, dropCount);
	}

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::tail_view(const size_type n) const& noexcept
	{
		const auto dropCount = (n < size()) ? (size() - n) : 0;
		return std::views::drop(m_container, dropCount);
	}

	template <class Type, class Allocator>
	constexpr auto Array<Type, Allocator>::tail_view(const size_type n) && noexcept
	{
		const auto dropCount = (n < size()) ? (size() - n) : 0;
		return std::views::drop(std::move(*this), dropCount);
	}

	////////////////////////////////////////////////////////////////
	//
	//	take
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::take(const size_type n) const&
	{
		const auto k = Min(n, m_container.size());
		return Array(m_container.begin(), m_container.begin() + k, m_container.get_allocator());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::take(const size_type n)&&
	{
		const auto k = Min(n, m_container.size());
		m_container.erase((m_container.begin() + k), m_container.end());
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	take_while
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::take_while(Fty f) const&
		requires std::predicate<Fty&, const value_type&>
	{
		return Array(m_container.begin(), std::find_if_not(m_container.begin(), m_container.end(), detail::PassFunction(std::forward<Fty>(f))), m_container.get_allocator());
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::take_while(Fty f) &&
		requires std::predicate<Fty&, const value_type&>
	{
		const auto first = std::find_if_not(m_container.begin(), m_container.end(), detail::PassFunction(std::forward<Fty>(f)));
		m_container.erase(first, m_container.end());
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	unique_consecutive, uniqued_consecutive
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator>& Array<Type, Allocator>::unique_consecutive() &
		requires std::equality_comparable<value_type>
	{
		auto result = std::ranges::unique(m_container);
		m_container.erase(result.begin(), result.end());
		return *this;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::unique_consecutive() &&
		requires std::equality_comparable<value_type>
	{
		return std::move(unique_consecutive());
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::uniqued_consecutive() const&
		requires std::equality_comparable<value_type>
	{
		Array result(m_container.get_allocator());
		std::ranges::unique_copy(m_container, std::back_inserter(result));
		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::uniqued_consecutive() &&
		requires std::equality_comparable<value_type>
	{
		return std::move(unique_consecutive());
	}

	////////////////////////////////////////////////////////////////
	//
	//	values_at
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::values_at(const std::initializer_list<size_type> indices) const
	{
		Array result(m_container.get_allocator());
		result.reserve(indices.size());

		for (auto index : indices)
		{
			if (index < m_container.size())
			{
				result.push_back(m_container[index]);
			}
			else
			{
				detail::ThrowArrayValuesAtIndexOutOfRange();
			}
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	without
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::without(const value_type& value) const&
	{
		Array result(m_container.get_allocator());
		result.reserve(m_container.size());

		for (const auto& v : m_container)
		{
			if (v != value)
			{
				result.push_back(v);
			}
		}

		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::without(const value_type& value)&&
	{
		std::erase(m_container, value);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	without_at
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::without_at(const size_type index) const&
	{
		if (m_container.size() <= index)
		{
			detail::ThrowArrayWithoutAtIndexOutOfRange();
		}

		Array result(m_container.get_allocator());
		result.reserve(m_container.size() - 1);
		result.insert(result.end(), m_container.begin(), (m_container.begin() + index));
		result.insert(result.end(), (m_container.begin() + index + 1), m_container.end());

		return result;
	}

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::without_at(const size_type index)&&
	{
		if (m_container.size() <= index)
		{
			detail::ThrowArrayWithoutAtIndexOutOfRange();
		}

		m_container.erase(m_container.begin() + index);
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	without_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::without_if(Fty f) const&
		requires std::predicate<Fty&, const value_type&>
	{
		Array result(m_container.get_allocator());
		result.reserve(m_container.size());

		for (const auto& v : m_container)
		{
			if (not std::invoke(f, v))
			{
				result.push_back(v);
			}
		}

		return result;
	}

	template <class Type, class Allocator>
	template <class Fty>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::without_if(Fty f) &&
		requires std::predicate<Fty&, const value_type&>
	{
		std::erase_if(m_container, std::ref(f));
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator >>
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	constexpr auto Array<Type, Allocator>::operator >>(Fty f) const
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
	//	Generate
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	constexpr Array<Type, Allocator> Array<Type, Allocator>::Generate(const size_type size, FunctionRef<value_type()> generator, const Allocator& alloc)
	{
		Array result(Arg::reserve = size, alloc);

		for (size_type i = 0; i < size; ++i)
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
	constexpr Array<Type, Allocator> Array<Type, Allocator>::IndexedGenerate(const size_type size, FunctionRef<value_type(size_t)> generator, const Allocator& alloc)
	{
		Array result(Arg::reserve = size, alloc);

		for (size_type i = 0; i < size; ++i)
		{
			result.m_container.push_back(generator(i));
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	ToArray
	//
	////////////////////////////////////////////////////////////////

	template <class Range, class Elem>
	constexpr Array<Elem> ToArray(Range&& range)
		requires Concept::ContainerCompatibleRange<Range, Elem>
	{
		return Array<Elem>(std::from_range, std::forward<Range>(range));
	}

}
