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

namespace s3d
{
	/// @brief フォントのオプション
	struct FontOptions
	{
		/// @brief フォントコレクション内の書体のインデックス
		/// @remark 0 の場合、`Typeface` 指定時はその地域の書体、ファイルや Reader 指定時は先頭の書体を選びます。
		uint32 faceIndex = 0;

		/// @brief Variable Font の場合の定義済みスタイル名
		String styleName = U"";

		/// @brief 選択した書体の字形を合成で太くするか
		/// @remark 太字用の書体を使う場合は、例えば `Typeface::Bold` を指定し、この設定は false のままにします。
		bool bold = false;

		/// @brief イタリック修飾を適用するか
		bool italic = false;

		/// @brief ビットマップグリフの生成時に、指定サイズの埋め込み画像を優先するか
		/// @remark 単色の書体で画像がない場合は、通常どおりアンチエイリアスをかけて輪郭から生成します。
		/// カラー書体とビットマップ専用の書体は、この設定によらず固有の描画方式を使います。
		bool preferEmbeddedBitmap = false;
	};
}
