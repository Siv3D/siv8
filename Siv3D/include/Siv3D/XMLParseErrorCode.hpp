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
	/// @brief XML 文書を読み込めなかった理由
	enum class XMLParseErrorCode : uint8
	{
		/// @brief ファイルを開けない、または Reader やその読み込み位置が無効
		InvalidReader,

		/// @brief 入力を最後まで読み込めなかった
		ReadFailed,

		/// @brief 文字コードが不正、未対応、または XML 宣言と一致しない
		InvalidEncoding,

		/// @brief XML の構文が不正
		InvalidSyntax,

		/// @brief ルート要素がない
		NoRootElement,

		/// @brief ルート要素の後に別の要素や余分なデータがある
		MultipleRootElements,

		/// @brief 同じ要素内に同名の属性が複数ある
		DuplicateAttribute,

		/// @brief 開始タグと終了タグが一致しない
		MismatchedTag,

		/// @brief 未定義の実体が参照された
		UndefinedEntity,

		/// @brief 文書型宣言（DOCTYPE）がある
		DoctypeNotAllowed,

		/// @brief 入力サイズの上限を超えた
		SizeLimitExceeded,

		/// @brief 要素の深さの上限を超えた
		DepthLimitExceeded,

		/// @brief ノード数の上限を超えた
		NodeLimitExceeded,

		/// @brief パーサがメモリを確保できなかった
		OutOfMemory,
	};
}
