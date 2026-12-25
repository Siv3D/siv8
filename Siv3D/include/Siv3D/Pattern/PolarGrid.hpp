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
# include "../Common.hpp"
# include "../MathConstants.hpp"
# include "PatternParameters.hpp"

namespace s3d
{
	namespace Pattern
	{
		/// @brief 同心円と等角度の放射線を同じ太さで描く極座標の格子模様を指定します。
		/// @remark 半透明の格子線を使っても交点で色が重なりません。
		/// @remark 透明な背景に少数の円や放射線を描く場合は、`Circle::drawFrame()` と `Line::draw()` を使うと、
		/// 線の間の計算を省けます。線ごとに描くと交点では色が重なります。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct PolarGrid
		{
			/// @brief 格子線の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 同心円の半径の間隔です。描画座標の単位で 0 より大きい値を指定します。
			double pitch = 32.0;

			/// @brief 同心円と放射線の線幅です。描画座標の単位で 0 以上 pitch 以下の値を指定します。
			/// @remark 0 では背景のみ、pitch では全体が格子線の色になります。
			double thickness = 2.0;

			/// @brief 中心から伸びる放射線の本数です。1 以上の値を指定します。
			uint32 rayCount = 16;

			/// @brief 格子の中心です。描画座標で指定します。図形の外側にも置けます。
			Vec2 center{ 0, 0 };

			/// @brief 最初の放射線の向きです。真上から時計回りの角度をラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 模様の描画パラメータに変換します。
			/// @return 格子の中心、同心円の間隔、放射線の配置、線幅を格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "PolarGrid.ipp"
