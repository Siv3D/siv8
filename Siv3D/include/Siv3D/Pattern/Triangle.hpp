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
		/// @brief 正三角形を上下交互に敷き詰める模様です。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Triangle
		{
			/// @brief `angle` が 0 のときに下を向く正三角形の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief `angle` が 0 のときに上を向く正三角形の色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 正三角形の一辺の長さです。描画座標の単位で 0 より大きい値を指定します。
			double scale = 16.0;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 模様の軸に沿った移動量です。正三角形の一辺の長さを 1 として指定します。
			Vec2 offset{ 0, 0 };

			/// @brief 三角形の模様の描画パラメータに変換します。
			/// @return 2 色と正三角形の大きさ、配置を格納した描画パラメータ
			[[nodiscard]]
			operator PatternParameters() const noexcept
			{
				return{
					.primaryColor = primary.toFloat4(),
					.backgroundColor = background.toFloat4(),
					.uvTransform = Mat3x2::Rotate(-angle).scaled(1.0 / scale).translated(-offset),
					.param0 = 0.0f,
					.param1 = 0.0f,
					.type = PatternType::Triangle
				};
			}
		};
	}
}
