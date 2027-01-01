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
		/// @brief 長方形を段ごとにずらして積むれんが模様を指定します。
		/// @remark 例えば Pattern::Brick{ .size = { 160, 24 }, .rowOffset = 0.25, .variation = 0.2 } で
		/// 板ごとに色の異なる板張りの床を描けます。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Brick
		{
			/// @brief 目地の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief れんがの地の色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 目地の中心間で測ったれんが 1 個の幅と高さです。描画座標の単位でそれぞれ 0 より大きい値を指定します。
			Vec2 size{ 48, 24 };

			/// @brief 目地の幅です。描画座標の単位で 0 以上、れんがの幅と高さの小さい方以下の値を指定します。
			/// @remark 0 では目地を描きません。variation による色の変化は残ります。
			double thickness = 2.0;

			/// @brief 1 段下がるごとの右へのずれです。れんがの幅を 1 とします。0 では縦の目地がそろいます。
			double rowOffset = 0.5;

			/// @brief れんがごとの色のばらつきです。0 以上 1 以下の値を指定します。
			/// @remark 0 ではすべて background、1 では background から primary までの範囲で色が変わります。
			double variation = 0.0;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 基準のれんがの左上で縦横の目地の中心線が交わる位置です。描画座標で指定します。
			Vec2 origin{ 0, 0 };

			/// @brief れんがごとの色のばらつきを決めるシード値です。
			uint32 seed = 0;

			/// @brief 模様の描画パラメータに変換します。
			/// @return れんがの配置、色のばらつき、目地の幅を格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "Brick.ipp"
