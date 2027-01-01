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
# include "PaletteMapper.hpp"

namespace s3d::ImageProcessing
{
	////////////////////////////////////////////////////////////////
	//
	//	QuantizeColors
	//
	////////////////////////////////////////////////////////////////

	/// @brief 画像から代表色を選び、指定した色数以内に減色します。
	/// @anchor image_quantization
	/// @param src 入力画像またはその部分領域
	/// @param maxColors 代表色の上限（2～256）。すでに収まる場合は画素を変更しません。
	/// @param dither 代表色を適用するときのディザリング方式
	/// @param premultiplied アルファ乗算済みなら Yes、未乗算なら No
	/// @return 同じサイズの結果画像。入力が空、または引数が無効なら空の画像
	/// @remark 減色とパレット適用では未乗算 RGB で色を選び、元のアルファ値と乗算の有無を保ちます。
	/// 完全透明な画素はそのまま残します。半透明の画素があると RGBA の組み合わせは代表色数を超えることがあります。
	/// @remark 出力先指定版は領域が重なっていても処理前の画素を参照します。
	/// 入力が空、入出力のサイズが異なる、または引数が無効なら書き込まず false を返します。
	/// @remark 同じ配色を複数の画像に使うときは BuildPalette() と PaletteMapper で色の選定と探索表を再利用できます。
	[[nodiscard]]
	Image QuantizeColors(ImageView src, int32 maxColors, ImageDither dither = ImageDither::FloydSteinberg,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 減色した画像を dst に書き込みます。
	/// @return 書き込めた場合は true
	/// @see @ref image_quantization
	bool QuantizeColors(ImageView src, MutableImageView dst, int32 maxColors, ImageDither dither = ImageDither::FloydSteinberg,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	BuildPalette
	//
	////////////////////////////////////////////////////////////////

	/// @brief 画像から代表色を抽出します。完全透明な画素は除外し、半透明な画素はアルファ値に応じて重み付けします。
	/// @param maxColors 代表色の上限（2～256）
	/// @return アルファ値が 255 の未乗算 RGB の配列。対象画素がない場合や色数の指定が無効な場合は空の配列
	/// @see @ref image_quantization
	[[nodiscard]]
	Array<Color> BuildPalette(ImageView src, int32 maxColors, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 複数の画像から共通の代表色を抽出します。空のビューは無視します。
	/// @param images 同じアルファ表現の画像または部分領域の配列
	/// @see BuildPalette(ImageView, int32, IsAlphaPremultiplied)
	[[nodiscard]]
	Array<Color> BuildPalette(std::span<const ImageView> images, int32 maxColors, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	ApplyPalette
	//
	////////////////////////////////////////////////////////////////

	/// @brief 指定したパレットの色で画像を表現します。既定では RGB の距離が最も近い色を選びます。
	/// @param palette 1～256 色の未乗算 RGB。各色のアルファ値は無視します。
	/// @return 変換後の画像。入力が空、または引数が無効なら空の画像
	/// @see @ref image_quantization
	[[nodiscard]]
	Image ApplyPalette(ImageView src, std::span<const Color> palette, ImageDither dither = ImageDither::None_,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief パレットを適用した画像を dst に書き込みます。
	/// @return 書き込めた場合は true
	/// @see @ref image_quantization
	bool ApplyPalette(ImageView src, MutableImageView dst, std::span<const Color> palette, ImageDither dither = ImageDither::None_,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);
}
