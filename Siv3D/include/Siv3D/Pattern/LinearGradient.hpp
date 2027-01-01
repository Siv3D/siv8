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
		/// @brief 始点から終点に向かって 2 色が変化する線形グラデーションです。
		/// @remark 軸に垂直な直線上は同じ色です。始点より手前は startColor、終点より先は endColor になります。
		/// 始点と終点が同じときは、全体が endColor になります。
		/// @remark 2 色にはアルファを乗算していない色を指定します。補間はアルファを乗算してから行います。
		/// @code
		/// polygon.draw(Pattern::LinearGradient{ { 0, 0 }, { 200, 80 }, Palette::Skyblue, Palette::Orange });
		/// @endcode
		/// @see PatternParameters 模様の基準座標と描画変換の扱い
		struct LinearGradient
		{
			/// @brief 描画座標での始点です。
			Vec2 start{ 0, 0 };

			/// @brief 描画座標での終点です。
			Vec2 end{ 100, 0 };

			/// @brief 始点の色です。
			ColorF startColor{ 1.0, 1.0 };

			/// @brief 終点の色です。
			ColorF endColor{ 0.0, 0.0 };

			/// @brief グラデーションを描画パラメータに変換します。
			/// @return 軸と 2 色を反映した描画パラメータ
			[[nodiscard]]
			constexpr operator PatternParameters() const noexcept;
		};
	}
}

# include "LinearGradient.ipp"
