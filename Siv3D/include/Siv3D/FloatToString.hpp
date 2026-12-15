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
	//	ToSting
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
	[[nodiscard]]
	String ToString(float value, int32 decimalPlace);

	/// @brief 浮動小数点数を文字列に変換します。
	/// @param value 変換する値
	/// @param decimalPlace 小数点以下の桁数
	/// @return 文字列
	/// @remark 小数部の末尾の 0 は削除されます。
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
	[[nodiscard]]
	String ToFixed(float value, int32 decimalPlace);

	/// @brief 浮動小数点数を文字列に変換します。
	/// @param value 変換する値
	/// @param decimalPlace 小数点以下の桁数
	/// @return 文字列
	/// @remark 小数部の末尾の 0 は削除されません。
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
