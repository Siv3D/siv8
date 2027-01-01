//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

TEST_CASE("SimpleTooltip.source_and_reflow")
{
	constexpr Vec2 pos{ 100, 80 };
	SimpleTooltip tip{ U"あい、う", pos, Anchor::Center };
	const auto& style = tip.getTheme().getShapeStyle();
	const double size = style[Theme::Constant::TooltipFontSize];
	const double padding = (2 * style[Theme::Constant::TooltipTextHorizontalPadding]);
	const double em = TextLine{ SimpleGUI::GetFont(), U"あ", { .size = size } }.width();
	const auto height = [&](const double rows)
	{
		return (Math::Ceil(SimpleGUI::GetFont().height(size) * rows) + 2 * style[Theme::Constant::TooltipTextVerticalPadding]);
	};

	CHECK(tip.getText() == U"あい、う");
	CHECK_FALSE(tip.getWidth());
	const RectF original{ Anchor::Center, pos, (4 * em + padding), height(1) };
	CHECK(tip.regionOverlay() == original);
	tip.setWidth(2 * em + padding);
	CHECK(tip.getWidth() == (2 * em + padding));
	CHECK(tip.regionOverlay() == RectF{ Anchor::Center, pos, (2 * em + padding), height(3) });
	CHECK(tip.getText() == U"あい、う");
	tip.setWidth(none);
	CHECK(tip.regionOverlay() == original);

	tip.setText(U"");
	CHECK(tip.getText().empty());
	CHECK(tip.regionOverlay().size == SizeF{ padding, height(1) });
	tip.setText(U"あ\r\nいう\n").setAnchor(Anchor::TopCenter);
	CHECK(tip.regionOverlay() == RectF{ Anchor::TopCenter, pos.movedBy(0, style[Theme::Constant::TooltipArrowHeight]),
		(2 * em + padding), height(3) });
}

TEST_CASE("SimpleTooltip.narrow_overlay_and_dismissal")
{
	constexpr Vec2 pos{ 96, 96 };
	SimpleDismissibleTooltip tip{ U"あい、う", pos, Anchor::Center, 160.0 };
	REQUIRE(tip.regionOverlay().w == 160);
	tip.setTheme(Theme::DarkLarge);
	const auto& style = tip.getTheme().getShapeStyle();
	const auto& colors = tip.getTheme().getColorStyle();
	const double size = style[Theme::Constant::TooltipFontSize];
	const double x = style[Theme::Constant::TooltipTextHorizontalPadding];
	const double y = style[Theme::Constant::TooltipTextVerticalPadding];
	const TextLayout expected{ SimpleGUI::GetFont(), U"あ\nい、\nう", { .size = size } };
	REQUIRE(expected.lines().size() == 3);
	const RenderTexture output{ Size{ 192, 192 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };

	// The second row must keep its comma even when the box is narrower than the padding.
	for (const double width : { (expected.width() + 2 * x), 1.0 })
	{
		CAPTURE(width);
		tip.setWidth(width);
		output.clear(Palette::Black);
		tip.draw(SimpleGUILayer::Overlay);
		Image actual, reference;
		REQUIRE(output.readAsImage(actual));

		const RectF rect{ Anchor::Center, pos, width, (Math::Ceil(expected.height()) + 2 * y) };
		CHECK(tip.regionOverlay() == rect);
		output.clear(Palette::Black);
		rect.rounded(style[Theme::Constant::TooltipCornerRadius]).draw(colors.getTooltipColor(true, false, false));
		const Vec2 textPos{ rect.x + x, (rect.y + y - size / SimpleGUI::DefaultFontSize) };
		REQUIRE(expected.draw(textPos, colors.getTooltipTextColor(true, false, false)));
		REQUIRE(output.readAsImage(reference));
		CHECK(actual == reference);
	}
	tip.onMouseDown();
	CHECK_FALSE(tip.isVisible());
}
