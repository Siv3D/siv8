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
	//	CSVReadOptions
	//
	////////////////////////////////////////////////////////////////

	/// @brief CSV 読み込み時のオプション
	struct CSVReadOptions
	{
		/// @brief レコード区切りとして LF 単独を許可します。
		/// @remark デフォルトでは `true` です。RFC 4180 strict mode では `false` にしてください。
		bool allowLoneLF = true;

		/// @brief レコード区切りとして CR 単独を許可します。
		/// @remark デフォルトでは `false` です。
		bool allowLoneCR = false;

		/// @brief 各レコードの列数が 1 レコード目と一致することを要求します。
		bool requireConsistentColumns = false;

		/// @brief UTF-8 BOM を読み飛ばします。
		bool skipUTF8BOM = true;
	};
}
