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

	/// @brief GlowLayer2D の光源と光彩の品質設定
	/// @remark draw() は記録した光源も描きます。Fast で光彩だけを作り、本体を鮮明に描くには、drawGlow() を使って本体を別に描きます。
	struct GlowQuality
	{
		/// @brief 光源を記録する解像度倍率（0 より大きく 1 以下）。各辺を切り上げます。
		double resolutionScale = 1.0;

		/// @brief 光源を描くときの MSAA サンプル数。省略時は 4× MSAA
		MSAASampleCount samples = MSAASampleCount::X4MSAA;

		/// @brief true なら光彩を光源の縦横半分（端数切り上げ）の解像度で保持します。光源自体の解像度は変わりません。
		bool halfResolutionGlow = true;

		/// @brief 光源も光彩も縦横半分、MSAA なし。負荷を抑えますが、細線や小さな粒子が消えることがあります。
		static const GlowQuality Fast;

		/// @brief 光源は等倍・4× MSAA、光彩は縦横半分（既定）。光源の輪郭を保ちながら光彩の描画負荷とメモリ使用量を抑えます。
		static const GlowQuality Balanced;

		/// @brief 光源は等倍・4× MSAA、光彩も等倍。小さな半径の光彩を拡大したり、端まで描いたりするときに適しています。
		static const GlowQuality High;

		[[nodiscard]]
		friend constexpr bool operator ==(const GlowQuality&, const GlowQuality&) noexcept = default;
	};
}

# include "detail/GlowQuality.ipp"
