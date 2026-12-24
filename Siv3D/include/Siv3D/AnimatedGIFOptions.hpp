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
# include "Array.hpp"
# include "Color.hpp"
# include "ImageDither.hpp"
# include "Optional.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	/// @brief アニメーション GIF のパレットの生成方法
	enum class GIFPaletteMode : uint8
	{
		/// @brief 全フレームから共通の配色を選びます。同じ背景の色を安定させたい場合に適しています。
		Global,

		/// @brief フレームごとに配色を選びます。場面によって必要な色が大きく変わる場合に適しています。
		PerFrame,
	};

	/// @brief アニメーション GIF の一括保存の設定
	/// @anchor animated_gif_options
	/// @remark 入力はすべて同じサイズの合成済み画像です。透明と判定した画素の RGB は破棄します。
	/// ほかの画素は未乗算 RGB を使って不透明にします。乗算済みの入力では 8 ビットの丸め誤差が生じます。
	/// @remark 透明画素がある場合は、残像を防ぐため不透明なフレームにも透明色を 1 色確保します。
	/// @remark 共通パレットと Ordered を組み合わせると、同じ座標の同じ色はフレーム間で同じ色になります。
	/// @remark 不透明な動画では前のフレームとの差分だけを囲む矩形を保存します。比較用に 1 画素あたり 1 バイトを追加で使います。
	/// 同じ画像が続いても各フレームとその表示時間を保持します。
	struct AnimatedGIFEncodeOptions
	{
		/// @brief 透明色を含むパレットの色数の上限（2～256）
		int32 maxColors = 256;

		/// @brief パレットを適用するときのディザリング方式
		ImageDither dither = ImageDither::Ordered;

		/// @brief この値未満のアルファ値を透明にします。0 で全画素を不透明にします。
		uint8 alphaThreshold = 128;

		/// @brief 入力画像がアルファ乗算済みかどうか
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes;

		/// @brief パレットの生成方法
		GIFPaletteMode paletteMode = GIFPaletteMode::Global;

		/// @brief 自動生成の代わりに使う共通パレット。未乗算 RGB を 1 色以上指定し、各色のアルファ値は無視します。
		/// @remark 指定した場合は paletteMode より優先して全フレームに適用します。透明画素がある場合は透明色を 1 色追加します。
		/// 追加後に maxColors を超える設定では保存できません。
		Optional<Array<Color>> palette;
	};

	/// @brief アニメーション GIF の逐次出力の設定
	/// @remark 後のフレームに備えて、alphaThreshold が 0 以外なら常に透明色を 1 色予約します。
	/// 不透明な動画では alphaThreshold を 0 にすると全色を使え、フレーム間の差分も利用できます。
	/// @see @ref animated_gif_options
	struct AnimatedGIFWriterOptions
	{
		/// @brief 透明色を含むパレットの色数の上限（2～256）
		int32 maxColors = 256;

		/// @brief パレットを適用するときのディザリング方式
		ImageDither dither = ImageDither::Ordered;

		/// @brief この値未満のアルファ値を透明にします。0 で全画素を不透明にします。
		uint8 alphaThreshold = 128;

		/// @brief 入力画像がアルファ乗算済みかどうか
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes;

		/// @brief 総再生回数（0 は無限再生、1～65,536 は指定回数）
		uint32 playCount = 0;

		/// @brief 事前に指定する共通パレット。省略すると各フレームでパレットを生成します。
		/// @remark 未乗算 RGB を 1 色以上、予約する透明色と合わせて maxColors 色以内で指定します。各色のアルファ値は無視します。
		Optional<Array<Color>> palette;
	};

	/// @brief アニメーション GIF の逐次出力で発生したエラー
	enum class AnimatedGIFEncodeError : uint8
	{
		/// @brief エラーなし
		None_,

		/// @brief キャンバスの寸法が範囲外
		InvalidSize,

		/// @brief 保存設定が無効
		InvalidOptions,

		/// @brief フレームが空またはキャンバスと寸法が異なる
		InvalidFrame,

		/// @brief 表示時間が範囲外
		InvalidDuration,

		/// @brief フレームを 1 枚も書き込んでいない
		NoFrames,

		/// @brief 出力を開始していない
		NotOpen,

		/// @brief 出力先を開けない
		OpenFailed,

		/// @brief 書き込みまたはファイルの確定に失敗
		WriteFailed,

		/// @brief フレームのエンコードに失敗
		EncodeFailed,

		/// @brief メモリの確保に失敗
		OutOfMemory,
	};
}
