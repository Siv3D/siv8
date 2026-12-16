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
		[[noreturn]]
		void ThrowJSONGetError(const char* type, std::string_view s);
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
		requires std::constructible_from<JSON::json_base, Type>
	JSON::JSON(Type&& value)
		: m_json(std::forward<Type>(value)) {}

	template <std::input_iterator Iterator>
	JSON::JSON(Iterator first, Iterator last)
		: m_json(std::in_place_type<json_base>, typename json_base::array_t(first, last)) {}

	inline JSON::JSON(std::reference_wrapper<json_base> json)
		: m_json(json) {}

	inline JSON::JSON(std::reference_wrapper<const json_base> json)
		: m_json(json) {}

	////////////////////////////////////////////////////////////////
	//
	//	load
	//
	////////////////////////////////////////////////////////////////

	template <ReaderObject Reader>
	bool JSON::load(Reader&& reader, const AllowExceptions allowExceptions)
	{
		Reader owned(std::move(reader));
		return load(owned, allowExceptions);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator = 
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
		requires (not std::same_as<std::remove_cvref_t<Type>, JSON>)
	JSON& JSON::operator =(Type&& value)
	{
		getRef() = std::forward<Type>(value);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	get
	//
	////////////////////////////////////////////////////////////////

	/// @brief 値を Type 型として取得します。
	/// @tparam Type 値の型
	/// @return 値
	/// @throw Error JSON の値を Type 型に変換できない場合
	template <class Type>
	Type JSON::get() const
	{
		return FromJSON<Type>(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getOr
	//
	////////////////////////////////////////////////////////////////

	/// @brief 値を Type 型として取得します。取得できなかった場合は defaultValue を返します。
	/// @tparam Type 値の型
	/// @tparam U 取得できなかった場合に返す値の型
	/// @param defaultValue 取得できなかった場合に返す値
	/// @return 値
	template <class Type, class U>
	Type JSON::getOr(U&& defaultValue) const
	{
		return FromJSONOpt<Type>(*this).value_or(std::forward<U>(defaultValue));
	}

	////////////////////////////////////////////////////////////////
	//
	//	getOpt
	//
	////////////////////////////////////////////////////////////////

	/// @brief 値を Type 型として取得します。
	/// @tparam Type 値の型
	/// @return 値。取得できなかった場合は none
	template <class Type>
	Optional<Type> JSON::getOpt() const
	{
		return FromJSONOpt<Type>(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	JSON::BasicArrayView
	//
	////////////////////////////////////////////////////////////////

	template <bool Const>
	auto JSON::BasicArrayView<Const>::begin() const noexcept -> iterator
	{
		return iterator{ m_array->data() };
	}

	template <bool Const>
	auto JSON::BasicArrayView<Const>::end() const noexcept -> iterator
	{
		return iterator{ (m_array->data() + m_array->size()) };
	}

	template <bool Const>
	size_t JSON::BasicArrayView<Const>::size() const noexcept
	{
		return m_array->size();
	}

	template <bool Const>
	bool JSON::BasicArrayView<Const>::isEmpty() const noexcept
	{
		return m_array->empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	Load
	//
	////////////////////////////////////////////////////////////////

	template <ReaderObject Reader>
	JSON JSON::Load(Reader&& reader, const AllowExceptions allowExceptions)
	{
		Reader owned(std::move(reader));
		return Load(owned, allowExceptions);
	}

	////////////////////////////////////////////////////////////////
	//
	//	ToJSON
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
		requires std::constructible_from<JSON::json_base, Type>
	JSON ToJSON(Type&& value)
	{
		return JSON(std::forward<Type>(value));
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromJSON
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
	Type FromJSON(const JSON& json)
	{
		try
		{
			return json.base().template get<Type>();
		}
		catch (const JSON::json_base::exception&)
		{
			detail::ThrowJSONGetError(typeid(Type).name(), json.base().dump(-1, ' ', false, JSON::json_base::error_handler_t::replace));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromJSONOr
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
		requires (not std::is_reference_v<Type>)
	Type FromJSONOr(const JSON& json, Type&& defaultValue)
	{
		return json.getOr<Type>(std::forward<Type>(defaultValue));
	}

	template <class Type>
	Type FromJSONOr(const JSON& json, const Type& defaultValue)
	{
		return json.getOr<Type>(defaultValue);
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromJSONOpt
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
	Optional<Type> FromJSONOpt(const JSON& json)
	{
		try
		{
			return json.base().template get<Type>();
		}
		catch (const JSON::json_base::exception&)
		{
			return none;
		}
	}
}

