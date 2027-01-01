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
# include <algorithm>
# include <cmath>
# include <numbers>
# include <Siv3D/CPUInfo.hpp>
# include <Siv3D/SIMD.hpp>

// MSVC emits the AVX2 intrinsics locally, without changing the ISA for the
// whole translation unit. Other compilers use the scalar kernel by default.
# if SIV3D_INTRINSIC(SSE) && ((defined(_MSC_VER) && !defined(__clang__)) || defined(__AVX2__))
#	define SIV3D_PROCEDURAL_IMAGE_AVX2 1
# else
#	define SIV3D_PROCEDURAL_IMAGE_AVX2 0
# endif

namespace s3d::ProceduralImage::inline v1::Field
{
	template <class V>
	inline constexpr int32 Lanes = (sizeof(V) / sizeof(float));

	template <class V>
	[[nodiscard]] inline V Load(const float* p) noexcept { return *p; }

	inline void Store(float* p, float value) noexcept { *p = value; }

	[[nodiscard]] inline float Min(float a, float b) noexcept { return std::min(a, b); }

	[[nodiscard]] inline float Max(float a, float b) noexcept { return std::max(a, b); }

	[[nodiscard]] inline float Inverse(float x) noexcept { return (1.0f / x); }

	[[nodiscard]] inline float Exp(float x) noexcept { return std::exp(x); }

# if SIV3D_PROCEDURAL_IMAGE_AVX2

	struct Float8
	{
		__m256 value;

		Float8() = default;
		Float8(float v) noexcept : value{ _mm256_set1_ps(v) } {}
		Float8(__m256 v) noexcept : value{ v } {}

		friend Float8 operator -(Float8 v) noexcept { return _mm256_sub_ps(_mm256_setzero_ps(), v.value); }
		friend Float8 operator +(Float8 a, Float8 b) noexcept { return _mm256_add_ps(a.value, b.value); }
		friend Float8 operator -(Float8 a, Float8 b) noexcept { return _mm256_sub_ps(a.value, b.value); }
		friend Float8 operator *(Float8 a, Float8 b) noexcept { return _mm256_mul_ps(a.value, b.value); }
		friend Float8 operator /(Float8 a, Float8 b) noexcept { return _mm256_div_ps(a.value, b.value); }
	};

	template <>
	[[nodiscard]] inline Float8 Load<Float8>(const float* p) noexcept { return _mm256_loadu_ps(p); }

	inline void Store(float* p, Float8 v) noexcept { _mm256_storeu_ps(p, v.value); }

	[[nodiscard]] inline Float8 Min(Float8 a, Float8 b) noexcept { return _mm256_min_ps(a.value, b.value); }

	[[nodiscard]] inline Float8 Max(Float8 a, Float8 b) noexcept { return _mm256_max_ps(a.value, b.value); }

	[[nodiscard]] inline Float8 Inverse(Float8 x) noexcept
	{
		const Float8 a = _mm256_rcp_ps(x.value);
		return (a * (2.0f - x * a));
	}

	// Range reduction for bounded particle profiles. Clamping the Gaussian
	// tail avoids subnormals far below the precision of a color channel.
	[[nodiscard]] inline Float8 Exp(Float8 x) noexcept
	{
		const Float8 t = Field::Max(-125.0f, x * std::numbers::log2e_v<float>);
		const Float8 k = _mm256_round_ps(t.value, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
		const Float8 r = (t - k) * std::numbers::ln2_v<float>;
		const __m256i exponent = _mm256_add_epi32(_mm256_cvtps_epi32(k.value), _mm256_set1_epi32(127));
		const Float8 scale = _mm256_castsi256_ps(_mm256_slli_epi32(exponent, 23));
		return (scale * (1 + r * (1 + r * (0.5f + r * (1.f/6 + r * (1.f/24 + r * (1.f/120 + r * (1.f/720))))))));
	}

# endif

	template <class F>
	decltype(auto) Dispatch(F&& kernel)
	{
	# if SIV3D_PROCEDURAL_IMAGE_AVX2
		if (SupportsAVX2())
		{
			return kernel.template operator ()<Float8>();
		}
	# endif
		return kernel.template operator ()<float>();
	}
}
