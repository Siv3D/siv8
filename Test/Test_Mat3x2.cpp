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
# include <cmath>
# include <sstream>

namespace
{
	template <class Width, class Height>
	concept CanMakeScreen = requires(Width w, Height h) { Mat3x2::Screen(w, h); };

	static_assert(not CanMakeScreen<bool, int32> && not CanMakeScreen<int32, bool>);
	static_assert(Mat3x2::Screen(800, 600.0) == Mat3x2::Screen(Float2{ 800, 600 }));
}

TEST_CASE("Mat3x2::rmsScaling")
{
	static_assert(noexcept(Mat3x2::Identity().rmsScaling()));

	CHECK(Mat3x2::Identity().rmsScaling() == 1.0f);
	CHECK(Mat3x2::Translate(100.0f, -200.0f).rmsScaling() == 1.0f);
	CHECK(Mat3x2::Scale(3.0f).rmsScaling() == 3.0f);
	CHECK(Mat3x2::Scale(-3.0f).rmsScaling() == 3.0f);
	CHECK(Mat3x2::Scale(-1.0f, 1.0f).rmsScaling() == 1.0f);
	CHECK(Mat3x2::Scale(0.0f).rmsScaling() == 0.0f);
	CHECK(Mat3x2::Scale(0.0f).translated(100.0f, -200.0f).rmsScaling() == 0.0f);
	CHECK(std::abs(Mat3x2::Scale(4.0f, 1.0f).rmsScaling() - std::sqrt(8.5f)) < 1e-5f);
	CHECK(std::abs(Mat3x2::Scale(4.0f, 0.0f).rmsScaling() - std::sqrt(8.0f)) < 1e-5f);
	CHECK(std::abs(Mat3x2::ShearX(2.0f).rmsScaling() - std::sqrt(3.0f)) < 1e-5f);
	CHECK(std::abs(Mat3x2::ShearY(2.0f).rmsScaling() - std::sqrt(3.0f)) < 1e-5f);

	// A nonzero linear map that annihilates the diagonal direction still has scale.
	const Mat3x2 collapsedDiagonal{ 1, 0, -1, 0, 0, 0 };
	CHECK(collapsedDiagonal.rmsScaling() == 1.0f);
}

TEST_CASE("Mat3x2::rmsScaling_rotation_invariance")
{
	const Mat3x2 transforms[] = {
		Mat3x2::Scale(4.0f, 1.0f),
		Mat3x2::ShearX(2.0f),
		Mat3x2::Scale(-2.0f, 0.0f),
	};

	for (const auto& transform : transforms)
	{
		for (int32 i = 0; i < 24; ++i)
		{
			const Mat3x2 rotation = Mat3x2::Rotate(i * 15_deg);
			CHECK(std::abs((rotation * transform).rmsScaling() - transform.rmsScaling()) < 1e-5f);
			CHECK(std::abs((transform * rotation).rmsScaling() - transform.rmsScaling()) < 1e-5f);
		}
	}
}

TEST_CASE("Mat3x2::rmsScaling_directional_mean")
{
	const Mat3x2 transform{ 2.0f, -1.0f, 3.0f, 0.5f, 0.0f, 0.0f };
	double squaredLengthSum = 0.0;
	constexpr int32 Samples = 360;
	for (int32 i = 0; i < Samples; ++i)
	{
		const double angle = (i * 1_deg);
		const Float2 direction{ static_cast<float>(std::cos(angle)), static_cast<float>(std::sin(angle)) };
		squaredLengthSum += transform.transformPoint(direction).lengthSq();
	}
	CHECK(std::abs(transform.rmsScaling() - std::sqrt(squaredLengthSum / Samples)) < 1e-5);
}

TEST_CASE("Mat3x2.affine_transformations")
{
	constexpr Float2 center{ 1, 2 };
	constexpr Mat3x2 identity = Mat3x2::Identity();
	static_assert(identity == Mat3x2{ 1 });
	constexpr auto move = Mat3x2::Translate(3, -2);
	static_assert(move == Mat3x2::Translate(Float2{ 3, -2 }));
	static_assert(move == identity.translated(3, -2));
	static_assert(move == identity.translated(Float2{ 3, -2 }));
	static_assert(move.scaled(2, center) == move * Mat3x2::Scale(2, center));
	static_assert(move.scaled(2, -3, center) == move * Mat3x2::Scale(Float2{ 2, -3 }, center));
	static_assert(move.scaled(Float2{ 2, -3 }, center) == move * Mat3x2::Scale(2, -3, center));

	// Fractional scales expose differences in rounding the translation terms.
	constexpr Float2 pivot{ 400, 300 };
	constexpr auto uniform = Mat3x2::Scale(Float2{ 0.4f, 0.4f }, pivot);
	static_assert(uniform == Mat3x2::Scale(0.4f, pivot));
	static_assert(uniform == identity.scaled(0.4f, pivot));
	constexpr Float2 scale{ 0.4f, 0.9f };
	constexpr auto nonUniform = Mat3x2::Scale(scale, pivot);
	static_assert(nonUniform == Mat3x2::Scale(scale.x, scale.y, pivot));
	static_assert(nonUniform == identity.scaled(scale, pivot));
	static_assert(nonUniform == identity.scaled(scale.x, scale.y, pivot));

	static_assert(move.shearedX(2) == move * Mat3x2::ShearX(2));
	static_assert(move.shearedY(-3) == move * Mat3x2::ShearY(-3));
	static_assert(Mat3x2::ShearX(2).transformPoint(center) == Float2{ -3, 2 });
	static_assert(Mat3x2::ShearY(-3).transformPoint(center) == Float2{ 1, -1 });

	constexpr auto m = move.scaled(2, -1, center);
	static_assert(m.determinant() == -2);
	static_assert(m.transformPoint(Point{ 1, 2 }) == Float2{ 7, 4 });
	static_assert(m.transformPoint(center) == Float2{ 7, 4 });
	static_assert(m.transformPoint(Vec2{ 1.25, 2.5 }) == Vec2{ 7.5, 3.5 });
	static_assert(m.inverse() * m == identity);
	static_assert(Mat3x2::Scale(0).determinant() == 0);
	constexpr auto screen = Mat3x2::Screen(128, 64);
	static_assert(screen.transformPoint(Point{ 0, 0 }) == Float2{ -1, 1 });
	static_assert(screen.transformPoint(Point{ 128, 64 }) == Float2{ 1, -1 });

	const auto rotation = Mat3x2::Rotate(90_deg, center);
	CHECK(rotation.transformPoint(center).distanceFrom(center) < 1e-5);
	CHECK(rotation.transformPoint(Float2{ 2, 2 }).distanceFrom(Float2{ 1, 3 }) < 1e-5);
	CHECK(move.rotated(90_deg, center) == move * rotation);
	Mat3x2 product = m;
	product.setProduct(product, move);
	CHECK(product == m * move);
	product.setProduct(move, product);
	CHECK(product == move * (m * move));
}

TEST_CASE("Mat3x2.hash_and_text")
{
	const Mat3x2 identity = Mat3x2::Identity();
	const Mat3x2 negativeZero{ 1, -0.0f, -0.0f, 1, -0.0f, -0.0f };
	CHECK(identity == negativeZero);
	CHECK(identity.hash() == negativeZero.hash());
	CHECK(std::hash<Mat3x2>{}(identity) == std::hash<Mat3x2>{}(negativeZero));
	const HashSet<Mat3x2> keys{ identity };
	CHECK(keys.contains(negativeZero));

	const Mat3x2 m{ 1, 2, 3, 4, 5, 6 };
	CHECK(Format(m) == U"((1, 2),(3, 4),(5, 6))");
	CHECK(U"{}"_fmt(m) == U"((1, 2), (3, 4), (5, 6))");
	CHECK(U"{:.1f}"_fmt(m) == U"((1.0, 2.0), (3.0, 4.0), (5.0, 6.0))");
	std::stringstream stream;
	stream << m;
	Mat3x2 read{};
	REQUIRE(static_cast<bool>(stream >> read));
	CHECK(read == m);
	std::istringstream incomplete{ "((8, 7),(6, 5)" };
	CHECK_FALSE(static_cast<bool>(incomplete >> read));
	CHECK(read == m);
}
