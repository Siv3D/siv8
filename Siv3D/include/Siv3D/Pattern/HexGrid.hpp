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
		/// @brief 正六角形を敷き詰めた格子模様を指定します。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct HexGrid
		{
			/// @brief 格子線の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 六角形の内側の色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 辺を共有する六角形の中心間の距離です。描画座標の単位で 0 より大きい値を指定します。
			double scale = 20.0;

			/// @brief 格子線の太さを決める倍率です。0～2 の範囲で、大きいほど線が太くなります。
			/// @remark 線幅の目安は `scale * thicknessScale / 2` です。描画時の倍率によって見た目の太さが変わります。
			double thicknessScale = 0.2;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 模様の軸に沿った移動量です。六角形の中心間の距離を 1 として指定します。
			Vec2 offset{ 0, 0 };

			/// @brief 六角形の格子模様の描画パラメータに変換します。
			/// @return 格子線の色、太さ、配置と内側の色を格納した描画パラメータ
			[[nodiscard]]
			operator PatternParameters() const noexcept
			{
				return{
					.primaryColor = primary.toFloat4(),
					.backgroundColor = background.toFloat4(),
					.uvTransform = Mat3x2::Rotate(-angle).scaled(1.0 / scale).translated(-offset),
					.param0 = (0.5f - static_cast<float>(thicknessScale) * 0.25f),
					.param1 = 0.0f,
					.type = PatternType::HexGrid
				};
			}
		};
	}
}
