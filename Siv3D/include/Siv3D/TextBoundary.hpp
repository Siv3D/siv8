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
# include "Array.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	TextRange
	//
	////////////////////////////////////////////////////////////////

	/// @brief 原文の UTF-32 インデックスで表す半開区間 `[begin, end)`
	struct TextRange
	{
		/// @brief 範囲の先頭位置
		size_t begin = 0;

		/// @brief 範囲の末尾の次の位置
		size_t end = 0;

		[[nodiscard]]
		friend constexpr bool operator ==(const TextRange&, const TextRange&) = default;
	};

	////////////////////////////////////////////////////////////////
	//
	//	LineBreak
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列内の位置で改行できるか
	enum class LineBreak : uint8
	{
		/// @brief 自動改行できない位置
		Prohibited,

		/// @brief 自動改行の候補
		Allowed,

		/// @brief 改行文字の直後（CRLF は 1 つの改行）
		Mandatory,

		/// @brief 改行文字で終わらない文字列の終端（空文字列を含む）
		EndOfText,

		/// @brief 通常の候補より優先する自動改行の候補（BudouX の文節境界など）
		Preferred,
	};

	////////////////////////////////////////////////////////////////
	//
	//	LineBreakMode
	//
	////////////////////////////////////////////////////////////////

	/// @brief 自動改行の候補を決める規則
	enum class LineBreakMode : uint8
	{
		/// @brief Unicode の既定の改行規則（UAX #14）。書記素の内部にも候補が生じることがあります。
		Unicode,

		/// @brief 書記素の途中で区切らず、日本語の禁則を適用します。小書きの仮名や長音符の行頭を許容します。
		Japanese,

		/// @brief Japanese に加え、小書きの仮名や長音符も行頭禁則の対象にします。
		JapaneseStrict,
	};

	namespace Unicode
	{
		////////////////////////////////////////////////////////////////
		//
		//	GraphemeRanges
		//
		////////////////////////////////////////////////////////////////

		/// @brief 拡張書記素クラスタ（UAX #29）ごとの範囲を返します。
		/// @param text 原文
		/// @return 原文を先頭から順に区切った範囲の配列。空文字列なら空の配列
		/// @remark 例えば `U"か\u3099👩‍🚀A"` の範囲は [0, 2), [2, 5), [5, 6) です。
		/// 不正な UTF-32 要素は 1 要素ずつ U+FFFD として扱い、原文上の位置を保ちます。
		[[nodiscard]]
		Array<TextRange> GraphemeRanges(StringView text);

		/// @brief 書記素の範囲で出力先を上書きします。
		/// @param text 原文
		/// @param dst 結果の格納先
		/// @see GraphemeRanges(StringView)
		void GraphemeRanges(StringView text, Array<TextRange>& dst);

		////////////////////////////////////////////////////////////////
		//
		//	LineBreaks
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原文の各位置での改行の可否を返します。
		/// @param text 原文
		/// @param mode 自動改行の規則
		/// @return 要素数が `text.size() + 1` の配列。添字 i は原文の先頭から i 個の UTF-32 要素を消費した位置です。
		/// @remark 例えば `U"A\r\nB"` は位置 3 が Mandatory、位置 4 が EndOfText、それ以外は Prohibited です。
		/// 末尾が改行文字なら最後の要素は Mandatory です。不正な UTF-32 要素は 1 要素ずつ U+FFFD として扱います。
		/// @see GraphemeRanges(StringView)
		[[nodiscard]]
		Array<LineBreak> LineBreaks(StringView text, LineBreakMode mode = LineBreakMode::Unicode);

		/// @brief 各位置での改行の可否で出力先を上書きします。
		/// @param text 原文
		/// @param dst 結果の格納先
		/// @param mode 自動改行の規則
		/// @see LineBreaks(StringView, LineBreakMode)
		void LineBreaks(StringView text, Array<LineBreak>& dst, LineBreakMode mode = LineBreakMode::Unicode);
	}
}
