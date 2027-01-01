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
	/// @brief 宝石の形状
	enum class GemShape : uint8
	{
		/// @brief 円形にカットした石
		Round,

		/// @brief 楕円形にカットした石
		Oval,

		/// @brief 大きな面がさまざまな方向を向いた原石
		Rough,

		/// @brief 薄い断面の見える破片
		Sliver,

		/// @brief 単独の角張った粒
		Grain,

		/// @brief 複数の小さなかけらをまとめた絵柄
		Chips,
	};

	/// @brief 宝石の生成品質
	enum class GemQuality : uint8
	{
		/// @brief 細かな反射や面の境界を精細に描きます。
		High,

		/// @brief 輪郭の被覆率を保ちながら内部のサンプルを減らします。細い反射や面の境界の色が変わることがあります。
		Fast,
	};

	/// @brief 宝石の設定
	struct GemOptions
	{
		/// @brief 明暗や反射の配色に使う基調色。各成分を 0～1 に制限し、アルファは光沢を含む全体に掛けます。
		ColorF color{ 0.22, 0.82, 1.0 };

		/// @brief 宝石の形状
		GemShape shape = GemShape::Round;

		/// @brief 輪郭とカットのばらつきを決めるシード値
		uint64 seed = 0;

		/// @brief 宝石の生成品質
		GemQuality quality = GemQuality::High;
	};

	/// @brief 面の反射や内部の屈折を描き込んだ宝石を作ります。
	/// @param size 正方形の一辺（ピクセル）
	/// @param options 宝石の設定
	/// @return 生成した画像。無効な寸法では空の画像
	/// @remark 光路を計算するため、初期化時に生成して使い回すのに適しています。多数の絵柄を作るときは GemQuality::Fast で生成時間を短縮できます。
	/// @see @ref procedural_image, GemQuality
	[[nodiscard]]
	Image Gem(int32 size, const GemOptions& options = {});

	/// @brief ビュー全体に宝石を描き込みます。
	/// @param dst 出力先
	/// @param options 宝石の設定
	/// @return 空のビューなら false、それ以外は true
	/// @see @ref procedural_image, GemQuality
	bool Gem(MutableImageView dst, const GemOptions& options = {});
}
