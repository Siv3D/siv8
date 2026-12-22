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
# include "Optional.hpp"
# include "PredefinedYesNo.hpp"
# include "String.hpp"

namespace s3d
{
	/// @brief 自動改行で使う規則
	/// @remark Phrase と PhraseStrict では、文節境界が noBreak 区間の内側にあるとき、
	/// 区間の直前で通常の改行ができれば、その位置を優先します。
	enum class TextWrap : uint8
	{
		/// @brief Unicode の改行規則。書記素内では区切りません。
		Unicode,

		/// @brief 日本語の禁則処理
		Japanese,

		/// @brief 小書き仮名と長音符にも行頭禁則を適用します。
		JapaneseStrict,

		/// @brief Japanese の候補のうち、BudouX の文節境界を優先します。
		Phrase,

		/// @brief JapaneseStrict の候補のうち、BudouX の文節境界を優先します。
		PhraseStrict,
	};

	/// @brief 折り返しても枠や行数の上限に収まらない場合の扱い
	/// @remark Ellipsis と Stop は、最終行で禁則と分割禁止の指定を守りながら単語や文節の途中まで表示することがあります。
	enum class TextOverflow : uint8
	{
		/// @brief 表示できる最終行に主書体の「…」を付けます。記号が収まらない場合や代替書体を含めて字形がない場合は付けません。
		/// @remark 行頭の文字や画像が大きくて収まらない場合は、記号だけでも収まればその行に表示します。
		Ellipsis,

		/// @brief 省略記号を付けずに収まるところまで表示します。
		Stop,

		/// @brief 分割できない部分が行の幅（縦書きでは列の高さ）を超えることを許します。行数や列数の上限では表示を止めます。
		Allow,
	};

	/// @brief 文字列やリッチテキストを矩形に配置するときの設定
	struct TextDrawOptions
	{
		/// @brief 既定の文字サイズ（ピクセル）。省略すると主書体の基本サイズを使用します。
		Optional<double> size;

		/// @brief 折り返し位置の選び方。BudouX のモデルがない環境では対応する日本語の規則を使用します。
		TextWrap wrap = TextWrap::Japanese;

		/// @brief 行数（縦書きでは列数）の上限。省略すると枠の高さ（縦書きでは幅）だけで制限します。
		Optional<size_t> maxLines;

		/// @brief 枠に収まらない場合の扱い
		TextOverflow overflow = TextOverflow::Ellipsis;

		/// @brief 行間（縦書きでは列間）に加える空き（ピクセル）。0 以上を指定します。行高倍率はこの値に影響しません。
		double lineGap = 0.0;

		/// @brief 欧文の fi などの任意合字を有効にするか
		EnableLigatures ligatures = EnableLigatures::Yes;

		/// @brief 既定の BCP 47 言語タグ。空なら描画環境の既定言語を使用します。
		String language;

		[[nodiscard]]
		friend bool operator ==(const TextDrawOptions&, const TextDrawOptions&) = default;
	};
}
