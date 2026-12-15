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

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	RandomVec4
	//
	////////////////////////////////////////////////////////////////

	inline Vec4 RandomVec4(
		const std::pair<double, double>& xMinMax,
		const std::pair<double, double>& yMinMax,
		const std::pair<double, double>& zMinMax,
		const std::pair<double, double>& wMinMax)
	{
		return RandomVec4(xMinMax, yMinMax, zMinMax, wMinMax, GetDefaultRNG());
	}

	Vec4 RandomVec4(
		const std::pair<double, double>& xMinMax,
		const std::pair<double, double>& yMinMax,
		const std::pair<double, double>& zMinMax,
		const std::pair<double, double>& wMinMax, Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return{
			RandomClosedOpen(xMinMax.first, xMinMax.second, urbg),
			RandomClosedOpen(yMinMax.first, yMinMax.second, urbg),
			RandomClosedOpen(zMinMax.first, zMinMax.second, urbg),
			RandomClosedOpen(wMinMax.first, wMinMax.second, urbg)
		};
	}

	inline Vec4 RandomVec4(const double xMax, const double yMax, const double zMax, const double wMax)
	{
		return RandomVec4(xMax, yMax, zMax, wMax, GetDefaultRNG());
	}

	Vec4 RandomVec4(const double xMax, const double yMax, const double zMax, const double wMax, Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return RandomVec4({ 0.0, xMax }, { 0.0, yMax }, { 0.0, zMax }, { 0.0, wMax }, urbg);
	}
}
