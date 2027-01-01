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
# include "PNGFilter.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	/// @anchor animated_png_options
	/// @brief APNG の一括保存の設定
	/// @remark 入力は同じサイズの合成済み画像です。各フレームの表示時間は 0～65,535 秒で、分数秒に変換して記録します。
	/// @remark 乗算済みの入力は保存時に乗算を解除するため、8 ビットの丸め誤差が生じます。
	/// 完全に透明な画素の RGB も保持するには未乗算の画像と IsAlphaPremultiplied::No を指定します。
	/// @remark 同じ画像が続いても各フレームとその表示時間を保持します。
	/// 差分比較に使う画像は 1 画素あたり 4 バイトです。未乗算の画像を一括保存するときは入力を直接参照します。
	struct AnimatedPNGEncodeOptions
	{
		/// @brief 圧縮前に各行で使うフィルタの候補
		PNGFilter filter = PNGFilter::Default;

		/// @brief 圧縮レベル（0～9）。画素値は変わりません。
		int32 compressionLevel = 2;

		/// @brief 入力画像がアルファ乗算済みかどうか
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes;
	};

	/// @brief APNG の逐次出力の設定
	/// @see @ref animated_png_options
	struct AnimatedPNGWriterOptions
	{
		/// @brief 圧縮前に各行で使うフィルタの候補
		PNGFilter filter = PNGFilter::Default;

		/// @brief 圧縮レベル（0～9）。画素値は変わりません。
		int32 compressionLevel = 2;

		/// @brief 入力画像がアルファ乗算済みかどうか
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes;

		/// @brief 総再生回数（0 は無限再生、1～2,147,483,647 は指定回数）。1 枚だけの場合は 1 回です。
		uint32 playCount = 0;
	};
}
