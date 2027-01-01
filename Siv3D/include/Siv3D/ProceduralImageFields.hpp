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
# include <memory>
# include "ColorGradient.hpp"
# include "Image.hpp"
# include "Optional.hpp"
# include "SpriteSheetLayout.hpp"

namespace s3d::ProceduralImage::inline v1
{
	////////////////////////////////////////////////////////////////
	//
	//	Smoke
	//
	////////////////////////////////////////////////////////////////

	/// @brief 煙のふくらみと濃淡の設定
	/// @anchor procedural_image_fields
	/// @remark Smoke, Wisp, Flame, Shockwave の phase は 1 周を 1 とし、小数部分を使います。
	/// N コマをループさせる場合は seed を固定し、0 番から順に phase を `i / double(N)` とします。
	/// 設定値は各項目の範囲に制限します。
	/// @remark gradient は薄い部分を 0、濃い部分や明るい芯を 1 として色を選びます。
	/// 色のアルファ値は素材の不透明度に掛かります。不透明な色だけでも素材の輪郭を保てます。
	/// @see @ref procedural_image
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

		/// @brief 渦の流れを取り入れる強さ（0～1）。0 で丸い煙、1 で渦の目立つ煙になります。
		double advection = 0.0;

		/// @brief 煙の配色。省略時は描画色で着色できる白
		Optional<ColorGradient> gradient = none;
	};

	/// @brief 煙の粒を作ります。`.roughness = 0.1, .softness = 0.05` で雲のような煙になります。
	/// @param size 正方形の一辺（ピクセル）
	/// @param options 煙の設定
	/// @remark advection が正のときは渦の初期計算が必要です。連番は SmokeSheet()、繰り返しの調整は SmokeGenerator で計算を共有できます。
	/// @see @ref procedural_image_fields
	[[nodiscard]]
	Image Smoke(int32 size, const SmokeOptions& options = {});

	/// @brief 出力先全体に煙の粒を作ります。
	/// @see @ref procedural_image_fields
	bool Smoke(MutableImageView dst, const SmokeOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	SmokeGenerator
	//
	////////////////////////////////////////////////////////////////

	/// @brief 丸い煙と渦の濃度を再利用して、煙の静止画や連番を作ります。
	/// @remark seed、roughness、softness が同じなら、位相や配色、advection を変えても分布を再利用します。
	/// 丸い煙と渦はそれぞれ 1 周分で約 12 MiB のデータと作業領域を直近の 1 設定分保持します。
	/// @remark 複数の操作で同時には使えません。移動元は空の生成器として再利用できます。
	/// @see Smoke(), SmokeSheet()
	class SmokeGenerator
	{
	public:

		/// @brief 計算結果を持たない生成器を作ります。
		[[nodiscard]]
		SmokeGenerator() noexcept;

		SmokeGenerator(const SmokeGenerator&) = delete;

		[[nodiscard]]
		SmokeGenerator(SmokeGenerator&&) noexcept;

		~SmokeGenerator();

		SmokeGenerator& operator =(const SmokeGenerator&) = delete;

		SmokeGenerator& operator =(SmokeGenerator&&) noexcept;

		/// @brief advection の値によらず丸い煙と渦の両方を 1 周分、先に計算します。
		/// @param options 濃度分布の計算に使う設定。generate() と generateSheet() には引き継がれません。
		/// @remark この呼び出しを省くと、生成時に必要な分布だけを計算します。丸い煙だけなら渦の計算は不要です。
		void precompute(const SmokeOptions& options = {});

		/// @brief Smoke() と同じ画像を作ります。
		/// @param size 正方形の一辺（ピクセル）
		/// @param options 煙の設定
		/// @return 生成した画像。無効な寸法では空の画像
		[[nodiscard]]
		Image generate(int32 size, const SmokeOptions& options = {});

		/// @brief 出力先全体に Smoke() と同じ画像を作ります。
		/// @return 空のビューなら false、それ以外は true
		bool generate(MutableImageView dst, const SmokeOptions& options = {});

		/// @brief SmokeSheet() と同じ連番を作ります。
		/// @return 余白が透明なシート。配置が無効なら空の画像
		[[nodiscard]]
		Image generateSheet(const SpriteSheetLayout& layout, SmokeOptions options = {});

		/// @brief 保持している分布と作業領域を解放します。次回の生成時に再び計算します。
		void release() noexcept;

	private:

		class Detail;
		std::unique_ptr<Detail> pImpl;
	};

	////////////////////////////////////////////////////////////////
	//
	//	Wisp
	//
	////////////////////////////////////////////////////////////////

	/// @brief 風や霊気のようにたなびく半透明の筋の設定
	/// @see @ref procedural_image_fields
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
	/// @see @ref procedural_image_fields
	[[nodiscard]]
	Image Wisp(int32 size, const WispOptions& options = {});

	/// @brief 出力先全体に流れを作ります。縦長の領域を使うと筋が長く伸びます。
	/// @see @ref procedural_image_fields
	bool Wisp(MutableImageView dst, const WispOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Flame
	//
	////////////////////////////////////////////////////////////////

	/// @brief 下から上に向かって揺らめく炎の設定
	/// @see @ref procedural_image_fields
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

		/// @brief 炎の形と階調をまとめる強さ（0～1）。0 で熱の細部を保ち、1 でアニメ調になります。
		double stylization = 0.20;

		/// @brief 炎の配色。省略時は赤橙から黄、白へ変化します。
		Optional<ColorGradient> gradient = none;
	};

	/// @brief 上向きの炎を作ります。`.width = 0.24, .turbulence = 0.2` で細く穏やかな炎になります。
	/// @param size 正方形の一辺（ピクセル）
	/// @param options 炎の設定
	/// @remark 1 枚でも熱分布の計算が必要です。連番は FlameSheet()、繰り返しの調整は FlameGenerator で計算を共有できます。
	/// @see @ref procedural_image_fields
	[[nodiscard]]
	Image Flame(int32 size, const FlameOptions& options = {});

	/// @brief 出力先全体に上向きの炎を作ります。
	/// @see @ref procedural_image_fields
	bool Flame(MutableImageView dst, const FlameOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	FlameGenerator
	//
	////////////////////////////////////////////////////////////////

	/// @brief 炎の熱分布を再利用して、炎の静止画や連番を作ります。
	/// @remark seed、turbulence が同じなら、位相や配色、stylization を変えても分布を再利用します。
	/// 1 周分で約 24 MiB のデータと作業領域を直近の 1 設定分保持します。
	/// @remark 複数の操作で同時には使えません。移動元は空の生成器として再利用できます。
	/// @see Flame(), FlameSheet()
	class FlameGenerator
	{
	public:

		/// @brief 計算結果を持たない生成器を作ります。
		[[nodiscard]]
		FlameGenerator() noexcept;

		FlameGenerator(const FlameGenerator&) = delete;

		[[nodiscard]]
		FlameGenerator(FlameGenerator&&) noexcept;

		~FlameGenerator();

		FlameGenerator& operator =(const FlameGenerator&) = delete;

		FlameGenerator& operator =(FlameGenerator&&) noexcept;

		/// @brief 炎の熱分布を 1 周分、先に計算します。
		/// @param options 熱分布の計算に使う設定。generate() と generateSheet() には引き継がれません。
		/// @remark この呼び出しを省くと、生成時に熱分布を計算します。
		void precompute(const FlameOptions& options = {});

		/// @brief Flame() と同じ画像を作ります。
		/// @param size 正方形の一辺（ピクセル）
		/// @param options 炎の設定
		/// @return 生成した画像。無効な寸法では空の画像
		[[nodiscard]]
		Image generate(int32 size, const FlameOptions& options = {});

		/// @brief 出力先全体に Flame() と同じ画像を作ります。
		/// @return 空のビューなら false、それ以外は true
		bool generate(MutableImageView dst, const FlameOptions& options = {});

		/// @brief FlameSheet() と同じ連番を作ります。
		/// @return 余白が透明なシート。配置が無効なら空の画像
		[[nodiscard]]
		Image generateSheet(const SpriteSheetLayout& layout, FlameOptions options = {});

		/// @brief 保持している分布と作業領域を解放します。次回の生成時に再び計算します。
		void release() noexcept;

	private:

		class Detail;
		std::unique_ptr<Detail> pImpl;
	};

	////////////////////////////////////////////////////////////////
	//
	//	Shockwave
	//
	////////////////////////////////////////////////////////////////

	/// @brief 衝撃波の輪と飛沫の設定。中心から画像の辺までの距離を 1 とします。
	/// @see @ref procedural_image_fields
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
	/// @see @ref procedural_image_fields
	[[nodiscard]]
	Image Shockwave(int32 size, const ShockwaveOptions& options = {});

	/// @brief 出力先全体に衝撃波を作ります。
	/// @see @ref procedural_image_fields
	bool Shockwave(MutableImageView dst, const ShockwaveOptions& options = {});
}
