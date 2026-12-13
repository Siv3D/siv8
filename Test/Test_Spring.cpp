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
	static_assert(std::same_as<decltype(std::declval<const Line&>().drawSpring()), const Line&>);
	static_assert(std::same_as<decltype(std::declval<const P2DistanceJoint&>().drawSpring()), const P2DistanceJoint&>);
	static_assert(std::same_as<decltype(std::declval<P2DistanceJoint>().drawSpring()), void>);

	[[nodiscard]]
	Image Render(const auto& draw)
	{
		const RenderTexture texture{ Size{ 256, 128 }, Palette::Black };
		{
			const ScopedRenderTarget2D target{ texture };
			const ScopedViewport2D viewport{ none };
			const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
			const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
			draw();
			Graphics2D::Flush();
		}
		Image image;
		REQUIRE(texture.readAsImage(image));
		return image;
	}
}

TEST_CASE("Spring.joins_and_single_coverage")
{
	const Line axis{ 20, 64, 236, 64 };
	const SpringStyle style{ .turns = 3, .width = 80, .leadLength = 12 };
	const ColorF ink{ 1.0, 0.5 };
	for (const auto join : { JoinStyle::Bevel, JoinStyle::Round, JoinStyle::Miter })
	{
		CAPTURE(join);
		const auto image = Render([&] { axis.drawSpring(style, 16, ink, join); });
		const Color stroke = image[64][24];
		REQUIRE(stroke.r > 0);
		REQUIRE(stroke.r < 255);
		CHECK(image[24][48] == stroke); // First peak, one quarter of a turn past the lead.
		CHECK(image[104][80] == stroke);
		CHECK(image[64][48] == Palette::Black);
		CHECK((image[10][48] == stroke) == (join == JoinStyle::Miter));
		CHECK((image[16][52] == stroke) == (join != JoinStyle::Round));
		CHECK(std::ranges::all_of(image, [stroke](Color c) { return (c.r <= (stroke.r + 1)); }));
		if (join == JoinStyle::Bevel)
		{
			CHECK(image == Render([&] { axis.drawSpring(style, 16, ink); }));
		}
	}
}

TEST_CASE("Spring.orientation_flat_caps_and_compression")
{
	const auto image = Render([]
	{
		Line{ 200, 12, 200, 116 }.drawSpring({ .turns = 2, .width = 32, .leadLength = 12 }, 4);
		Line{ 24, 64, 64, 64 }.drawSpring({ .turns = 2, .width = 40, .leadLength = 0 }, 8);
	});
	CHECK(image[34][216] == Palette::White);
	CHECK(image[54][184] == Palette::White);
	CHECK(image[34][184] == Palette::Black);
	CHECK(image[11][200] == Palette::Black);
	CHECK(image[12][200] == Palette::White);
	CHECK(image[115][200] == Palette::White);
	CHECK(image[116][200] == Palette::Black);
	CHECK(image[54][29] == Palette::White); // Pitch 2.5 times the thickness halves the amplitude.
	CHECK(image[44][29] == Palette::Black);
}

TEST_CASE("Spring.bevel_preserves_sixty_degree_corners")
{
	const SpringStyle style{ .turns = 2, .width = 40 * Math::Sqrt3, .leadLength = 8 };
	const Line line = Line{ 40, 64, 216, 64 }.rotatedAtCenter(0.11);
	const auto bevel = Render([&] { line.drawSpring(style, 8); });
	CHECK(bevel == Render([&] { line.drawSpring(style, 8, Palette::White, JoinStyle::Miter); }));
}

TEST_CASE("Spring.straight_and_empty_paths")
{
	const Line noTurns{ 16, 16, 200, 16 };
	const Line noWidth{ 16, 36, 200, 36 };
	const Line compressed{ 16, 56, 80, 56 };
	const Line shortLine{ 16, 76, 24, 76 };
	const auto image = Render([&]
	{
		noTurns.drawSpring({ .turns = 0 }, 8);
		noWidth.drawSpring({ .width = 0 }, 8);
		compressed.drawSpring({ .turns = 4, .leadLength = 0 }, 8);
		shortLine.drawSpring(8);
		Line{ 16, 104, 16, 104 }.drawSpring(8);
		Line{ 24, 104, 200, 104 }.drawSpring(0).drawSpring(-2);
	});
	const auto expected = Render([&]
	{
		for (const auto& line : { noTurns, noWidth, compressed, shortLine })
		{
			line.draw(LineCap::Flat, LineCap::Flat, 8);
		}
	});
	CHECK(image == expected);
}

TEST_CASE("Spring.turn_limit_and_rounded_bends_at_high_zoom")
{
	const auto draw = [](const int32 turns)
	{
		const SpringStyle style{ .turns = turns, .width = 24, .leadLength = 8 };
		const Line line{ 8, 32.5, 248, 32.5 };
		line.drawSpring(style, 1, Palette::White, JoinStyle::Round);
		// Magnify the first peak while keeping the full turn count.
		const Transformer2D zoom{ Mat3x2::Scale(64).translated(128 - 16.875 * 64, 96 - 20.5 * 64) };
		line.drawSpring(style, 1, Palette::Red, JoinStyle::Round);
	};
	const auto limit = Render([&] { draw(64); });
	CHECK(limit[96][128] == Palette::Red);
	CHECK(limit[32][10] == Palette::White);
	CHECK(limit == Render([&] { draw(65); }));
}

TEST_CASE("Spring.distance_joint_follows_world_anchors")
{
	P2World world;
	const auto ground = world.createBody({});
	auto body = world.createDynamicCircle({ 136, 72 }, 8);
	const auto joint = world.createDistanceJoint(ground, body, { 24, 64 }, { 136, 64 }).setSpring(3, 0.7);
	body.setPos({ 232, 72 }).setAwake(false);
	const auto image = Render([&]
	{
		joint.drawSpring({ .turns = 2, .width = 48, .leadLength = 16 }, 4, Palette::Red, JoinStyle::Round);
		joint.drawSpring(0).drawSpring(-2);
	});
	CHECK(image[69][24] == Palette::Red);
	CHECK(image[69][232] == Palette::Red);
	CHECK(image[64][128] == Palette::Red);
	CHECK(image[40][62] == Palette::Red); // The lead starts at the pin center.
	CHECK(joint.getLength() == Test::Approx(208));
	CHECK(joint.getRestLength() == Test::Approx(112));
	CHECK(joint.isSpringEnabled());
	CHECK_FALSE(body.isAwake());

	const auto translucent = Render([&]
	{
		joint.drawSpring({ .turns = 4, .width = 64, .leadLength = 0 }, 8, ColorF{ 1.0, 0.5 });
	});
	const Color pinColor = translucent[64][24];
	CHECK(std::ranges::all_of(translucent, [pinColor](Color c) { return (c.r <= (pinColor.r + 1)); }));

	body.setPos({ 24, 72 });
	const auto pin = Render([&] { joint.drawSpring(4); });
	CHECK(pin[64][24] == Palette::White);
	CHECK(pin[64][128] == Palette::Black);
	body.reset();
	CHECK_THROWS_AS(joint.drawSpring(), Error);
}
