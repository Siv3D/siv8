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
# include "INIDuplicatePolicy.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	INIReadOptions
	//
	////////////////////////////////////////////////////////////////

	/// @brief INI 読み込み時のオプション
	struct INIReadOptions
	{
		/// @brief UTF-8 BOM を読み飛ばします。
		bool skipUTF8BOM = true;

		/// @brief 改行として CR 単独を許可します。
		/// @remark デフォルトでは `false` です。
		bool allowLoneCR = false;

		/// @brief 行頭の `#` をコメントとして扱います。
		bool allowHashComment = true;

		/// @brief 行頭の `;` をコメントとして扱います。
		bool allowSemicolonComment = true;

		/// @brief セクション名の前後の空白を除去します。
		bool trimSectionName = true;

		/// @brief キーの前後の空白を除去します。
		bool trimKey = true;

		/// @brief 値の前後の空白を除去します。
		bool trimValue = true;

		/// @brief 重複するセクションの扱い
		INIDuplicateSectionPolicy duplicateSectionPolicy = INIDuplicateSectionPolicy::Merge;

		/// @brief 重複するキーの扱い
		INIDuplicateKeyPolicy duplicateKeyPolicy = INIDuplicateKeyPolicy::Overwrite;
	};
}
