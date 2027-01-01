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
# include <span>
# include <tuple>
# include <vector>
# include <Siv3D/Array.hpp>
# include <Siv3D/PointsAndVectors.hpp>
# include <Siv3D/Vertex2D.hpp>
# include "TriangleFan.hpp"
# include <ThirdParty/Earcut/earcut.hpp>

// Earcut s3d::Vec2 adapter
namespace mapbox::util
{
	template <>
	struct nth<0, s3d::Vec2>
	{
		static constexpr auto get(const s3d::Vec2& t)
		{
			return t.x;
		}
	};

	template <>
	struct nth<1, s3d::Vec2>
	{
		static constexpr auto get(const s3d::Vec2& t)
		{
			return t.y;
		}
	};
}

namespace s3d::detail
{
	// Borrow each ring in vertex order: the outer boundary, then the holes.
	template <class InnerRing>
	struct EarcutRings
	{
		std::span<const Vec2> outer;
		std::span<const InnerRing> holes;

		[[nodiscard]]
		size_t size() const noexcept
		{
			return (1 + holes.size());
		}

		[[nodiscard]]
		bool empty() const noexcept
		{
			return false; // The first ring always represents the outer boundary.
		}

		[[nodiscard]]
		std::span<const Vec2> operator [](const size_t index) const noexcept
		{
			return ((index == 0) ? outer : std::span<const Vec2>{ holes[index - 1] });
		}
	};

	template <class InnerRing>
	[[nodiscard]]
	std::vector<Vertex2D::IndexType> MakeTriangleIndices(const std::span<const Vec2> outer, const Array<InnerRing>& holes)
	{
		// Earcut は頂点を登録する時点で添字を IndexType に変換する。
		if (not FitsPolygonVertexLimit(outer.size(), holes))
		{
			return {};
		}

		const EarcutRings<InnerRing> polygon{ outer, holes };
		auto indices = mapbox::earcut<Vertex2D::IndexType>(polygon);

		if (indices.size() % 3 != 0)
		{
			indices.clear();
		}

		return indices;
	}
}
