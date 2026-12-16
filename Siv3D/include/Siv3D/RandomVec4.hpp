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
# include <utility>
# include "Common.hpp"
# include "PointsAndVectors.hpp"
# include "Random.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	RandomVec4
	//
	////////////////////////////////////////////////////////////////

	/// @brief 現在のスレッドの乱数エンジンを用いて、各成分が指定した範囲にあるランダムなベクトルを返します。
	/// @param xMinMax X 成分の { 最小値, 上限値 }
	/// @param yMinMax Y 成分の { 最小値, 上限値 }
	/// @param zMinMax Z 成分の { 最小値, 上限値 }
	/// @param wMinMax W 成分の { 最小値, 上限値 }
	/// @pre 各範囲は最小値 <= 上限値とし、その差が double の有限値に収まるように指定してください。
	/// @return 各成分をそれぞれの範囲から独立に、一様に選んだベクトル。
	/// 最小値を含み、上限値は含みません。両者が等しい成分は、その値に固定されます。
	/// @par 使用例
	/// W 成分を 1 に固定し、X、Y、Z 成分をそれぞれ異なる範囲から選びます。
	/// @code
	/// const Vec4 v = RandomVec4({ -1.0, 1.0 }, { 0.0, 2.0 }, { 3.0, 4.0 }, { 1.0, 1.0 });
	/// // -1 <= v.x < 1、0 <= v.y < 2、3 <= v.z < 4、v.w == 1
	/// @endcode
	[[nodiscard]]
	Vec4 RandomVec4(
		const std::pair<double, double>& xMinMax,
		const std::pair<double, double>& yMinMax,
		const std::pair<double, double>& zMinMax,
		const std::pair<double, double>& wMinMax);

	/// @brief 各成分の範囲を指定して、ランダムなベクトルを返します。
	/// @param xMinMax X 成分の { 最小値, 上限値 }
	/// @param yMinMax Y 成分の { 最小値, 上限値 }
	/// @param zMinMax Z 成分の { 最小値, 上限値 }
	/// @param wMinMax W 成分の { 最小値, 上限値 }
	/// @param urbg 使用する乱数エンジン
	/// @pre 各範囲は最小値 <= 上限値とし、その差が double の有限値に収まるように指定してください。
	/// @return 各成分をそれぞれの範囲から独立に、一様に選んだベクトル。
	/// 最小値を含み、上限値は含みません。両者が等しい成分は、その値に固定されます。
	[[nodiscard]]
	Vec4 RandomVec4(
		const std::pair<double, double>& xMinMax,
		const std::pair<double, double>& yMinMax,
		const std::pair<double, double>& zMinMax,
		const std::pair<double, double>& wMinMax, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 各成分の上限を指定して、現在のスレッドの乱数エンジンでランダムなベクトルを生成します。
	/// @param xMax X 成分の上限値（0 以上の有限値）
	/// @param yMax Y 成分の上限値（0 以上の有限値）
	/// @param zMax Z 成分の上限値（0 以上の有限値）
	/// @param wMax W 成分の上限値（0 以上の有限値）
	/// @return 各成分を 0 以上、指定した上限未満から独立に、一様に選んだベクトル。上限が 0 の成分は 0
	[[nodiscard]]
	Vec4 RandomVec4(double xMax, double yMax, double zMax, double wMax);

	/// @brief 各成分の上限を指定して、ランダムなベクトルを返します。
	/// @param xMax X 成分の上限値（0 以上の有限値）
	/// @param yMax Y 成分の上限値（0 以上の有限値）
	/// @param zMax Z 成分の上限値（0 以上の有限値）
	/// @param wMax W 成分の上限値（0 以上の有限値）
	/// @param urbg 使用する乱数エンジン
	/// @return 各成分を 0 以上、指定した上限未満から独立に、一様に選んだベクトル。上限が 0 の成分は 0
	[[nodiscard]]
	Vec4 RandomVec4(double xMax, double yMax, double zMax, double wMax, Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/RandomVec4.ipp"

