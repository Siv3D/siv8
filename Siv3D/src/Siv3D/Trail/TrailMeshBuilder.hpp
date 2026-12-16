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
# include <Siv3D/FunctionRef.hpp>
# include <Siv3D/Mesh2D.hpp>
# include <Siv3D/Trail.hpp>

namespace s3d::detail
{
	struct TrailMeshBuilder
	{
		// Each batch is valid only for the duration of submit().
		static void Build(const Trail& trail, double width, const ColorF& color, const TrailStyle& style,
			bool textured, Mesh2D& mesh, FunctionRef<void(const Mesh2D&)> submit, float rasterScale = 1.0f);
	};
}
