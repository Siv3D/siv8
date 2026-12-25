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
# include "../Utility.hpp"
# include "PatternParameters.hpp"

namespace s3d
{
	namespace Pattern
	{
		/// @brief 山形の折れ線を等間隔に並べたジグザグ模様を指定します。
		/// @remark angle が 0 のとき、origin を基準に (0, -amplitude) の山と
		/// (wavelength / 2, amplitude) の谷を交互に結びます。90_deg で右向きの山形になります。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Zigzag
		{
			/// @brief 折れ線の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 折れ線を並べる間隔です。描画座標の単位で 0 より大きい値を指定します。
			double pitch = 24.0;

			/// @brief 各線分に垂直な方向で測った線幅です。描画座標の単位で 0 以上 pitch 以下の値を指定します。
			/// @remark 0 では背景のみになります。傾きが急なほど、小さな線幅でも隣の線に接して全面が折れ線の色になります。
			double thickness = 6.0;

			/// @brief 山から谷までの高低差の半分です。描画座標の単位で 0 以上の値を指定します。
			/// @remark 0 では直線の縞模様になります。
			double amplitude = 10.0;

			/// @brief 山から次の山までの距離です。描画座標の単位で 0 より大きい値を指定します。
			double wavelength = 40.0;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 山の真下にある、山と谷の中間の高さの点です。描画座標で指定します。
			Vec2 origin{ 0, 0 };

			/// @brief 模様の描画パラメータに変換します。
			/// @return 折れ線の配置、太さ、形状を格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "Zigzag.ipp"
