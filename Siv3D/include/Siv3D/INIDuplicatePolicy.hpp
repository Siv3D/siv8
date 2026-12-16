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

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	INIDuplicateSectionPolicy
	//
	////////////////////////////////////////////////////////////////

	/// @brief INI 読み込み時に重複するセクションを検出した場合の扱い
	enum class INIDuplicateSectionPolicy : uint8
	{
		/// @brief 同じ名前のセクションを 1 つのセクションとして結合します。
		Merge,

		/// @brief エラーにします。
		Error,
	};

	////////////////////////////////////////////////////////////////
	//
	//	INIDuplicateKeyPolicy
	//
	////////////////////////////////////////////////////////////////

	/// @brief INI 読み込み時に重複するキーを検出した場合の扱い
	enum class INIDuplicateKeyPolicy : uint8
	{
		/// @brief 後から出現した値で上書きします。
		Overwrite,

		/// @brief 最初に出現した値を保持します。
		KeepFirst,

		/// @brief エラーにします。
		Error,
	};
}
