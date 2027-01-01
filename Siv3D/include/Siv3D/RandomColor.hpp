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
# include "Color.hpp"
# include "ColorF.hpp"
# include "HSV.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	RandomColor
	//
	////////////////////////////////////////////////////////////////

	/// @brief HSV の色相を 0° 以上 360° 未満から一様に選びます。
	/// @return 彩度と明度がともに 1.0 の不透明な色
	/// @remark 黒・グレー・白は出ません。目的に応じて次のように選べます。
	/// @code
	/// const Color vivid = RandomColor();
	/// const Color rgb = RandomColor({ 0, 255 }, { 0, 255 }, { 0, 255 }); // RGB の全色
	/// const Color gray{ Random(0, 63) }; // 黒から暗いグレーまで
	/// @endcode
	[[nodiscard]]
	Color RandomColor();

	/// @brief 指定した乱数エンジンで RandomColor() と同じ分布から色を選びます。
	/// @param urbg 乱数エンジン
	/// @return 色相だけをランダムに選んだ不透明な色
	[[nodiscard]]
	Color RandomColor(Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief R, G, B をそれぞれの範囲から独立に一様に選びます。
	/// @anchor random_color_rgb
	/// @param rMinMax 赤成分の { 最小値, 最大値 }
	/// @param gMinMax 緑成分の { 最小値, 最大値 }
	/// @param bMinMax 青成分の { 最小値, 最大値 }
	/// @pre 各範囲は `0 ≤ 最小値 ≤ 最大値 ≤ 255` としてください。
	/// @return 各範囲の両端を含めて選んだ不透明な色。最小値と最大値が等しい成分はその値に固定されます。
	[[nodiscard]]
	Color RandomColor(
		const std::pair<uint32, uint32>& rMinMax,
		const std::pair<uint32, uint32>& gMinMax,
		const std::pair<uint32, uint32>& bMinMax);

	/// @brief 指定した乱数エンジンで R, G, B を独立に一様に選びます。
	/// @param rMinMax 赤成分の { 最小値, 最大値 }
	/// @param gMinMax 緑成分の { 最小値, 最大値 }
	/// @param bMinMax 青成分の { 最小値, 最大値 }
	/// @param urbg 乱数エンジン
	/// @see @ref random_color_rgb "各成分の範囲と戻り値"
	[[nodiscard]]
	Color RandomColor(
		const std::pair<uint32, uint32>& rMinMax,
		const std::pair<uint32, uint32>& gMinMax,
		const std::pair<uint32, uint32>& bMinMax,
		Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomColorF
	//
	////////////////////////////////////////////////////////////////

	[[nodiscard]]
	ColorF RandomColorF();

	[[nodiscard]]
	ColorF RandomColorF(Concept::UniformRandomBitGenerator auto&& urbg);

	[[nodiscard]]
	ColorF RandomColorF(
		const std::pair<double, double>& rMinMax,
		const std::pair<double, double>& gMinMax,
		const std::pair<double, double>& bMinMax);

	[[nodiscard]]
	ColorF RandomColorF(
		const std::pair<double, double>& rMinMax,
		const std::pair<double, double>& gMinMax,
		const std::pair<double, double>& bMinMax,
		Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomHSV
	//
	////////////////////////////////////////////////////////////////

	[[nodiscard]]
	HSV RandomHSV();

	[[nodiscard]]
	HSV RandomHSV(Concept::UniformRandomBitGenerator auto&& urbg);

	[[nodiscard]]
	HSV RandomHSV(
		const std::pair<double, double>& hMinMax,
		const std::pair<double, double>& sMinMax,
		const std::pair<double, double>& vMinMax);

	[[nodiscard]]
	HSV RandomHSV(
		const std::pair<double, double>& hMinMax,
		const std::pair<double, double>& sMinMax,
		const std::pair<double, double>& vMinMax,
		Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/RandomColor.ipp"
