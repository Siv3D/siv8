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
# include <array>
# include <bit>
# include "../Common.hpp"
# include "PatternParameters.hpp"

namespace s3d
{
	namespace Pattern
	{
		/// @brief 8×8 ドットの 2 色の絵柄を繰り返すタイル模様を指定します。
		/// @remark 既定の絵柄はハートです。ドットの境界を画面のピクセル境界に合わせると、絵柄がくっきりと表示されます。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct PixelTile
		{
			/// @brief ビットが 1 のドットの色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief ビットが 0 のドットの色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 絵柄の各行を上から順に 1 バイトずつ指定します。最上位ビットが左端です。
			/// @remark 例えば 0b11000001 の行では、左端の 2 ドットと右端の 1 ドットが primary になります。
			std::array<uint8, 8> rows{ 0x00, 0x24, 0x7E, 0x7E, 0x7E, 0x3C, 0x18, 0x00 };

			/// @brief 正方形のドット 1 個の一辺の長さです。描画座標の単位で 0 より大きい値を指定します。
			double pixelSize = 4.0;

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 基準のタイルの左上の頂点です。描画座標で指定します。
			Vec2 origin{ 0, 0 };

			/// @brief 模様の描画パラメータに変換します。
			/// @return タイルの絵柄、配置、ドットの大きさを格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "PixelTile.ipp"
