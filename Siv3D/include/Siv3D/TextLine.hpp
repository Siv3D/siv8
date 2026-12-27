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
# include "RichText.hpp"

namespace s3d
{
	/// @brief 横書き 1 行の配置設定
	struct TextLineOptions
	{
		/// @brief 文字サイズ（ピクセル）。省略すると主書体の基本サイズを使用します。
		Optional<double> size;

		/// @brief 行全体の読み方向。LeftToRight または RightToLeft を指定します。
		ReadingDirection direction = ReadingDirection::LeftToRight;

		/// @brief 欧文の fi などの任意合字を有効にするか
		EnableLigatures ligatures = EnableLigatures::Yes;

		/// @brief 字形の選択に使う BCP 47 言語タグ。空なら描画環境の既定言語を使用します。
		/// @remark 例は日本語 `U"ja"`、簡体字中国語 `U"zh-Hans"`、繁体字中国語 `U"zh-Hant"`、韓国語 `U"ko"`。
		/// 言語ごとの字形があるかは書体と文字によります。
		String language;
	};

	/// @brief 行または列の字形と位置。座標はピクセル単位で右と下が正です。
	struct TextLineGlyph
	{
		/// @brief この字形に対応する原文の範囲。合字が複数の書記素にまたがる場合や、複数の字形が同じ範囲に対応する場合があります。
		TextRange source;

		/// @brief 担当書体でのグリフインデックス。欠字は 0 です。
		GlyphIndex glyphIndex;

		/// @brief 行の左端または列の上端のベースラインを原点とした、字形を置く前のペン位置
		Vec2 pen;

		/// @brief 字形の送り。縦書きでは字間を含まず、次の字形の pen に字間が反映されます。
		Vec2 advance;

		/// @brief 字形の配置補正。字形の原点は pen + offset です。
		Vec2 offset;

		/// @brief 字形形成時に、対応するクラスタの先頭で区切ると前後の再処理が必要と判定されたか
		bool unsafeToBreak;
	};

	/// @brief 同じ書体、サイズ、色、装飾を使う描画区間、または 1 つの画像や制御文字
	struct TextLineRun
	{
		/// @brief 原文上の範囲
		TextRange source;

		/// @brief TextLine::glyphs() または TextLayout::glyphs() 内の先頭インデックス
		size_t firstGlyph;

		/// @brief 字形数。画像とタブは 0 です。
		size_t glyphCount;

		/// @brief 代替書体の選択を反映した、実際に描画する書体
		Font font;

		/// @brief 文字サイズ（ピクセル）
		double size;

		/// @brief 区間に指定された色。none なら描画時の本文色を使います。
		/// @see TextSpanStyle::color
		Optional<ColorF> color;

		/// @brief 画像の区間でのみ有効なアイコン
		TextIcon icon;

		/// @brief 行の左端または列の上端のベースラインからのペン位置（ピクセル）
		Vec2 pen;

		/// @brief 後続の区間との字間を含む区間全体の送り（ピクセル）
		Vec2 advance;

		/// @brief 区間の下線
		TextDecoration underline;

		/// @brief 区間の取り消し線
		TextDecoration strikethrough;

		/// @brief 区間の背景色。アルファが 0 なら背景を描きません。
		Color backgroundColor{ 0, 0 };

		/// @brief 区間の文字の描画効果。none なら描画時の TextStyle を使います。
		/// @see TextSpanStyle::textStyle
		Optional<TextStyle> textStyle;
	};

	/// @brief 書式や画像を含む 1 行のテキストを配置し、計測と描画に再利用します。
	/// @remark 原文と書体を保持します。作成と計測だけではグリフ画像を生成しません。
	/// 色や装飾の変更は字形形成を分断しません。書記素内の書式は先頭のものを、合字の色や装飾は先頭文字のものを使います。
	/// 両方向の文字が混在する場合の自動並べ替えや、折り返しは行いません。
	/// @remark 繰り返し描くときや、原文・書記素・区間・字形を参照するときは行を変数に保持してください。
	class TextLine
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 未配置の行を作成します。
		[[nodiscard]]
		TextLine() = default;

		/// @brief 文字列を 1 行に配置します。空文字列でも主書体の高さを持ちます。
		/// @param font 主書体
		/// @param text 原文
		/// @param options 行の設定
		/// @remark 改行を含む入力、空の書体、0 以下の文字サイズ、縦書き、字形形成の失敗時は無効な行になります。
		[[nodiscard]]
		TextLine(const Font& font, StringView text, const TextLineOptions& options = {});

		/// @brief 書式と画像を含むテキストを 1 行に配置します。
		/// @param font 主書体
		/// @param text 原文と書式
		/// @param options 行の設定
		/// @see TextLine(const Font&, StringView, const TextLineOptions&)
		[[nodiscard]]
		TextLine(const Font& font, const RichText& text, const TextLineOptions& options = {});

		/// @brief 配置が成功したかを返します。欠字を含む行も有効です。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	text / graphemes / runs / glyphs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原文を返します。
		[[nodiscard]]
		const String& text() const& noexcept SIV3D_LIFETIMEBOUND;

		const String& text() const&& = delete;

		/// @brief 原文順の拡張書記素の範囲を返します。挿入した画像は独立した 1 要素です。
		[[nodiscard]]
		const Array<TextRange>& graphemes() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextRange>& graphemes() const&& = delete;

		/// @brief 左から右への描画順に並んだ区間を返します。
		[[nodiscard]]
		const Array<TextLineRun>& runs() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextLineRun>& runs() const&& = delete;

		/// @brief 描画順に並んだ字形と位置を返します。各字形の担当書体は runs() を参照してください。
		[[nodiscard]]
		const Array<TextLineGlyph>& glyphs() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextLineGlyph>& glyphs() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	metrics
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の空白も含む行の送り幅（ピクセル）を返します。
		[[nodiscard]]
		double width() const noexcept;

		/// @brief 行の高さ（ピクセル）を返します。
		[[nodiscard]]
		double height() const noexcept;

		/// @brief 行の上端からベースラインまでの距離（ピクセル）を返します。
		[[nodiscard]]
		double ascender() const noexcept;

		/// @brief ベースラインから行の下端までの距離（ピクセル）を返します。
		[[nodiscard]]
		double descender() const noexcept;

		/// @brief 行の配置領域を返します。字形や画像がこの領域からはみ出す場合があります。
		/// @param pos 行の左上
		[[nodiscard]]
		RectF region(Vec2 pos = Vec2{ 0, 0 }) const noexcept;

		/// @brief ベースラインを指定して行の配置領域を返します。
		/// @param pos 行の左端のベースライン位置
		[[nodiscard]]
		RectF regionBase(Vec2 pos = Vec2{ 0, 0 }) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	draw / drawBase
		//
		////////////////////////////////////////////////////////////////

		/// @brief 行を描画します。
		/// @param pos 行の左上
		/// @param color 本文色。アルファは全区間に乗算します。@ref text_span_color "区間の色指定"
		/// @return 無効な行、またはグリフの準備に失敗した場合は false
		bool draw(Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief ベースラインを指定して行を描画します。
		/// @param pos 行の左端のベースライン位置
		/// @param color 本文色。アルファは全区間に乗算します。@ref text_span_color "区間の色指定"
		/// @return draw() と同じ成否
		bool drawBase(Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 配置を保って行の文字全体に TextStyle を適用します。
		/// @param style 文字の描画効果。字間と行高倍率は配置済みの行には反映しません。
		/// @param pos 行の左上
		/// @param color 本文色。アルファは全区間に乗算します。
		/// @return draw() と同じ成否
		/// @anchor prepared_text_style
		/// @remark 輪郭・影・発光は MSDF の文字が対象です。TextSpanStyle::textStyle を指定した区間はその効果を優先します。
		/// 画像、背景、下線、取り消し線には効果を付けません。
		/// カスタムシェーダーは通常の文字とカラー絵文字でそれぞれ TextStyle の指定に従います。
		bool draw(const std::same_as<TextStyle> auto& style, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief ベースラインを指定し、配置を保って行の文字全体に TextStyle を適用します。
		/// @see @ref prepared_text_style "配置済みの文字のスタイル"
		bool drawBase(const std::same_as<TextStyle> auto& style, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

	private:

		friend class CFont;
		friend class TextLayout;

		String m_text;
		Array<TextRange> m_graphemes;
		Array<TextLineRun> m_runs;
		Array<TextLineGlyph> m_glyphs;
		double m_width = 0;
		double m_ascender = 0;
		double m_descender = 0;
		bool m_valid = false;

		bool drawBaseImpl(Vec2 pos, const ColorF& color, const TextStyle* style) const;
	};
}

# include "detail/TextLine.ipp"
