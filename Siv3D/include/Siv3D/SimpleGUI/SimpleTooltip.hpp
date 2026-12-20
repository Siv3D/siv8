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
# include "../TextLayout.hpp"
# include "ISimpleGUIElement.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	SimpleTooltip
	//
	////////////////////////////////////////////////////////////////

	/// @brief 説明文をオーバーレイに表示する吹き出しです。
	/// @remark 幅を省略するか `none` を指定すると、明示的な改行だけで行を分け、最も長い行に幅を合わせます。
	/// 幅を指定すると、吹き出しの幅から左右の余白を除いた範囲で、日本語の禁則処理に従って折り返します。
	/// 1 文字や分割できない部分が収まらない場合も、省略せずに枠を越えて描画します。
	/// 空の文字列や末尾の改行に続く空行にも 1 行分の高さを確保します。
	class SimpleTooltip : public ISimpleGUIElement
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		SimpleTooltip() = default;

		[[nodiscard]]
		SimpleTooltip(StringView text, const Vec2& pos, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleTooltip(StringView text, const Vec2& pos, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleTooltip(StringView text, const Vec2& pos, const Optional<double>& width, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleTooltip(StringView text, const Vec2& pos, const Optional<double>& width, bool enabled, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleTooltip(StringView text, const Vec2& pos, Anchor anchor, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleTooltip(StringView text, const Vec2& pos, Anchor anchor, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleTooltip(StringView text, const Vec2& pos, Anchor anchor, const Optional<double>& width, Theme theme = Theme::Light);

		/// @brief 表示位置と幅を指定して吹き出しを作成します。
		/// @param text 表示する文字列
		/// @param pos 吹き出しの矢印の先端。中央揃えの場合は吹き出しの中心
		/// @param anchor 位置に合わせる基準点
		/// @param width 左右の余白を含む吹き出しの幅（ピクセル、0 以上）。`none` で自動調整
		/// @param enabled 操作を受け付けるか
		/// @param theme 配色と形状
		[[nodiscard]]
		SimpleTooltip(StringView text, const Vec2& pos, Anchor anchor, const Optional<double>& width, bool enabled, Theme theme = Theme::Light);

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		virtual ~SimpleTooltip() override = default;

		////////////////////////////////////////////////////////////////
		//
		//	setText, getText
		//
		////////////////////////////////////////////////////////////////

		/// @brief 表示する文字列を変更します。
		/// @param text 新しい文字列
		/// @return *this
		virtual SimpleTooltip& setText(StringView text);

		/// @brief 自動改行を含まない元の文字列を返します。
		[[nodiscard]]
		virtual const String& getText() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setWidth, getWidth
		//
		////////////////////////////////////////////////////////////////

		/// @brief 吹き出しの幅を変更し、本文の折り返しを調整します。
		/// @param width 左右の余白を含む幅（ピクセル、0 以上）。`none` で自動調整
		/// @return *this
		virtual SimpleTooltip& setWidth(const Optional<double>& width);

		/// @brief 指定した幅を返します。自動調整の場合は `none` を返します。
		[[nodiscard]]
		virtual const Optional<double>& getWidth() const;

		////////////////////////////////////////////////////////////////
		//
		//	region, regionOverlay
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual RectF region() const override;

		/// @brief 折り返しと余白を含む吹き出しの矩形を返します。矢印は含みません。
		[[nodiscard]]
		virtual RectF regionOverlay() const;

	protected:

		////////////////////////////////////////////////////////////////
		//
		//	updateBase, updateOverlay
		//
		////////////////////////////////////////////////////////////////

		virtual bool updateBase() override;

		virtual bool updateOverlay() override;

		////////////////////////////////////////////////////////////////
		//
		//	drawBase, drawOverlay
		//
		////////////////////////////////////////////////////////////////

		virtual void drawBase() const override;

		virtual void drawOverlay() const override;

		String m_text;

		Optional<double> m_width;

		mutable struct Cache
		{
			double textWidth = 0.0;
			double fontSize = 0.0;
			TextLayout layout;
		} m_cache;

	private:

		void updateLayout(const GUIShapeStyle& shapeStyle) const;
	};
}

# include "SimpleTooltip.ipp"
