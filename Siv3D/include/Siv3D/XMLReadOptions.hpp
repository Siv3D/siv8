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
	/// @brief XML の読み込み上限。各項目とも 0 は追加の制限なし
	/// @remark 文書全体を保持します。外部から受け取るデータには、用途に応じて入力サイズと構造の両方に上限を設定できます。
	struct XMLReadOptions
	{
		/// @brief BOM を含む入力の最大バイト数。StringView は UTF-8 換算。入力は最大 2,147,483,647 バイトです。
		size_t maxInputBytes = 0;

		/// @brief 要素の深さの上限（ルート要素は 1）
		size_t maxDepth = 0;

		/// @brief 要素、テキスト、CDATA、コメント、処理命令の合計数の上限。属性と XML 宣言は含みません。
		size_t maxNodes = 0;
	};
}
