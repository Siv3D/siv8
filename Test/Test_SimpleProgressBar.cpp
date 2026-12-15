//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/SimpleGUI/ProgressBarFill.hpp"
# include <cmath>

namespace
{
	template <class... Args>
	concept CanDrawProgressBar = requires (Args... args) { SimpleGUI::ProgressBar(args...); };

	template <class Current, class Total>
	concept CanSetProgress = requires (SimpleProgressBar& bar, Current current, Total total)
	{
		bar.setProgress(current, total);
	};

	double CheckFill(const Array<Float2>& vertices, const size_t outlineSize, const double right)
	{
		REQUIRE(vertices.size() <= (outlineSize + 1));
		for (const auto point : vertices)
		{
			REQUIRE(point.x <= static_cast<float>(right));
		}

		double area = 0.0;
		for (size_t i = 2; i < vertices.size(); ++i)
		{
			const Vec2 a = vertices[0], b = vertices[i - 1], c = vertices[i];
			const double twiceArea = (b - a).cross(c - a);
			REQUIRE(0.0 < twiceArea);
			area += (twiceArea * 0.5);
		}
		return area;
	}
}

TEST_CASE("SimpleProgressBar.numeric_progress_and_enabled")
{
	static_assert(CanDrawProgressBar<double, Vec2, bool>);
	static_assert(CanDrawProgressBar<int32, uint32, Vec2, bool>);
	static_assert(not CanDrawProgressBar<double, bool, Vec2>);
	static_assert(not CanDrawProgressBar<bool, int32, Vec2>);
	static_assert(not std::is_constructible_v<SimpleProgressBar, double, bool, Vec2>);
	static_assert(not std::is_constructible_v<SimpleProgressBar, bool, int32, Vec2>);
	static_assert(not CanSetProgress<int32, bool>);
	static_assert(not CanSetProgress<bool, int32>);

	SimpleProgressBar bar{ 1, 4u, Vec2{ 10, 20 }, false };
	CHECK(bar.getProgress() == 0.25);
	CHECK_FALSE(bar.isEnabled());
	CHECK(bar.setProgress(1.5, 2).getProgress() == 0.75);
	CHECK(bar.setProgress(3, 2).getProgress() == 1.0);
}

TEST_CASE("SimpleProgressBar.fill_geometry")
{
	Array<Float2> vertices;
	for (const double width : { 1.0, 1.02, 4.0, 8.0, 9.9999999999, 10.0, 10.000000001, 100.0, 100.25 })
	{
		CAPTURE(width);
		const auto outline = RoundRect{ 0, 0, width, 10, 5 }.outer(QualityFactor{ 1.0 });
		const auto fill = [&](const double progress)
		{
			CAPTURE(progress);
			s3d::detail::BuildProgressBarFill(vertices, outline, width, progress);
			return CheckFill(vertices, outline.size(), (width * progress));
		};

		const double full = fill(1.0);
		REQUIRE(0.0 < full);
		CHECK(fill(0.0) == 0.0);
		CHECK(vertices.isEmpty());
		CHECK(Abs(fill(0.5) - full * 0.5) < 0.0001);
		double previous = 0.0;
		for (const double p : { 1e-6, 0.01, 0.05, 0.25, 0.5, 0.75, 0.95, 0.99, 1.0 })
		{
			const double area = fill(p);
			CHECK(previous < area);
			CHECK(Abs(area + fill(1.0 - p) - full) < 0.0001);
			previous = area;
		}

		// Cutting exactly through a vertex and a single double step to either side.
		for (const Vec2 point : outline)
		{
			const double p = Clamp((point.x / width), 0.0, 1.0);
			fill(std::nextafter(p, 0.0));
			fill(p);
			fill(std::nextafter(p, 1.0));
		}
	}

	const auto rectangle = RoundRect{ 0, 0, 100, 10, 0 }.outer(QualityFactor{ 1.0 });
	s3d::detail::BuildProgressBarFill(vertices, rectangle, 100.0, 0.25);
	CHECK(CheckFill(vertices, rectangle.size(), 25.0) == 250.0);
	s3d::detail::BuildProgressBarFill(vertices, {}, 100.0, 1.0);
	CHECK(vertices.isEmpty());
}

TEST_CASE("SimpleProgressBar.retained_fill")
{
	const auto background = Scene::GetBackground();
	const ScopeExit restore{ [&] { Scene::SetBackground(background); } };
	Scene::SetBackground(Palette::Black);
	const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
	const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
	const ScopedColorMul2D mul{ ColorF{ 1.0, 0.5 }, ScopedColorMul2D::Target::Set };
	const ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
	REQUIRE(System::Update());

	SimpleProgressBar bar{ 1.0, Vec2{ 0, 0 }, 116.0 };
	const auto draw = [&]
	{
		for (const auto layer : SimpleGUI::AllLayers)
		{
			bar.draw(layer);
		}
	};
	draw();
	bar.setPos({ 0, 40 }).setProgress(0.0);
	draw();
	bar.setPos({ 0, 80 }).setProgress(0.5);
	draw();
	bar.setAnchor(Anchor::Center).setPos({ 58, 138 });
	draw();
	bar.setWidth(66).setPos({ 33, 178 }).setProgress(0.0).setTheme(Theme::DarkCompact);
	CHECK(bar.getTheme().getColorID() == Theme::DarkCompact.colorID);
	CHECK(bar.getTheme().getShapeID() == Theme::DarkCompact.shapeID);
	(void)bar.region();
	bar.setTheme(Theme::Light).setProgress(0.5);
	draw();
	SimpleGUI::ProgressBar(0.5, Vec2{ 0, 200 }, 66.0);

	ScreenCapture::RequestCurrentFrame();
	REQUIRE(System::Update());
	REQUIRE(ScreenCapture::HasNewFrame());
	const auto& image = ScreenCapture::GetFrame();
	REQUIRE(116 <= image.width());
	REQUIRE(236 <= image.height());
	const Color filled = image[18][24];
	const Color empty = image[58][24];
	REQUIRE(filled != empty);
	for (int32 x = 15; x < 101; ++x)
	{
		const Color expected = (x < 58) ? filled : empty;
		CHECK(image[98][x] == expected);
		CHECK(image[138][x] == expected);
	}
	for (int32 x = 15; x < 51; ++x)
	{
		const Color expected = (x < 33) ? filled : empty;
		CHECK(image[178][x] == expected);
		CHECK(image[218][x] == expected);
	}
}
