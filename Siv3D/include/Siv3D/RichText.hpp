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
# include "Font.hpp"
# include "TextBoundary.hpp"
# include "TextIcon.hpp"

namespace s3d
{
	/// @brief 文字列や画像を追加する区間の書式
	struct TextSpanStyle
	{
		/// @brief 使用する書体。省略すると行の主書体を使用します。
		Optional<Font> font;

		/// @brief 文字サイズ（ピクセル）。省略すると行の指定サイズを使用します。
		Optional<double> size;

		/// @brief 区間の文字色。省略すると描画時の本文色を使います。
		/// @anchor text_span_color
		/// @remark 色を指定した区間は本文色の RGB に影響されません。白を指定した区間も白のままです。
		/// 描画時のアルファはすべての区間のアルファに乗算します。生成した省略記号には本文色を使います。
		/// カラー絵文字と TextIconOptions::tint が false の画像にはアルファだけを適用します。
		/// 画像を含む全体に色を乗算するには ScopedColorMul2D を使います。
		Optional<ColorF> color;

		/// @brief 字形の選択に使う BCP 47 言語タグ（例 `U"ja"`）。空なら行の指定に従います。
		String language;

		/// @brief この区間内では自動改行しません。隣り合う true の区間はまとめて扱い、明示的な改行は維持します。
		bool noBreak = false;
	};

	/// @brief 原文と書式を対応付ける区間
	struct TextSpan
	{
		/// @brief 原文上の範囲
		TextRange source;

		/// @brief 区間の書式
		TextSpanStyle style;

		/// @brief 挿入した画像。文字列の区間では空です。
		TextIcon icon;
	};

	/// @brief 書式の異なる文字列や画像を順に連結したテキスト
	/// @remark 既定の書式は追加のたびに適用されます。直前の区間の書式は引き継ぎません。
	/// @remark 原文や区間を参照するときは変数に保持してください。追加後は文字や区間の要素への参照を取得し直してください。
	/// @code
	/// RichText text;
	/// text.append(U"扉を").append(U"開く", { .font = bold, .color = Palette::Orange });
	/// const TextLine line{ font, text };
	/// @endcode
	class RichText
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	append
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を末尾に追加します。空の文字列は無視します。
		/// @param text 追加する文字列。内容をコピーします。
		/// @param style 区間の書式
		/// @return *this
		RichText& append(StringView text, const TextSpanStyle& style = {}) & SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトに文字列を追加し、連結結果を値で返します。
		[[nodiscard]]
		RichText append(StringView text, const TextSpanStyle& style = {}) &&;

		/// @brief 画像を末尾に追加します。空の画像は無視します。
		/// @param icon 追加する画像。素材を共有します。
		/// @param style 画像に適用する文字サイズと色
		/// @return *this
		RichText& append(const TextIcon& icon, const TextSpanStyle& style = {}) & SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトに画像を追加し、連結結果を値で返します。
		[[nodiscard]]
		RichText append(const TextIcon& icon, const TextSpanStyle& style = {}) &&;

		////////////////////////////////////////////////////////////////
		//
		//	text
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原文を返します。挿入した画像は 1 個の U+FFFC で表します。
		/// @remark 本文中の U+FFFC は通常の文字です。画像かどうかは spans() で判別できます。
		[[nodiscard]]
		const String& text() const& noexcept SIV3D_LIFETIMEBOUND;

		const String& text() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	spans
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原文順の書式区間を返します。
		[[nodiscard]]
		const Array<TextSpan>& spans() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextSpan>& spans() const&& = delete;

	private:

		String m_text;

		Array<TextSpan> m_spans;
	};
}
