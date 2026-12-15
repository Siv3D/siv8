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
		/// @brief 等間隔の縞模様を指定します。
		/// @remark 既定では幅 2、周期 20 の縦縞を描きます。帯の中心は `x = 10, 30, 50, ...` です。
		/// @remark 広い範囲に細い縦縞や横縞を数本だけ描く場合は、帯ごとに `RectF::draw()` を使うと、
		/// 透明な隙間の描画を省けます。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Stripe
		{
			/// @brief 帯の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 隣り合う帯の中心間の距離です。描画座標の単位で 0 より大きい値を指定します。
			double scale = 20.0;

			/// @brief 間隔の半分を 1 とした帯幅の倍率です。帯幅は `scale * thicknessScale / 2` です。
			/// @remark 0 では背景のみ、1 では帯と隙間が同じ幅、2 では全面が帯の色になります。
			double thicknessScale = 0.2;

			/// @brief 縦縞を基準とする時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief `offset.x` は帯に垂直な方向の移動量です。縞の 1 周期を 1 として指定します。
			/// @remark `angle` が 0 のとき、正の値で右に移動します。`offset.y` は描画に影響しません。
			Vec2 offset{ 0, 0 };

			/// @brief 縞模様の描画パラメータに変換します。
			/// @return 帯の色、幅、配置と背景色を格納した描画パラメータ
			[[nodiscard]]
			operator PatternParameters() const noexcept
			{
				return{
					.primaryColor = primary.toFloat4(),
					.backgroundColor = background.toFloat4(),
					.uvTransform = Mat3x2::Rotate(-angle).scaled(1.0 / scale).translated(-offset),
					.param0 = (static_cast<float>(thicknessScale) * 0.5f),
					.param1 = 0.0f,
					.type = PatternType::Stripe
				};
			}
		};
	}
}
