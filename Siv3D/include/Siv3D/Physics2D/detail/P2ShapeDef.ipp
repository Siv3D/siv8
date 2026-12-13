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

namespace s3d
{
	constexpr P2ShapeDef P2ShapeDef::withDensity(const Optional<double> newDensity) const noexcept
	{
		P2ShapeDef result = *this;
		result.density = newDensity;
		return result;
	}

	constexpr P2ShapeDef P2ShapeDef::withSurface(const P2Surface& newSurface) const noexcept
	{
		P2ShapeDef result = *this;
		result.surface = newSurface;
		return result;
	}

	constexpr P2ShapeDef P2ShapeDef::withFilter(const P2Filter& newFilter) const noexcept
	{
		P2ShapeDef result = *this;
		result.filter = newFilter;
		return result;
	}

	constexpr P2ShapeDef P2ShapeDef::withTag(const uint64 newTag) const noexcept
	{
		P2ShapeDef result = *this;
		result.tag = newTag;
		return result;
	}
}
