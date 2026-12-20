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
# include "ColorGradient.hpp"
# include "Image.hpp"
# include "Optional.hpp"

namespace s3d::ParticleImage
{
	////////////////////////////////////////////////////////////////
	//
	//	Smoke
	//
	////////////////////////////////////////////////////////////////

	/// @brief 煙のふくらみと濃淡の設定
	/// @anchor particle_image_fields
	/// @remark Smoke, Wisp, Flame, Shockwave の phase は 1 周を 1 とし、小数部分を使います。
	/// N コマをループさせる場合は seed を固定し、0 番から順に phase を `i / double(N)` とします。
	/// 設定値は各項目の範囲に制限します。浮動小数点数は有限値を指定してください。
	/// @remark gradient は薄い部分を 0、濃い部分や明るい芯を 1 として色を選びます。
	/// 色のアルファ値は素材の不透明度に掛かります。不透明な色だけでも素材の輪郭を保てます。
	/// @see @ref particle_image
	struct SmokeOptions
	{
		/// @brief ふくらみの配置や内部の模様を決めるシード
		uint64 seed = 42;

		/// @brief 煙のうねりの位相
		double phase = 0.0;

		/// @brief 煙の濃さ（0～1）。0 なら透明
		double density = 0.8;

		/// @brief 輪郭の乱れと内部の濃淡の強さ（0～1）
		double roughness = 0.6;

		/// @brief 縁の柔らかさ（0～1）。小さいと房の形がくっきりし、大きいと霞のように広がります。
		double softness = 0.55;

		/// @brief 煙の配色。省略時は描画色で着色できる白
		Optional<ColorGradient> gradient = none;
	};

	/// @brief 煙の粒を作ります。`.roughness = 0.1, .softness = 0.05` で雲のような煙になります。
	/// @param size 正方形の一辺（ピクセル）
	/// @param options 煙の設定
	/// @see @ref particle_image_fields
	[[nodiscard]]
	Image Smoke(int32 size, const SmokeOptions& options = {});

	/// @brief 出力先全体に煙の粒を作ります。
	/// @see @ref particle_image_fields
	bool Smoke(MutableImageView dst, const SmokeOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Wisp
	//
	////////////////////////////////////////////////////////////////

	/// @brief 風や霊気のようにたなびく半透明の筋の設定
	/// @see @ref particle_image_fields
	struct WispOptions
	{
		/// @brief 筋の並びや流れの形を決めるシード
		uint64 seed = 42;

		/// @brief 下から上へ流れる模様の位相
		double phase = 0.0;

		/// @brief 筋の束の幅（0～1）。0 なら透明
		double width = 0.55;

		/// @brief うねりの強さ（0～1）。大きいほど筋が互いに絡み合います。
		double curl = 0.6;

		/// @brief 筋の濃淡に沿った配色。省略時は描画色で着色できる白
		Optional<ColorGradient> gradient = none;
	};

	/// @brief 上へたなびく細い筋を重ねた画像を作ります。`.width = 0.32, .curl = 0.25` で細く穏やかな流れになります。
	/// @param size 正方形の一辺（ピクセル）
	/// @param options 流れの設定
	/// @see @ref particle_image_fields
	[[nodiscard]]
	Image Wisp(int32 size, const WispOptions& options = {});

	/// @brief 出力先全体に流れを作ります。縦長の領域を使うと筋が長く伸びます。
	/// @see @ref particle_image_fields
	bool Wisp(MutableImageView dst, const WispOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Flame
	//
	////////////////////////////////////////////////////////////////

	/// @brief 下から上に向かって揺らめく炎の設定
	/// @see @ref particle_image_fields
	struct FlameOptions
	{
		/// @brief 火の先の分かれ方や内部の模様を決めるシード
		uint64 seed = 42;

		/// @brief 立ちのぼる炎の位相
		double phase = 0.0;

		/// @brief 画像の幅に対する炎の基準幅（0～1）。0 なら透明
		double width = 0.55;

		/// @brief 先端の傾き（-1～1）。正で右、負で左へ曲がります。
		double bend = 0.0;

		/// @brief 揺れと炎の分裂の強さ（0～1）
		double turbulence = 0.65;

		/// @brief 炎の配色。省略時は赤橙から黄、白へ変化します。
		Optional<ColorGradient> gradient = none;
	};

	/// @brief 上向きの炎を作ります。`.width = 0.24, .turbulence = 0.2` で細く穏やかな炎になります。
	/// @param size 正方形の一辺（ピクセル）
	/// @param options 炎の設定
	/// @see @ref particle_image_fields
	[[nodiscard]]
	Image Flame(int32 size, const FlameOptions& options = {});

	/// @brief 出力先全体に上向きの炎を作ります。
	/// @see @ref particle_image_fields
	bool Flame(MutableImageView dst, const FlameOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Shockwave
	//
	////////////////////////////////////////////////////////////////

	/// @brief 衝撃波の輪と飛沫の設定。中心から画像の辺までの距離を 1 とします。
	/// @see @ref particle_image_fields
	struct ShockwaveOptions
	{
		/// @brief 輪の切れ目や飛沫の配置を決めるシード
		uint64 seed = 42;

		/// @brief 輪の乱れと飛沫の位相。基準半径は変わりません。
		double phase = 0.0;

		/// @brief 輪の基準半径（0～1）。0 なら透明
		double radius = 0.68;

		/// @brief 輪の基準の太さ（0～1）。0 なら透明
		double thickness = 0.10;

		/// @brief 輪の歪みと途切れ方の強さ（0～1）
		double roughness = 0.65;

		/// @brief 外側に散る飛沫の強さ（0～1）
		double spray = 0.55;

		/// @brief 輪と飛沫の配色。省略時は青から水色、白へ変化します。
		Optional<ColorGradient> gradient = none;
	};

	/// @brief 衝撃波を作ります。`.roughness = 0, .spray = 0` で滑らかな輪になります。
	/// @param size 正方形の一辺（ピクセル）
	/// @param options 衝撃波の設定
	/// @see @ref particle_image_fields
	[[nodiscard]]
	Image Shockwave(int32 size, const ShockwaveOptions& options = {});

	/// @brief 出力先全体に衝撃波を作ります。
	/// @see @ref particle_image_fields
	bool Shockwave(MutableImageView dst, const ShockwaveOptions& options = {});
}
