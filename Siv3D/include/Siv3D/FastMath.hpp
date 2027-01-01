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
# include <cmath>
# include "Common.hpp"
# include "MathConstants.hpp"
# include "SinCosResult.hpp"
# include "SIMD.hpp"

namespace s3d
{
	namespace FastMath
	{
		////////////////////////////////////////////////////////////////
		//
		//	SinCos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正弦と余弦を高速に近似計算します。
		/// @param angleRadians ラジアン角
		/// @return 正弦と余弦の近似値を格納した `SinCosResult<float>`
		[[nodiscard]]
		constexpr SinCosResult<float> SinCos(float angleRadians) noexcept;

		/// @brief 正弦と余弦を高速に近似計算します。
		/// @param angleRadians ラジアン角
		/// @return 入力が `double` の場合も、近似値を `SinCosResult<float>` で返します。
		[[nodiscard]]
		constexpr SinCosResult<float> SinCos(double angleRadians) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	InvSqrt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 逆平方根を高速に近似計算します。
		/// @param value 逆平方根を計算する値
		/// @return 逆平方根の近似結果
		[[nodiscard]]
		float InvSqrt(float value) noexcept;

		/// @brief 逆平方根を高速に近似計算します。
		/// @param value 逆平方根を計算する値
		/// @return 逆平方根の近似結果
		[[nodiscard]]
		double InvSqrt(double value) noexcept;
	}
}

# include "detail/FastMath.ipp"
