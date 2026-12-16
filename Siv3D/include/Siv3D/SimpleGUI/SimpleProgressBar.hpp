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
# include "../Array.hpp"
# include "../TriangleIndex.hpp"
# include "ISimpleGUIElement.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	SimpleProgressBar
	//
	////////////////////////////////////////////////////////////////

	class SimpleProgressBar : public ISimpleGUIElement
	{
	public:

		static constexpr double DefaultWidth = 116.0;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		SimpleProgressBar() = default;

		[[nodiscard]]
		SimpleProgressBar(double progress, const Vec2& pos, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleProgressBar(double progress, const Vec2& pos, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleProgressBar(double progress, const Vec2& pos, double width, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleProgressBar(double progress, const Vec2& pos, double width, bool enabled, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleProgressBar(double progress, const Vec2& pos, Anchor anchor, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleProgressBar(double progress, const Vec2& pos, Anchor anchor, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleProgressBar(double progress, const Vec2& pos, Anchor anchor, double width, Theme theme = Theme::Light);

		[[nodiscard]]
		SimpleProgressBar(double progress, const Vec2& pos, Anchor anchor, double width, bool enabled, Theme theme = Theme::Light);

		/// @brief 現在値と合計から進捗率を計算し、プログレスバーを作成します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		[[nodiscard]]
		SimpleProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Theme theme = Theme::Light);

		/// @brief 有効状態を指定して、現在値と合計からプログレスバーを作成します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		[[nodiscard]]
		SimpleProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief 幅を指定して、現在値と合計からプログレスバーを作成します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		[[nodiscard]]
		SimpleProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, double width, Theme theme = Theme::Light);

		/// @brief 幅と有効状態を指定して、現在値と合計からプログレスバーを作成します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		[[nodiscard]]
		SimpleProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, double width, bool enabled, Theme theme = Theme::Light);

		/// @brief アンカーを指定して、現在値と合計からプログレスバーを作成します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		[[nodiscard]]
		SimpleProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Anchor anchor, Theme theme = Theme::Light);

		/// @brief アンカーと有効状態を指定して、現在値と合計からプログレスバーを作成します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		[[nodiscard]]
		SimpleProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Anchor anchor, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief アンカーと幅を指定して、現在値と合計からプログレスバーを作成します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		[[nodiscard]]
		SimpleProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Anchor anchor, double width, Theme theme = Theme::Light);

		/// @brief アンカー、幅、有効状態を指定して、現在値と合計からプログレスバーを作成します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		[[nodiscard]]
		SimpleProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Anchor anchor, double width, bool enabled, Theme theme = Theme::Light);

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		virtual ~SimpleProgressBar() override = default;

		////////////////////////////////////////////////////////////////
		//
		//	setWidth, getWidth
		//
		////////////////////////////////////////////////////////////////

		virtual SimpleProgressBar& setWidth(double width);

		[[nodiscard]]
		virtual double getWidth() const;

		////////////////////////////////////////////////////////////////
		//
		//	setProgress, getProgress
		//
		////////////////////////////////////////////////////////////////

		virtual SimpleProgressBar& setProgress(double progress);

		/// @anchor simple_progress_ratio
		/// @brief 現在値と合計から進捗率を設定します。
		/// @param current 現在値（`bool` を除く数値）
		/// @param total 合計（`bool` を除く 0 以外の数値）
		/// @remark `current` と `total` は異なる型でも指定できます。進捗率は `current / total` を実数で計算し、[0, 1] に収めます。
		/// @return *this
		SimpleProgressBar& setProgress(Concept::Number auto current, Concept::Number auto total);

		[[nodiscard]]
		virtual double getProgress() const;

		////////////////////////////////////////////////////////////////
		//
		//	region
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual RectF region() const override;

	protected:

		////////////////////////////////////////////////////////////////
		//
		//	updateBase
		//
		////////////////////////////////////////////////////////////////

		virtual bool updateBase() override;

		////////////////////////////////////////////////////////////////
		//
		//	drawBase
		//
		////////////////////////////////////////////////////////////////

		virtual void drawBase() const override;

	private:

		double m_width;

		struct State
		{
			double progress = 0.0;
		} m_state;

		mutable struct Cache
		{
			RoundRect track{};
			Array<Vec2> outline;
			Array<Float2> vertices;
			Array<TriangleIndex> indices;
		} m_cache;
	};
}

# include "SimpleProgressBar.ipp"
