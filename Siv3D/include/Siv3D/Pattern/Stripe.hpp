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
		/// @brief 縞の模様を指定します。
		/// @remark 広い範囲に細い縦縞や横縞を数本だけ描く場合は、帯ごとに `RectF::draw()` を使うと、
		/// 透明な隙間の描画を省けます。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Stripe
		{
			ColorF primary{ 1.0, 1.0 };

			ColorF background{ 0.0, 0.0 };

			double scale = 20.0;

			double thicknessScale = 0.2;

			double angle = 0.0_deg;

			Vec2 offset{ 0, 0 };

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
