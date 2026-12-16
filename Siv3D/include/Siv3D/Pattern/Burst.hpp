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
		/// @brief 中心から等角度で広がる放射状の縞模様を指定します。
		/// @remark 例えば Pattern::Burst{ .center = rect.center(), .angle = Scene::Time() * 10_deg } で
		/// 長方形の中心を軸に回転する模様を描けます。
		/// @remark `rayRatio` を小さくしても、模様を計算する範囲は変わりません。
		/// 画面全体に細い帯を描き、帯の間を透明にする場合は、`Circle::drawPie()` で帯だけを描くと
		/// GPU 負荷を抑えられることがあります。扇形の数に応じて CPU の処理は増えます。
		/// 中心付近で帯が密集する部分を滑らかに描くには `Burst` が適しています。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Burst
		{
			/// @brief 放射状の帯の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 帯の間の色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 1 周に並べる帯の本数です。1 以上の値を指定します。
			uint32 rayCount = 16;

			/// @brief 1 周期の角度に占める帯の割合です。0 以上 1 以下の値を指定します。
			/// @remark 0 では背景色のみ、1 では帯の色のみになります。
			double rayRatio = 0.5;

			/// @brief 放射の中心を描画座標で指定します。図形の外側にも置けます。
			Vec2 center{ 0, 0 };

			/// @brief 最初の帯の中心線の向きです。真上から時計回りの角度をラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 模様の描画パラメータに変換します。
			/// @pre 各数値は有限で、各メンバに記載された条件を満たす必要があります。
			/// @return 帯の配置と幅を格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "Burst.ipp"
