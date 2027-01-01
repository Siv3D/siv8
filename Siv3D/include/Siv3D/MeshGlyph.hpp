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
# include "GlyphInfo.hpp"
# include "Mesh3D.hpp"

namespace s3d
{
	/// @brief 字形を厚みのある 3D メッシュで表すグリフです。
	/// @remark フォントの基本サイズと同じ単位で、XY 平面の右が +X、上が +Y、正面が −Z 側です。
	/// 厚みの中心は Z = 0 です。横書きでは原点がベースライン上のペン位置になります。
	/// 頂点には getBase() の配置量が反映されています。
	struct MeshGlyph : GlyphInfo
	{
		/// @brief 穴の内壁と離れた部品を含む字形全体のメッシュ
		Mesh3D mesh;
	};
}
