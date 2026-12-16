//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <type_traits>

static_assert(not std::is_default_constructible_v<Anchor::Name>);
static_assert(not std::is_constructible_v<Anchor::Name, uint8>);
static_assert(std::is_convertible_v<Anchor::Name, Anchor>);
static_assert(Anchor{} == Anchor::Center);
static_assert(Anchor{ U"topRight" } == Anchor::Center);
static_assert(Anchor{ U"TopRight" } == Anchor::TopRight);

TEST_CASE("Anchor.names_and_positions")
{
	constexpr Anchor::Name anchors[]{
		Anchor::TopLeft, Anchor::TopCenter, Anchor::TopRight,
		Anchor::MiddleLeft, Anchor::Center, Anchor::MiddleRight,
		Anchor::BottomLeft, Anchor::BottomCenter, Anchor::BottomRight
	};
	constexpr StringView names[]{
		U"TopLeft", U"TopCenter", U"TopRight",
		U"MiddleLeft", U"Center", U"MiddleRight",
		U"BottomLeft", U"BottomCenter", U"BottomRight"
	};
	static_assert(std::size(anchors) == std::size(names));

	for (size_t i = 0; i < std::size(anchors); ++i)
	{
		CAPTURE(i);
		const Anchor anchor = anchors[i];
		const String name = Format(anchor);
		CHECK(name == names[i]);
		CHECK(Anchor{ name } == anchor);
		const RectF rect{ anchor, 100, 200, 40, 60 };
		CHECK(rect.pos == Vec2{ 100.0 - (i % 3) * 20.0, 200.0 - (i / 3) * 30.0 });
	}
}
