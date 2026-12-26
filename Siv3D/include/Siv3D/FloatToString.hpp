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
# include "LetterCase.hpp"

namespace s3d
{
	class String;

	////////////////////////////////////////////////////////////////
	//
	//	ToString
	//
	////////////////////////////////////////////////////////////////

	/// @brief 浮動小数点数を文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToString(float value);

	/// @brief 浮動小数点数を文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToString(double value);

	/// @brief 浮動小数点数を文字列に変換します。
	/// @param value 変換する値
	/// @param decimalPlace 小数点以下の桁数
	/// @return 文字列
	/// @remark 小数部の末尾の 0 は削除されます。
	/// @see @ref float_decimal_places "桁数指定時の丸めと範囲"
	[[nodiscard]]
	String ToString(float value, int32 decimalPlace);

	/// @brief 浮動小数点数を文字列に変換します。
	/// @param value 変換する値
	/// @param decimalPlace 小数点以下の桁数
	/// @return 文字列
	/// @remark 小数部の末尾の 0 は削除されます。
	/// @anchor float_decimal_places
	/// @remark 指定桁数で最も近い数に丸め、ちょうど中間なら 0 から遠い方に丸めます。例えば `ToString(-1.25, 1)` は `U"-1.3"` を返します。
	/// `decimalPlace` が 0～100 の範囲外か、値の絶対値が `1e60` 以上の場合は、元の値を復元できる最短の有効桁を指数表記を使わずに出力します。
	[[nodiscard]]
	String ToString(double value, int32 decimalPlace);

	////////////////////////////////////////////////////////////////
	//
	//	ToFixed
	//
	////////////////////////////////////////////////////////////////

	/// @brief 浮動小数点数を文字列に変換します。
	/// @param value 変換する値
	/// @param decimalPlace 小数点以下の桁数
	/// @return 文字列
	/// @remark 小数部の末尾の 0 は削除されません。
	/// @see @ref float_decimal_places "桁数指定時の丸めと範囲"
	[[nodiscard]]
	String ToFixed(float value, int32 decimalPlace);

	/// @brief 浮動小数点数を文字列に変換します。
	/// @param value 変換する値
	/// @param decimalPlace 小数点以下の桁数
	/// @return 文字列
	/// @remark 小数部の末尾の 0 は削除されません。
	/// @see @ref float_decimal_places "桁数指定時の丸めと範囲"
	[[nodiscard]]
	String ToFixed(double value, int32 decimalPlace);

	////////////////////////////////////////////////////////////////
	//
	//	ToBinary
	//
	////////////////////////////////////////////////////////////////

	/// @brief 浮動小数点数のビット列を 2 進数文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToBinary(float value);

	/// @brief 浮動小数点数のビット列を 2 進数文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToBinary(double value);

	////////////////////////////////////////////////////////////////
	//
	//	ToOctal
	//
	////////////////////////////////////////////////////////////////

	/// @brief 浮動小数点数のビット列を 8 進数文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToOctal(float value);

	/// @brief 浮動小数点数のビット列を 8 進数文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToOctal(double value);

	////////////////////////////////////////////////////////////////
	//
	//	ToHex
	//
	////////////////////////////////////////////////////////////////

	/// @brief 浮動小数点数のビット列を 16 進数文字列に変換します。
	/// @param value 変換する値
	/// @param letterCase 大文字か小文字か
	/// @return 文字列
	[[nodiscard]]
	String ToHex(float value, LetterCase letterCase = LetterCase::Upper);

	/// @brief 浮動小数点数のビット列を 16 進数文字列に変換します。
	/// @param value 変換する値
	/// @param letterCase 大文字か小文字か
	/// @return 文字列
	[[nodiscard]]
	String ToHex(double value, LetterCase letterCase = LetterCase::Upper);
}
