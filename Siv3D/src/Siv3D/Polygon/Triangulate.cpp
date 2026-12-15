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

# include "Triangulate.hpp"
# include "EarcutIndices.hpp"
# include <cstring>

namespace s3d
{
	bool Triangulate(const std::span<const Vec2> outer, const Array<Array<Vec2>>& holes, Array<TriangleIndex>& dstIndices)
	{
		const auto indices = detail::MakeTriangleIndices(outer, holes);

		if (indices.empty())
		{
			return false;
		}

		const size_t triangleCount = (indices.size() / 3);

		dstIndices.resize(triangleCount);

		std::memcpy(dstIndices.data(), indices.data(), dstIndices.size_bytes());

		return true;
	}
}
