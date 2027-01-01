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

namespace s3d::ProceduralImage::inline v1
{
	////////////////////////////////////////////////////////////////
	//
	//	Star
	//
	////////////////////////////////////////////////////////////////

	/// @brief 辺の曲がり方と角の丸みを別々に指定する星の設定
	/// @anchor procedural_image_shapes
	/// @remark Star, Petal, Leaf, Feather, Ink, Blob, Dust は透明な背景に白い素材を描きます。
	/// 設定値は各項目の範囲に制限します。
	/// @see @ref procedural_image
	struct StarOptions
	{
		/// @brief 先端の数（3～32）。最初の先端が真上を向きます。
		int32 points = 5;

		/// @brief 角を丸める前の、外半径に対する谷の半径の割合（0.05～1）
		double innerRadius = 0.5;

		/// @brief 辺のふくらみ（-1～1）。負で内側にくびれ、0 で直線、正で外側にふくらみます。
		double bulge = 0.45;

		/// @brief 先端の丸み（0～1）。0 で鋭い先端になります。
		double tipRoundness = 0.32;

		/// @brief 谷の丸み（0～1）
		double valleyRoundness = 0.35;

		/// @brief 手描き風の輪郭の揺らぎ（0～1）
		double roughness = 0.0;

		/// @brief 輪郭の揺らぎを決めるシード
		uint64 seed = 0;
	};

	/// @brief 白い星を作ります。`.points = 4, .bulge = -1, .tipRoundness = 0` で鋭い四方向の光になります。
	/// @param size 正方形の一辺（ピクセル）
	/// @param options 星の設定
	/// @see @ref procedural_image_shapes
	[[nodiscard]]
	Image Star(int32 size, const StarOptions& options = {});

	/// @brief 出力先全体に白い星を作ります。
	/// @see @ref procedural_image_shapes
	bool Star(MutableImageView dst, const StarOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Petal
	//
	////////////////////////////////////////////////////////////////

	/// @brief 花びらの設定
	struct PetalOptions
	{
		/// @brief 花びらの幅（0～1）。0 で透明
		double width = 0.7;

		/// @brief 反り（-1～1）。正で先端が右を向きます。
		double bend = 0.15;

		/// @brief 上端の切れ込みの深さ（0～1）。0 で丸い先端になります。
		double notch = 0.5;

		/// @brief 手描き風の輪郭の揺らぎ（0～1）
		double roughness = 0.0;

		/// @brief 輪郭の揺らぎを決めるシード
		uint64 seed = 0;
	};

	/// @brief 上がふくらみ、根元に向かって細くなる白い花びらを作ります。
	/// @see @ref procedural_image_shapes
	[[nodiscard]]
	Image Petal(int32 size, const PetalOptions& options = {});

	/// @brief 出力先全体に白い花びらを作ります。
	/// @see @ref procedural_image_shapes
	bool Petal(MutableImageView dst, const PetalOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Leaf
	//
	////////////////////////////////////////////////////////////////

	/// @brief 葉の設定
	struct LeafOptions
	{
		/// @brief 葉の幅（0～1）。0 で透明
		double width = 0.52;

		/// @brief 反り（-1～1）。正で先端が右を向きます。
		double bend = 0.3;

		/// @brief 手描き風の輪郭の揺らぎ（0～1）
		double roughness = 0.0;

		/// @brief 輪郭の揺らぎを決めるシード
		uint64 seed = 0;
	};

	/// @brief 先端が上を向いた、両端のとがった白い葉を作ります。
	/// @see @ref procedural_image_shapes
	[[nodiscard]]
	Image Leaf(int32 size, const LeafOptions& options = {});

	/// @brief 出力先全体に白い葉を作ります。
	/// @see @ref procedural_image_shapes
	bool Leaf(MutableImageView dst, const LeafOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Feather
	//
	////////////////////////////////////////////////////////////////

	/// @brief 羽根の設定
	struct FeatherOptions
	{
		/// @brief 羽根の幅（0～1）。0 で透明
		double width = 0.4;

		/// @brief 羽軸の反り（-1～1）。正で先端が右を向きます。
		double bend = 0.65;

		/// @brief 左右の切れ込みの合計数（0～24）。2 以上では 1 本が羽軸に沿って根元から入ります。
		int32 splits = 7;

		/// @brief 切れ込みの位置や深さを決めるシード
		uint64 seed = 0;
	};

	/// @brief 羽軸に向かって斜めに裂けた白い羽根を作ります。
	/// @see @ref procedural_image_shapes
	[[nodiscard]]
	Image Feather(int32 size, const FeatherOptions& options = {});

	/// @brief 出力先全体に白い羽根を作ります。
	/// @see @ref procedural_image_shapes
	bool Feather(MutableImageView dst, const FeatherOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Ink
	//
	////////////////////////////////////////////////////////////////

	/// @brief インクの飛び散りの設定
	struct InkOptions
	{
		/// @brief 外側に伸びる突起の数（3～32）。短い突起は丸いふくらみになります。
		int32 spikes = 10;

		/// @brief 飛び散る強さ（0～1）。大きいほど中心が小さくなり、突起や周囲の飛沫が目立ちます。
		double spread = 0.6;

		/// @brief インクの輪郭と飛沫の配置を決めるシード
		uint64 seed = 0;
	};

	/// @brief 長く伸びた突起の先にしずくが飛び散る、白いインクのシルエットを作ります。
	/// @see @ref procedural_image_shapes
	[[nodiscard]]
	Image Ink(int32 size, const InkOptions& options = {});

	/// @brief 出力先全体にインクの飛び散りを作ります。
	/// @see @ref procedural_image_shapes
	bool Ink(MutableImageView dst, const InkOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Blob
	//
	////////////////////////////////////////////////////////////////

	/// @brief 丸みのある不規則な形の設定
	struct BlobOptions
	{
		/// @brief 輪郭のふくらみの数の目安（2～12）。大きいほど細かく波打ちます。
		int32 lobes = 5;

		/// @brief 輪郭の変形の強さ（0～1）。0 で円になります。
		double irregularity = 0.68;

		/// @brief ふくらみの位置や深さを決めるシード
		uint64 seed = 0;
	};

	/// @brief なめらかな輪郭の白い塊を作ります。`.lobes = 3, .irregularity = 0.35` で丸い水滴のような形になります。
	/// @see @ref procedural_image_shapes
	[[nodiscard]]
	Image Blob(int32 size, const BlobOptions& options = {});

	/// @brief 出力先全体になめらかな輪郭の白い塊を作ります。
	/// @see @ref procedural_image_shapes
	bool Blob(MutableImageView dst, const BlobOptions& options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Dust
	//
	////////////////////////////////////////////////////////////////

	/// @brief 粉や砂のような細かい粒の設定
	struct DustOptions
	{
		/// @brief 粒の数（0～2048）。0 で透明
		int32 count = 96;

		/// @brief 画像の一辺に対する粒の直径の上限（0～0.12）。0 で透明
		double grainSize = 0.036;

		/// @brief 中心からの広がり（0～1）。0 ですべての粒が中央に重なります。
		double spread = 1.0;

		/// @brief 粒の位置、大きさ、濃淡を決めるシード
		uint64 seed = 0;
	};

	/// @brief 中心ほど密になる白い粒の集まりを作ります。`.count = 180, .grainSize = 0.024` で細かい砂埃になります。
	/// @remark 粒をまとめて 1 枚の画像として動かせます。個々の粒は独立して動きません。
	/// @see @ref procedural_image_shapes
	[[nodiscard]]
	Image Dust(int32 size, const DustOptions& options = {});

	/// @brief 出力先全体に白い粒の集まりを作ります。
	/// @see @ref procedural_image_shapes
	bool Dust(MutableImageView dst, const DustOptions& options = {});
}
