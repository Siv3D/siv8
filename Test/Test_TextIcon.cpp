//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

namespace
{
	template <class T>
	concept CanBorrowAltText = requires(T&& icon)
	{
		{ std::forward<T>(icon).altText() } -> std::same_as<StringView>;
	};

	static_assert(CanBorrowAltText<TextIcon&>);
	static_assert(CanBorrowAltText<const TextIcon&>);
	static_assert(not CanBorrowAltText<TextIcon>);
	static_assert(not CanBorrowAltText<const TextIcon>);

	Image RenderIcons(const Size size, auto draw)
	{
		REQUIRE(System::Update());
		const RenderTexture canvas{ size, ColorF{ 0, 0 } };
		REQUIRE(canvas);
		const ScopedRenderTarget2D target{ canvas };
		const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		const ScopedScissorRect2D scissor{ none };
		const ScopedColorMul2D mul{ 1.0, ScopedColorMul2D::Target::Set };
		const ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
		const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D, SamplerState::ClampNearest };
		draw();
		Image result;
		REQUIRE(canvas.readAsImage(result));
		return result;
	}
}

TEST_CASE("TextIcon.baseline_and_advance")
{
	const Texture texture{ Image{ 4, 2, Palette::White } };
	REQUIRE(texture);
	const TextureRegion source{ texture };
	const TextIcon icon{ source };
	REQUIRE(icon);
	const Vec2 pos{ 10, 20 };
	CHECK(icon.advance(8) == 16);
	CHECK(icon.verticalAdvance(8) == 8);
	CHECK(icon.regionBase(8, pos) == RectF{ 10, 13, 16, 8 });
	CHECK(TextIcon{ source.scaled(-1, 2) }.advance(8) == 8);
	const TextIcon centered{ source, U"button", { .height = 0.5, .baseline = 0.25, .advance = 1.5 } };
	CHECK(centered.advance(8) == 12);
	CHECK(centered.verticalAdvance(8) == 12);
	CHECK(centered.regionBase(8, pos) == RectF{ 12, 19, 8, 4 });
	const TextIcon overlay{ source, U"", { .advance = 0.0 } };
	CHECK(overlay.advance(8) == 0);
	CHECK(overlay.verticalAdvance(8) == 0);
	CHECK(overlay.regionBase(8, pos) == RectF{ 2, 13, 16, 8 });

	const RectF empty{ pos, 0, 0 };
	TextIcon missing;
	CHECK_FALSE(missing.replace(source));
	for (const auto& invalid : { TextIcon{}, TextIcon{ TextureRegion{} }, TextIcon{ ImageView{} },
		TextIcon{ source.scaled(0, 1) }, TextIcon{ source.scaled(1, 0) },
		TextIcon{ source, U"button", { .height = 0.0 } }, TextIcon{ source, U"", { .height = -1.0 } },
		TextIcon{ source, U"", { .advance = -0.5 } } })
	{
		CHECK(invalid.isEmpty());
		CHECK_FALSE(invalid);
		CHECK(invalid.altText().isEmpty());
		CHECK(invalid.advance(8) == 0);
		CHECK(invalid.verticalAdvance(8) == 0);
		CHECK(invalid.regionBase(8, pos) == empty);
		CHECK(invalid.drawBase(8, pos) == empty);
	}
	for (const double size : { 0.0, -8.0 })
	{
		CHECK(icon.advance(size) == 0);
		CHECK(icon.verticalAdvance(size) == 0);
		CHECK(icon.regionBase(size, pos) == empty);
		CHECK(icon.drawBase(size, pos) == empty);
	}
}

TEST_CASE("TextIcon.shared_replacement_and_lifetime")
{
	TextIcon retained;
	{
		const Texture texture{ Image{ 2, 2, Palette::Red } };
		String label = U"Jump";
		HashMap<String, TextIcon> icons;
		icons.try_emplace(U"jump", TextureRegion{ texture }, label, TextIconOptions{ .baseline = 1.0 });
		label[0] = U'X';
		CHECK(icons.find(U"missing") == icons.end());
		const auto it = icons.find(U"jump");
		REQUIRE(it != icons.end());
		retained = it->second;
	}
	const TextIcon copy = retained;
	const auto altText = retained.altText();
	const auto check = [&](const Color color)
	{
		REQUIRE(copy);
		CHECK(copy.altText() == U"Jump");
		CHECK(altText == U"Jump");
		CHECK(copy.advance(2) == 2);
		const Vec2 pos{ 0, 2 };
		CHECK(copy.regionBase(2, pos) == RectF{ 0, 0, 2, 2 });
		const Image pixels = RenderIcons({ 2, 2 }, [&]
		{
			CHECK(copy.drawBase(2, pos) == copy.regionBase(2, pos));
		});
		CHECK(pixels == Image{ 2, 2, color });
	};

	const Image straight{ 4, 4, Color{ 255, 128, 64, 128 } };
	CHECK_FALSE(retained.replace(straight(0, 0, 4, 2)));
	check(Palette::Red);
	REQUIRE(retained.replace(straight, IsAlphaPremultiplied::No));
	CHECK_FALSE(retained.replace(TextureRegion{}));
	CHECK_FALSE(retained.replace(ImageView{}));

	const Texture texture{ Image{ 2, 2, Palette::Blue } };
	CHECK_FALSE(retained.replace(texture(0, 0, 1, 2)));
	CHECK_FALSE(retained.replace(texture.scaled(0, 1)));
	check(Color{ 128, 64, 32, 128 });
	const Image premultiplied{ 2, 2, Color{ 16, 32, 64, 128 } };
	REQUIRE(retained.replace(premultiplied));
	check(Color{ 16, 32, 64, 128 });
	REQUIRE(retained.replace(texture(0, 0, 1, 1)));
	check(Palette::Blue);
}

TEST_CASE("TextIcon.replacement_preserves_layout")
{
	const Font font{ 40, Typeface::Regular };
	const Texture texture{ Image{ 6, 4, Palette::White } };
	TextIcon icon{ texture.scaled(-1, 1) };
	RichText text;
	text.append(icon).append(U"X");
	const TextLine line{ font, text };
	TextLayout layout{ font, text };
	const auto check = [](const auto& placed)
	{
		REQUIRE(placed.runs().size() == 2);
		const auto& first = placed.runs()[0];
		CHECK(first.icon.regionBase(40).w == 60);
		CHECK(first.advance.x == 60);
		CHECK(placed.runs()[1].pen.x == 60);
	};
	CHECK_FALSE(icon.replace(texture.resized(8, 4)));
	check(line);
	check(layout);
	REQUIRE(icon.replace(texture.scaled(0.1)));
	CHECK_FALSE(icon.replace(texture.scaled(0.1, 0.1001)));
	REQUIRE(icon.replace(texture.resized(3, -2)));
	REQUIRE(layout.setWidthLimit(120));
	check(line);
	check(layout);
}

TEST_CASE("TextIcon.cropped_uv_and_signed_size")
{
	Image atlas{ 4, 4, Palette::Black };
	atlas[1][1] = Palette::Red;
	atlas[1][2] = Palette::Green;
	atlas[2][1] = Palette::Blue;
	atlas[2][2] = Palette::White;
	const Texture texture{ atlas, TextureDesc::NoMipmap };
	REQUIRE(texture);
	const auto source = texture(1, 1, 2, 2);
	const auto pixels = RenderIcons({ 8, 2 }, [&]
	{
		const auto draw = [](const TextureRegion& region, const double x)
		{
			const TextIcon icon{ region, U"", { .baseline = 1.0 } };
			CHECK(icon.advance(2) == 2);
			CHECK(icon.drawBase(2, { x, 2 }) == RectF{ x, 0, 2, 2 });
		};
		draw(source.mirrored(), 0);
		draw(source.scaled(1, -1), 2);
		draw(source.flipped().scaled(-1, 1), 4);
		draw(source.mirrored().flipped().scaled(-1), 6);
	});
	for (int32 y = 0; y < 2; ++y)
	for (int32 x = 0; x < 2; ++x)
	{
		CAPTURE(x, y);
		CHECK(pixels[y][x] == atlas[1 + y][2 - x]);
		CHECK(pixels[y][2 + x] == atlas[2 - y][1 + x]);
		CHECK(pixels[y][4 + x] == atlas[2 - y][2 - x]);
		CHECK(pixels[y][6 + x] == atlas[1 + y][1 + x]);
	}
}

TEST_CASE("TextIcon.replacement_between_runs")
{
	const Texture first{ Image{ 4, 4, Palette::Red } };
	const Texture second{ Image{ 8, 8, Palette::Blue } };
	TextIcon key{ TextureRegion{ first }, U"決定", { .advance = 1.5 } };
	const TextIcon copy = key;
	const RectF box = copy.regionBase(16, { 0, 32 });
	const Font font{ FontMethod::MSDF, 32, Typeface::Bold };
	const auto letter = font(U"A");
	const Image pixels = RenderIcons({ 96, 48 }, [&]
	{
		copy.drawBase(16, { 0, 32 });
		letter.drawBase(30, 32);
		CHECK_FALSE(key.replace(second.scaled(2, 1)));
		REQUIRE(key.replace(TextureRegion{ second }));
		CHECK(copy.regionBase(16, { 0, 32 }) == box);
		CHECK(copy.advance(16) == 24);
		copy.drawBase(16, { 64, 32 });
	});
	CHECK(pixels[24][12] == Palette::Red);
	CHECK(pixels[24][76] == Palette::Blue);
}

TEST_CASE("TextIcon.strided_image_alpha_and_tint")
{
	TextIcon original, tinted;
	{
		Image sheet{ 5, 4, Palette::Black };
		sheet[1][2] = Color{ 128, 64, 32, 128 };
		sheet[2][3] = Palette::Blue;
		const ImageView view = sheet(2, 1, 2, 2);
		original = TextIcon{ view, U"", { .baseline = 1.0 } };
		sheet[1][2] = Color{ 255, 128, 64, 128 };
		tinted = TextIcon{ view, U"", { .baseline = 1.0, .tint = true }, IsAlphaPremultiplied::No };
		CHECK(sheet[1][2] == Color{ 255, 128, 64, 128 });
		sheet.fill(Palette::White);
	}
	const Image pixels = RenderIcons({ 6, 2 }, [&]
	{
		const ColorF color{ 0.5, 0.0, 1.0, 0.5 };
		original.drawBase(2, { 0, 2 });
		original.drawBase(2, { 2, 2 }, color);
		tinted.drawBase(2, { 4, 2 }, color);
	});
	CHECK(pixels[0][0] == Color{ 128, 64, 32, 128 });
	CHECK(pixels[1][1] == Palette::Blue);
	CHECK(pixels[0][2] == Color{ 64, 32, 16, 64 });
	CHECK(pixels[0][4] == Color{ 32, 0, 16, 64 });
}

TEST_CASE("TextIcon.vertical_layout")
{
	const Font font{ 16, Typeface::Regular };
	Image image{ 32, 16, Palette::Blue };
	image[0][0] = Palette::Red;
	image[15][31] = Palette::Green;
	RichText text;
	text.append(TextIcon{ image, U"key", { .baseline = 2, .advance = 1.5 } })
		.append(TextIcon{ image, U"key" });
	const TextLayout layout{ font, text, { .characterSpacing = 6, .direction = ReadingDirection::TopToBottom } };
	REQUIRE(layout.fits());
	CHECK(layout.width() == 32);
	CHECK(layout.height() == 46);
	const auto placed = layout({ 8, 4 });
	Image expected{ 48, 56, Color{ 0, 0 } };
	// Center the first icon in its 24 px advance, excluding the following 6 px gap.
	image.overwrite(expected, Point{ 8, 8 });
	const Image first = RenderIcons(expected.size(), [&] { REQUIRE(placed.drawUntil({ 1 })); });
	CHECK(first == expected);
	image.overwrite(expected, Point{ 8, 34 });
	const Image both = RenderIcons(expected.size(), [&] { REQUIRE(placed.draw()); });
	CHECK(both == expected);
}
