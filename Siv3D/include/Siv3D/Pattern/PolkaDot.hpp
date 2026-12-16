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
		/// @brief 水玉を正方格子状に並べる模様です。
		/// @remark 既定では (10, 10) に水玉の中心があります。`offset = { 0.5, 0.5 }` で原点に中心を合わせられます。
		/// @par 種類の異なる模様を共通の配列に入れて描く例
		/// @code
		/// # include <Siv3D.hpp>
		///
		/// void Main()
		/// {
		/// 	const ColorF ink{ 0.12, 0.18, 0.32 };
		/// 	const PatternParameters patterns[] = {
		/// 		Pattern::PolkaDot{ Palette::Skyblue, ink, 24, 0.7 },
		/// 		Pattern::Checker{ Palette::Orange, ink, 20 },
		/// 		Pattern::Grid{ Palette::Aquamarine, ink, 24, 0.3 },
		/// 		Pattern::Triangle{ Palette::Pink, ink, 32 },
		/// 		Pattern::HexGrid{ Palette::Gold, ink, 28, 0.3 },
		/// 	};
		///
		/// 	while (System::Update())
		/// 	{
		/// 		for (int32 i = 0; i < 5; ++i)
		/// 		{
		/// 			RoundRect{ 48 + 144 * i, 140, 128, 320, 32 }.draw(patterns[i]);
		/// 		}
		/// 	}
		/// }
		/// @endcode
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct PolkaDot
		{
			/// @brief 水玉の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 隣り合う水玉の中心間の距離です。描画座標の単位で 0 より大きい値を指定します。
			double scale = 20.0;

			/// @brief 水玉の大きさを決める倍率です。直径は `scale * radiusScale / Math::Sqrt2` です。
			/// @remark 0 では背景のみになり、`Math::Sqrt2` で隣り合う水玉が接します。
			double radiusScale = 0.2;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 模様の軸に沿った移動量です。水玉の中心間の距離を 1 として指定します。
			Vec2 offset{ 0, 0 };

			/// @brief 水玉模様の描画パラメータに変換します。
			/// @return 水玉の色、配置、大きさと背景色を格納した描画パラメータ
			[[nodiscard]]
			operator PatternParameters() const noexcept
			{
				return{
					.primaryColor = primary.toFloat4(),
					.backgroundColor = background.toFloat4(),
					.uvTransform = Mat3x2::Rotate(-angle).scaled(1.0 / scale).translated(-offset),
					.param0 = (static_cast<float>(radiusScale) * 0.5f * Math::Constants::Sqrt2_v<float>),
					.param1 = 0.0f,
					.type = PatternType::PolkaDot
				};
			}
		};
	}
}
