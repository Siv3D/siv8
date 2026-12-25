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
		/// @brief 円弧を段ごとに重ねたうろこ模様を指定します。
		/// @remark ringCount を 1 にするとうろこや瓦、複数にすると青海波を描けます。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Scales
		{
			/// @brief 円弧の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 一番外側の円弧の半径です。描画座標の単位で 0 より大きい値を指定します。
			/// @remark 同じ段の円の中心間隔は半径の 2 倍、段の間隔は半径の半分です。
			double radius = 32.0;

			/// @brief うろこ 1 枚に描く同心円の本数です。1 以上の値を指定します。
			uint32 ringCount = 3;

			/// @brief 同心円の間隔に占める線幅の割合です。0 以上 1 以下の値を指定します。
			/// @remark 0 では背景色のみ、1 では円弧の色のみになります。
			double ringRatio = 0.35;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。0 では円弧が上に膨らみます。
			double angle = 0.0_deg;

			/// @brief 基準の円の中心です。描画座標で指定します。
			Vec2 origin{ 0, 0 };

			/// @brief 模様の描画パラメータに変換します。
			/// @return うろこの配置と円弧の本数、太さを格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "Scales.ipp"
