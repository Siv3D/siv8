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
# include "Common.hpp"
# include "String.hpp"
# include "Format.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Pad
	//
	////////////////////////////////////////////////////////////////

	/// @brief 値を文字列に変換し、指定した文字数に満たない場合は値の左を埋め文字で埋めます。
	/// @param value 変換する値
	/// @param padding 文字数と埋め文字のペア
	/// @return パディングされた文字列
	[[nodiscard]]
	String Pad(const auto& value, const std::pair<int32, char32>& padding);

	////////////////////////////////////////////////////////////////
	//
	//	FormatDataSize
	//
	////////////////////////////////////////////////////////////////

	/// @brief データサイズを文字列に変換します。
	/// @param bytes データサイズ
	/// @return 変換した結果
	[[nodiscard]]
	String FormatDataSize(int64 bytes);
}

# include "detail/FormatUtility.ipp"
