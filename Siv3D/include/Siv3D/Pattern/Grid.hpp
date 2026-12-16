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
# include "PatternParameters.hpp"

namespace s3d
{
	namespace Pattern
	{
		/// @brief 格子の模様を指定します。
		/// @remark 背景が透明で格子の間隔が広い場合は、縦横の線を `Line::draw()` で個別に描くと、
		/// 隙間の描画を省けます。半透明の線で交点の重ね塗りを避けたい場合は `Grid` が適しています。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Grid
		{
			/// @brief 格子線の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 隣り合う平行な格子線の中心間の距離です。描画座標の単位で 0 より大きい値を指定します。
			double scale = 20.0;

			/// @brief 格子の間隔の半分を 1 とした線幅の倍率です。線幅は `scale * thicknessScale / 2` です。
			/// @remark 0 では背景のみ、2 では全面が格子線の色になります。
			double thicknessScale = 0.2;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 模様の軸に沿った移動量です。格子の間隔を 1 として指定します。
			/// @remark 既定では (10, 10) に交点があります。`offset = { 0.5, 0.5 }` で原点にも交点を置けます。
			Vec2 offset{ 0, 0 };

			/// @brief 格子模様の描画パラメータに変換します。
			/// @return 格子線の色、幅、配置と背景色を格納した描画パラメータ
			[[nodiscard]]
			operator PatternParameters() const noexcept
			{
				return{
					.primaryColor = primary.toFloat4(),
					.backgroundColor = background.toFloat4(),
					.uvTransform = Mat3x2::Rotate(-angle).scaled(1.0 / scale).translated(-offset),
					.param0 = (static_cast<float>(thicknessScale) * 0.5f),
					.param1 = 0.0f,
					.type = PatternType::Grid
				};
			}
		};
	}
}
