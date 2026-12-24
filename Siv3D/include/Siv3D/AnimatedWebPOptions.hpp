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
# include "Optional.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	/// @anchor animated_webp_options
	/// @brief アニメーション WebP の一括保存の設定
	/// @remark 同じサイズの合成済み画像を渡します。各辺は 1～16,383 ピクセルです。
	/// 表示時間は 1 枚あたり 0～16,777.215 秒で、累積時間をミリ秒単位に丸めます。
	/// @remark 既定では入力画像のアルファ乗算を解除するため、8 ビットの丸め誤差が生じます。
	/// 完全に透明な画素の RGB も保持するには未乗算画像と IsAlphaPremultiplied::No を指定して可逆保存します。
	struct AnimatedWebPEncodeOptions
	{
		/// @brief 入力画像がアルファ乗算済みかどうか
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes;
	};

	/// @brief アニメーション WebP の逐次出力の設定
	/// @see @ref animated_webp_options
	struct AnimatedWebPWriterOptions
	{
		/// @brief 入力画像がアルファ乗算済みかどうか
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes;

		/// @brief 総再生回数（0 は無限再生、1～65,535 は指定回数）。1 枚だけの場合は 1 回です。
		uint32 playCount = 0;

		/// @brief none なら可逆圧縮。値を指定すると RGB を非可逆圧縮します（0～100 に制限され、大きいほど高画質）。
		/// @remark 品質 100 でも RGB が変わることがあります。どちらの方式でもアルファ値は保持します。
		Optional<int32> lossyQuality;
	};
}
