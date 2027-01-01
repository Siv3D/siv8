//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------
# pragma once
# include <limits>
# include <Siv3D/Array.hpp>
# include <Siv3D/TriangleIndex.hpp>

namespace s3d::detail
{
	// BuildPolygon() は頂点数自体を IndexType で受け取れる範囲に制限する。
	inline constexpr size_t MaxPolygonVertexCount = std::numeric_limits<Vertex2D::IndexType>::max();

	// 外周とすべての穴を合わせた頂点数が描画時の上限に収まるかを調べる。
	template <class InnerRing>
	[[nodiscard]]
	inline bool FitsPolygonVertexLimit(const size_t outerVertexCount, const Array<InnerRing>& holes) noexcept
	{
		if (MaxPolygonVertexCount < outerVertexCount)
		{
			return false;
		}

		size_t remaining = (MaxPolygonVertexCount - outerVertexCount);
		for (const auto& hole : holes)
		{
			if (remaining < hole.size())
			{
				return false;
			}
			remaining -= hole.size();
		}
		return true;
	}

	// 頂点 0 を共有する三角形ファン。頂点数は 3 以上で、各添字が IndexType に収まること。
	[[nodiscard]]
	inline Array<TriangleIndex> MakeTriangleFan(const size_t vertexCount)
	{
		Array<TriangleIndex> indices(vertexCount - 2);

		for (size_t i = 0; i < indices.size(); ++i)
		{
			indices[i] = { 0, static_cast<Vertex2D::IndexType>(i + 1), static_cast<Vertex2D::IndexType>(i + 2) };
		}

		return indices;
	}
}
