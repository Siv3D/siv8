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
# include "Colors.hpp"
# include "Concepts.hpp"
# include "Font.hpp"
# include "TextBoundary.hpp"
# include "TextIcon.hpp"

namespace s3d
{
	/// @brief リッチテキストの区間に指定する文字サイズ
	/// @remark `24` は 24 ピクセル、`1.5_em` は本文の文字サイズの 1.5 倍です。
	struct TextSpanSize
	{
		/// @brief ピクセル数または本文サイズに対する倍率
		double value;

		/// @brief 倍率（em）で指定した場合は true
		bool relative = false;

		/// @brief ピクセル数から文字サイズを作成します。
		[[nodiscard]]
		constexpr TextSpanSize(Concept::Number auto pixels) noexcept;

		/// @brief 本文の文字サイズに対する倍率から文字サイズを作成します。
		/// @param scale 倍率。例えば `TextSpanSize::Em(1.5)` は `1.5_em` と同じです。
		[[nodiscard]]
		static constexpr TextSpanSize Em(double scale) noexcept;

		/// @brief 本文の文字サイズを基準に、区間の文字サイズをピクセル単位で返します。
		/// @param bodySize 本文の文字サイズ（ピクセル）
		[[nodiscard]]
		constexpr double resolve(double bodySize) const noexcept;

		[[nodiscard]]
		friend constexpr bool operator ==(TextSpanSize, TextSpanSize) = default;
	};

	inline namespace Literals
	{
		inline namespace TextSpanSizeLiterals
		{
			/// @brief 本文の文字サイズに対する倍率を整数で指定します。
			[[nodiscard]]
			constexpr TextSpanSize operator ""_em(unsigned long long scale) noexcept;

			/// @brief 本文の文字サイズに対する倍率を浮動小数点数で指定します。
			[[nodiscard]]
			constexpr TextSpanSize operator ""_em(long double scale) noexcept;
		}
	}

	/// @brief リッチテキストの下線または取り消し線の指定
	/// @remark `true` で文字と同じ色、`Palette::Red` などの色で文字とは別の色を指定できます。
	class TextDecoration
	{
	public:

		/// @brief 線なしの指定を作成します。
		[[nodiscard]]
		constexpr TextDecoration() = default;

		/// @brief 文字色で線を引くかを指定します。
		/// @param enabled true なら文字色に従い、false なら線を引きません。
		[[nodiscard]]
		constexpr TextDecoration(Concept::ExactlyBool auto enabled) noexcept;

		/// @brief 線の色を指定します。アルファが 0 なら線を引きません。
		[[nodiscard]]
		constexpr TextDecoration(Color color) noexcept;

		/// @brief Color に変換して線の色を指定します。各成分は 8 ビットに丸められます。
		[[nodiscard]]
		constexpr TextDecoration(const ColorF& color) noexcept;

		/// @brief 線を引く設定かを返します。
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept;

		/// @brief 文字色に従う設定かを返します。
		[[nodiscard]]
		constexpr bool usesTextColor() const noexcept;

		/// @brief 描画時の線の色を返します。
		/// @param textColor 描画時のアルファを適用済みの区間の文字色
		/// @param alpha 明示した線色のアルファに掛ける描画時のアルファ
		/// @return 文字色に従う場合は textColor、線なしの場合は透明な黒、それ以外は alpha を適用した線色
		[[nodiscard]]
		constexpr ColorF resolve(const ColorF& textColor, double alpha) const noexcept;

		[[nodiscard]]
		friend constexpr bool operator ==(TextDecoration, TextDecoration) = default;

	private:

		Color m_color{ 0, 0 };

		bool m_usesTextColor = false;
	};

	/// @brief 文字列や画像を追加する区間の書式
	/// @remark 背景は文字や画像の後ろ、下線と取り消し線の塗りはその手前に描きます。明示した線色と背景色には描画時のアルファだけを掛けます。
	/// 装飾は空白やタブも含み、改行や自動で付く省略記号には付きません。合字や結合文字には先頭の装飾を使います。
	struct TextSpanStyle
	{
		/// @brief 使用する書体。省略すると行の主書体を使用します。
		Optional<Font> font;

		/// @brief 正の文字サイズ。数値はピクセル、`_em` は本文サイズに対する倍率です。省略すると本文と同じサイズになります。
		/// @remark 本文サイズは描画・配置時に指定した値で、省略時は主書体の基本サイズです。
		/// 区間に別の書体を指定しても基準は変わりません。挿入画像の高さと送り幅の 1 em は、この区間の文字サイズです。
		Optional<TextSpanSize> size;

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

		/// @brief 下線。縦書きでは列の右側に引きます。
		TextDecoration underline;

		/// @brief 取り消し線。下線と併用できます。
		TextDecoration strikethrough;

		/// @brief 行の高さ（縦書きでは列の幅）に合わせた背景色。アルファが 0 なら背景を描きません。
		Color backgroundColor{ 0, 0 };

		/// @brief この区間の文字と線の描画効果。省略すると描画時の TextStyle を継承します。
		/// @remark 指定すると全体の効果を置き換えます。TextStyle::Default() でこの区間だけ効果を外せます。
		/// 下線と取り消し線には輪郭と影を適用し、線色のアルファを掛けて背景と文字の間に描きます。画像と背景には効果を付けません。
		/// 連続した下線の輪郭と影は先頭の文字サイズを基準にします。太い内縁でも線の塗りが残るように幅を制限します。
		/// 区間の characterSpacing と lineHeightScale は配置に影響しません。
		/// 合字や結合文字には先頭の指定を使い、自動で付く省略記号には全体の効果を使います。
		Optional<TextStyle> textStyle;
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
	/// const TextSpanStyle accent{ .font = bold, .size = 1.5_em, .color = Palette::Orange, .underline = true, .textStyle = TextStyle::Outline(4) };
	/// const RichText text = RichText{}.append(U"扉を").append(U"開く", accent);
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
		/// @param style 画像に適用する文字サイズ、色、装飾、改行の指定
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

# include "detail/RichText.ipp"
