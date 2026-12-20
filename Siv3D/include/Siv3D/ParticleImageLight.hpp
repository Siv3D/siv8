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

namespace s3d::ParticleImage
{
	////////////////////////////////////////////////////////////////
	//
	//	Sparkle
	//
	////////////////////////////////////////////////////////////////

	/// @brief 光条のあるきらめきの設定
	/// @anchor particle_image_light
	/// @remark Sparkle, Bubble, Shard, Lightning は color の各成分を 0～1 に制限し、アルファ値を光沢を含む全体の不透明度に掛けます。
	/// 浮動小数点数は有限値を指定してください。
	/// @see @ref particle_image
	struct SparkleOptions
	{
		/// @brief 光の色。中心に近づくほど白くなります。
		ColorF color{ 1.0, 0.68, 0.26 };

		/// @brief 向かい合う主光条の組数（1～8 に制限）。1 で縦線、2 で十字、3 で六方向です。
		int32 rayPairs = 2;

		/// @brief 光条の太さの倍率（0～3 に制限）。0 で中心と光のにじみだけを残します。
		double width = 1.0;

		/// @brief 周囲の光のにじみの強さ（0～1 に制限）
		double glow = 0.65;

		/// @brief 真上を基準とする主光条の角度（ラジアン、時計回りが正）
		double angle = 0.0;
	};

	/// @brief 白い中心から細い光条が伸びるきらめきを作ります。`.rayPairs = 2, .angle = 45_deg` で斜め十字になります。
	/// @param size 一辺の長さ（ピクセル）
	/// @param options 光条と色の設定
	/// @see @ref particle_image_light
	[[nodiscard]]
	Image Sparkle(int32 size, const SparkleOptions& options = {});

	/// @brief 出力先全体にきらめきを生成します。
	/// @param dst 出力先
	/// @param options 光条と色の設定
	/// @see @ref particle_image_light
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

		/// @brief 膜の虹色の強さ（0～1 に制限）。0 で単色の水泡になります。
		double iridescence = 0.82;

		/// @brief 光の映り込みを左上から回転させる角度（ラジアン、時計回りが正）
		double angle = 0.0;
	};

	/// @brief 薄い膜に虹色の縁と白い光が映り込むシャボン玉を作ります。
	/// @param size 一辺の長さ（ピクセル）
	/// @param options 膜の色と光の設定
	/// @see @ref particle_image_light
	[[nodiscard]]
	Image Bubble(int32 size, const BubbleOptions& options = {});

	/// @brief 出力先全体にシャボン玉を生成します。
	/// @param dst 出力先
	/// @param options 膜の色と光の設定
	/// @see @ref particle_image_light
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

		/// @brief 出力先の幅に対する破片の幅の上限（0～1 に制限）。0 で全体が透明になります。
		double width = 0.56;

		/// @brief 破片の輪郭とカットの位置を決めるシード
		uint64 seed = 0;
	};

	/// @brief 上を向いた結晶の破片を作ります。面ごとに色と明るさが変わります。
	/// @param size 一辺の長さ（ピクセル）
	/// @param options 破片の形と色の設定
	/// @see @ref particle_image_light
	[[nodiscard]]
	Image Shard(int32 size, const ShardOptions& options = {});

	/// @brief 出力先全体に結晶の破片を生成します。
	/// @param dst 出力先
	/// @param options 破片の形と色の設定
	/// @see @ref particle_image_light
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

		/// @brief 芯の太さの倍率（0～3）。0 で透明
		double width = 1.0;

		/// @brief 主線と枝が折れ曲がる強さ（0～1）
		double roughness = 0.82;

		/// @brief 枝の本数（0～8）
		int32 branches = 4;
	};

	/// @brief 上端から 6% と 94% の高さで左右中央を結ぶ稲妻を作ります。
	/// @remark 軸を固定した連番は seed をそろえ、phase だけを変えます。
	/// @see @ref particle_image_light
	[[nodiscard]]
	Image Lightning(int32 size, const LightningOptions& options = {});

	/// @brief ビュー全体に稲妻を作ります。細長い領域では放電経路が細長くなります。
	/// @see @ref particle_image_light
	bool Lightning(MutableImageView dst, const LightningOptions& options = {});
}
