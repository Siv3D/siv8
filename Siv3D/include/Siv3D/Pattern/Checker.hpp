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
		/// @brief 市松の模様を指定します。
		/// @remark 両方の強度を 1 にすると 2 色の市松模様になります。片方の強度だけを 0 にすると縞模様になります。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Checker
		{
			/// @brief 市松模様の基準色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 交互に配置するもう一方の色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 正方形 1 マスの一辺の長さです。描画座標の単位で 0 より大きい値を指定します。
			double scale = 16.0;

			/// @brief 横縞の強さです。0～1 で指定します。
			double horizontalIntensity = 1.0;

			/// @brief 縦縞の強さです。0～1 で指定します。
			double verticalIntensity = 1.0;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 模様の軸に沿った移動量です。1 マスの幅を 1 として指定します。
			/// @remark 既定の強度では、横に 1 マスずらすと 2 色が入れ替わり、2 マスで元に戻ります。
			Vec2 offset{ 0, 0 };

			/// @brief 市松模様の描画パラメータに変換します。
			/// @return 2 色と各方向の強さ、配置を格納した描画パラメータ
			[[nodiscard]]
			operator PatternParameters() const noexcept
			{
				return{
					.primaryColor = primary.toFloat4(),
					.backgroundColor = background.toFloat4(),
					.uvTransform = Mat3x2::Rotate(-angle).scaled(1.0 / scale).translated(-offset),
					.param0 = static_cast<float>(verticalIntensity),
					.param1 = static_cast<float>(horizontalIntensity),
					.type = PatternType::Checker
				};
			}
		};
	}
}
