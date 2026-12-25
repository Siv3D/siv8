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
# include <cmath>
# include "../Common.hpp"
# include "PatternParameters.hpp"

namespace s3d
{
	namespace Pattern
	{
		/// @brief 星やハートなどの図形を等間隔に並べた模様を指定します。
		/// @remark 図形の向きを変えずに並びだけを傾けるには、motifAngle に angle の符号を反転した値を指定します。
		/// @remark 透明な背景に少数の星を描く場合は、`Shape2D::Star()` で作った星を各位置に描くと、
		/// 星の間の計算を省けます。図形の輪郭に沿って模様を切り抜く場合は Motif が適しています。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Motif
		{
			/// @brief 並べる図形の種類です。
			enum class Shape : uint8
			{
				/// @brief 十字
				Plus,

				/// @brief ひし形
				Diamond,

				/// @brief 5 つの角を持つ星
				Star,

				/// @brief 4 つの角を持つきらめき
				Sparkle,

				/// @brief ハート
				Heart,

				/// @brief 花びらが 5 枚の花
				Flower,
			};

			/// @brief 図形の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 並べる図形の種類です。
			Shape shape = Shape::Star;

			/// @brief 同じ段の図形の中心間隔と、段の間隔です。描画座標の単位で 0 より大きい値を指定します。
			double pitch = 40.0;

			/// @brief 各図形が収まる円の直径です。描画座標の単位で 0 以上 pitch 以下の値を指定します。
			/// @remark 0 では背景のみになります。
			double size = 20.0;

			/// @brief 各図形をその中心のまわりに時計回りに回す角度です。ラジアンで指定します。
			double motifAngle = 0.0_deg;

			/// @brief 1 段下がるごとの右へのずれです。pitch を 1 とします。0.5 では互い違いに並びます。
			double rowOffset = 0.5;

			/// @brief 模様全体の時計回りの回転角度です。図形の向きも一緒に回ります。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 基準の図形の中心です。描画座標で指定します。
			Vec2 origin{ 0, 0 };

			/// @brief 模様の描画パラメータに変換します。
			/// @return 図形の種類、大きさ、向き、配置を格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "Motif.ipp"
