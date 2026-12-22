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
# include "Common.hpp"
# include "PointsAndVectors.hpp"
# include "GlyphIndex.hpp"

namespace s3d
{
	/// @brief フォントの基本サイズでのグリフの寸法と配置情報です。単位はピクセルです。
	/// @remark 空白のように描く部分がないグリフにも送りがあります。取得に失敗した場合は全項目が 0 です。
	/// @remark 画像の画素境界と輪郭の座標では、同じ字形でも寸法や配置が異なることがあります。
	struct GlyphInfo
	{
		/// @brief 担当する書体内のグリフインデックス。0 は欠字用のグリフにも使われます。
		GlyphIndex glyphIndex = 0;

		/// @brief 画像の各辺に追加した余白の厚さ。輪郭や多角形では 0 です。
		int16 bufferThickness = 0;

		/// @brief 字形原点から余白を除いた左端までの横方向の距離。左側は負です。
		float left = 0.0f;

		/// @brief 横書きではベースラインから上端までの高さ。縦書きでは縦方向のベアリングです。
		float top = 0.0f;

		/// @brief 余白を除く幅
		float width = 0.0f;

		/// @brief 余白を除く高さ
		float height = 0.0f;

		/// @brief 行の上端からベースラインまでの距離
		float ascender = 0.0f;

		/// @brief ベースラインから行の下端までの距離。下向きが正です。
		float descender = 0.0f;

		/// @brief 読み方向に沿った単体の送り。前後の文字による配置調整は含みません。
		float advance = 0.0f;

		/// @brief 行の上端のペン位置から余白を含むグリフの左上への移動量を返します。
		/// @param scale 基本サイズに対する倍率
		/// @return 右と下を正とした移動量
		[[nodiscard]]
		constexpr Vec2 getOffset(double scale = 1.0) const noexcept;

		/// @brief ベースライン上のペン位置から余白を含むグリフの左上への移動量を返します。
		/// @param scale 基本サイズに対する倍率
		/// @return 右と下を正とした移動量
		[[nodiscard]]
		constexpr Vec2 getBase(double scale = 1.0) const noexcept;
	};
}

# include "detail/GlyphInfo.ipp"
