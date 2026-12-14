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
					.type = PatternType::Grid
				};
			}
		};
	}
}
