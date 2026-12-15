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
# include <sstream>
# include <source_location>
# include "Common.hpp"
# include "Error.hpp"
# include "Unicode.hpp"
# include "ParseBool.hpp"
# include "ParseInt.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Parse
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列から Type 型の値をパースします。
	/// @tparam Type パースする値の型
	/// @param s パースする文字列
	/// @param location 呼び出し元のソースコードの位置
	/// @throw ParseError パースに失敗した場合
	/// @return パースによって得られた値
	template <class Type>
	[[nodiscard]]
	Type Parse(std::string_view s, const std::source_location& location = std::source_location::current());

	/// @brief 文字列から Type 型の値をパースします。
	/// @tparam Type パースする値の型
	/// @param s パースする文字列
	/// @param location 呼び出し元のソースコードの位置
	/// @throw ParseError パースに失敗した場合
	/// @return パースによって得られた値
	template <class Type>
	[[nodiscard]]
	Type Parse(StringView s, const std::source_location& location = std::source_location::current());

	////////////////////////////////////////////////////////////////
	//
	//	ParseOr
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列から Type 型の値をパースします。
	/// @tparam Type パースする値の型
	/// @tparam U パースに失敗した場合に返す値の型
	/// @param s パースする文字列
	/// @param defaultValue パースに失敗した場合に返す値
	/// @return パースによって得られた値。パースに失敗した場合は defaultValue
	template <class Type, class U>
		requires std::is_convertible_v<U, Type>
	[[nodiscard]]
	Type ParseOr(std::string_view s, U&& defaultValue);

	/// @brief 文字列から Type 型の値をパースします。
	/// @tparam Type パースする値の型
	/// @tparam U パースに失敗した場合に返す値の型
	/// @param s パースする文字列
	/// @param defaultValue パースに失敗した場合に返す値
	/// @return パースによって得られた値。パースに失敗した場合は defaultValue
	template <class Type, class U>
		requires std::is_convertible_v<U, Type>
	[[nodiscard]]
	Type ParseOr(StringView s, U&& defaultValue);

	////////////////////////////////////////////////////////////////
	//
	//	ParseOpt
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列から Type 型の値をパースします。
	/// @tparam Type パースする値の型
	/// @param s パースする文字列
	/// @return パースによって得られた値。パースに失敗した場合は none
	template <class Type>
	[[nodiscard]]
	Optional<Type> ParseOpt(std::string_view s) noexcept;

	/// @brief 文字列から Type 型の値をパースします。
	/// @tparam Type パースする値の型
	/// @param s パースする文字列
	/// @return パースによって得られた値。パースに失敗した場合は none
	template <class Type>
	[[nodiscard]]
	Optional<Type> ParseOpt(StringView s) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	ParseResult
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列から Type 型の値をパースします。
	/// @tparam Type パースする値の型
	/// @param s パースする文字列
	/// @return パースによって得られた値。パースに失敗した場合はエラーの原因
	template <class Type>
	[[nodiscard]]
	Result<Type, ParseErrorReason> ParseResult(std::string_view s) noexcept;

	/// @brief 文字列から Type 型の値をパースします。
	/// @tparam Type パースする値の型
	/// @param s パースする文字列
	/// @return パースによって得られた値。パースに失敗した場合はエラーの原因
	template <class Type>
	[[nodiscard]]
	Result<Type, ParseErrorReason> ParseResult(StringView s) noexcept;
}

# include "detail/Parse.ipp"
