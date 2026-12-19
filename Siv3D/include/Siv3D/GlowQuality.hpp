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
# include "MSAASampleCount.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	GlowQuality
	//
	////////////////////////////////////////////////////////////////

	/// @brief GlowLayer2D で光源を描くときの品質設定
	/// @remark draw() では光源自体にもこの設定が反映されます。低解像度で光を作り、本体を鮮明に描くには、drawGlow() で光だけを描いて本体を別に描きます。
	struct GlowQuality
	{
		/// @brief 内部画像の解像度倍率（0 より大きく 1 以下）。各辺を切り上げます。
		double resolutionScale = 1.0;

		/// @brief 光源を描くときの MSAA サンプル数
		MSAASampleCount samples = MSAASampleCount::NoMSAA;

		/// @brief 縦横半分の解像度、MSAA なし。負荷を抑えますが、細線や小さな粒子が消えることがあります。
		static const GlowQuality Fast;

		/// @brief 等倍、MSAA なし。既定の設定です。
		static const GlowQuality Balanced;

		/// @brief 等倍、4× MSAA。細い光源の輪郭や動きの滑らかさを優先します。
		static const GlowQuality High;

		[[nodiscard]]
		friend constexpr bool operator ==(const GlowQuality&, const GlowQuality&) noexcept = default;
	};
}

# include "detail/GlowQuality.ipp"
