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

/// @file RandomColor.hpp
/// @brief 色相だけをランダムに選ぶか、各成分の範囲を指定して不透明な色を生成します。
/// @details 乱数エンジンを省略すると、現在のスレッドの既定の乱数エンジンを使います。
/// 成分の範囲を指定した場合、`Color` は両端を含み、`ColorF` と `HSV` は上限を含みません。
/// どの型でも、両端を等しく指定した成分はその値に固定されます。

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
	/// @param urbg 使用する乱数エンジン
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
	/// @param urbg 使用する乱数エンジン
	/// @return 各範囲の両端を含めて選んだ不透明な色
	/// @see @ref random_color_rgb "各成分に指定できる範囲"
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

	/// @brief HSV の色相を 0° 以上 360° 未満から一様に選びます。
	/// @return RandomColor() と同じく、彩度と明度がともに 1.0 の不透明な色
	/// @remark RGB 各成分は 8 ビットの値を 255 で割った値です。
	/// 色相から直接浮動小数点数の RGB を求めるには `RandomHSV().toColorF()` を使います。
	[[nodiscard]]
	ColorF RandomColorF();

	/// @brief 指定した乱数エンジンで RandomColorF() と同じ分布から色を選びます。
	/// @param urbg 使用する乱数エンジン
	/// @return 色相だけをランダムに選んだ不透明な色
	[[nodiscard]]
	ColorF RandomColorF(Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief R, G, B をそれぞれの範囲から独立に一様に選びます。
	/// @anchor random_color_f_rgb
	/// @param rMinMax 赤成分の { 最小値, 上限値 }
	/// @param gMinMax 緑成分の { 最小値, 上限値 }
	/// @param bMinMax 青成分の { 最小値, 上限値 }
	/// @pre 各範囲の幅（上限値 − 最小値）は 0 以上とし、`double` の有限値に収めてください。
	/// @return 各成分が最小値以上、上限値未満の不透明な色。両端が等しい成分はその値に固定されます。
	/// @remark 各成分を `[0.0, 1.0]` に制限せず、指定した範囲の値をそのまま使います。
	[[nodiscard]]
	ColorF RandomColorF(
		const std::pair<double, double>& rMinMax,
		const std::pair<double, double>& gMinMax,
		const std::pair<double, double>& bMinMax);

	/// @brief 指定した乱数エンジンで R, G, B を独立に一様に選びます。
	/// @param rMinMax 赤成分の { 最小値, 上限値 }
	/// @param gMinMax 緑成分の { 最小値, 上限値 }
	/// @param bMinMax 青成分の { 最小値, 上限値 }
	/// @param urbg 使用する乱数エンジン
	/// @return 指定した RGB の範囲から選んだ不透明な色
	/// @see @ref random_color_f_rgb "各成分の範囲と固定方法"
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

	/// @brief 色相を 0° 以上 360° 未満から一様に選びます。
	/// @return 彩度、明度、アルファ値がすべて 1.0 の色
	[[nodiscard]]
	HSV RandomHSV();

	/// @brief 指定した乱数エンジンで色相を 0° 以上 360° 未満から一様に選びます。
	/// @param urbg 使用する乱数エンジン
	/// @return 彩度、明度、アルファ値がすべて 1.0 の色
	[[nodiscard]]
	HSV RandomHSV(Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 色相、彩度、明度をそれぞれの範囲から独立に一様に選びます。
	/// @anchor random_color_hsv
	/// @param hMinMax 色相の { 最小値, 上限値 }（度）
	/// @param sMinMax 彩度の { 最小値, 上限値 }（通常は 0.0 ～ 1.0）
	/// @param vMinMax 明度の { 最小値, 上限値 }（通常は 0.0 ～ 1.0）
	/// @pre 各範囲の幅（上限値 − 最小値）は 0 以上とし、`double` の有限値に収めてください。
	/// @return 各成分が最小値以上、上限値未満の不透明な色。両端が等しい成分はその値に固定されます。
	/// @remark 色相は指定範囲の値をそのまま保持し、RGB への変換時に 360° 周期で扱います。
	/// @par 使用例
	/// 赤を中心に、色相を 360° にまたがる範囲から選びます。
	/// @code
	/// const HSV red = RandomHSV({ 340.0, 380.0 }, { 0.6, 1.0 }, { 1.0, 1.0 });
	/// // 色相は 340° 以上 380° 未満、彩度は 0.6 以上 1.0 未満、明度は 1.0
	/// @endcode
	[[nodiscard]]
	HSV RandomHSV(
		const std::pair<double, double>& hMinMax,
		const std::pair<double, double>& sMinMax,
		const std::pair<double, double>& vMinMax);

	/// @brief 指定した乱数エンジンで色相、彩度、明度を独立に一様に選びます。
	/// @param hMinMax 色相の { 最小値, 上限値 }（度）
	/// @param sMinMax 彩度の { 最小値, 上限値 }
	/// @param vMinMax 明度の { 最小値, 上限値 }
	/// @param urbg 使用する乱数エンジン
	/// @return 指定した HSV の範囲から選んだ不透明な色
	/// @see @ref random_color_hsv "各成分の範囲と固定方法"
	[[nodiscard]]
	HSV RandomHSV(
		const std::pair<double, double>& hMinMax,
		const std::pair<double, double>& sMinMax,
		const std::pair<double, double>& vMinMax,
		Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/RandomColor.ipp"
