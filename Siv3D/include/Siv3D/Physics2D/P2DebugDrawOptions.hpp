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
# include "../Optional.hpp"

namespace s3d
{
	/// @brief 2D 物理演算のデバッグ描画設定
	/// @remark `world.drawDebug({ .drawJoints = true, .drawContactNormals = true })` で、子形状の輪郭にジョイントと接触法線を重ねて確認できます。
	/// @remark 線幅と点の直径、接触法線の長さは画面上の描画単位です。非一様な拡大縮小やせん断では近似になります。
	/// @see P2World::drawDebug()
	struct P2DebugDrawOptions
	{
		/// @brief 描画候補を絞り込む世界座標の範囲（cm）。省略すると現在の可視範囲を使用し、幅または高さが 0 以下なら描画しません。
		Optional<RectF> bounds;

		/// @brief センサーを含め、子形状ごとの輪郭を描きます。
		bool drawShapes = true;

		/// @brief 形状の空間検索に使う、余白を含む軸平行境界ボックスを描きます。
		bool drawBounds = false;

		/// @brief 描画範囲にかかる物体のジョイントを描きます。接続点や可動範囲など、種類に応じて表示が変わります。
		bool drawJoints = false;

		/// @brief 接触点を描きます。接触イベントを有効にする必要はありません。
		bool drawContacts = false;

		/// @brief 接触点と接触法線を描きます。
		bool drawContactNormals = false;

		/// @brief 片面の折れ線の輪郭に、衝突する側を向く法線を加えます。
		bool drawChainNormals = false;

		/// @brief 動的物体の重心に物体の座標軸を描きます。
		bool drawCenters = false;

		/// @brief 物理演算で同時に解けるグループごとに接触点を色分けします。
		bool drawGraphColors = false;

		/// @brief 接触やジョイントで結ばれた物体群の境界ボックスを描きます。
		bool drawIslands = false;

		/// @brief 線幅。0 以下なら線を描きません。
		double lineWidth = 1.5;

		/// @brief 点の直径。0 以下なら点を描きません。
		double pointSize = 5.0;

		/// @brief 接触法線の長さ。0 以下なら接触法線を描きません。
		double normalLength = 20.0;
	};
}
