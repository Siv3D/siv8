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
		/// @brief 中心からの距離に応じて 2 色が変化する放射グラデーションです。
		/// @remark 円周とその外側は outerColor になります。半径が 0 のときは、全体が outerColor になります。
		/// @remark 2 色にはアルファを乗算していない色を指定します。補間はアルファを乗算してから行います。
		/// @code
		/// polygon.draw(Pattern::RadialGradient{ { 100, 80 }, 120, Palette::Gold, Palette::Orange });
		/// @endcode
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct RadialGradient
		{
			/// @brief 描画座標での中心です。
			Vec2 center{ 0, 0 };

			/// @brief 描画座標での半径です。0 以上の値を指定します。
			double radius = 100.0;

			/// @brief 中心の色です。
			ColorF innerColor{ 1.0, 1.0 };

			/// @brief 円周の色です。
			ColorF outerColor{ 0.0, 0.0 };

			/// @brief グラデーションを描画パラメータに変換します。
			/// @return 中心、半径、2 色を反映した描画パラメータ
			[[nodiscard]]
			constexpr operator PatternParameters() const noexcept;
		};
	}
}

# include "RadialGradient.ipp"
