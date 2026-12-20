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
# include <span>
# include "TextBoundary.hpp"

namespace s3d
{
	/// @brief BudouX による日本語の文節の推定
	namespace BudouX
	{
		////////////////////////////////////////////////////////////////
		//
		//	IsJapaneseModelAvailable
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日本語の文節を推定できるかを返します。
		/// @return ライブラリに日本語モデルが組み込まれている場合は true
		[[nodiscard]]
		bool IsJapaneseModelAvailable() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	JapanesePhraseBoundaries
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力全体を一続きの文として、文節の境界を推定します。
		/// @param text 原文
		/// @return 先頭と終端を除く、原文上の UTF-32 インデックスの昇順配列。モデルを利用できない場合は空の配列
		/// @remark 例えば `U"今日はいい天気ですね。"` では `{ 3, 5 }` を返します。
		/// ゼロ幅スペース（U+200B）は推定時に読み飛ばし、返す位置には数えます。
		/// 改行や禁則も考慮する場合は JapaneseLineBreaks() を使用します。
		[[nodiscard]]
		Array<size_t> JapanesePhraseBoundaries(StringView text);

		/// @brief 推定した文節境界で出力先を上書きします。
		/// @param text 原文
		/// @param dst 結果の格納先
		/// @see JapanesePhraseBoundaries(StringView)
		void JapanesePhraseBoundaries(StringView text, Array<size_t>& dst);

		////////////////////////////////////////////////////////////////
		//
		//	JapaneseLineBreaks
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文節の境界を優先した改行候補を返します。
		/// @param text 原文
		/// @param mode 自動改行の規則
		/// @param inlineObjects 画像などを表す U+FFFC の原文上の位置。指定しない U+FFFC は本文として扱います。
		/// @pre inlineObjects は重複のない昇順で、各位置は原文の U+FFFC を指す必要があります。
		/// @return Unicode::LineBreaks() の Allowed のうち、推定した文節境界を Preferred とした配列
		/// @remark 強制改行と指定した画像で区切って推定します。モデルを利用できない場合は Unicode::LineBreaks() と同じ結果です。
		/// 表示幅だけが変わる場合は、同じ候補を使い回せます。
		/// @see Unicode::LineBreaks(StringView, LineBreakMode)
		[[nodiscard]]
		Array<LineBreak> JapaneseLineBreaks(StringView text, LineBreakMode mode = LineBreakMode::Japanese, std::span<const size_t> inlineObjects = {});

		/// @brief 文節の境界を優先した改行候補で出力先を上書きします。
		/// @param text 原文
		/// @param dst 結果の格納先
		/// @param mode 自動改行の規則
		/// @param inlineObjects 画像などを表す U+FFFC の原文上の位置
		/// @see JapaneseLineBreaks(StringView, LineBreakMode, std::span<const size_t>)
		void JapaneseLineBreaks(StringView text, Array<LineBreak>& dst, LineBreakMode mode = LineBreakMode::Japanese, std::span<const size_t> inlineObjects = {});
	}
}
