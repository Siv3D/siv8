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
# include "MultiPolygon.hpp"
# include "GlyphInfo.hpp"
# include "MeshGlyph.hpp"

namespace s3d
{
	/// @brief 字形の輪郭と穴を多角形で表すグリフです。
	struct PolygonGlyph : GlyphInfo
	{
		/// @brief 字形の左上を基準とした多角形の集合
		MultiPolygon polygons;

		////////////////////////////////////////////////////////////////
		//
		//	toMeshGlyph
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各多角形を押し出し、1 個の立体グリフを作成します。
		/// @param depth 厚み。フォントの基本サイズと同じ単位で、正の値を指定します。
		/// @param options 側面の法線補間の設定。既定では隣接する面の角度が 30° 以内の部分を滑らかにします。
		/// @return 元の寸法と送りを保持する立体グリフ。字形が空、厚みが 0 以下、または一部でも押し出せない場合、メッシュは空です。
		/// @remark 正面と背面の UV は字形全体の外接矩形を基準にします。側面の UV は Mesh3D::Extrude() と同じです。
		/// @see MeshGlyph
		[[nodiscard]]
		MeshGlyph toMeshGlyph(double depth, const ExtrudeOptions& options = { .smoothingAngle = 30_deg }) const;
	};
}
