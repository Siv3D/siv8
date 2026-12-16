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
# include "Concepts.hpp"
# include "2DShapes.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	FloatRect
	//
	////////////////////////////////////////////////////////////////

	/// @brief 左・上・右・下の各辺の座標を float 型で持つ長方形
	/// @remark `FloatRect{ 10, 20, 30, 40 }` の右下は `(30, 40)` です。
	/// 位置とサイズから指定する場合は `FloatRect{ RectF{ 10, 20, 30, 40 } }` と書くと、右下は `(40, 60)` になります。
	/// @remark 各辺の座標は大小順に並べ替えません。例えば `FloatRect{ 1, 0, 0, 1 }` を UV 矩形に使うと画像が左右反転します。
	struct FloatRect
	{
		/// @brief 左辺の X 座標
		float left;

		/// @brief 上辺の Y 座標
		float top;

		/// @brief 右辺の X 座標
		float right;

		/// @brief 下辺の Y 座標
		float bottom;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		FloatRect() = default;

		/// @brief 4 辺の座標から長方形を作成します。
		/// @param left 左辺の X 座標
		/// @param top 上辺の Y 座標
		/// @param right 右辺の X 座標
		/// @param bottom 下辺の Y 座標
		[[nodiscard]]
		constexpr FloatRect(float left, float top, float right, float bottom) noexcept;

		/// @brief 4 辺の座標を float 型に変換して長方形を作成します。
		/// @param left 左辺の X 座標
		/// @param top 上辺の Y 座標
		/// @param right 右辺の X 座標
		/// @param bottom 下辺の Y 座標
		[[nodiscard]]
		constexpr FloatRect(Concept::Arithmetic auto left, Concept::Arithmetic auto top, Concept::Arithmetic auto right, Concept::Arithmetic auto bottom) noexcept;

		/// @brief 長方形の位置とサイズから 4 辺の座標を求めます。
		/// @param rect 変換元の長方形
		[[nodiscard]]
		explicit constexpr FloatRect(const Rect& rect) noexcept;

		/// @brief 長方形の位置とサイズから 4 辺の座標を求めます。
		/// @param rect 変換元の長方形
		[[nodiscard]]
		explicit constexpr FloatRect(const RectF& rect) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isFinite
		//
		////////////////////////////////////////////////////////////////

		/// @brief left, top, right, bottom のすべてが有限値であるかを返します。
		/// @return NaN または無限大の成分を含まない場合 true, それ以外の場合は false
		/// @remark 辺の大小関係や長方形の面積は検査しません。
		[[nodiscard]]
		bool isFinite() const noexcept;
	};
}

# include "detail/FloatRect.ipp"

