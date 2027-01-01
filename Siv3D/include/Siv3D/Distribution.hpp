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

/// @file Distribution.hpp
/// @brief 一様分布、正規分布、ベルヌーイ分布を提供します。
/// @details
/// 分布オブジェクト `dist` に乱数エンジン `rng` を渡して `dist(rng)` と呼ぶと、その分布に従う乱数を 1 つ生成します。
/// 一様分布のコンストラクタに数値を 1 つだけ渡すと、その値が下限になります。

# pragma once
SIV3D_DISABLE_MSVC_WARNINGS_PUSH(6294)
# include <ThirdParty/absl/random/distributions.h>
SIV3D_DISABLE_MSVC_WARNINGS_POP()
# include "Common.hpp"
# include "Concepts.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	UniformIntDistribution
	//
	////////////////////////////////////////////////////////////////

	/// @brief 両端を含む整数の一様分布です。
	/// @tparam IntType 生成する整数の型（`bool` を除く）
	/// @remark 最小値、最大値の順に指定します（最小値 ≤ 最大値）。省略時はそれぞれ 0、`IntType` の最大値です。
	template <Concept::Integral IntType = int32>
		requires Concept::Number<IntType>
	using UniformIntDistribution = absl::uniform_int_distribution<IntType>;

	////////////////////////////////////////////////////////////////
	//
	//	UniformRealDistribution
	//
	////////////////////////////////////////////////////////////////

	/// @brief 下限を含み、上限を含まない浮動小数点数の一様分布です。
	/// @tparam RealType 生成する浮動小数点数の型
	/// @remark 下限、上限の順に指定します。省略時はそれぞれ 0、1 です。両端が等しい場合は常にその値を返します。
	/// @pre 範囲の幅（上限 − 下限）は 0 以上とし、`RealType` の有限値に収めてください。
	template <Concept::FloatingPoint RealType = double>
	using UniformRealDistribution = absl::uniform_real_distribution<RealType>;

	////////////////////////////////////////////////////////////////
	//
	//	NormalDistribution
	//
	////////////////////////////////////////////////////////////////

	/// @brief 平均と標準偏差を指定する正規分布です。
	/// @tparam RealType 生成する浮動小数点数の型
	/// @remark 平均、標準偏差（0 以上）の順に指定します。省略時はそれぞれ 0、1 です。
	/// 標準偏差が 0 の場合は常に平均値を返します。
	/// @par 使用例
	/// 平均 120、標準偏差 15 の正規分布から速さを選びます。
	/// @code
	/// NormalDistribution<> speed{ 120.0, 15.0 };
	/// const double v = speed(GetDefaultRNG());
	/// @endcode
	template <Concept::FloatingPoint RealType = double>
	using NormalDistribution = absl::gaussian_distribution<RealType>;

	////////////////////////////////////////////////////////////////
	//
	//	BernoulliDistribution
	//
	////////////////////////////////////////////////////////////////

	/// @brief 確率 `p` で `true`、確率 `1 - p` で `false` を返すベルヌーイ分布です。
	/// @remark `p` は 0 以上 1 以下で指定します。既定値は 0.5 です。
	using BernoulliDistribution = absl::bernoulli_distribution;

	namespace detail
	{
		template <class Type>
		struct UniformDistributionHelper
		{
			using DistributionType = UniformIntDistribution<Type>;
		};

		template <>
		struct UniformDistributionHelper<float>
		{
			using DistributionType = UniformRealDistribution<float>;
		};

		template <>
		struct UniformDistributionHelper<double>
		{
			using DistributionType = UniformRealDistribution<double>;
		};

		template <>
		struct UniformDistributionHelper<long double>
		{
			using DistributionType = UniformRealDistribution<long double>;
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	UniformDistribution
	//
	////////////////////////////////////////////////////////////////

	/// @brief 整数型では UniformIntDistribution、浮動小数点数型では UniformRealDistribution を使う一様分布です。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @see UniformIntDistribution, UniformRealDistribution, BernoulliDistribution
	template <Concept::Number Number>
	using UniformDistribution = typename detail::UniformDistributionHelper<Number>::DistributionType;
}
