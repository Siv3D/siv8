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
# include "Image.hpp"

namespace s3d::ImageProcessing
{
	////////////////////////////////////////////////////////////////
	//
	//	Grayscale
	//
	////////////////////////////////////////////////////////////////

	/// @brief 格納 RGB を Color::grayscale8() でグレースケール化します。アルファ値は保持します。
	/// @anchor image_color_processing
	/// @param src 入力画像またはその部分領域
	/// @return 同じサイズの結果画像。空の入力または無効な引数の場合は空の画像
	/// @remark このヘッダの色処理では、入力と出力のアルファ表現を揃えます。色空間の変換は行いません。
	/// premultiplied にはアルファ乗算済みなら IsAlphaPremultiplied::Yes（既定）、
	/// 未乗算なら IsAlphaPremultiplied::No を指定します。乗算済みの色調補正には 8 ビットの丸め誤差が伴います。
	/// @remark 出力先指定版は同じ領域での処理や部分的な重なりにも対応し、処理前の画素を参照します。
	/// 入力が空、入出力のサイズが異なる、または引数が無効なら書き込まずに false を返します。
	[[nodiscard]]
	Image Grayscale(ImageView src);

	/// @brief グレースケール画像を dst に書き込みます。
	/// @return 書き込めた場合は true
	/// @see @ref image_color_processing
	bool Grayscale(ImageView src, MutableImageView dst);

	////////////////////////////////////////////////////////////////
	//
	//	Negate, ApplyLUT, Brighten, GammaCorrect, Posterize
	//
	////////////////////////////////////////////////////////////////

	/// @brief アルファ値を保って RGB を反転します。乗算済みでは各成分をアルファ値から引きます。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image Negate(ImageView src, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 反転した画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool Negate(ImageView src, MutableImageView dst, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief アルファ値を保って RGB 各成分を同じ変換表で置き換えます。
	/// @param lut 未乗算の入力値 0～255 に対応する未乗算の出力値
	/// @remark 同じトーンカーブを繰り返し使う場合、表を一度作っておくと画素ごとの関数評価を省けます。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image ApplyLUT(ImageView src, const std::array<uint8, 256>& lut, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 変換表を適用した画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool ApplyLUT(ImageView src, MutableImageView dst, const std::array<uint8, 256>& lut, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief アルファ値を保って明るさを変えます。
	/// @param delta 未乗算 RGB 各成分への加算量。結果は 0～255 に制限されます。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image Brighten(ImageView src, int32 delta, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 明るさを変えた画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool Brighten(ImageView src, MutableImageView dst, int32 delta, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief アルファ値を保って未乗算の RGB 各成分を 0～1 で 1 / gamma 乗します。
	/// @param gamma 正のガンマ値。1 より大きいと明るくなります。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image GammaCorrect(ImageView src, double gamma, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief ガンマ補正した画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool GammaCorrect(ImageView src, MutableImageView dst, double gamma, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief アルファ値を保って未乗算の RGB 各成分を均等な階調に丸めます。
	/// @param levels 各成分の階調数（2～256、両端の 0 と 255 を含む）
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image Posterize(ImageView src, int32 levels, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 階調を減らした画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool Posterize(ImageView src, MutableImageView dst, int32 levels, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	AdjustContrast, AdjustSaturation, Sepia
	//
	////////////////////////////////////////////////////////////////

	/// @brief アルファ値を保って未乗算の RGB 各成分の 127.5 からの差を factor 倍します。
	/// @param factor コントラストの倍率（0 以上、1 で変化なし）
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image AdjustContrast(ImageView src, double factor, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief コントラストを変えた画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool AdjustContrast(ImageView src, MutableImageView dst, double factor, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief アルファ値を保って格納 RGB 各成分の Color::grayscale8() からの差を factor 倍します。
	/// @param factor 彩度の倍率（0 で Grayscale()、1 で変化なし、負の値は無効）
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image AdjustSaturation(ImageView src, double factor, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 彩度を変えた画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool AdjustSaturation(ImageView src, MutableImageView dst, double factor, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief アルファ値を保ってセピア色に変換します。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image Sepia(ImageView src, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief セピア色の画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool Sepia(ImageView src, MutableImageView dst, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	GrayscaleHistogram, OtsuThreshold, Threshold, AdaptiveThreshold
	//
	////////////////////////////////////////////////////////////////

	/// @brief 完全透明の画素を除き、未乗算 RGB の Color::grayscale8() ごとの画素数を求めます。
	/// @return 濃度 0～255 の画素数。空の画像ではすべて 0
	/// @see @ref image_color_processing
	[[nodiscard]]
	std::array<uint32, 256> GrayscaleHistogram(ImageView src, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) noexcept;

	/// @brief GrayscaleHistogram() から大津の方法で二値化のしきい値を選びます。
	/// @return Threshold() に渡す値。濃度が 2 種類未満なら 0
	/// @see @ref image_color_processing
	[[nodiscard]]
	uint8 OtsuThreshold(ImageView src, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) noexcept;

	/// @brief アルファ値を保って白黒に二値化します。
	/// @param threshold 未乗算 RGB の Color::grayscale8() がこの値を超えると白、それ以外は黒
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image Threshold(ImageView src, uint8 threshold, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 二値化した画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool Threshold(ImageView src, MutableImageView dst, uint8 threshold, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 近傍の濃度に応じて二値化します。アルファ値は保持します。
	/// @param radius 正方形の近傍の半径（ピクセル、0 以上）。領域外と完全透明の画素を平均から除きます。
	/// @param bias 局所平均から引く値。未乗算 RGB の Color::grayscale8() がこのしきい値を超えると白、それ以外と近傍がすべて透明なら黒
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image AdaptiveThreshold(ImageView src, int32 radius, int32 bias = 0, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 局所的に二値化した画像を dst に書き込みます。
	/// @remark `AdaptiveThreshold(image, image, radius)` のように同じ領域を指定しても、入力画像全体の退避は発生しません。
	/// @see @ref image_color_processing
	bool AdaptiveThreshold(ImageView src, MutableImageView dst, int32 radius, int32 bias = 0, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	Mosaic
	//
	////////////////////////////////////////////////////////////////

	/// @brief 左上を基準にブロックごとの平均色でモザイクをかけます。
	/// @param blockSize ブロックの幅と高さ（各 1 ピクセル以上）。端のブロックは領域内の画素だけを使います。
	/// @remark アルファ値も平均します。未乗算 RGB はアルファ値を重みとして平均し、重みの合計が 0 なら黒にします。
	/// 1×1 のブロックでは格納値をそのまま使います。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image Mosaic(ImageView src, Size blockSize, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief モザイクをかけた画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool Mosaic(ImageView src, MutableImageView dst, Size blockSize, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 一辺が blockSize ピクセルの正方形でモザイクをかけます。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image Mosaic(ImageView src, int32 blockSize, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 正方形のモザイクをかけた画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool Mosaic(ImageView src, MutableImageView dst, int32 blockSize, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	ReplaceColor, FloodFill
	//
	////////////////////////////////////////////////////////////////

	/// @brief 格納 RGBA が from と完全一致する画素をすべて to に置き換えます。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image ReplaceColor(ImageView src, Color from, Color to);

	/// @brief 色を置き換えた画像を dst に書き込みます。
	/// @see @ref image_color_processing
	bool ReplaceColor(ImageView src, MutableImageView dst, Color from, Color to);

	/// @brief seed から上下左右につながる領域を replacement の格納 RGBA で塗りつぶします。
	/// @param seed 入力領域内の開始画素の局所座標。範囲外は無効です。
	/// @param tolerance 開始画素との格納 RGBA 各成分の差の許容値。0 で完全一致です。
	/// @see @ref image_color_processing
	[[nodiscard]]
	Image FloodFill(ImageView src, Point seed, Color replacement, uint8 tolerance = 0);

	/// @brief 塗りつぶした画像を dst に書き込みます。
	/// @remark 同じ領域で処理すると、塗らない領域も含めた画像全体のコピーを省けます。
	/// @see @ref image_color_processing
	bool FloodFill(ImageView src, MutableImageView dst, Point seed, Color replacement, uint8 tolerance = 0);
}
