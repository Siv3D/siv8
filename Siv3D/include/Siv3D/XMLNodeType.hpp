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
	/// @brief XML 文書内のノードの種類
	enum class XMLNodeType : uint8
	{
		/// @brief 無効なノード
		Invalid,

		/// @brief 要素
		Element,

		/// @brief テキスト
		Text,

		/// @brief CDATA セクション
		CData,

		/// @brief コメント
		Comment,

		/// @brief 処理命令
		ProcessingInstruction,
	};
}
