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
# include "../Array.hpp"
# include "../LineString.hpp"
# include "../MultiPolygon.hpp"

namespace s3d
{
	namespace Geometry2D
	{
		//////////////////////////////////////////////////
		//
		//	ComposePolygons
		//
		//////////////////////////////////////////////////

		/// @brief 複数のリングから多角形を組み立てます。
		/// @param rings 多角形の境界として使用するリングの配列。外周リングは時計回り、穴を表すリングは反時計回り
		/// @return 入力リングから組み立てられた多角形群。多角形を構成できない場合は、空の `MultiPolygon`
		/// @remark 各リングは自己交差せず、互いの境界が不正に交差しない有効なリングである必要があります。
		/// @remark 穴を表すリングは、対応する外周リングの内部に配置する必要があります。
		[[nodiscard]]
		MultiPolygon ComposePolygons(const Array<LineString>& rings);
	}
}
