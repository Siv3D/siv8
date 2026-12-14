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
	//	ParseInt
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列をパースして整数値を返します。
	/// @tparam Int `int8`～`int64` または `uint8`～`uint64`
	/// @param s パースする文字列
	/// @param radix 基数（2～36、または自動判定の 0）
	/// @param location 呼び出し元のソースコードの位置
	/// @return パースした整数値
	/// @throw ParseError パースに失敗した場合
	/// @anchor parse_int_syntax
	/// @par 整数の書式
	/// 前後の空白を除き、符号（省略可）と ASCII の数字・英字からなる整数全体を読み取ります。
	/// 英字の大文字と小文字は区別しません。符号なし型では `-0` を含めて負号を受け付けません。
	/// 基数 0 では、符号の後の `0x` または `0X` で 16 進数、先頭の `0` で 8 進数、それ以外で 10 進数と判定します。
	/// 基数 16 でも接頭辞 `0x` または `0X` を使用できます。
	/// 例えば、`ParseInt<int32>(U"010")` は 10、`ParseInt<int32>(U"010", 0)` は 8 を返します。
	template <Concept::Integral Int>
	[[nodiscard]]
	Int ParseInt(std::string_view s, int32 radix = 10, const std::source_location& location = std::source_location::current());

	/// @brief 文字列をパースして整数値を返します。
	/// @tparam Int `int8`～`int64` または `uint8`～`uint64`
	/// @param s パースする文字列
	/// @param radix 基数（2～36、または自動判定の 0）
	/// @param location 呼び出し元のソースコードの位置
	/// @return パースした整数値
	/// @throw ParseError パースに失敗した場合
	/// @see @ref parse_int_syntax "整数の書式"
	template <Concept::Integral Int>
	[[nodiscard]]
	Int ParseInt(StringView s, int32 radix = 10, const std::source_location& location = std::source_location::current());

	////////////////////////////////////////////////////////////////
	//
	//	ParseIntOpt
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列をパースして整数値を返します。
	/// @tparam Int `int8`～`int64` または `uint8`～`uint64`
	/// @param s パースする文字列
	/// @param radix 基数（2～36、または自動判定の 0）
	/// @return パースした整数値。パースに失敗した場合は none
	/// @see @ref parse_int_syntax "整数の書式"
	template <Concept::Integral Int>
	[[nodiscard]]
	Optional<Int> ParseIntOpt(std::string_view s, int32 radix = 10) noexcept;

	/// @brief 文字列をパースして整数値を返します。
	/// @tparam Int `int8`～`int64` または `uint8`～`uint64`
	/// @param s パースする文字列
	/// @param radix 基数（2～36、または自動判定の 0）
	/// @return パースした整数値。パースに失敗した場合は none
	/// @see @ref parse_int_syntax "整数の書式"
	template <Concept::Integral Int>
	[[nodiscard]]
	Optional<Int> ParseIntOpt(StringView s, int32 radix = 10) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	ParseIntResult
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列をパースして整数値を返します。
	/// @tparam Int `int8`～`int64` または `uint8`～`uint64`
	/// @param s パースする文字列
	/// @param radix 基数（2～36、または自動判定の 0）
	/// @return パースした整数値。パースに失敗した場合はエラーの原因
	/// @see @ref parse_int_syntax "整数の書式"
	template <Concept::Integral Int>
	[[nodiscard]]
	Result<Int, ParseErrorReason> ParseIntResult(std::string_view s, int32 radix = 10) noexcept;

	/// @brief 文字列をパースして整数値を返します。
	/// @tparam Int `int8`～`int64` または `uint8`～`uint64`
	/// @param s パースする文字列
	/// @param radix 基数（2～36、または自動判定の 0）
	/// @return パースした整数値。パースに失敗した場合はエラーの原因
	/// @see @ref parse_int_syntax "整数の書式"
	template <Concept::Integral Int>
	[[nodiscard]]
	Result<Int, ParseErrorReason> ParseIntResult(StringView s, int32 radix = 10) noexcept;

	template <>
	[[nodiscard]]
	Result<int8, ParseErrorReason> ParseIntResult<int8>(std::string_view s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<int8, ParseErrorReason> ParseIntResult<int8>(StringView s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<uint8, ParseErrorReason> ParseIntResult<uint8>(std::string_view s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<uint8, ParseErrorReason> ParseIntResult<uint8>(StringView s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<int16, ParseErrorReason> ParseIntResult<int16>(std::string_view s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<int16, ParseErrorReason> ParseIntResult<int16>(StringView s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<uint16, ParseErrorReason> ParseIntResult<uint16>(std::string_view s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<uint16, ParseErrorReason> ParseIntResult<uint16>(StringView s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<int32, ParseErrorReason> ParseIntResult<int32>(std::string_view s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<int32, ParseErrorReason> ParseIntResult<int32>(StringView s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<uint32, ParseErrorReason> ParseIntResult<uint32>(std::string_view s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<uint32, ParseErrorReason> ParseIntResult<uint32>(StringView s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<int64, ParseErrorReason> ParseIntResult<int64>(std::string_view s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<int64, ParseErrorReason> ParseIntResult<int64>(StringView s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<uint64, ParseErrorReason> ParseIntResult<uint64>(std::string_view s, int32 radix) noexcept;

	template <>
	[[nodiscard]]
	Result<uint64, ParseErrorReason> ParseIntResult<uint64>(StringView s, int32 radix) noexcept;
}

# include "detail/ParseInt.ipp"
