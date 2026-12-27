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
# include "TextDrawOptions.hpp"
# include "TextDrawResult.hpp"
# include "TextLayoutResult.hpp"

namespace s3d
{
	class TextLayout;

	namespace detail
	{
		struct LabelLayout;
	}

	/// @brief `font(richText)` で作成し、書式と画像を含む文章を左から右に配置・描画します。
	/// @remark 作成時の原文と書式を保持し、画像の素材は共有します。元の RichText を変更・破棄しても使用できます。
	/// 位置指定と矩形指定の配置は初めて必要になったときにそれぞれ作成し、同じラベルで再利用します。
	/// 色・位置・輪郭・影だけを変える場合や TextIcon::replace() で画像を差し替える場合は、ループの外で作成したラベルを再利用できます。
	/// @code
	/// RichText message;
	/// message.append(U"扉を").append(U"開く", { .font = bold, .color = Palette::Orange });
	/// const auto label = font(message);
	/// label.draw(Vec2{ 40, 60 }, Palette::Black); // 本文は黒、「開く」はオレンジ
	/// label.draw(TextStyle::Outline(4), RectF{ 40, 140, 300, 90 }, { .maxLines = 2 });
	/// @endcode
	class DrawableRichText
	{
	public:

		/// @brief 主書体と書式付きの原文を保持するラベルを作成します。
		[[nodiscard]]
		DrawableRichText(const Font& font, RichText text);

		////////////////////////////////////////////////////////////////
		//
		//	region
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左上を pos に合わせた配置領域を返します。明示的な改行だけで行を区切ります。
		[[nodiscard]]
		RectF region(Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief TextStyle の字間と行高倍率を使い、左上を pos に合わせた配置領域を返します。
		[[nodiscard]]
		RectF region(const std::same_as<TextStyle> auto& style, Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief 中心を pos に合わせた配置領域を返します。
		[[nodiscard]]
		RectF regionAt(Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief TextStyle の字間と行高倍率を使い、中心を pos に合わせた配置領域を返します。
		[[nodiscard]]
		RectF regionAt(const std::same_as<TextStyle> auto& style, Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief 先頭行のベースラインの左端を pos に合わせた配置領域を返します。
		[[nodiscard]]
		RectF regionBase(Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief TextStyle の字間と行高倍率を使い、先頭行のベースラインの左端を pos に合わせた配置領域を返します。
		[[nodiscard]]
		RectF regionBase(const std::same_as<TextStyle> auto& style, Vec2 pos = Vec2{ 0, 0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左上を pos に合わせて描画します。明示的な改行だけで行を区切ります。
		/// @param pos 配置領域の左上
		/// @param color 本文色。アルファは全区間に乗算します。@ref text_span_color "区間の色指定"
		/// @return 配置領域。配置または描画に失敗した場合は空の矩形
		RectF draw(Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief TextStyle を適用し、左上を pos に合わせて描画します。
		/// @anchor rich_text_style
		/// @param style 全体のスタイル。字間と行高倍率を配置に反映します。
		/// @param pos 配置領域の左上
		/// @param color 本文色。アルファは全区間に乗算します。
		/// @return 配置領域。配置または描画に失敗した場合は空の矩形
		/// @remark 輪郭・影・発光は MSDF の文字に適用し、配置領域には含めません。
		/// TextSpanStyle::textStyle を指定した区間はその効果を優先します。
		/// 区間色は維持し、画像、背景、下線、取り消し線には効果を付けません。
		RectF draw(const std::same_as<TextStyle> auto& style, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 左上を (x, y) に合わせて描画し、配置領域を返します。
		RectF draw(double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 全体のスタイルと左上の座標を指定して描画し、配置領域を返します。
		/// @see @ref rich_text_style "全体のスタイル"
		RectF draw(const TextStyle& style, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 中心を pos に合わせて描画し、配置領域を返します。
		RectF drawAt(Vec2 pos, const ColorF& color = Palette::White) const;

		/// @brief TextStyle を適用し、中心を pos に合わせて描画します。
		/// @see @ref rich_text_style "全体のスタイル"
		RectF drawAt(const std::same_as<TextStyle> auto& style, Vec2 pos, const ColorF& color = Palette::White) const;

		/// @brief 先頭行のベースラインの左端を pos に合わせて描画し、配置領域を返します。
		RectF drawBase(Vec2 pos, const ColorF& color = Palette::White) const;

		/// @brief TextStyle を適用し、先頭行のベースラインの左端を pos に合わせて描画します。
		/// @see @ref rich_text_style "全体のスタイル"
		RectF drawBase(const std::same_as<TextStyle> auto& style, Vec2 pos, const ColorF& color = Palette::White) const;

		/// @brief 矩形の左上から日本語禁則で折り返して描画します。
		/// @param area 配置の左上と幅・高さの上限
		/// @param color 本文色。アルファは全区間に乗算します。@ref text_span_color "区間の色指定"
		/// @return 描画結果と省略した原文の範囲。画像は原文の 1 要素として数えます。
		/// @see @ref drawable_text_area "矩形内での折り返しと省略"
		TextDrawResult draw(const RectF& area, const ColorF& color = Palette::White) const;

		/// @brief 全体のスタイルを指定して矩形に描画します。
		/// @see @ref rich_text_style "全体のスタイル"
		TextDrawResult draw(const std::same_as<TextStyle> auto& style, const std::convertible_to<RectF> auto& area, const ColorF& color = Palette::White) const;

		/// @brief 文字サイズや折り返しの規則を指定して矩形に描画します。
		/// @param area 配置する矩形
		/// @param options 配置の設定
		/// @param color 本文色。アルファは全区間に乗算します。@ref text_span_color "区間の色指定"
		/// @return 描画結果
		TextDrawResult draw(const RectF& area, const TextDrawOptions& options, const ColorF& color = Palette::White) const;

		/// @brief 全体のスタイルと折り返しの規則を指定して矩形に描画します。
		/// @see @ref rich_text_style "全体のスタイル"
		TextDrawResult draw(const TextStyle& style, const RectF& area, const TextDrawOptions& options, const ColorF& color = Palette::White) const;

		/// @brief 描画せずに全文の収まりと配置領域を調べます。同じ条件での draw() はこの配置を再利用します。
		[[nodiscard]]
		TextLayoutResult fits(const RectF& area, const TextDrawOptions& options = {}) const;

		/// @brief 全体のスタイルの字間と行高倍率を使い、全文の収まりと配置領域を調べます。
		/// @see @ref rich_text_style "全体のスタイル"
		[[nodiscard]]
		TextLayoutResult fits(const std::same_as<TextStyle> auto& style, const RectF& area) const;

		/// @brief 全体のスタイルと折り返しの規則を指定して、全文の収まりと配置領域を調べます。
		[[nodiscard]]
		TextLayoutResult fits(const TextStyle& style, const RectF& area, const TextDrawOptions& options) const;

	private:

		Font m_font;

		RichText m_text;

		struct UnboundedLayout;

		mutable std::shared_ptr<const UnboundedLayout> m_unbounded;

		mutable std::shared_ptr<detail::LabelLayout> m_layout;

		enum class Origin : uint8
		{
			TopLeft,
			Center,
			Baseline,
		};

		RectF place(const TextStyle& style, Vec2 pos, Origin origin, const ColorF* color) const;
	};
}

# include "detail/DrawableRichText.ipp"
