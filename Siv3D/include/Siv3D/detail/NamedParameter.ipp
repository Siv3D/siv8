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
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <class Tag, class Type>
	constexpr NamedParameter<Tag, Type>::NamedParameter(const Type& value) noexcept(std::is_nothrow_copy_constructible_v<Type>)
		requires std::is_copy_constructible_v<Type>
		: m_value(value) {}

	template <class Tag, class Type>
	constexpr NamedParameter<Tag, Type>::NamedParameter(Type&& value) noexcept(std::is_nothrow_move_constructible_v<Type>)
		requires std::is_move_constructible_v<Type>
		: m_value(std::move(value)) {}

	template <class Tag, class Type>
	template <class U>
		requires (not std::same_as<Type, U> && std::convertible_to<const U&, Type>)
	constexpr NamedParameter<Tag, Type>::NamedParameter(const NamedParameter<Tag, U>& other)
		: m_value(static_cast<Type>(other.m_value)) {}

	template <class Tag, class Type>
	template <class U>
		requires (not std::same_as<Type, U> && std::convertible_to<U&, Type>)
	constexpr NamedParameter<Tag, Type>::NamedParameter(NamedParameter<Tag, U>& other)
		: m_value(static_cast<Type>(other.m_value)) {}

	template <class Tag, class Type>
	template <class U>
		requires (not std::same_as<Type, U> && std::convertible_to<U&&, Type>)
	constexpr NamedParameter<Tag, Type>::NamedParameter(NamedParameter<Tag, U>&& other)
		: m_value(static_cast<Type>(std::move(other.m_value))) {}

	template <class Tag, class Type>
	template <class... Args>
		requires (not std::same_as<Type, detail::NamedArgs<Args...>> && std::constructible_from<Type, const Args&...>)
	constexpr NamedParameter<Tag, Type>::NamedParameter(const NamedParameter<Tag, detail::NamedArgs<Args...>>& other)
		: m_value(other.m_value.template make<Type>()) {}

	template <class Tag, class Type>
	template <class... Args>
		requires (not std::same_as<Type, detail::NamedArgs<Args...>> && std::constructible_from<Type, Args&...>)
	constexpr NamedParameter<Tag, Type>::NamedParameter(NamedParameter<Tag, detail::NamedArgs<Args...>>& other)
		: m_value(other.m_value.template make<Type>()) {}

	template <class Tag, class Type>
	template <class... Args>
		requires (not std::same_as<Type, detail::NamedArgs<Args...>> && std::constructible_from<Type, Args&&...>)
	constexpr NamedParameter<Tag, Type>::NamedParameter(NamedParameter<Tag, detail::NamedArgs<Args...>>&& other)
		: m_value(std::move(other.m_value).template make<Type>()) {}

	template <class Tag, class Type>
	template <class... Args>
	constexpr NamedParameter<Tag, Type>::NamedParameter(std::in_place_t, Args&&... args)
		: m_value(std::in_place, std::forward<Args>(args)...) {}

	////////////////////////////////////////////////////////////////
	//
	//	operator ->, operator *, value
	//
	////////////////////////////////////////////////////////////////

	template <class Tag, class Type>
	constexpr const Type* NamedParameter<Tag, Type>::operator ->() const& noexcept
	{
		return std::addressof(m_value);
	}

	template <class Tag, class Type>
	constexpr const Type& NamedParameter<Tag, Type>::operator *() const& noexcept
	{
		return value();
	}

	template <class Tag, class Type>
	constexpr Type NamedParameter<Tag, Type>::operator *() && noexcept(std::is_nothrow_move_constructible_v<Type>)
		requires std::is_move_constructible_v<Type>
	{
		return std::move(*this).value();
	}

	template <class Tag, class Type>
	constexpr const Type& NamedParameter<Tag, Type>::value() const& noexcept
	{
		return m_value;
	}

	template <class Tag, class Type>
	constexpr Type NamedParameter<Tag, Type>::value() && noexcept(std::is_nothrow_move_constructible_v<Type>)
		requires std::is_move_constructible_v<Type>
	{
		return std::move(m_value);
	}

	////////////////////////////////////////////////////////////////
	//
	//	NamedParameterHelper
	//
	////////////////////////////////////////////////////////////////

	template <class Tag>
	template <class Type>
		requires std::constructible_from<std::decay_t<Type>, Type>
	constexpr NamedParameterHelper<Tag>::named_argument_type<std::decay_t<Type>> NamedParameterHelper<Tag>::operator =(Type&& value) const
	{
		return{ std::forward<Type>(value) };
	}

	template <class Tag>
	template <class... Args>
		requires (std::constructible_from<std::decay_t<Args>, Args> && ...)
	constexpr NamedParameterHelper<Tag>::named_argument_type<detail::NamedArgs<std::decay_t<Args>...>> NamedParameterHelper<Tag>::operator ()(Args&&... args) const
	{
		return{ std::in_place, std::forward<Args>(args)... };
	}
}
