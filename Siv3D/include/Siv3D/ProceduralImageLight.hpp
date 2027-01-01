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
# include "Image.hpp"
# include "MathConstants.hpp"

namespace s3d::ProceduralImage::inline v1
{
	////////////////////////////////////////////////////////////////
	//
	//	SoftDot
	//
	////////////////////////////////////////////////////////////////

	/// @brief 光点の濃淡の設定
	/// @anchor procedural_image_masks
	/// @remark SoftDot, Streak, SoftRing は描画時に着色できる白い素材です。各設定値は記載した範囲に制限します。
	/// @see @ref procedural_image
	struct SoftDotOptions
	{
		/// @brief 中心からの減衰の指数（0.25～32）。大きいほど光が中心に集まります。
		double falloff = 3.0;
	};

	/// @brief 中心が白く、外側へなめらかに消える光点を作ります。
	/// @remark 中心から辺までを 1 とした距離 r が 1 未満のとき、不透明度は `(1 - r²)` の falloff 乗です。
	/// @see @ref procedural_image_masks
	[[nodiscard]]
	Image SoftDot(int32 size, const SoftDotOptions& options = {});

	/// @brief ビュー全体に光点を作ります。
	/// @see @ref procedural_image_masks
	bool SoftDot(MutableImageView dst, const SoftDotOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Streak
	//
	////////////////////////////////////////////////////////////////

	/// @brief 先端が明るく、下に向かって細くなる光跡の設定
	struct StreakOptions
	{
		/// @brief 画像の幅に対する光跡の最大幅の割合（0～1）。0 で透明
		double width = 0.58;

		/// @brief 尾を細くする強さ（0～1）。0 で幅を保ち、1 で先細りにします。
		double taper = 0.8;

		/// @brief 尾の減衰の指数（0.25～32）。大きいほど短い光跡になります。
		double falloff = 1.5;
	};

	/// @brief 上向きの光跡を作ります。最も明るい部分は上端から高さの約 20% の位置です。
	/// @remark ParticleStyle2D の `.scaleY = 3, .alignToVelocity = true` で進行方向に伸びた火花になります。
	/// @see @ref procedural_image_masks
	[[nodiscard]]
	Image Streak(int32 size, const StreakOptions& options = {});

	/// @brief ビュー全体に上向きの光跡を作ります。
	/// @see @ref procedural_image_masks
	bool Streak(MutableImageView dst, const StreakOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	SoftRing
	//
	////////////////////////////////////////////////////////////////

	/// @brief 光の輪の設定。画像の中心から辺までの距離を 1 とします。
	struct SoftRingOptions
	{
		/// @brief 輪の中心線の半径（0～1）。0 で透明
		double radius = 0.76;

		/// @brief 輪の太さ（0～1、直径まで）。0 で内側の塗りだけを残します。
		double thickness = 0.15;

		/// @brief 輪の内外の縁をぼかす強さ（0～1）。0 でくっきりした輪になります。
		double softness = 0.65;

		/// @brief 輪の内側の不透明度（0～1）。0 で中空、1 で塗りつぶした円になります。
		double fill = 0.0;

		/// @brief 縁が明るく、内側が半透明の玉ボケの設定を返します。
		[[nodiscard]]
		static SoftRingOptions Bokeh() noexcept;
	};

	/// @brief 光の輪を作ります。`SoftRing(96, SoftRingOptions::Bokeh())` で玉ボケを作れます。
	/// @see @ref procedural_image_masks
	[[nodiscard]]
	Image SoftRing(int32 size, const SoftRingOptions& options = {});

	/// @brief ビュー全体に光の輪を作ります。
	/// @see @ref procedural_image_masks
	bool SoftRing(MutableImageView dst, const SoftRingOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Sparkle
	//
	////////////////////////////////////////////////////////////////

	/// @brief 光条のあるきらめきの設定
	/// @remark 細い光条が多いほど生成に時間がかかります。向きだけを変える場合は、テクスチャを回転して描くと細線が少しぼけることがありますが、角度ごとの生成を省けます。
	/// @anchor procedural_image_light
	/// @remark Sparkle, Bubble, Shard, Lightning は color の各成分を 0～1 に制限し、アルファ値を光沢を含む全体の不透明度に掛けます。
	/// @see @ref procedural_image
	struct SparkleOptions
	{
		/// @brief 光の色。中心に近づくほど白くなります。
		ColorF color{ 1.0, 0.68, 0.26 };

		/// @brief 向かい合う主光条の組数（1～8 に制限）。1 で縦線、2 で十字、3 で六方向です。
		int32 rayPairs = 2;

		/// @brief 光条の太さの倍率（0～3 に制限）。0 で中心と光のにじみだけを残します。
		double rayWidthScale = 1.0;

		/// @brief 周囲の光のにじみの強さ（0～1 に制限）
		double glow = 0.65;

		/// @brief 真上を基準とする主光条の角度（ラジアン、時計回りが正）
		double angle = 0.0;
	};

	/// @brief 白い中心から細い光条が伸びるきらめきを作ります。`.rayPairs = 2, .angle = 45_deg` で斜め十字になります。
	/// @param size 一辺の長さ（ピクセル）
	/// @param options 光条と色の設定
	/// @see @ref procedural_image_light
	[[nodiscard]]
	Image Sparkle(int32 size, const SparkleOptions& options = {});

	/// @brief 出力先全体にきらめきを生成します。
	/// @param dst 出力先
	/// @param options 光条と色の設定
	/// @see @ref procedural_image_light
	bool Sparkle(MutableImageView dst, const SparkleOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Bubble
	//
	////////////////////////////////////////////////////////////////

	/// @brief シャボン玉の設定
	struct BubbleOptions
	{
		/// @brief 膜の基調色
		ColorF color{ 0.39, 0.82, 1.0 };

		/// @brief 膜の虹色の強さ（0～1 に制限）。0 で基調色と白い反射だけを残します。
		double iridescence = 0.82;

		/// @brief 光源の方向（真上を 0 として時計回り、ラジアン）。膜の模様を固定したまま、光の映り込みだけを回します。
		double lightAngle = -Math::QuarterPi;
	};

	/// @brief 透明感のある中心を虹色の膜と白い反射が囲むシャボン玉を作ります。
	/// @param size 一辺の長さ（ピクセル）
	/// @param options 膜の色と光の設定
	/// @see @ref procedural_image_light
	[[nodiscard]]
	Image Bubble(int32 size, const BubbleOptions& options = {});

	/// @brief 出力先全体にシャボン玉を生成します。
	/// @param dst 出力先
	/// @param options 膜の色と光の設定
	/// @see @ref procedural_image_light
	bool Bubble(MutableImageView dst, const BubbleOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Shard
	//
	////////////////////////////////////////////////////////////////

	/// @brief 結晶の破片の設定
	struct ShardOptions
	{
		/// @brief 結晶の基調色
		ColorF color{ 0.22, 0.82, 1.0 };

		/// @brief 結晶の形を決めるシード
		uint64 seed = 0;

		/// @brief 縦軸まわりの回転の位相（1 周を 1 とし、小数部分を使用）。値を増やすと手前の面が右に動きます。
		double phase = 0.0;

		/// @brief 出力先の幅に対する破片の幅の上限（0～1 に制限）。見える幅は回転に応じて変わります。0 で全体が透明になります。
		double width = 0.56;
	};

	/// @brief 両端が尖った結晶の破片を、面の向きに応じた明暗で描きます。
	/// @remark ShardSheet() で回転 1 周分の連番を作れます。
	/// @param size 一辺の長さ（ピクセル）
	/// @param options 破片の形、色、回転の設定
	/// @see @ref procedural_image_light
	[[nodiscard]]
	Image Shard(int32 size, const ShardOptions& options = {});

	/// @brief 出力先全体に結晶の破片を生成します。
	/// @param dst 出力先
	/// @param options 破片の形、色、回転の設定
	/// @see @ref procedural_image_light
	bool Shard(MutableImageView dst, const ShardOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Lightning
	//
	////////////////////////////////////////////////////////////////

	/// @brief 両端の位置を保ちながら枝分かれする稲妻の設定
	struct LightningOptions
	{
		/// @brief 白い芯を囲む光の色
		ColorF color{ 0.24, 0.46, 1.0 };

		/// @brief 放電経路を選ぶシード値
		uint64 seed = 0;

		/// @brief 揺らぎの位相（1 周を 1 とし、小数部分を使用）
		double phase = 0.0;

		/// @brief 芯の太さの倍率（0～3 に制限）。0 で透明
		double coreWidthScale = 1.0;

		/// @brief 主線と枝が折れ曲がる強さ（0～1）
		double roughness = 0.82;

		/// @brief 主線から伸びる枝の本数（0～8）。roughness が正のときは枝先も分岐します。
		int32 branches = 4;
	};

	/// @brief 上端から 6% と 94% の高さで左右中央を結ぶ稲妻を作ります。
	/// @remark 軸を固定した連番は seed をそろえ、phase だけを変えます。
	/// @see @ref procedural_image_light
	[[nodiscard]]
	Image Lightning(int32 size, const LightningOptions& options = {});

	/// @brief ビュー全体に稲妻を作ります。細長い領域では放電経路が細長くなります。
	/// @see @ref procedural_image_light
	bool Lightning(MutableImageView dst, const LightningOptions& options = {});
}
