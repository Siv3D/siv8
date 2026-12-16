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
# include <source_location>
# include "Common.hpp"
# include "ParseErrorReason.hpp"
# include "Optional.hpp"
# include "Result.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ParseBool
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @param location 呼び出し元のソースコードの位置
	/// @throw ParseError パースに失敗した場合
	/// @return パースによって得られた bool 値
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	bool ParseBool(std::string_view s, const std::source_location& location = std::source_location::current());

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @param location 呼び出し元のソースコードの位置
	/// @throw ParseError パースに失敗した場合
	/// @return パースによって得られた bool 値
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	bool ParseBool(StringView s, const std::source_location& location = std::source_location::current());

	////////////////////////////////////////////////////////////////
	//
	//	ParseBoolOpt
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @return パースによって得られた bool 値。パースに失敗した場合は none
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	Optional<bool> ParseBoolOpt(std::string_view s) noexcept;

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @return パースによって得られた bool 値。パースに失敗した場合は none
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	Optional<bool> ParseBoolOpt(StringView s) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	ParseBoolResult
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @return パースによって得られた bool 値。パースに失敗した場合はエラーの原因
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	Result<bool, ParseErrorReason> ParseBoolResult(std::string_view s) noexcept;

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @return パースによって得られた bool 値。パースに失敗した場合はエラーの原因
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	Result<bool, ParseErrorReason> ParseBoolResult(StringView s) noexcept;
}
