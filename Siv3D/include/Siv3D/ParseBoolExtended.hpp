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
	//	ParseBoolExtended
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @param location 呼び出し元のソースコードの位置
	/// @throw ParseError パースに失敗した場合
	/// @return パースによって得られた bool 値
	/// @remark `ParseBool` と異なり、Yes/No, On/Off, 1/0, y/n にも対応します。
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	bool ParseBoolExtended(std::string_view s, const std::source_location& location = std::source_location::current());

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @param location 呼び出し元のソースコードの位置
	/// @throw ParseError パースに失敗した場合
	/// @return パースによって得られた bool 値
	/// @remark `ParseBool` と異なり、Yes/No, On/Off, 1/0, y/n にも対応します。
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	bool ParseBoolExtended(StringView s, const std::source_location& location = std::source_location::current());

	////////////////////////////////////////////////////////////////
	//
	//	ParseBoolExtendedOpt
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @return パースによって得られた bool 値。パースに失敗した場合は none
	/// @remark `ParseBoolOpt` と異なり、Yes/No, On/Off, 1/0, y/n にも対応します。
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	Optional<bool> ParseBoolExtendedOpt(std::string_view s) noexcept;

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @return パースによって得られた bool 値。パースに失敗した場合は none
	/// @remark `ParseBoolOpt` と異なり、Yes/No, On/Off, 1/0, y/n にも対応します。
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	Optional<bool> ParseBoolExtendedOpt(StringView s) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	ParseBoolExtendedResult
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @return パースによって得られた bool 値。パースに失敗した場合はエラーの原因
	/// @remark `ParseBoolResult` と異なり、Yes/No, On/Off, 1/0, y/n にも対応します。
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	Result<bool, ParseErrorReason> ParseBoolExtendedResult(std::string_view s) noexcept;

	/// @brief 文字列を bool 値にパースします。
	/// @param s パースする文字列
	/// @return パースによって得られた bool 値。パースに失敗した場合はエラーの原因
	/// @remark `ParseBoolResult` と異なり、Yes/No, On/Off, 1/0, y/n にも対応します。
	/// @remark 小文字と大文字は問いません。
	[[nodiscard]]
	Result<bool, ParseErrorReason> ParseBoolExtendedResult(StringView s) noexcept;
}
