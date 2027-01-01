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

namespace
{
	struct ConstLerpValue
	{
		double value;

		[[nodiscard]]
		constexpr ConstLerpValue lerp(const ConstLerpValue& other, const double f) const noexcept
		{
			return{ Math::Lerp(value, other.value, f) };
		}
	};

	struct MutableOnlyLerpValue
	{
		[[nodiscard]]
		MutableOnlyLerpValue lerp(const MutableOnlyLerpValue&, double)
		{
			return{};
		}
	};

	struct ThrowingLerpValue
	{
		[[nodiscard]]
		ThrowingLerpValue lerp(const ThrowingLerpValue&, double) const
		{
			return{};
		}
	};

	static_assert(HasLerp<ConstLerpValue>);
	static_assert(not HasLerp<MutableOnlyLerpValue>);
	static_assert(not HasLerp<ThrowingLerpValue>);
	static_assert(noexcept(Math::Lerp(ConstLerpValue{}, ConstLerpValue{}, 0.5)));
	static_assert(noexcept(Math::Map(0.5, 0.0, 1.0, ConstLerpValue{}, ConstLerpValue{})));
}

TEST_CASE("Math::Lerp")
{
	CHECK(Math::Lerp(0.0, 10.0, 0.25) == 2.5);
	CHECK(Math::Lerp(10.0, 0.0, 0.25) == 7.5);
	CHECK(Math::Lerp(uint32{ 10 }, uint32{ 0 }, 0.5) == 5.0);

	const ConstLerpValue result = Math::Lerp(ConstLerpValue{ 2.0 }, ConstLerpValue{ 6.0 }, 0.25);
	CHECK(result.value == 3.0);
}

TEST_CASE("Math::InvLerp")
{
	CHECK(Math::InvLerp(0.0, 10.0, 2.5) == 0.25);
	CHECK(Math::InvLerp(10.0, 0.0, 2.5) == 0.75);
	CHECK(Math::InvLerp(0.0, 10.0, 15.0) == 1.5);
}

TEST_CASE("Math::DeltaAngle")
{
	static_assert(std::same_as<decltype(Math::DeltaAngle(0.0f, 1.0f)), float>);
	static_assert(std::same_as<decltype(Math::DeltaAngle(0, 1)), double>);
	CHECK(Math::DeltaAngle(350_deg, 10_deg) == Test::Approx(20_deg));
	CHECK(Math::DeltaAngle(10_deg, 350_deg) == Test::Approx(-20_deg));
	CHECK(Math::DeltaAngle(0.0, Math::Pi) == -Math::Pi);
	CHECK(Math::DeltaAngle(Math::Pi, 0.0) == Math::Pi);
	CHECK(Math::DeltaAngle(Math::TwoPi, -Math::TwoPi) == 0.0);
	CHECK(Math::DeltaAngle(2u, 1u) == -1.0);
	CHECK(Math::DeltaAngle(0.0f, Math::PiF) == -Math::PiF);
}

TEST_CASE("Math::LerpAngle")
{
	CHECK(Math::LerpAngle(0.0, Math::Pi, 0.5) == Test::Approx(-Math::HalfPi));
	CHECK(Math::LerpAngle(uint32{ 10 }, uint32{ 0 }, 0.5)
		== Test::Approx(Math::LerpAngle(10.0, 0.0, 0.5)));
}

TEST_CASE("Math::Eerp")
{
	CHECK(Math::Eerp(2.0, 8.0, 0.0) == 2.0);
	CHECK(Math::Eerp(2.0, 8.0, 0.5) == Test::Approx(4.0));
	CHECK(Math::Eerp(2.0, 8.0, 1.0) == 8.0);
	CHECK(Math::Eerp(-2, -8, 0.5) == Test::Approx(-4.0));
}

TEST_CASE("Math::Map")
{
	CHECK(Math::Map(2.5, 0.0, 10.0, 0.0, 100.0) == 25.0);
	CHECK(Math::Map(15.0, 0.0, 10.0, 0.0, 100.0) == 150.0);
	CHECK(Math::Map(0.5, 0.0, 1.0, uint32{ 10 }, uint32{ 0 }) == 5.0);

	const ConstLerpValue result = Math::Map(0.25, 0.0, 1.0, ConstLerpValue{ 2.0 }, ConstLerpValue{ 6.0 });
	CHECK(result.value == 3.0);
}

TEST_CASE("Math::MoveTowards")
{
	CHECK(Math::MoveTowards(0.0, 10.0, 2.0) == 2.0);
	CHECK(Math::MoveTowards(9.0, 10.0, 2.0) == 10.0);
	CHECK(Math::MoveTowards(1.0, 2.0, 0.0) == 1.0);
	CHECK(Math::MoveTowards(1.0, 2.0, -1.0) == 1.0);
	CHECK(Math::MoveTowards(1.0, 1.0, -1.0) == 1.0);

	CHECK(Math::MoveTowards(Vec2{ 0.0, 0.0 }, Vec2{ 3.0, 4.0 }, 2.5) == Vec2{ 1.5, 2.0 });
	CHECK(Math::MoveTowards(Vec2{ 1.0, 1.0 }, Vec2{ 2.0, 2.0 }, -1.0) == Vec2{ 1.0, 1.0 });
	CHECK(Math::MoveTowards(Vec2{ 1.0, 1.0 }, Vec2{ 1.0, 1.0 }, -1.0) == Vec2{ 1.0, 1.0 });
	CHECK(Math::MoveTowards(ColorF{ 0.1, 0.2, 0.3, 0.4 }, ColorF{ 0.5, 0.6, 0.7, 0.8 }, -1.0)
		== ColorF{ 0.1, 0.2, 0.3, 0.4 });
	CHECK(Math::MoveTowards(HSV{ 120.0, 0.5, 0.75, 0.25 }, HSV{ 240.0, 0.25, 0.5, 0.75 }, -1.0)
		== HSV{ 120.0, 0.5, 0.75, 0.25 });
}

TEST_CASE("Math::Damp")
{
	CHECK(Math::Damp(0.0, 1.0, 1.0, 0.0) == 0.0);
	CHECK(Math::Damp(0.0, 1.0, 1.0, 1.0) == Test::Approx(1.0 - std::exp(-1.0)));

	const Vec2 result = Math::Damp(Vec2{ 0.0, 0.0 }, Vec2{ 1.0, 2.0 }, 1.0, 1.0);
	CHECK(result.x == Test::Approx(1.0 - std::exp(-1.0)));
	CHECK(result.y == Test::Approx(2.0 * (1.0 - std::exp(-1.0))));
}

TEST_CASE("Math::SmoothDamp")
{
	SECTION("normal")
	{
		double velocity = 0.0;
		const double result = Math::SmoothDamp(0.0, 1.0, velocity, 0.2, unspecified, (1.0 / 60.0));

		CHECK(0.0 < result);
		CHECK(result < 1.0);
		CHECK(0.0 < velocity);
	}

	SECTION("zero deltaTime")
	{
		double velocity = 3.0;
		const double result = Math::SmoothDamp(1.0, 1.0, velocity, 0.2, unspecified, 0.0);

		CHECK(result == 1.0);
		CHECK(velocity == 3.0);
	}

	SECTION("negative deltaTime")
	{
		double velocity = 3.0;
		const double result = Math::SmoothDamp(1.0, 2.0, velocity, 0.2, unspecified, -0.1);

		CHECK(result == 1.0);
		CHECK(velocity == 3.0);
	}

	SECTION("HSV with zero deltaTime")
	{
		constexpr HSV value{ 120.0, 0.5, 0.75, 0.25 };
		HSV velocity{ 1.0, 0.1, 0.2, 0.3 };
		const HSV result = Math::SmoothDamp(value, value, velocity, 0.2, unspecified, 0.0);

		CHECK(result == value);
		CHECK(velocity == HSV{ 1.0, 0.1, 0.2, 0.3 });
	}

	SECTION("overshoot")
	{
		double velocity = 100.0;
		const double result = Math::SmoothDamp(0.0, 1.0, velocity, 0.2, unspecified, 0.1);

		CHECK(result == 1.0);
		CHECK(velocity == 0.0);
	}

	SECTION("zero smoothTime")
	{
		double velocity = 0.0;
		const double result = Math::SmoothDamp(1.0, 2.0, velocity, 0.0, unspecified, 0.1);

		CHECK(std::isfinite(result));
		CHECK(std::isfinite(velocity));
		CHECK(1.0 < result);
		CHECK(result <= 2.0);
	}

	SECTION("negative smoothTime")
	{
		double velocity = 0.0;
		const double result = Math::SmoothDamp(1.0, 2.0, velocity, -1.0, unspecified, 0.1);

		CHECK(std::isfinite(result));
		CHECK(std::isfinite(velocity));
		CHECK(1.0 < result);
		CHECK(result <= 2.0);
	}

	SECTION("negative maxSpeed")
	{
		{
			double velocity = 0.0;
			const double result = Math::SmoothDamp(1.0, 2.0, velocity, 0.2, -1.0, 0.1);

			CHECK(result == 1.0);
			CHECK(velocity == 0.0);
		}

		{
			Vec2 velocity{ 0.0, 0.0 };
			const Vec2 result = Math::SmoothDamp(Vec2{ 1.0, 1.0 }, Vec2{ 2.0, 2.0 }, velocity, 0.2, -1.0, 0.1);

			CHECK(result == Vec2{ 1.0, 1.0 });
			CHECK(velocity == Vec2{ 0.0, 0.0 });
		}
	}

	SECTION("current equals target")
	{
		{
			double velocity = -1.0;
			const double result = Math::SmoothDamp(1.0, 1.0, velocity, 0.2, unspecified, 0.1);

			CHECK(result == 1.0);
			CHECK(velocity == 0.0);
		}

		{
			double velocity = 1.0;
			const double result = Math::SmoothDamp(1.0, 1.0, velocity, 0.2, unspecified, 0.1);

			CHECK(result == 1.0);
			CHECK(velocity == 0.0);
		}

		{
			Vec2 velocity{ -1.0, 0.0 };
			const Vec2 result = Math::SmoothDamp(Vec2{ 1.0, 1.0 }, Vec2{ 1.0, 1.0 }, velocity, 0.2, unspecified, 0.1);

			CHECK(result == Vec2{ 1.0, 1.0 });
			CHECK(velocity == Vec2{ 0.0, 0.0 });
		}

		{
			constexpr HSV value{ 120.0, 0.5, 0.75, 0.25 };
			HSV velocity{ 1.0, 0.1, 0.2, 0.3 };
			const HSV result = Math::SmoothDamp(value, value, velocity, 0.2, unspecified, 0.1);

			CHECK(result == value);
			CHECK(velocity == HSV::Zero());
		}
	}
}

TEMPLATE_TEST_CASE("Math::SmoothDamp.exact arrival", "", float, double)
{
	using Float = TestType;
	for (const Float target : { Float{ 1 }, Float{ -1 } })
	{
		CAPTURE(target);
		Float velocity = (4 * target);
		CHECK(Math::SmoothDamp(Float{ 0 }, target, velocity, Float{ 1 }, unspecified, Float{ 0.5 }) == target);
		CHECK(velocity == 0);
	}

	// Reaching the target's x coordinate alone must not snap y to the target.
	using Vector = Vector2D<Float>;
	Vector velocity{ 4, 2 };
	const Vector result = Math::SmoothDamp(Vector{ 0, 0 }, Vector{ 1, 0 }, velocity, Float{ 1 }, unspecified, Float{ 0.5 });
	CHECK(result.x == 1);
	CHECK(result.y > 0);
}

TEMPLATE_TEST_CASE("Math::SmoothDamp.maxSpeed does not clamp existing velocity", "", float, double)
{
	using Float = TestType;
	using Vector = Vector2D<Float>;
	constexpr Float smoothTime = Float{ 0.2 };
	constexpr Float deltaTime = (Float{ 1 } / Float{ 60 });

	for (const Float maxSpeed : { Float{ 1 }, Float{ 0 }, Float{ -1 } })
	{
		CAPTURE(maxSpeed);
		const Float limit = Max(maxSpeed, Float{ 0 });
		Float velocity = 10;
		const Float result = Math::SmoothDamp(Float{ 0 }, Float{ 1000 }, velocity, smoothTime, maxSpeed, deltaTime);

		CHECK(result > (limit * deltaTime));
		CHECK(velocity > limit);
		CHECK(velocity < Float{ 10 });

		Vector vectorVelocity{ 6, 8 };
		const Vector vectorResult = Math::SmoothDamp(Vector{ 0, 0 }, Vector{ 600, 800 }, vectorVelocity, smoothTime, maxSpeed, deltaTime);

		CHECK(vectorResult.length() > (limit * deltaTime));
		CHECK(vectorVelocity.length() > limit);
		CHECK(vectorVelocity.length() < Float{ 10 });
	}
}
