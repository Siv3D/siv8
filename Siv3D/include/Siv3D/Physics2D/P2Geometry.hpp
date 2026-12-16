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
# include "../2DShapes.hpp"
# include "../LineString.hpp"
# include <concepts>
# include <variant>

namespace s3d
{
	namespace detail
	{
		// Keep { x, y }, { w, h } unambiguous with both world and local rectangles.
		template <class Type>
		concept P2Rectangle = (std::same_as<Type, Rect> || std::same_as<Type, RectF>);
	}

	/// @brief 線分を中心線とするカプセル
	/// @remark 両端の半円の中心を線分の端点に置きます。中心線は長さ 0 なら円になり、それ以外では 0.5 cm を超える長さが必要です。
	struct P2Capsule
	{
		/// @brief 中心線（cm）
		Line line{ 0, 0, 0, 0 };

		/// @brief 半径（cm）。正の値を指定します。
		double r = 50.0;
	};

	/// @brief 回転した角丸長方形を表す部品の図形
	struct P2OrientedRoundRect
	{
		/// @brief 中心を現在の世界座標に置いた、回転前の角丸長方形（cm）
		RoundRect rect;

		/// @brief `rect.center()` を中心とした時計回りの回転角（rad）
		double angle = 0.0;
	};

	/// @brief 折れ線の部品の図形
	struct P2ChainGeometry
	{
		/// @brief 世界座標の頂点列（cm）。閉線でも始点を末尾に重複させません。
		LineString points;

		/// @brief 終点と始点を結ぶ場合は true
		bool closed = false;

		/// @brief 片面からだけ衝突する場合は true
		bool oneSided = false;
	};

	/// @brief 重なり検索および形状キャストに使える単一の凸形状
	/// @remark 四角形は凸である必要があります。線分に厚さはありません。
	using P2QueryShape = std::variant<Circle, RectF, RoundRect, P2Capsule, Line, Triangle, Quad>;
}
