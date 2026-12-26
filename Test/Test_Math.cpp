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

# include "Siv3DTest.hpp"
# include <algorithm>
# include <array>
# include <cmath>
# include <concepts>
# include <limits>
# include <type_traits>
# include <utility>

TEST_CASE("Math::AbsDiff")
{
	static_assert(Math::AbsDiff('a', 'b') == 1);
	static_assert(Math::AbsDiff(U'z', u'a') == 25);
	static_assert(Math::AbsDiff(-1, U'A') == 66);
	static_assert(Math::AbsDiff(L'A', -1) == 66);
	static_assert(Math::AbsDiff(u8'0', u8'9') == 9);
	static_assert(not std::is_invocable_v<decltype(Math::AbsDiff), int32, bool>);
	static_assert(not std::is_invocable_v<decltype(Math::AbsDiff), bool, bool>);

	static_assert(std::same_as<decltype(Math::AbsDiff(int8{}, int8{})), int>);
	static_assert(std::same_as<decltype(Math::AbsDiff(int32{}, int32{})), uint32>);
	static_assert(Math::AbsDiff(int8{ -1 }, int8{ 2 }) == 3);
	static_assert(Math::AbsDiff(int16{ 32767 }, int16{ -32768 }) == 65535);
	static_assert(Math::AbsDiff(std::numeric_limits<int64>::min(), std::numeric_limits<int64>::max()) == std::numeric_limits<uint64>::max());
	static_assert(Math::AbsDiff(3u, -4) == 7u);
	static_assert(Math::AbsDiff(-1.25f, 0.5f) == 1.75f);
	static_assert(Math::AbsDiff(0.5, -1.25) == 1.75);
	static_assert(Math::AbsDiff(1.5, -2) == 3.5);
	static_assert(Math::AbsDiff(1.5L, true) == 0.5L);
	static_assert(noexcept(Math::AbsDiff('a', 'b')));

	for (const int8 x : { int8{ -128 }, int8{ -1 }, int8{ 0 }, int8{ 127 } })
	{
		CHECK(Math::AbsDiff(x, int8{ 1 }) == s3d::AbsDiff(x, int8{ 1 }));
		CHECK(Math::AbsDiff(int8{ 1 }, x) == s3d::AbsDiff(x, int8{ 1 }));
	}
}

TEST_CASE("Math::ClampAngle")
{
	static_assert(std::same_as<decltype(Math::ClampAngle(1, 0, 2)), double>);
	static_assert(std::same_as<decltype(Math::ClampAngle(1.0f, 0, 2)), double>);
	static_assert(std::same_as<decltype(Math::ClampAngle(1.0f, 0.0f, 2.0f)), float>);
	static_assert(not std::is_invocable_v<decltype(Math::ClampAngle), bool, int32, int32>);
	static_assert(noexcept(Math::ClampAngle(1, 0, 2)));

	CHECK(Math::ClampAngle(1, 0, 2) == 1.0);
	CHECK(Math::ClampAngle(Math::TwoPiF + 1.5f, 0.0f, 1.0f) == (Math::TwoPiF + 1.0f));
	CHECK(Math::ClampAngle(-Math::TwoPiF - 0.5f, -1.0f, 0.0f) == (-Math::TwoPiF - 0.5f));
	CHECK(Math::ClampAngle(0.5, 1.0, 1.0) == 1.0);
	CHECK(Math::ClampAngle(-2, -1, 1u) == -1.0);
	CHECK(Math::ClampAngle(3.0f, 0, 2.0) == 2.0);
	CHECK(Math::ClampAngle(0.5, false, 1.0f) == 0.5);
	CHECK(Math::ClampAngle(Math::TwoPi + 1.5, 0, 1) == Test::Approx(Math::TwoPi + 1));
	CHECK(Math::ClampAngle(-Math::TwoPi - 1.5, -1, 0) == Test::Approx(-Math::TwoPi - 1));
}

TEMPLATE_TEST_CASE("Math::remainders and fractional parts", "", float, double)
{
	using T = TestType;
	static_assert(std::same_as<decltype(Math::Fmod(T{}, T{})), T>);
	static_assert(std::same_as<decltype(Math::Fmod(7, 2.5f)), double>);

	CHECK(Math::Fmod(T{ -5.25 }, T{ 2 }) == T{ -1.25 });
	CHECK(Math::Fmod(T{ 5.25 }, T{ -2 }) == T{ 1.25 });
	CHECK(Math::Fmod(T{ -6 }, T{ 2 }) == 0);
	CHECK(Math::Fmod(7, 2.5f) == 2.0);

	T integral = 0;
	CHECK(Math::Fraction(T{ -1.25 }) == T{ 0.75 });
	CHECK(Math::Modf(T{ -1.25 }, integral) == T{ -0.25 });
	CHECK(integral == -1);
	CHECK(Math::Fraction(T{ 3 }) == 0);
	CHECK(Math::Modf(T{ 3 }, integral) == 0);
	CHECK(integral == 3);
}

TEMPLATE_TEST_CASE("Math::rounding", "", float, double)
{
	using T = TestType;
	static_assert(std::same_as<decltype(Math::Round(T{})), T>);
	CHECK(Math::Ceil(T{ -1.75 }) == -1);
	CHECK(Math::Ceil(T{ 1.75 }) == 2);
	CHECK(Math::Floor(T{ -1.75 }) == -2);
	CHECK(Math::Floor(T{ 1.75 }) == 1);
	CHECK(Math::Trunc(T{ -1.75 }) == -1);
	CHECK(Math::Trunc(T{ 1.75 }) == 1);
	CHECK(Math::Round(T{ -1.5 }) == -2);
	CHECK(Math::Round(T{ 1.5 }) == 2);
	CHECK(Math::Round(T{ -1.25 }) == -1);
}

TEMPLATE_TEST_CASE("Math::scalar signs and bounds", "", float, double)
{
	using T = TestType;
	static_assert(std::same_as<decltype(Math::Sign(T{})), int32>);
	static_assert(std::same_as<decltype(Math::Normalize(T{})), T>);
	static_assert(Math::Abs(T{ -0.75 }) == T{ 0.75 });
	static_assert(Math::Square(T{ -1.5 }) == T{ 2.25 });
	static_assert(Math::Min(T{ 1 }, T{ -2 }) == -2);
	static_assert(Math::Max(T{ -2 }, T{ 1 }) == 1);
	static_assert(Math::Clamp(T{ 1 }, T{ 2 }, T{ 2 }) == 2);
	static_assert(Math::Saturate(T{ 0.25 }) == T{ 0.25 });
	static_assert(Math::Normalize(T{ -0.0 }) == 0);

	for (const T x : { T{ -2 }, T{ -1 }, T{ 0 }, T{ 0.25 }, T{ 1 }, T{ 2 } })
	{
		CAPTURE(x);
		const int32 sign = ((0 < x) - (x < 0));
		CHECK(Math::Sign(x) == sign);
		CHECK(Math::Normalize(x) == static_cast<T>(sign));
		CHECK(Math::Min(x, T{ 0 }) == std::min(x, T{ 0 }));
		CHECK(Math::Max(x, T{ 0 }) == std::max(x, T{ 0 }));
		CHECK(Math::Clamp(x, T{ -1 }, T{ 1 }) == std::clamp(x, T{ -1 }, T{ 1 }));
		CHECK(Math::Saturate(x) == std::clamp(x, T{ 0 }, T{ 1 }));
	}
}

TEMPLATE_TEST_CASE("Math::Smoothstep.scalar", "", float, double)
{
	using T = TestType;
	static_assert(Math::Smoothstep(T{ 2 }, T{ 2 }, T{ 2 }) == 0);
	static_assert(Math::Smoothstep(T{ 2 }, T{ 2 }, T{ 3 }) == 1);
	static_assert(Math::Smoothstep(T{ 0.25 }) == T{ 0.15625 });
	static_assert(Math::Smoothstep(T{ 2 }, T{ 6 }, T{ 5 }) == T{ 0.84375 });
	for (const T x : { T{ -1 }, T{ 0 }, T{ 0.25 }, T{ 0.5 }, T{ 1 }, T{ 2 } })
	{
		CAPTURE(x);
		const T t = std::clamp(x, T{ 0 }, T{ 1 });
		const T expected = (3 * t * t - 2 * t * t * t);
		CHECK(Math::Smoothstep(x) == expected);
		CHECK(Math::Smoothstep(T{ -2 }, T{ 2 }, (4 * x - 2)) == expected);
	}
}

TEMPLATE_TEST_CASE("Math::powers and logarithms", "", int32, float, double)
{
	using T = TestType;
	using Result = std::conditional_t<std::integral<T>, double, T>;
	constexpr double epsilon = (8 * std::numeric_limits<Result>::epsilon());
	static_assert(std::same_as<decltype(Math::Pow(T{}, T{})), Result>);
	static_assert(std::same_as<decltype(Math::Sqrt(T{})), Result>);
	static_assert(std::same_as<decltype(Math::Log(T{})), Result>);
	static_assert(noexcept(Math::Rsqrt(T{ 1 })));

	CHECK(Math::Pow(T{ -2 }, T{ 3 }) == Test::Approx(-8).epsilon(epsilon));
	CHECK(Math::Pow(T{ 2 }, T{ -3 }) == Test::Approx(0.125).epsilon(epsilon));
	CHECK(Math::Pow(T{ 9 }, 0.5) == Test::Approx(3).epsilon(epsilon));
	CHECK(Math::Sqrt(T{ 0 }) == 0);
	CHECK(Math::Sqrt(T{ 2 }) == Test::Approx(Math::Sqrt2).epsilon(epsilon));
	CHECK(Math::Rsqrt(T{ 2 }) == Test::Approx(Math::InvSqrt2).epsilon(epsilon));
	CHECK(Math::Exp(T{ 1 }) == Test::Approx(Math::E).epsilon(epsilon));
	CHECK(Math::Exp2(T{ -2 }) == Test::Approx(0.25).epsilon(epsilon));
	CHECK(Math::Log(T{ 2 }) == Test::Approx(Math::Ln2).epsilon(epsilon));
	CHECK(Math::Log2(T{ 8 }) == Test::Approx(3).epsilon(epsilon));
	CHECK(Math::Log10(T{ 100 }) == Test::Approx(2).epsilon(epsilon));
}

TEMPLATE_TEST_CASE("Math::angles and trigonometry", "", int32, float, double)
{
	using T = TestType;
	using Result = std::conditional_t<std::integral<T>, double, T>;
	constexpr double epsilon = (8 * std::numeric_limits<Result>::epsilon());
	static_assert(std::same_as<decltype(Math::ToRadians(T{})), Result>);
	static_assert(std::same_as<decltype(Math::ToDegrees(T{})), Result>);
	static_assert(std::same_as<decltype(Math::Atan2(T{}, T{})), Result>);
	static_assert(Math::ToRadians(T{ 0 }) == 0);

	CHECK(Math::ToRadians(T{ -90 }) == Test::Approx(-Math::HalfPi).epsilon(epsilon));
	CHECK(Math::ToDegrees(T{ 1 }) == Test::Approx(180 / Math::Pi).epsilon(epsilon));
	CHECK(Math::Acos(T{ -1 }) == Test::Approx(Math::Pi).epsilon(epsilon));
	CHECK(Math::Asin(T{ -1 }) == Test::Approx(-Math::HalfPi).epsilon(epsilon));
	CHECK(Math::Atan(T{ 1 }) == Test::Approx(Math::QuarterPi).epsilon(epsilon));
	CHECK(Math::Atan2(T{ 1 }, T{ -1 }) == Test::Approx(3 * Math::QuarterPi).epsilon(epsilon));
	CHECK(Math::Atan2(T{ -1 }, T{ 0 }) == Test::Approx(-Math::HalfPi).epsilon(epsilon));
	CHECK(Math::Atan2(T{}, -T{}) == 0);
	CHECK(Math::Cos(T{ -1 }) == Test::Approx(std::cos(-1.0)).epsilon(epsilon));
	CHECK(Math::Sin(T{ -1 }) == Test::Approx(std::sin(-1.0)).epsilon(epsilon));
	CHECK(Math::Tan(T{ -1 }) == Test::Approx(std::tan(-1.0)).epsilon(epsilon));
	CHECK(Math::Cosh(T{ -1 }) == Test::Approx(std::cosh(-1.0)).epsilon(epsilon));
	CHECK(Math::Sinh(T{ -1 }) == Test::Approx(std::sinh(-1.0)).epsilon(epsilon));
	CHECK(Math::Tanh(T{ -1 }) == Test::Approx(std::tanh(-1.0)).epsilon(epsilon));
}

TEST_CASE("Math::integer arithmetic and function objects")
{
	static_assert(Math::Sign(-4) == -1);
	static_assert(Math::Sign(0u) == 0);
	static_assert(Math::Sign(1u) == 1);
	static_assert(Math::Abs(int8{ -128 }) == 128);
	static_assert(Math::Square(-7) == 49);
	static_assert(Math::Square(uint32{ 65535 }) == 4'294'836'225u);
	static_assert(Math::GCD(0, 0) == 0);
	static_assert(Math::GCD(0, -12) == 12);
	static_assert(Math::GCD(-18, 24) == 6);
	static_assert(Math::LCM(-18, 24) == 72);
	static_assert(Math::LCM(0, 12) == 0);
	static_assert(std::same_as<decltype(Math::GCD(int32{}, int64{})), int64>);
	static_assert(std::same_as<decltype(Math::LCM(int32{}, int64{})), int64>);

	const Array<int32> values{ -3, 0, 4 };
	CHECK((values.map(Math::Square) == Array<int64>{ 9, 0, 16 }));
}

TEMPLATE_TEST_CASE("Math::Min Max Clamp.same integer type", "", int8, uint8, int16, uint16, int32, uint32, int64, uint64)
{
	using T = TestType;
	constexpr T lo = std::numeric_limits<T>::min();
	constexpr T hi = std::numeric_limits<T>::max();
	static_assert(std::same_as<decltype(Math::Min(lo, hi)), T>);
	static_assert(std::same_as<decltype(Math::Max(lo, hi)), T>);
	static_assert(std::same_as<decltype(Math::Clamp(lo, lo, hi)), T>);
	static_assert(Math::Min(hi, lo) == lo);
	static_assert(Math::Max(lo, hi) == hi);
	static_assert(Math::Clamp(lo, T{ 1 }, hi) == 1);
	static_assert(Math::Clamp(hi, lo, T{ 1 }) == 1);
	static_assert(Math::Clamp(T{ 1 }, lo, hi) == 1);
	CHECK(Math::Clamp(hi, lo, hi) == hi);
}

TEST_CASE("Math::integer selection requires one type")
{
	static_assert(not std::is_invocable_v<decltype(Math::Min), int32, uint32>);
	static_assert(not std::is_invocable_v<decltype(Math::Max), int32, int64>);
	static_assert(not std::is_invocable_v<decltype(Math::Clamp), int16, int32, int32>);
	static_assert(not std::is_invocable_v<decltype(Math::Min), bool, bool>);
	static_assert(not std::is_invocable_v<decltype(Math::Max), bool, bool>);
	static_assert(not std::is_invocable_v<decltype(Math::Clamp), bool, bool, bool>);
	constexpr uint64 value = ((uint64{ 1 } << 53) + 1);
	CHECK(Math::Max(value, uint64{ 0 }) == value);
}

TEST_CASE("Math::Square.integer boundaries")
{
	static_assert(std::same_as<decltype(Math::Square(HalfFloat{})), float>);
	CHECK(Math::Square(HalfFloat{ -1.5f }) == 2.25f);
	static_assert(Math::Square(int8{ -128 }) == 16'384);
	static_assert(Math::Square(uint8{ 255 }) == 65'025);
	static_assert(Math::Square(std::numeric_limits<int16>::min()) == 1'073'741'824);
	static_assert(std::same_as<decltype(Math::Square(uint16{})), uint32>);
	static_assert(Math::Square(uint16{ 65535 }) == 4'294'836'225u);
	static_assert(std::same_as<decltype(Math::Square(int32{})), int64>);
	static_assert(Math::Square(std::numeric_limits<int32>::min()) == (int64{ 1 } << 62));
	static_assert(Math::Square(std::numeric_limits<uint32>::max()) == 18'446'744'065'119'617'025ULL);
	static_assert(std::same_as<decltype(Math::Square(int64{})), uint64>);
	static_assert(Math::Square(int64{ -4'000'000'000 }) == 16'000'000'000'000'000'000ULL);
	static_assert(Math::Square(std::numeric_limits<int64>::min()) == 0);
	static_assert(Math::Square(std::numeric_limits<uint64>::max()) == 1);
	CHECK(Math::Square(BigInt{ std::numeric_limits<int64>::min() }) == (BigInt{ 1 } << 126));
}

TEST_CASE("Math::GCD and LCM.integer domains")
{
	const auto check = []<class F>(F)
	{
		static_assert(not std::is_invocable_v<F, bool, int32>);
		static_assert(not std::is_invocable_v<F, int32, bool>);
		static_assert(not std::is_invocable_v<F, bool, bool>);
		static_assert(not std::is_invocable_v<F, BigInt, bool>);
		static_assert(not std::is_invocable_v<F, bool, BigInt>);
		static_assert(not std::is_invocable_v<F, double, int32>);
		static_assert(not std::is_invocable_v<F, BigInt, double>);
		static_assert(std::is_nothrow_invocable_v<F, int32, int64>);
		static_assert(std::same_as<std::invoke_result_t<F, int32, BigInt>, BigInt>);
	};
	check(Math::GCD);
	check(Math::LCM);

	constexpr int32 min = std::numeric_limits<int32>::min();
	static_assert(Math::GCD(min, int64{ 0 }) == 2'147'483'648LL);
	static_assert(Math::LCM(min, int64{ 3 }) == 6'442'450'944LL);
	static_assert(Math::GCD(-6, 9u) == 3u);
	static_assert(Math::LCM(-6, 9u) == 18u);
	static_assert(Math::LCM(0, 0) == 0);

	const BigInt n{ std::numeric_limits<int64>::min() };
	CHECK(Math::GCD(n, 0) == -n);
	CHECK(Math::GCD(6, n) == 2);
	CHECK(Math::LCM(3, n) == (-3 * n));
	CHECK(Math::LCM(n, 0) == 0);
}

TEMPLATE_TEST_CASE("Math::Frexp and Ldexp.scalar", "", float, double, long double)
{
	using T = TestType;
	using Limits = std::numeric_limits<T>;
	static_assert(std::same_as<decltype(Math::Frexp(T{})), std::pair<T, int32>>);
	static_assert(std::same_as<decltype(Math::Frexp(T{}, std::declval<int32&>())), T>);
	static_assert(std::same_as<decltype(Math::Ldexp(T{}, 0)), T>);
	static_assert(not std::is_invocable_v<decltype(Math::Frexp), T, T&>);
	static_assert(not std::is_invocable_v<decltype(Math::Ldexp), T, T>);
	static_assert(not std::is_invocable_v<decltype(Math::Ldexp), T, int64>);
	static_assert(noexcept(Math::Frexp(T{})));
	static_assert(noexcept(Math::Ldexp(T{}, 0)));

	for (const T x : { T{ 0 }, T{ -0.0 }, T{ -8 }, T{ 0.375 }, Limits::min(), Limits::denorm_min(), Limits::max(), Limits::lowest() })
	{
		CAPTURE(x);
		const auto [m, e] = Math::Frexp(x);
		int32 exp = 7;
		CHECK(Math::Frexp(x, exp) == m);
		CHECK(exp == e);
		if (x == 0)
		{
			CHECK(m == 0);
			CHECK(e == 0);
		}
		else
		{
			CHECK(std::abs(m) >= T{ 0.5 });
			CHECK(std::abs(m) < T{ 1 });
		}
		CHECK(std::signbit(m) == std::signbit(x));
		CHECK(Math::Ldexp(m, e) == x);
	}

	CHECK(Math::Ldexp(T{ 0.5 }, Limits::max_exponent) == std::ldexp(T{ 1 }, Limits::max_exponent - 1));
	CHECK(Math::Ldexp(T{ 0 }, Limits::max_exponent) == 0);
}

TEST_CASE("Math::Frexp and Ldexp.integer and multiprecision")
{
	static_assert(std::same_as<decltype(Math::Frexp(-8)), std::pair<double, int32>>);
	static_assert(std::same_as<decltype(Math::Frexp(true)), std::pair<double, int32>>);
	static_assert(std::same_as<decltype(Math::Ldexp(false, 1)), double>);
	static_assert(std::same_as<decltype(Math::Ldexp(3, -1)), double>);
	static_assert(std::same_as<decltype(Math::Frexp(BigFloat{})), std::pair<BigFloat, int32>>);
	static_assert(not std::is_invocable_v<decltype(Math::Ldexp), BigFloat, double>);
	static_assert(not std::is_invocable_v<decltype(Math::Ldexp), BigFloat, BigFloat>);
	int32 e = 0;
	CHECK(Math::Frexp(-8, e) == -0.5);
	CHECK(e == 4);
	CHECK(Math::Ldexp(3, -1) == 1.5);

	const BigFloat x{ "-1e1000" };
	const auto [m, exp] = Math::Frexp(x);
	CHECK(m <= -0.5);
	CHECK(m > -1);
	CHECK(Math::Frexp(x, e) == m);
	CHECK(e == exp);
	CHECK((Math::Ldexp(m, e) / x - 1).abs() < BigFloat{ "1e-90" });
	// The odd exponent crosses the backend's internal split point.
	const BigFloat ten{ 10 };
	const BigFloat scaled = Math::Ldexp(ten, -33'554'433);
	CHECK((Math::Ldexp(ten, -33'554'432) / scaled - 2).abs() < BigFloat{ "1e-90" });
	CHECK((Math::Ldexp(scaled, 33'554'433) - ten).abs() < BigFloat{ "1e-90" });

	CHECK(Math::Frexp(BigFloat{ 0 }, e) == 0);
	CHECK(e == 0);
}

TEMPLATE_TEST_CASE("Math::Frexp and Ldexp.components", "", Float2, Vec2, Float3, Vec3, Float4, Vec4)
{
	using V = TestType;
	using T = typename V::value_type;
	using Exponents = std::array<int32, V::Dimension>;
	static_assert(std::same_as<decltype(Math::Frexp(V{})), std::pair<V, Exponents>>);
	static_assert(not std::is_invocable_v<decltype(Math::Ldexp), V, V>);

	constexpr auto max = std::numeric_limits<T>::max();
	constexpr V v = []()
	{
		if constexpr (V::Dimension == 2) { return V{ max, -3 }; }
		else if constexpr (V::Dimension == 3) { return V{ max, -3, 0 }; }
		else { return V{ max, -3, 0, 0.125 }; }
	}();

	const auto [m, e] = Math::Frexp(v);
	Exponents output{};
	CHECK(Math::Frexp(v, output) == m);
	CHECK(output == e);
	for (size_t i = 0; i < V::Dimension; ++i)
	{
		int32 expected = 0;
		CHECK(m.elem(i) == std::frexp(v.elem(i), &expected));
		CHECK(e[i] == expected);
	}
	CHECK(Math::Ldexp(m, e) == v);
}

TEST_CASE("Math::Pow.multiprecision exponent selection")
{
	const BigInt base{ 4 };
	static_assert(std::same_as<decltype(Math::Pow(base, 3)), BigInt>);
	static_assert(std::same_as<decltype(Math::Pow(base, 0.5)), BigFloat>);
	static_assert(std::same_as<decltype(Math::Pow(base, 0.5f)), BigFloat>);
	static_assert(std::same_as<decltype(Math::Pow(base, BigInt{ 3 })), BigInt>);
	CHECK(Math::Pow(base, 0) == 1);
	CHECK(Math::Pow(base, BigInt{ 3 }) == 64);
	CHECK(Math::Pow(base, 3u) == 64);
	CHECK(Math::Pow(base, int64{ 80 }) == (BigInt{ 1 } << 160));
	CHECK(Math::Pow(base, 0.5).asDouble() == Test::Approx(2));
	CHECK(Math::Pow(base, -0.5f).asDouble() == Test::Approx(0.5));
	CHECK(Math::Pow(BigFloat{ 2 }, BigFloat{ -3 }).asDouble() == Test::Approx(0.125));

	// Keep the result small even if an invalid exponent is inadvertently converted to uint32.
	const BigInt one{ 1 };
	CHECK_THROWS_AS(Math::Pow(one, -1), Error);
	CHECK_THROWS_AS(Math::Pow(one, BigInt{ -1 }), Error);
	CHECK_THROWS_AS(Math::Pow(one, (one << 64)), Error);
	CHECK_THROWS_AS(Math::Pow(one, (uint64{ 1 } << 32)), Error);
	CHECK(Math::Pow(one, std::numeric_limits<uint32>::max()) == 1);
}

TEMPLATE_TEST_CASE("Math::Min Max Clamp.multiprecision lifetimes", "", BigInt, BigFloat)
{
	using T = TestType;
	T a{ -2 };
	const T b{ 3 }, c{ 6 };
	static_assert(std::same_as<decltype(Math::Min(a, b)), const T&>);
	static_assert(std::same_as<decltype(Math::Max(b, c)), const T&>);
	static_assert(std::same_as<decltype(Math::Clamp(a, b, c)), const T&>);
	CHECK(&Math::Min(b, a) == &a);
	CHECK(&Math::Max(a, b) == &b);
	CHECK(&Math::Clamp(a, b, c) == &b);
	CHECK(&Math::Clamp(b, a, c) == &b);
	CHECK(&Math::Clamp(c, a, b) == &b);

	static_assert(std::same_as<decltype(Math::Min(T{}, b)), T>);
	static_assert(std::same_as<decltype(Math::Max(a, T{})), T>);
	static_assert(std::same_as<decltype(Math::Clamp(T{}, b, c)), T>);
	static_assert(std::same_as<decltype(Math::Clamp(a, T{}, c)), T>);
	static_assert(std::same_as<decltype(Math::Clamp(a, b, T{})), T>);
	static_assert(std::same_as<decltype(Math::Min(0, b)), T>);
	static_assert(std::same_as<decltype(Math::Max(a, 0)), T>);
	static_assert(std::same_as<decltype(Math::Clamp(a, 0, 10)), T>);
	const auto& small = Math::Min(T{ -4 }, b);
	const auto& large = Math::Max(a, 0);
	const auto& limited = Math::Clamp(c, 0, T{ 5 });
	CHECK(small == -4);
	CHECK(large == 0);
	CHECK(limited == 5);
	CHECK(Math::Clamp(1u, -2, b) == 1);
	CHECK(Math::Max(a, T{ -5 }) == a);
	const T equal{ 3 };
	CHECK(&Math::Min(b, equal) == &b);
	CHECK(&Math::Max(b, equal) == &b);
	CHECK(&Math::Clamp(equal, b, c) == &equal);
}

TEST_CASE("Math::Min Max Clamp.mixed precision")
{
	const BigInt integer{ 2 };
	const BigFloat fraction{ 2.5 };
	static_assert(std::same_as<decltype(Math::Max(integer, fraction)), BigFloat>);
	static_assert(std::same_as<decltype(Math::Min(fraction, integer)), BigFloat>);
	static_assert(std::same_as<decltype(Math::Clamp(integer, 0, fraction)), BigFloat>);
	CHECK(Math::Max(integer, 2.5) == fraction);
	CHECK(Math::Min(fraction, integer) == 2);
	CHECK(Math::Clamp(BigInt{ 5 }, BigFloat{ 0.5 }, 2.5) == fraction);
}

TEST_CASE("Math::Wrap.integers")
{
	static_assert(std::same_as<decltype(Math::Wrap(int8{}, int8{ 3 })), int8>);
	static_assert(not std::is_invocable_v<decltype(Math::Wrap), int32, uint32>);
	static_assert(not std::is_invocable_v<decltype(Math::Wrap), float, double>);
	static_assert(not std::is_invocable_v<decltype(Math::Wrap), bool, bool>);
	static_assert(Math::Wrap(-1, 5) == 4);
	static_assert(Math::Wrap(-10, 5) == 0);
	static_assert(Math::Wrap(int8{ -128 }, int8{ 3 }) == 1);
	static_assert(Math::Wrap(std::numeric_limits<int64>::min(), int64{ 3 }) == 1);
	static_assert(Math::Wrap(std::numeric_limits<uint64>::max(), uint64{ 2 }) == 1);
	CHECK(Math::Wrap((int64{ 1 } << 53) + 1, int64{ 2 }) == 1);
}

TEMPLATE_TEST_CASE("Math::Wrap.half-open intervals", "", float, double, long double)
{
	using T = TestType;
	constexpr T period{ 3.5 };
	static_assert(std::same_as<decltype(Math::Wrap(T{}, period)), T>);
	static_assert(noexcept(Math::Wrap(T{}, period)));
	CHECK(Math::Wrap(T{ -0.25 }, period) == T{ 3.25 });
	CHECK(Math::Wrap(T{ 7.5 }, period) == T{ 0.5 });
	CHECK(Math::Wrap(-2 * period, period) == 0);
	CHECK(Math::Wrap(period, period) == 0);
	CHECK(Math::Wrap(-std::numeric_limits<T>::epsilon() / 2, period) == 0);
	for (const T x : { T{ 0 }, T{ 0.25 }, std::nextafter(period, T{ 0 }) })
	{
		CHECK(Math::Wrap(x, period) == x);
	}
}

TEMPLATE_TEST_CASE("Math::ClampAngle.turn boundaries", "", float, double)
{
	using T = TestType;
	constexpr T pi = Math::Pi_v<T>;
	constexpr T turn = Math::TwoPi_v<T>;
	const auto clamp = [](T x) { return Math::ClampAngle(x, T{ -1 }, T{ 1 }); };
	CHECK(clamp(std::nextafter(pi, T{ 0 })) == 1);
	CHECK(clamp(pi) == (turn - 1));
	CHECK(clamp(std::nextafter(pi, turn)) == (turn - 1));
	CHECK(clamp(std::nextafter(-pi, T{ 0 })) == -1);
	CHECK(clamp(-pi) == -1);
	CHECK(clamp(std::nextafter(-pi, -turn)) == (1 - turn));

	for (const T n : { T{ 1 }, T{ 2 }, T{ 3 }, T{ 4 } })
	{
		// Round each turn offset before adding pi. A fused multiply-add can move the boundary by one ULP.
		const T offset = (n * turn);
		const T nextOffset = ((n + 1) * turn);
		const T boundary = (pi + offset);
		const T before = std::nextafter(boundary, T{ 0 });
		const T after = std::nextafter(boundary, boundary + 1);
		CAPTURE(n);
		CHECK(clamp(before) == (offset + 1));
		CHECK(clamp(boundary) == (nextOffset - 1));
		CHECK(clamp(after) == (nextOffset - 1));
		CHECK(clamp(-before) == (-offset - 1));
		CHECK(clamp(-boundary) == (-offset - 1));
		CHECK(clamp(-after) == (1 - nextOffset));
	}

	// The two rounded endpoints can be less than a full turn apart.
	for (const T center : { T{ -20 }, T{ -1.25 }, T{ 2.5 }, T{ 20 } })
	{
		const T lo = (center - 1), hi = (center + 1);
		const T start = (center - pi), end = (center + pi);
		CAPTURE(center);
		CHECK(Math::ClampAngle(std::nextafter(start, start - 1), lo, hi) == (hi - turn));
		CHECK(Math::ClampAngle(start, lo, hi) == lo);
		CHECK(Math::ClampAngle(std::nextafter(end, center), lo, hi) == hi);
		CHECK(Math::ClampAngle(end, lo, hi) == (lo + turn));
	}
}

TEMPLATE_TEST_CASE("Math::SinCos", "", int32, float, double, long double)
{
	using T = TestType;
	using Float = std::conditional_t<Concept::Integral<T>, double, T>;
	using R = SinCosResult<Float>;
	static_assert(std::same_as<decltype(Math::SinCos(T{})), R>);
	static_assert(noexcept(Math::SinCos(T{})));
	static_assert(std::is_aggregate_v<R>);
	static_assert(not std::is_convertible_v<R, std::pair<Float, Float>>);
	static_assert(R{ 0, 1 } == R{ 0, 1 });
	static_assert(R{ 0, 1 } != R{ 1, 1 });
	static_assert(R{ 0, 1 } != R{ 0, -1 });

	for (const T angle : { T{ -2 }, T{ 0 }, T{ 1 }, T{ 5 } })
	{
		const auto result = Math::SinCos(angle);
		const auto [s, c] = result;
		CHECK(result.sin == s);
		CHECK(result.cos == c);
		CHECK(s == std::sin(angle));
		CHECK(c == std::cos(angle));
	}
}

TEMPLATE_TEST_CASE("FastMath::SinCos", "", float, double)
{
	using T = TestType;
	static_assert(std::same_as<decltype(FastMath::SinCos(T{})), SinCosResult<float>>);
	static_assert(noexcept(FastMath::SinCos(T{})));
	static_assert(FastMath::SinCos(T{}) == SinCosResult<float>{ 0.0f, 1.0f });

	for (const T angle : { T{ -2 }, T{ 0 }, T{ 1 }, T{ 5 } })
	{
		const auto [s, c] = FastMath::SinCos(angle);
		CHECK(std::abs(s - std::sin(angle)) <= 1e-6);
		CHECK(std::abs(c - std::cos(angle)) <= 1e-6);
	}

	// Converting to float before reducing the angle would lose the quarter radian.
	constexpr double turns = (Math::TwoPi * (1 << 20));
	static_assert(FastMath::SinCos(turns + 0.25) == FastMath::SinCos(0.25));
}

TEMPLATE_TEST_CASE("Math::NormalizeAngle.half-open intervals", "", float, double)
{
	using T = TestType;
	constexpr T pi = Math::Pi_v<T>;
	constexpr T turn = Math::TwoPi_v<T>;
	constexpr T small = std::numeric_limits<T>::epsilon();
	static_assert(std::same_as<decltype(Math::NormalizeAngle(T{})), T>);
	static_assert(std::same_as<decltype(Math::NormalizeAngle(1)), double>);
	static_assert(noexcept(Math::NormalizeAngle(T{}, T{})));
	CHECK(Math::NormalizeAngle(0) == 0.0);
	CHECK(Math::NormalizeAngle(turn) == 0);
	CHECK(Math::NormalizeAngle(4 * turn) == 0);
	CHECK(Math::NormalizeAngle(-turn) == 0);
	CHECK(Math::NormalizeAngle(-small) == 0);
	CHECK(Math::NormalizeAngle(-small, T{ 0 }) == -small);
	CHECK(Math::NormalizeAngle(pi, T{ 0 }) == -pi);
	CHECK(Math::NormalizeAngle(-pi, T{ 0 }) == -pi);
	CHECK(Math::NormalizeAngle(turn + T{ 1 }) == Test::Approx(1).epsilon(4 * small));
	CHECK(Math::NormalizeAngle(-T{ 1 }) == (turn - T{ 1 }));

	for (const T center : { T{ 0 }, pi, T{ -1.25 }, T{ 2.5 }, T{ 20 } })
	{
		const T lo = (center - pi);
		const T hi = (center + pi);
		CHECK(Math::NormalizeAngle(hi, center) == lo);
		for (const T x : { lo, std::nextafter(lo, hi), center, std::nextafter(hi, lo) })
		{
			CHECK(Math::NormalizeAngle(x, center) == x);
		}
		for (const T x : { std::nextafter(lo, lo - 1), std::nextafter(hi, hi + 1),
			std::nextafter(lo - turn, lo), center - 4 * turn, center + 5 * turn })
		{
			CAPTURE(x, center);
			const T result = Math::NormalizeAngle(x, center);
			CHECK(lo <= result);
			CHECK(result < hi);
			CHECK(Math::NormalizeAngle(result, center) == result);
			CHECK(std::abs(std::remainder(result - x, turn)) <= (64 * small));
		}
	}
}

TEMPLATE_TEST_CASE("Math::vector_components", "", Float2, Vec2, Float3, Vec3, Float4, Vec4)
{
	using V = TestType;
	using F = typename V::value_type;
	constexpr auto make = [](const double x, const double y, [[maybe_unused]] const double z, [[maybe_unused]] const double w)
	{
		if constexpr (V::Dimension == 2) { return V{ x, y }; }
		else if constexpr (V::Dimension == 3) { return V{ x, y, z }; }
		else { return V{ x, y, z, w }; }
	};

	constexpr V a = make(-2.25, 1.5, -3.875, 4.375);
	constexpr V b = make(2, 0.625, 1.25, 3.75);
	constexpr V lo = make(-3, -1, -2, -3.75);
	constexpr V hi = make(0, 1, 3, 9.25);
	constexpr V t = make(-0.875, 0.375, 0.75, -0.125);

	static_assert(Math::Smoothstep(t) == make(0, 0.31640625, 0.84375, 0));
	static_assert(Math::Smoothstep(V::Zero(), V::One(), t) == Math::Smoothstep(t));
	static_assert(Math::Sign(make(-3, 0, 5, -7)) == make(-1, 0, 1, -1));
	static_assert(Math::Abs(a) == make(2.25, 1.5, 3.875, 4.375));
	static_assert(Math::AbsDiff(a, b) == make(4.25, 0.875, 5.125, 0.625));
	static_assert(Math::Square(b) == make(4, 0.390625, 1.5625, 14.0625));
	static_assert(Math::Min(a, b) == make(-2.25, 0.625, -3.875, 3.75));
	static_assert(Math::Max(a, b) == make(2, 1.5, 1.25, 4.375));
	static_assert(Math::Clamp(a, F{ -1 }, F{ 2 }) == make(-1, 1.5, -1, 2));
	static_assert(Math::Clamp(a, lo, hi) == make(-2.25, 1, -2, 4.375));
	static_assert(Math::Saturate(make(-2, 0.375, 0.75, 1.25)) == make(0, 0.375, 0.75, 1));

	CHECK(Math::Fmod(a, b) == make(-0.25, 0.25, -0.125, 0.625));
	CHECK(Math::Fraction(a) == make(0.75, 0.5, 0.125, 0.375));
	V integral = V::Zero();
	CHECK(Math::Modf(a, integral) == make(-0.25, 0.5, -0.875, 0.375));
	CHECK(integral == make(-2, 1, -3, 4));
	CHECK(Math::Trunc(a) == integral);
	CHECK(Math::Round(a) == make(-2, 2, -4, 4));
	CHECK(Math::Ceil(a) == make(-2, 2, -3, 5));
	CHECK(Math::Floor(a) == make(-3, 1, -4, 4));
	CHECK(Math::Smoothstep(t) == make(0, 0.31640625, 0.84375, 0));
	CHECK(Math::Smoothstep(lo, hi, a) == make(0.15625, 1, 0, 0.68359375));
	CHECK(Math::Atan2(V::Zero(), V::Zero()) == V::Zero());
	CHECK(Math::Normalize(V::Zero()) == V::Zero());

	static_assert(std::same_as<decltype(Math::Pow(a, 2)), V>);
	CHECK(Math::Pow(b, 2) == Math::Square(b));
	static_assert(std::same_as<decltype(Math::Normalize(a)), V>);
	static_assert(noexcept(Math::Modf(a, integral)));
	const auto approx = [](const double expected)
	{
		return Test::Approx(expected).epsilon(8 * std::numeric_limits<F>::epsilon());
	};
	const V direction = Math::Normalize(a);
	CHECK(direction.length() == approx(1));
	for (size_t i = 0; i < V::Dimension; ++i)
	{
		CAPTURE(i);
		const double x = a.elem(i);
		const double y = b.elem(i);
		const double u = t.elem(i);
		CHECK(direction.elem(i) == approx(x / a.length()));
		CHECK(Math::ToRadians(a).elem(i) == approx(x * Math::Pi / 180));
		CHECK(Math::ToDegrees(a).elem(i) == approx(x * 180 / Math::Pi));
		CHECK(Math::Log(b).elem(i) == approx(std::log(y)));
		CHECK(Math::Log2(b).elem(i) == approx(std::log2(y)));
		CHECK(Math::Log10(b).elem(i) == approx(std::log10(y)));
		CHECK(Math::Pow(b, F{ 1.5 }).elem(i) == approx(std::pow(y, 1.5)));
		CHECK(Math::Exp(a).elem(i) == approx(std::exp(x)));
		CHECK(Math::Exp2(a).elem(i) == approx(std::exp2(x)));
		CHECK(Math::Sqrt(b).elem(i) == approx(std::sqrt(y)));
		CHECK(Math::Rsqrt(b).elem(i) == approx(1 / std::sqrt(y)));
		CHECK(Math::Acos(t).elem(i) == approx(std::acos(u)));
		CHECK(Math::Asin(t).elem(i) == approx(std::asin(u)));
		CHECK(Math::Atan(t).elem(i) == approx(std::atan(u)));
		CHECK(Math::Atan2(a, lo).elem(i) == approx(std::atan2(x, lo.elem(i))));
		CHECK(Math::Cos(t).elem(i) == approx(std::cos(u)));
		CHECK(Math::Cosh(t).elem(i) == approx(std::cosh(u)));
		CHECK(Math::Sin(t).elem(i) == approx(std::sin(u)));
		CHECK(Math::Sinh(t).elem(i) == approx(std::sinh(u)));
		CHECK(Math::Tan(t).elem(i) == approx(std::tan(u)));
		CHECK(Math::Tanh(t).elem(i) == approx(std::tanh(u)));
	}
}

namespace
{
	template <class A, class B>
	void CheckMathVectorProducts()
	{
		using Result = std::common_type_t<A, B>;
		constexpr Vector2D<A> a2{ 2, -3 };
		constexpr Vector2D<B> b2{ -4, 1 };
		constexpr Vector3D<A> a3{ 2, -3, 5 };
		constexpr Vector3D<B> b3{ -4, 1, 6 };
		constexpr Vector4D<A> a4{ 2, -3, 5, -7 };
		constexpr Vector4D<B> b4{ -4, 1, 6, 2 };

		static_assert(std::same_as<decltype(Math::Dot(a2, b2)), Result>);
		static_assert(std::same_as<decltype(Math::Dot(a3, b3)), Result>);
		static_assert(std::same_as<decltype(Math::Dot(a4, b4)), Result>);
		static_assert(std::same_as<decltype(Math::Cross(a2, b2)), Result>);
		static_assert(std::same_as<decltype(Math::Cross(a3, b3)), Vector3D<Result>>);
		static_assert(Math::Dot(a2, b2) == -11);
		static_assert(Math::Dot(a3, b3) == 19);
		static_assert(Math::Dot(a4, b4) == 5);
		static_assert(Math::Cross(a2, b2) == -10);
		static_assert(Math::Cross(a3, b3) == Vector3D<Result>{ -23, -32, -10 });
	}
}

TEST_CASE("Math::Dot and Cross")
{
	CheckMathVectorProducts<float, float>();
	CheckMathVectorProducts<float, double>();
	CheckMathVectorProducts<double, float>();
	CheckMathVectorProducts<double, double>();

	// Narrowing the double operand before the products would lose the residual.
	constexpr Vec2 v{ 1 + 0x1p-40, 1 };
	CHECK(Math::Dot(Float2{ 1, -1 }, v) == 0x1p-40);
	CHECK(Math::Cross(v, Float2{ 1, 1 }) == 0x1p-40);
}

TEST_CASE("Math::Point")
{
	constexpr Point a{ -7, 12 }, b{ 3, -2 };
	static_assert(Math::Min(a, b) == Point{ -7, -2 });
	static_assert(Math::Max(a, b) == Point{ 3, 12 });
	static_assert(Math::Clamp(a, -1, 5) == Point{ -1, 5 });
	static_assert(Math::Clamp(a, Point{ -4, 2 }, Point{ 5, 8 }) == Point{ -4, 8 });
	static_assert(std::same_as<decltype(Math::Normalize(a)), Vec2>);
	CHECK(Math::Normalize(Point{ 0, 0 }) == Vec2::Zero());
	const Vec2 direction = Math::Normalize(Point{ 3, -4 });
	CHECK(direction.x == Test::Approx(0.6));
	CHECK(direction.y == Test::Approx(-0.8));
}

TEST_CASE("Math::multiprecision.sign_and_magnitude")
{
	static_assert(std::same_as<decltype(Math::Normalize(BigInt{})), BigFloat>);
	static_assert(std::same_as<decltype(Math::Normalize(BigFloat{})), BigFloat>);
	for (const int32 sign : { -1, 0, 1 })
	{
		const BigInt integer = (BigInt{ 1 } << 128) * sign;
		const BigFloat fraction = BigFloat{ "1e-1000" } * sign;
		CHECK(Math::Sign(integer) == sign);
		CHECK(Math::Sign(fraction) == sign);
		CHECK(Math::Normalize(integer) == sign);
		CHECK(Math::Normalize(fraction) == sign);
	}

	const BigInt n = (BigInt{ 1 } << 128);
	CHECK(Math::Abs(-n) == n);
	CHECK(Math::AbsDiff(-n, n) == (2 * n));
	CHECK(Math::Square(-n) == (BigInt{ 1 } << 256));
	CHECK(Math::GCD(-6 * n, 15 * n) == (3 * n));
	CHECK(Math::LCM(-6 * n, 15 * n) == (30 * n));
	CHECK(Math::GCD(n, BigInt{ 0 }) == n);
	CHECK(Math::LCM(n, BigInt{ 0 }) == 0);

	const BigFloat x{ -1.25 };
	CHECK(Math::Abs(x) == 1.25);
	CHECK(Math::AbsDiff(x, BigFloat{ 1.5 }) == 2.75);
	CHECK(Math::Square(x) == 1.5625);
}

TEST_CASE("Math::multiprecision.fractions_and_ranges")
{
	const BigFloat x{ -2.75 };
	BigFloat integer;
	CHECK(Math::Modf(x, integer) == -0.75);
	CHECK(integer == -2);
	CHECK(Math::Fraction(x) == 0.25);
	for (const int32 divisor : { -2, 2 })
	{
		CHECK(Math::Fmod(x, BigFloat{ divisor }) == -0.75);
		CHECK(Math::Fmod(-x, BigFloat{ divisor }) == 0.75);
		CHECK(Math::Fmod(BigFloat{ -0.75 }, BigFloat{ divisor }) == -0.75);
		CHECK(Math::Fmod(BigFloat{ -4 }, BigFloat{ divisor }) == 0);
	}
	CHECK(Math::Ceil(x) == -2);
	CHECK(Math::Floor(x) == -3);
	CHECK(Math::Trunc(x) == -2);
	CHECK(Math::Round(BigFloat{ -2.5 }) == -3);
	CHECK(Math::Round(BigFloat{ 2.5 }) == 3);

	const BigFloat lo{ 2 }, hi{ 6 };
	CHECK(Math::Saturate(x) == 0);
	CHECK(Math::Saturate(BigFloat{ 0.25 }) == 0.25);
	CHECK(Math::Saturate(hi) == 1);
	CHECK(Math::Smoothstep(x) == 0);
	CHECK(Math::Smoothstep(BigFloat{ 0.25 }) == 0.15625);
	CHECK(Math::Smoothstep(hi) == 1);
	CHECK(Math::Smoothstep(lo, hi, lo) == 0);
	CHECK(Math::Smoothstep(lo, hi, BigFloat{ 3 }).asDouble() == Test::Approx(0.15625).epsilon(1e-14));
	CHECK(Math::Smoothstep(lo, hi, hi) == 1);
}

TEST_CASE("Math::multiprecision.degree_radian_precision")
{
	const BigFloat pi{ "3.141592653589793238462643383279502884197169399375105820974944592307816406286208998628034825342117068" };
	const BigFloat tolerance{ "1e-90" };
	CHECK((Math::ToRadians(BigInt{ -180 }) + pi).abs() < tolerance);
	CHECK((Math::ToDegrees(BigInt{ 1 }) * pi - 180).abs() < tolerance);
	CHECK((Math::ToDegrees(pi) - 180).abs() < tolerance);

	// Scale back before comparing so that losing the tiny input cannot pass the tolerance.
	const BigFloat tiny{ "1e-1000" };
	const BigFloat radians = Math::ToRadians(tiny);
	CHECK((radians * 180 / tiny - pi).abs() < tolerance);
	CHECK((Math::ToDegrees(radians) / tiny - 1).abs() < tolerance);
}

TEST_CASE("Math::multiprecision.transcendentals")
{
	const auto approx = [](double expected) { return Test::Approx(expected).epsilon(1e-14); };
	CHECK(Math::Log(BigFloat{ 2 }).asDouble() == approx(Math::Ln2));
	CHECK(Math::Log2(BigFloat{ 0.125 }).asDouble() == approx(-3));
	CHECK(Math::Log10(BigFloat{ "1e1000" }).asDouble() == approx(1000));

	const auto check = [&]<class T>(const T& x)
	{
		const double d = static_cast<double>(x);
		CHECK(Math::Exp(x).asDouble() == approx(std::exp(d)));
		CHECK(Math::Exp2(x).asDouble() == approx(std::exp2(d)));
		CHECK(Math::Sqrt(T{ 4 }).asDouble() == approx(2));
		CHECK(Math::Rsqrt(T{ 4 }).asDouble() == approx(0.5));
		CHECK(Math::Acos(x).asDouble() == approx(std::acos(d)));
		CHECK(Math::Asin(x).asDouble() == approx(std::asin(d)));
		CHECK(Math::Atan(x).asDouble() == approx(std::atan(d)));
		CHECK(Math::Atan2(x, T{ -2 }).asDouble() == approx(std::atan2(d, -2.0)));
		CHECK(Math::Atan2(T{ 0 }, T{ 0 }) == 0);
		CHECK(Math::Cos(x).asDouble() == approx(std::cos(d)));
		CHECK(Math::Cosh(x).asDouble() == approx(std::cosh(d)));
		CHECK(Math::Sin(x).asDouble() == approx(std::sin(d)));
		CHECK(Math::Sinh(x).asDouble() == approx(std::sinh(d)));
		CHECK(Math::Tan(x).asDouble() == approx(std::tan(d)));
		CHECK(Math::Tanh(x).asDouble() == approx(std::tanh(d)));
	};
	check(BigInt{ -1 });
	check(BigFloat{ -0.25 });
}
