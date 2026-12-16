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

	/// @brief bool 型を文字列に変換します。
	/// @param value 変換する値
	/// @return 文字列
	[[nodiscard]]
	String ToString(bool value);

	/// @brief bool 型を文字列に変換します。
	/// @param value 変換する値
	/// @param letterCase 大文字か小文字か
	/// @return 文字列
	[[nodiscard]]
	String ToString(bool value, LetterCase letterCase);
}
