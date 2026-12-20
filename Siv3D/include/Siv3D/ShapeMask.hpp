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
# include "Image.hpp"
# include "Optional.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	class Shape2D;
	class Polygon;

	/// @brief 図形から白いマスク画像を作るときの設定
	struct ShapeMaskOptions
	{
		/// @brief 図形の原点を置く局所座標。省略時は画像の中心（幅 / 2, 高さ / 2）
		Optional<Vec2> origin;

		/// @brief 輪郭を中心とした枠の太さ（ピクセル）。省略時は塗りつぶし、0 以下では透明
		Optional<double> thickness;

		/// @brief 輪郭のアンチエイリアス
		EnableAntialiasing antialiasing = EnableAntialiasing::Yes;
	};

	namespace ImageProcessing
	{
		/// @brief Shape2D の頂点列を閉じた輪郭として白いマスクを作ります。
		/// @anchor shape_mask
		/// @param shape 原点を基準にした図形。三角形の添字は使いません。
		/// @param size 出力サイズ（ピクセル）
		/// @param options 原点、塗りまたは枠、アンチエイリアス
		/// @return 被覆率を RGBA すべてに入れた乗算済みの白い画像。無効なサイズなら空の画像
		/// @remark 塗りは偶奇規則です。枠は角を丸め、重なりも一度だけ描きます。範囲外は切り捨てます。
		/// @remark 例: `Texture{ ImageProcessing::ShapeMask(Shape2D::Star(30), { 64, 64 }) }`。再度のアルファ乗算は不要です。
		[[nodiscard]]
		Image ShapeMask(const Shape2D& shape, Size size, const ShapeMaskOptions& options = {});

		/// @brief 出力先全体を透明な黒で消去してから Shape2D のマスクを書き込みます。
		/// @return 出力先が空なら false、それ以外は true。図形が空なら透明な黒になります。
		/// @see @ref shape_mask
		bool ShapeMask(const Shape2D& shape, MutableImageView dst, const ShapeMaskOptions& options = {});

		/// @brief 穴を含む Polygon の白いマスクを作ります。
		/// @see @ref shape_mask
		[[nodiscard]]
		Image ShapeMask(const Polygon& polygon, Size size, const ShapeMaskOptions& options = {});

		/// @brief 出力先全体を消去して Polygon のマスクを書き込みます。出力先が空なら false を返します。
		/// @see @ref shape_mask
		bool ShapeMask(const Polygon& polygon, MutableImageView dst, const ShapeMaskOptions& options = {});

		/// @brief 点列を閉じて白いマスクを作ります。3 点未満は透明な黒になります。
		/// @see @ref shape_mask
		[[nodiscard]]
		Image ShapeMask(std::span<const Vec2> points, Size size, const ShapeMaskOptions& options = {});

		/// @brief 出力先全体を消去して閉じた点列のマスクを書き込みます。出力先が空なら false を返します。
		/// @see @ref shape_mask
		bool ShapeMask(std::span<const Vec2> points, MutableImageView dst, const ShapeMaskOptions& options = {});
	}
}
