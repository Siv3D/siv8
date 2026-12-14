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
		/// @brief 縦横の破線で正方形の格子を描く模様です。
		/// @remark 各交点に縦横の線分の中心が重なります。線分の両端は平らです。
		/// 例えば Pattern::DashedGrid{ .dashesPerCell = 1, .dashRatio = 0.25 } で交点に十字を描けます。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct DashedGrid
		{
			/// @brief 破線の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 格子の間隔です。描画座標の単位で 0 より大きい値を指定します。
			double pitch = 48.0;

			/// @brief 破線の幅です。描画座標の単位で 0 以上 pitch 以下の値を指定します。
			/// @remark 0 では背景のみになります。
			double thickness = 2.0;

			/// @brief 格子の 1 辺に収める破線の周期数です。1 以上の値を指定します。
			uint32 dashesPerCell = 4;

			/// @brief 破線の 1 周期 (pitch / dashesPerCell) のうち線を描く割合です。
			/// @remark 0 以上 1 以下の値を指定します。0 では背景のみ、1 では実線の格子になります。
			double dashRatio = 0.5;

			/// @brief 模様全体の回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 基準となる格子の交点です。描画座標で指定します。
			Vec2 origin{ 0, 0 };

			/// @brief 模様の描画パラメータに変換します。
			/// @pre 各数値は有限で、各メンバに記載された条件を満たす必要があります。
			/// @return 格子の配置と破線の形状を格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "DashedGrid.ipp"
