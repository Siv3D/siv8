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
		/// @brief 中心から渦を巻いて広がる帯の模様を指定します。
		/// @remark clockwise が true のとき、angle を増やすと帯が中心へ吸い込まれ、減らすと外へ広がるように見えます。
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct Spiral
		{
			/// @brief 帯の色です。
			ColorF primary{ 1.0, 1.0 };

			/// @brief 背景色です。
			ColorF background{ 0.0, 0.0 };

			/// @brief 中心から外に向かって測った隣り合う帯の間隔です。描画座標の単位で 0 より大きい値を指定します。
			double pitch = 32.0;

			/// @brief 間隔に占める帯の幅の割合です。0 以上 1 以下の値を指定します。
			/// @remark 0 では背景色のみ、1 では帯の色のみになります。
			double bandRatio = 0.5;

			/// @brief 渦の腕の本数です。1 以上の値を指定します。
			uint32 armCount = 1;

			/// @brief 外へ向かって時計回りに巻く場合は true、反時計回りに巻く場合は false を指定します。
			bool clockwise = true;

			/// @brief 渦の中心です。描画座標で指定します。
			Vec2 center{ 0, 0 };

			/// @brief 模様全体の時計回りの回転角度です。ラジアンで指定します。
			double angle = 0.0_deg;

			/// @brief 模様の描画パラメータに変換します。
			/// @return 渦の中心、向き、帯の配置を格納した描画パラメータ。
			[[nodiscard]]
			operator PatternParameters() const noexcept;
		};
	}
}

# include "Spiral.ipp"
