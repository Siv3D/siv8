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
# include <ThirdParty/absl/numeric/int128.h>
# include "Common.hpp"
# include "String.hpp"
# include "LetterCase.hpp"

namespace s3d
{
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	int128
	//
	////////////////////////////////////////////////////////////////

	/// @brief 符号付き 128-bit 整数型
	using int128 = absl::int128;

	////////////////////////////////////////////////////////////////
	//
	//	uint128
	//
	////////////////////////////////////////////////////////////////

	/// @brief 符号無し 128-bit 整数型
	using uint128 = absl::uint128;

	////////////////////////////////////////////////////////////////
	//
	//	MakeInt128
	//
	////////////////////////////////////////////////////////////////

	/// @brief 上位 64-bit と下位 64-bit から 128-bit 整数を作成します。
	/// @param high 上位 64-bit
	/// @param low 下位 64-bit
	/// @return 128-bit 整数
	[[nodiscard]]
	constexpr int128 MakeInt128(int64 high, uint64 low) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	MakeUint128
	//
	////////////////////////////////////////////////////////////////

	/// @brief 上位 64-bit と下位 64-bit から 128-bit 整数を作成します。
	/// @param high 上位 64-bit
	/// @param low 下位 64-bit
	/// @return 128-bit 整数
	[[nodiscard]]
	constexpr uint128 MakeUint128(uint64 high, uint64 low) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	ToSting
	//
	////////////////////////////////////////////////////////////////

	/// @brief 整数を文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToString(int128 value);

	/// @brief 整数を文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToString(uint128 value);

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief 値を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value 値
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, int128 value);

	/// @brief 値を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value 値
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, uint128 value);
}

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::int128>
{
	[[nodiscard]]
	size_t operator ()(const s3d::int128& value) const noexcept
	{
		return s3d::Hash(value);
	}
};

template <>
struct std::hash<s3d::uint128>
{
	[[nodiscard]]
	size_t operator ()(const s3d::uint128& value) const noexcept
	{
		return s3d::Hash(value);
	}
};


# include "detail/Int128.ipp"
