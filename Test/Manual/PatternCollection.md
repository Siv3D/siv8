# Pattern collection

A gallery of 420 × 104 swatches at 1:1 scale. Compare patterns in isolation,
combine two layers, or see how the same paint works behind game artwork.

## Execution

1. Use the complete program below as `Main.cpp` in a separate Siv3D application
   with the standard engine assets. Keep the repository's test entry points intact.
2. Run on Metal or D3D11. Select a collection in the sidebar or use Left/Right.
   Wave has a second page of variations. Use its arrows or PageUp/PageDown.
3. On Showcase, use the Artwork button or A to reveal just the backgrounds.
   Click any swatch to copy the C++ for its original background, including
   both layers when present. This replaces the clipboard. The snippet draws
   a panel at (0, 0). Use a Transformer2D to move it with its pattern.
4. Play/Pause or Space toggles motion. Reset or R pauses at the initial pose.
5. Optional arguments
   - `--collection=Truchet` selects a collection (case-sensitive).
   - `--page=2` selects a one-based page, clamped to the collection.
   - `--animate` starts in motion. `--plain` hides the Showcase artwork.
   - `--capture` saves the selected page after three frames (90 with motion).
   - `--capture-all` saves every page starting at Halftone, then exits.
     Motion restarts for each capture. Captures ignore interactive controls.
   Files are `pattern-collection-<collection>-<page>.png` in the application
   working directory, using zero-based indices. Remove them when no longer needed.

## Expected results

- The sidebar shows a cropped sample of each collection. Names, layer types
  and palette chips are outside each swatch. In Showcase the gem stays over
  the center of the rotating rays, and the sky radiates from below the banner.
- The two paths in Switchback and Neon tube stay registered. Waypoints keeps
  its bright crosses on the finer dashed grid. A change of collection preserves
  the animation phase. Reset reproduces the original patterns.
- Ripple expands and Burst rotates around fixed centers. The other patterns
  move together, with the Halftone radius field fixed in drawing coordinates.
  Very fine overlapping patterns can show moiré.

For diagnostic controls see [Halftone](Halftone.md) and
[Pattern transforms](PatternTransforms.md).

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>
# include <cmath>
# include <span>

namespace
{
	struct Paint
	{
		PatternParameters pattern;
		StringView code;
		// Expressions below all start with Pattern::Name{ ... }.
		StringView type = code.substr(0, code.find(U'{')).substr(StringView{ U"Pattern::" }.size());
	};

	struct ArtworkFonts
	{
		Font title{ FontMethod::MSDF, 48, Typeface::Heavy };
		Font hud{ FontMethod::MSDF, 48, Typeface::Oxanium_ExtraBold };
		Font display{ FontMethod::MSDF, 48, Typeface::ChangaOne_Italic };
	};

	struct Preset
	{
		StringView name;
		Paint base;
		Optional<Paint> overlay = none;
		void (*artwork)(const ArtworkFonts&) = nullptr;
	};

	// Capture the expression for copying without reverse-engineering packed parameters.
# define PAINT(...) Paint{ __VA_ARGS__, U"" #__VA_ARGS__ }

	const Preset HalftonePresets[] =
	{
		{ U"Prism",
			PAINT(Pattern::Halftone{ ColorF{ 0.20, 0.90, 0.93, 0.85 }, ColorF{ 0.07, 0.11, 0.20 }, 13, 0, 6.5, 45_deg, { 0, 0 }, { 160, 0 }, { 390, 120 } }),
			PAINT(Pattern::Halftone{ ColorF{ 1.0, 0.32, 0.65, 0.70 }, ColorF{ 0, 0 }, 13, 0, 6.5, 45_deg, { 6.5, 0 }, { 220, -5 }, { -10, 125 } }) },
		{ U"Acid",
			PAINT(Pattern::Halftone{ ColorF{ 0.09, 0.18, 0.12 }, ColorF{ 0.82, 0.98, 0.28 }, 16, 0, 8, 45_deg, { 0, 0 }, { 235, 5 }, { 325, 110 } }) },
		{ U"Glacier",
			PAINT(Pattern::Halftone{ ColorF{ 0.66, 0.81, 0.97 }, ColorF{ 0.95, 0.97, 1.0 }, 9, 0, 4.5, 45_deg, { 0, 0 }, { 0, 34 }, { 0, 110 } }) },
		{ U"Violet bubbles",
			PAINT(Pattern::Halftone{ ColorF{ U"#B78CFF" }, ColorF{ U"#291746" }, 24, 0, 12, 15_deg, {}, { 40, 15 }, { 305, 95 } }),
			PAINT(Pattern::Halftone{ ColorF{ U"#291746" }, ColorF{ 0, 0 }, 24, 0, 9, 15_deg, {}, { 135, 15 }, { 405, 95 } }) },
		{ U"Coral",
			PAINT(Pattern::Halftone{ ColorF{ 1.0, 0.92, 0.84 }, ColorF{ 0.97, 0.40, 0.37 }, 18, 0, 9, 45_deg, { 4, 0 }, { 240, 5 }, { 25, 125 } }) },
		{ U"Carbon",
			PAINT(Pattern::Halftone{ ColorF{ 0.18, 0.25, 0.34 }, ColorF{ 0.055, 0.075, 0.105 }, 7, 0.8, 2.7, 0_deg, { 2, 1 }, { 0, -80 }, { 420, 130 } }) },
		{ U"Blueprint",
			PAINT(Pattern::Halftone{ ColorF{ 0.37, 0.64, 0.94 }, ColorF{ 0.10, 0.28, 0.66 }, 10, 0.5, 2.4, 0_deg, { 5, 4 }, { 0, -35 }, { 0, 145 } }) },
		{ U"Champagne",
			PAINT(Pattern::Halftone{ ColorF{ 0.71, 0.51, 0.25 }, ColorF{ 0.99, 0.96, 0.88 }, 12, 0, 6, 45_deg, { 0, 0 }, { 125, 0 }, { -45, 65 } }),
			PAINT(Pattern::Halftone{ ColorF{ 0.71, 0.51, 0.25 }, ColorF{ 0, 0 }, 12, 0, 6, 45_deg, { 0, 0 }, { 295, 0 }, { 465, 65 } }) },
	};

	const Preset PolkaDotPresets[] =
	{
		{ U"Satellite",
			PAINT(Pattern::PolkaDot{ ColorF{ U"#FF926C" }, ColorF{ U"#291F46" }, 42, 0.92, 0_deg }),
			PAINT(Pattern::PolkaDot{ ColorF{ U"#FFEAC0" }, ColorF{ 0, 0 }, 42, 0.32, 0_deg, { 0.5, 0.5 } }) },
		{ U"Portholes",
			PAINT(Pattern::PolkaDot{ ColorF{ U"#282752" }, ColorF{ U"#78E0D2" }, 36, 1.20, 45_deg }),
			PAINT(Pattern::PolkaDot{ ColorF{ U"#78E0D2" }, ColorF{ 0, 0 }, 36, 0.72, 45_deg }) },
		{ U"Rose Dots",
			PAINT(Pattern::PolkaDot{ ColorF{ 0.90, 0.63, 0.70 }, ColorF{ 1.0, 0.91, 0.93 }, 15, 0.70, 45_deg }) },
		{ U"Noir Dots",
			PAINT(Pattern::PolkaDot{ ColorF{ 0.36, 0.32, 0.24 }, ColorF{ 0.10, 0.10, 0.095 }, 12, 0.38, 0_deg }) },
		{ U"Soda",
			PAINT(Pattern::PolkaDot{ ColorF{ 0.62, 0.88, 0.92 }, ColorF{ 0.88, 0.98, 0.98 }, 30, 1.0, 30_deg }) },
		{ U"Stardust",
			PAINT(Pattern::PolkaDot{ ColorF{ 0.40, 0.38, 0.61 }, ColorF{ 0.09, 0.075, 0.16 }, 7, 0.34, 45_deg }) },
		{ U"Apricot",
			PAINT(Pattern::PolkaDot{ ColorF{ 0.92, 0.65, 0.42 }, ColorF{ 1.0, 0.93, 0.81 }, 48, 0.82, 15_deg }) },
		{ U"Caviar",
			PAINT(Pattern::PolkaDot{ ColorF{ 0.07, 0.20, 0.18 }, ColorF{ 0.23, 0.44, 0.35 }, 20, 1.30, 45_deg }) },
	};

	const Preset StripePresets[] =
	{
		{ U"Track day",
			PAINT(Pattern::Stripe{ ColorF{ U"#F54846" }, ColorF{ U"#FFF4D7" }, 58, 0.90, -32_deg }),
			PAINT(Pattern::Stripe{ ColorF{ U"#222547" }, ColorF{ 0, 0 }, 58, 0.23, -32_deg, { 0.35, 0 } }) },
		{ U"Pinstripe",
			PAINT(Pattern::Stripe{ ColorF{ 0.27, 0.38, 0.52 }, ColorF{ 0.09, 0.15, 0.23 }, 10, 0.14, 0_deg }) },
		{ U"Candy cane",
			PAINT(Pattern::Stripe{ ColorF{ U"#FF6977" }, ColorF{ U"#FFECCF" }, 40, 0.66, 45_deg }),
			PAINT(Pattern::Stripe{ ColorF{ U"#F9AA92" }, ColorF{ 0, 0 }, 40, 0.19, 45_deg, { 0.5, 0 } }) },
		{ U"Racing",
			PAINT(Pattern::Stripe{ ColorF{ 0.74, 0.23, 0.15 }, ColorF{ 0.89, 0.34, 0.22 }, 38, 0.90, -35_deg }) },
		{ U"Deckchair",
			PAINT(Pattern::Stripe{ ColorF{ 0.48, 0.77, 0.76 }, ColorF{ 0.91, 0.98, 0.93 }, 64, 1.0, 90_deg }) },
		{ U"Mulberry",
			PAINT(Pattern::Stripe{ ColorF{ 0.39, 0.18, 0.33 }, ColorF{ 0.16, 0.065, 0.16 }, 24, 0.55, -60_deg }) },
		{ U"Regatta",
			PAINT(Pattern::Stripe{ ColorF{ U"#61B4C5" }, ColorF{ U"#132E54" }, 72, 0.64, 32_deg }),
			PAINT(Pattern::Stripe{ ColorF{ U"#FFF6DD" }, ColorF{ 0, 0 }, 36, 0.2, 32_deg, { 0.5, 0 } }) },
		{ U"Etched Gold",
			PAINT(Pattern::Stripe{ ColorF{ 0.78, 0.66, 0.43 }, ColorF{ 0.98, 0.95, 0.84 }, 6, 0.40, 18_deg }) },
	};

	const Preset GridPresets[] =
	{
		{ U"Blueprint",
			PAINT(Pattern::Grid{ ColorF{ U"#365099" }, ColorF{ U"#172D68" }, 16, 0.12, 0_deg, { 0.5, 0.5 } }),
			PAINT(Pattern::Grid{ ColorF{ U"#90C9FF" }, ColorF{ 0, 0 }, 80, 0.05, 0_deg, { 0.5, 0.5 } }) },
		{ U"Windowpane",
			PAINT(Pattern::Grid{ ColorF{ U"#D54B47" }, ColorF{ U"#FFDB8F" }, 44, 0.45, 45_deg }),
			PAINT(Pattern::Grid{ ColorF{ U"#244351" }, ColorF{ 0, 0 }, 44, 0.09, 45_deg, { 0.27, 0.27 } }) },
		{ U"Graphite",
			PAINT(Pattern::Grid{ ColorF{ 0.22, 0.29, 0.33 }, ColorF{ 0.07, 0.10, 0.12 }, 24, 0.09, 0_deg }),
			PAINT(Pattern::Grid{ ColorF{ 0.39, 0.50, 0.55, 0.30 }, ColorF{ 0, 0 }, 96, 0.06, 0_deg }) },
		{ U"Mint Grid",
			PAINT(Pattern::Grid{ ColorF{ 0.51, 0.78, 0.65 }, ColorF{ 0.87, 0.97, 0.90 }, 23, 0.12, 0_deg }) },
		{ U"Amethyst",
			PAINT(Pattern::Grid{ ColorF{ 0.45, 0.31, 0.60 }, ColorF{ 0.19, 0.12, 0.30 }, 30, 0.16, 45_deg }) },
		{ U"Terracotta",
			PAINT(Pattern::Grid{ ColorF{ 0.84, 0.62, 0.51 }, ColorF{ 0.99, 0.92, 0.83 }, 56, 0.28, 0_deg }) },
		{ U"Ice Lattice",
			PAINT(Pattern::Grid{ ColorF{ 0.66, 0.81, 0.94 }, ColorF{ 0.94, 0.98, 1.0 }, 38, 0.10, 30_deg }) },
		{ U"Microchip",
			PAINT(Pattern::Grid{ ColorF{ 0.13, 0.36, 0.30 }, ColorF{ 0.035, 0.13, 0.12 }, 9, 0.16, 0_deg }) },
	};

	const Preset DashedGridPresets[] =
	{
		{ U"Draft Paper",
			PAINT(Pattern::DashedGrid{ ColorF{ 0.54, 0.73, 0.94 }, ColorF{ 0.93, 0.97, 1 }, 48, 2, 4, 0.5, 0_deg, { 18, 28 } }) },
		{ U"Snap Points",
			PAINT(Pattern::DashedGrid{ ColorF{ 0.15, 0.59, 0.50 }, ColorF{ 0.035, 0.14, 0.17 }, 32, 2, 1, 0.375, 0_deg, { 18, 4 } }) },
		{ U"Dot Matrix",
			PAINT(Pattern::DashedGrid{ ColorF{ 0.86, 0.53, 0.17 }, ColorF{ 0.16, 0.10, 0.14 }, 40, 2, 5, 0.25, 0_deg, { 10, 32 } }) },
		{ U"Cross Stitch",
			PAINT(Pattern::DashedGrid{ ColorF{ 0.93, 0.53, 0.64 }, ColorF{ 1, 0.91, 0.90 }, 24, 3, 1, 0.5, 45_deg, { 210, 52 } }) },
		{ U"Quilt",
			PAINT(Pattern::DashedGrid{ ColorF{ 0.43, 0.78, 0.72 }, ColorF{ 0.88, 0.98, 0.92 }, 36, 2.5, 3, 0.67, 45_deg, { 210, 52 } }) },
		{ U"Switchyard",
			PAINT(Pattern::DashedGrid{ ColorF{ U"#8864E0" }, ColorF{ U"#241B44" }, 50, 5, 3, 0.68, -15_deg }),
			PAINT(Pattern::PolkaDot{ ColorF{ U"#FCA592" }, ColorF{ 0, 0 }, 50, 0.33, -15_deg, { 0.5, 0.5 } }) },
		{ U"Pixel Tiles",
			PAINT(Pattern::DashedGrid{ ColorF{ 1, 0.75, 0.38 }, ColorF{ 1, 0.93, 0.78 }, 24, 12, 1, 0.5, 0_deg, { 6, 4 } }) },
		{ U"Waypoints",
			PAINT(Pattern::DashedGrid{ ColorF{ 0.24, 0.43, 0.65 }, ColorF{ 0.055, 0.11, 0.22 }, 48, 1, 6, 0.5, 0_deg, { 18, 28 } }),
			PAINT(Pattern::DashedGrid{ ColorF{ 0.31, 0.87, 0.93 }, ColorF{ 0, 0 }, 48, 2, 1, 0.25, 0_deg, { 18, 28 } }) },
	};

	const Preset CheckerPresets[] =
	{
		{ U"Picnic",
			PAINT(Pattern::Checker{ ColorF{ U"#EF5350" }, ColorF{ U"#FFF4D5" }, 19, 0.5, 0.5 }),
			PAINT(Pattern::Grid{ ColorF{ U"#B53142" }, ColorF{ 0, 0 }, 38, 0.075, 0_deg, { 0.5, 0.5 } }) },
		{ U"Finish line",
			PAINT(Pattern::Checker{ ColorF{ U"#1E2029" }, ColorF{ U"#FFFBE6" }, 18, 1, 1, -12_deg }) },
		{ U"Gingham",
			PAINT(Pattern::Checker{ ColorF{ 0.65, 0.76, 0.91 }, ColorF{ 0.95, 0.97, 1.0 }, 14, 0.5, 0.5 }) },
		{ U"Copper Weave",
			PAINT(Pattern::Checker{ ColorF{ 0.47, 0.28, 0.19 }, ColorF{ 0.18, 0.12, 0.10 }, 8, 0.65, 0.35, 45_deg }) },
		{ U"Matcha",
			PAINT(Pattern::Checker{ ColorF{ 0.66, 0.76, 0.46 }, ColorF{ 0.83, 0.89, 0.65 }, 24, 1, 1, 45_deg }) },
		{ U"Piano",
			PAINT(Pattern::Checker{ ColorF{ 0.27, 0.29, 0.35 }, ColorF{ 0.09, 0.10, 0.14 }, 48, 1, 1 }) },
		{ U"Peach Twill",
			PAINT(Pattern::Checker{ ColorF{ 0.85, 0.63, 0.59 }, ColorF{ 1.0, 0.92, 0.85 }, 6, 0.70, 0.45, 45_deg }) },
		{ U"Lavender Plaid",
			PAINT(Pattern::Checker{ ColorF{ 0.70, 0.64, 0.84 }, ColorF{ 0.96, 0.93, 1.0 }, 36, 0.85, 0.30, 15_deg }) },
	};

	const Preset TrianglePresets[] =
	{
		{ U"Night facets",
			PAINT(Pattern::Triangle{ ColorF{ U"#394182" }, ColorF{ U"#19204D" }, 64, 0_deg }),
			PAINT(Pattern::Triangle{ ColorF{ U"#8380E375" }, ColorF{ 0, 0 }, 64, 30_deg }) },
		{ U"Paper lantern",
			PAINT(Pattern::Triangle{ ColorF{ U"#FF5F58" }, ColorF{ U"#FFE9BD" }, 44, 0_deg }),
			PAINT(Pattern::Triangle{ ColorF{ U"#C33C57" }, ColorF{ 0, 0 }, 22, 0_deg }) },
		{ U"Origami",
			PAINT(Pattern::Triangle{ ColorF{ 0.81, 0.70, 0.87 }, ColorF{ 0.95, 0.89, 0.98 }, 32, 15_deg }) },
		{ U"Tidal",
			PAINT(Pattern::Triangle{ ColorF{ 0.11, 0.42, 0.43 }, ColorF{ 0.07, 0.27, 0.32 }, 23, 30_deg }) },
		{ U"Confetti",
			PAINT(Pattern::Triangle{ ColorF{ 0.92, 0.66, 0.68 }, ColorF{ 1.0, 0.92, 0.88 }, 9, 0_deg }) },
		{ U"Obsidian",
			PAINT(Pattern::Triangle{ ColorF{ 0.27, 0.24, 0.36 }, ColorF{ 0.10, 0.085, 0.16 }, 64, -15_deg }) },
		{ U"Saffron",
			PAINT(Pattern::Triangle{ ColorF{ 0.91, 0.71, 0.29 }, ColorF{ 1.0, 0.95, 0.73 }, 44, 30_deg }) },
		{ U"Frost",
			PAINT(Pattern::Triangle{ ColorF{ 0.71, 0.83, 0.93 }, ColorF{ 0.95, 0.98, 1.0 }, 16, 45_deg }) },
	};

	const Preset HexGridPresets[] =
	{
		{ U"Reactor",
			PAINT(Pattern::HexGrid{ ColorF{ U"#FB6646" }, ColorF{ U"#241B36" }, 21, 1.35, 30_deg }),
			PAINT(Pattern::HexGrid{ ColorF{ U"#4E213C" }, ColorF{ 0, 0 }, 21, 1.1, 30_deg }) },
		{ U"Porcelain cells",
			PAINT(Pattern::HexGrid{ ColorF{ U"#3C7C95" }, ColorF{ U"#D5F5F2" }, 31, 0.45 }),
			PAINT(Pattern::HexGrid{ ColorF{ U"#D5F5F2" }, ColorF{ 0, 0 }, 31, 0.22 }) },
		{ U"Honeycomb",
			PAINT(Pattern::HexGrid{ ColorF{ 0.77, 0.53, 0.21 }, ColorF{ 1.0, 0.90, 0.62 }, 18, 0.20, 0_deg }) },
		{ U"Ion",
			PAINT(Pattern::HexGrid{ ColorF{ 0.20, 0.58, 0.44 }, ColorF{ 0.055, 0.14, 0.15 }, 17, 0.32, 30_deg }) },
		{ U"Pollen",
			PAINT(Pattern::HexGrid{ ColorF{ 0.85, 0.73, 0.43 }, ColorF{ 0.99, 0.96, 0.83 }, 8, 0.30, 15_deg }) },
		{ U"Deep Space",
			PAINT(Pattern::HexGrid{ ColorF{ 0.36, 0.30, 0.57 }, ColorF{ 0.09, 0.07, 0.17 }, 38, 0.08, 0_deg }) },
		{ U"Clay Cells",
			PAINT(Pattern::HexGrid{ ColorF{ 0.86, 0.64, 0.53 }, ColorF{ 1.0, 0.93, 0.85 }, 28, 0.48, 30_deg }) },
		{ U"Sea Glass",
			PAINT(Pattern::HexGrid{ ColorF{ 0.49, 0.75, 0.67 }, ColorF{ 0.89, 0.98, 0.93 }, 24, 0.16, -15_deg }) },
	};

	const Preset LayersPresets[] =
	{
		{ U"Woven Light",
			PAINT(Pattern::Weave{ ColorF{ 0.20, 0.33, 0.43 }, ColorF{ 0.055, 0.10, 0.17 }, 22, 10, 2, 45_deg }),
			PAINT(Pattern::Halftone{ ColorF{ 0.48, 0.91, 0.80, 0.65 }, ColorF{ 0, 0 }, 11, 0, 5, 45_deg, { 0, 0 }, { 185, 0 }, { 410, 125 } }) },
		{ U"Petal Cut",
			PAINT(Pattern::PolkaDot{ ColorF{ 0.91, 0.55, 0.47 }, ColorF{ 1.0, 0.91, 0.81 }, 28, 1.25, 0_deg }),
			PAINT(Pattern::Stripe{ ColorF{ 1.0, 0.91, 0.81 }, ColorF{ 0, 0 }, 28, 1.0, 90_deg, { 0.25, 0 } }) },
		{ U"Tartan",
			PAINT(Pattern::Stripe{ ColorF{ 0.43, 0.16, 0.22 }, ColorF{ 0.09, 0.14, 0.20 }, 46, 1.0, 0_deg }),
			PAINT(Pattern::Stripe{ ColorF{ 0.84, 0.63, 0.35, 0.44 }, ColorF{ 0, 0 }, 29, 0.75, 90_deg }) },
		{ U"Kaleidoscope",
			PAINT(Pattern::Triangle{ ColorF{ 0.80, 0.67, 0.93 }, ColorF{ 0.96, 0.91, 0.99 }, 31, 0_deg }),
			PAINT(Pattern::Triangle{ ColorF{ 0.20, 0.65, 0.73, 0.32 }, ColorF{ 0, 0 }, 31, 60_deg, { 0.5, 0.25 } }) },
		{ U"Pearl Circuit",
			PAINT(Pattern::Grid{ ColorF{ 0.80, 0.67, 0.66 }, ColorF{ 0.99, 0.93, 0.90 }, 28, 0.13 }),
			PAINT(Pattern::PolkaDot{ ColorF{ 0.65, 0.42, 0.43 }, ColorF{ 0, 0 }, 28, 0.28 }) },
		{ U"Ember Mesh",
			PAINT(Pattern::HexGrid{ ColorF{ 0.38, 0.24, 0.22 }, ColorF{ 0.14, 0.09, 0.14 }, 24, 0.28, 0_deg }),
			PAINT(Pattern::Halftone{ ColorF{ 1.0, 0.47, 0.18, 0.85 }, ColorF{ 0, 0 }, 14, 0, 6, 30_deg, { 0, 0 }, { 170, 5 }, { 400, 110 } }) },
		{ U"Solar Static",
			PAINT(Pattern::Halftone{ ColorF{ 0.99, 0.73, 0.27 }, ColorF{ 0.15, 0.13, 0.23 }, 17, 0, 8.5, 45_deg, { 0, 0 }, { 150, 0 }, { 395, 110 } }),
			PAINT(Pattern::Stripe{ ColorF{ 0.87, 0.77, 1.0, 0.24 }, ColorF{ 0, 0 }, 9, 0.25, -45_deg }) },
		{ U"Argyle",
			PAINT(Pattern::Checker{ ColorF{ U"#19404F" }, ColorF{ U"#39877B" }, 36, 1, 1, 45_deg, { 0.5, 0.5 } }),
			PAINT(Pattern::DashedGrid{ ColorF{ U"#FFE6A7" }, ColorF{ 0, 0 }, 36, 1.6, 4, 0.68, 45_deg }) },
	};

	const Preset WavePresets[] =
	{
		{ U"Lagoon",
			PAINT(Pattern::Wave{ ColorF{ 0.12, 0.58, 0.52 }, ColorF{ 0.02, 0.22, 0.25 }, 30, 8, 10, 90, -35_deg }) },
		{ U"Coral",
			PAINT(Pattern::Wave{ ColorF{ 0.98, 0.50, 0.44 }, ColorF{ 1, 0.88, 0.80 }, 42, 18, 12, 125, 15_deg }) },
		{ U"Cross Current",
			PAINT(Pattern::Wave{ ColorF{ 0.18, 0.32, 0.49 }, ColorF{ 0.055, 0.10, 0.18 }, 32, 7, 7, 100, 20_deg }),
			PAINT(Pattern::Wave{ ColorF{ 0.40, 0.69, 0.79, 0.5 }, ColorF{ 0, 0 }, 32, 3, 7, 100, -20_deg }) },
		{ U"Porcelain",
			PAINT(Pattern::Wave{ ColorF{ 0.65, 0.79, 0.90 }, ColorF{ 0.96, 0.98, 1 }, 18, 2, 4, 110 }) },
		{ U"Citrus",
			PAINT(Pattern::Wave{ ColorF{ 0.67, 0.84, 0.19 }, ColorF{ 0.95, 0.98, 0.72 }, 38, 15, 14, 100, -15_deg }) },
		{ U"Midnight",
			PAINT(Pattern::Wave{ ColorF{ 0.16, 0.27, 0.42 }, ColorF{ 0.045, 0.07, 0.12 }, 27, 8, 9, 100, -20_deg }) },
		{ U"Lilac",
			PAINT(Pattern::Wave{ ColorF{ 0.72, 0.59, 0.88 }, ColorF{ 0.96, 0.92, 1 }, 22, 5, 7, 70, 30_deg }) },
		{ U"Gold Thread",
			PAINT(Pattern::Wave{ ColorF{ 0.60, 0.44, 0.20 }, ColorF{ 0.11, 0.095, 0.09 }, 14, 1.5, 3, 110, 12_deg }) },
		{ U"Radio",
			PAINT(Pattern::Wave{ ColorF{ U"#54EBD7" }, ColorF{ U"#122444" }, 40, 3, 13, 68 }),
			PAINT(Pattern::Wave{ ColorF{ U"#C2A2FF" }, ColorF{ 0, 0 }, 40, 3, 13, 68, 0_deg, { 34, 0 } }) },
		{ U"Ribbon",
			PAINT(Pattern::Wave{ ColorF{ U"#156589" }, ColorF{ U"#FAD8BC" }, 52, 18, 12, 134 }),
			PAINT(Pattern::Wave{ ColorF{ U"#FFA069" }, ColorF{ 0, 0 }, 52, 7, 12, 134 }) },
		{ U"Pleats",
			PAINT(Pattern::Wave{ ColorF{ U"#DAB1FF" }, ColorF{ U"#593599" }, 22, 7, 5, 84, 90_deg }),
			PAINT(Pattern::Wave{ ColorF{ U"#341F6B" }, ColorF{ 0, 0 }, 22, 3, 5, 84, 90_deg, { 6, 0 } }) },
		{ U"Foam",
			PAINT(Pattern::Wave{ ColorF{ U"#4EBAB7" }, ColorF{ U"#104B66" }, 32, 13, 6, 68 }),
			PAINT(Pattern::Wave{ ColorF{ U"#D3FFF2" }, ColorF{ 0, 0 }, 32, 3, 6, 68, 0_deg, { 0, -5 } }) },
		{ U"Vinyl",
			PAINT(Pattern::Wave{ ColorF{ U"#FFBD45" }, ColorF{ U"#2E1A39" }, 22, 1.8, 9, 118, -21_deg }),
			PAINT(Pattern::Wave{ ColorF{ U"#FF794A" }, ColorF{ 0, 0 }, 22, 2.4, 8, 84, -21_deg }) },
		{ U"Flare",
			PAINT(Pattern::Wave{ ColorF{ U"#E84854" }, ColorF{ U"#FFF3D1" }, 72, 18, 25, 172 }),
			PAINT(Pattern::Wave{ ColorF{ U"#FF9E47" }, ColorF{ 0, 0 }, 72, 18, 25, 172, 0_deg, { 0, 19 } }) },
		{ U"Echo",
			PAINT(Pattern::Wave{ ColorF{ 0.75, 0.60, 0.81 }, ColorF{ 0.96, 0.92, 0.97 }, 36, 8, 9, 100 }),
			PAINT(Pattern::Wave{ ColorF{ 0.48, 0.32, 0.62, 0.65 }, ColorF{ 0, 0 }, 36, 2, 9, 100, 0_deg, { 0, 9 } }) },
		{ U"Straight",
			PAINT(Pattern::Wave{ ColorF{ 0.22, 0.33, 0.49 }, ColorF{ 0.10, 0.16, 0.27 }, 22, 5, 0, 80, -25_deg }) },
	};

	const Preset RipplePresets[] =
	{
		{ U"Record",
			PAINT(Pattern::Ripple{ ColorF{ U"#565275" }, ColorF{ U"#19192E" }, 6, 1.3, { 334, 52 } }),
			PAINT(Pattern::Ripple{ ColorF{ U"#EA6E72" }, ColorF{ 0, 0 }, 160, 66, { 334, 52 } }) },
		{ U"Solar wind",
			PAINT(Pattern::Ripple{ ColorF{ U"#FF7257" }, ColorF{ U"#461E45" }, 36, 12, { 360, -35 } }),
			PAINT(Pattern::Ripple{ ColorF{ U"#FFCE78" }, ColorF{ 0, 0 }, 36, 6, { 360, -35 }, 11 }) },
		{ U"Interference",
			PAINT(Pattern::Ripple{ ColorF{ 0.18, 0.32, 0.49 }, ColorF{ 0.055, 0.10, 0.18 }, 22, 5, { 55, 60 } }),
			PAINT(Pattern::Ripple{ ColorF{ 0.40, 0.69, 0.79, 0.5 }, ColorF{ 0, 0 }, 22, 3, { 315, 60 } }) },
		{ U"Sunrise",
			PAINT(Pattern::Ripple{ ColorF{ 0.96, 0.69, 0.20 }, ColorF{ 1, 0.95, 0.74 }, 36, 16, { 190, 240 } }) },
		{ U"Orbit",
			PAINT(Pattern::Ripple{ ColorF{ 0.73, 0.59, 0.84 }, ColorF{ 0.96, 0.92, 0.98 }, 32, 7, { 265, 68 } }),
			PAINT(Pattern::Ripple{ ColorF{ 0.48, 0.32, 0.62, 0.7 }, ColorF{ 0, 0 }, 32, 2, { 265, 68 }, 9 }) },
		{ U"Sonar",
			PAINT(Pattern::Ripple{ ColorF{ 0.13, 0.60, 0.42 }, ColorF{ 0.025, 0.13, 0.12 }, 18, 2, { 275, 65 } }) },
		{ U"Overtone",
			PAINT(Pattern::Ripple{ ColorF{ U"#F7786F" }, ColorF{ U"#152749" }, 29, 5, { 180, 130 } }),
			PAINT(Pattern::Ripple{ ColorF{ U"#78E7D4" }, ColorF{ 0, 0 }, 28, 4, { 247, 130 } }) },
		{ U"Eclipse",
			PAINT(Pattern::Ripple{ ColorF{ 0.20, 0.32, 0.49 }, ColorF{ 0.045, 0.07, 0.12 }, 28, 9, { 280, 55 }, 14 }) },
	};

	const Preset WeavePresets[] =
	{
		{ U"Rattan",
			PAINT(Pattern::Weave{ ColorF{ U"#B66137" }, ColorF{ U"#FFDF9E" }, 32, 14, 3, 45_deg }),
			PAINT(Pattern::Grid{ ColorF{ U"#FFE2A355" }, ColorF{ 0, 0 }, 32, 0.18, 45_deg, { 0.5, 0.5 } }) },
		{ U"Carbon",
			PAINT(Pattern::Weave{ ColorF{ 0.22, 0.27, 0.34 }, ColorF{ 0.075, 0.095, 0.13 }, 20, 12, 2, 45_deg }) },
		{ U"Gold braid",
			PAINT(Pattern::Weave{ ColorF{ U"#FFA83C" }, ColorF{ U"#382046" }, 36, 18, 3, 15_deg }),
			PAINT(Pattern::Weave{ ColorF{ U"#FFF0A8" }, ColorF{ 0, 0 }, 36, 8, 8, 15_deg }) },
		{ U"Linen",
			PAINT(Pattern::Weave{ ColorF{ 0.77, 0.70, 0.59 }, ColorF{ 0.96, 0.94, 0.88 }, 20, 7, 2 }) },
		{ U"Rose",
			PAINT(Pattern::Weave{ ColorF{ 0.87, 0.62, 0.68 }, ColorF{ 1, 0.91, 0.91 }, 28, 14, 3, 45_deg }) },
		{ U"Basket",
			PAINT(Pattern::Weave{ ColorF{ 0.79, 0.55, 0.26 }, ColorF{ 0.99, 0.90, 0.72 }, 36, 20, 8 }) },
		{ U"Oblique",
			PAINT(Pattern::Weave{ ColorF{ 0.35, 0.66, 0.59 }, ColorF{ 0.88, 0.96, 0.89 }, 34, 18, 4, -25_deg }) },
		{ U"Grid",
			PAINT(Pattern::Weave{ ColorF{ 0.72, 0.59, 0.84 }, ColorF{ 0.96, 0.92, 0.98 }, 24, 6, 0, 12_deg }) },
	};

	const Preset TruchetPresets[] =
	{
		{ U"Switchback",
			PAINT(Pattern::Truchet{ ColorF{ U"#FDF1CD" }, ColorF{ U"#107873" }, 42, 16, 0_deg, {}, Pattern::Truchet::Layout::Random, 23 }),
			PAINT(Pattern::Truchet{ ColorF{ U"#107873" }, ColorF{ 0, 0 }, 42, 6, 0_deg, {}, Pattern::Truchet::Layout::Random, 23 }) },
		{ U"Neon tube",
			PAINT(Pattern::Truchet{ ColorF{ U"#944288" }, ColorF{ U"#19152D" }, 38, 10, 0_deg, {}, Pattern::Truchet::Layout::Random, 3 }),
			PAINT(Pattern::Truchet{ ColorF{ U"#FFABBC" }, ColorF{ 0, 0 }, 38, 3, 0_deg, {}, Pattern::Truchet::Layout::Random, 3 }) },
		{ U"Key lime",
			PAINT(Pattern::Truchet{ ColorF{ U"#D4FF63" }, ColorF{ U"#1B4238" }, 54, 19, 0_deg, {}, Pattern::Truchet::Layout::Random, 17 }) },
		{ U"Loops",
			PAINT(Pattern::Truchet{ ColorF{ 0.87, 0.58, 0.67 }, ColorF{ 1, 0.91, 0.91 }, 34, 7, 0_deg, {}, Pattern::Truchet::Layout::Alternating }) },
		{ U"Labyrinth",
			PAINT(Pattern::Truchet{ ColorF{ 0.25, 0.32, 0.40 }, ColorF{ 0.06, 0.085, 0.12 }, 24, 6, 45_deg, {}, Pattern::Truchet::Layout::Random, 0x7FC00001u }) },
		{ U"Jade",
			PAINT(Pattern::Truchet{ ColorF{ 0.35, 0.66, 0.59 }, ColorF{ 0.88, 0.96, 0.89 }, 54, 13, -25_deg, {}, Pattern::Truchet::Layout::Uniform }) },
		{ U"Pearls",
			PAINT(Pattern::Truchet{ ColorF{ 0.72, 0.59, 0.84 }, ColorF{ 0.96, 0.92, 0.98 }, 30, 12, 45_deg, {}, Pattern::Truchet::Layout::Alternating }) },
		{ U"Orbit",
			PAINT(Pattern::Truchet{ ColorF{ 0.24, 0.69, 0.78 }, ColorF{ 0.065, 0.15, 0.22 }, 18.4, 3.3, 0_deg, { 0, 18.4 }, Pattern::Truchet::Layout::Alternating }) },
	};

	const Preset BurstPresets[] =
	{
		{ U"Rare drop",
			PAINT(Pattern::Burst{ ColorF{ U"#8860DF" }, ColorF{ U"#6940BF" }, 14, 0.46, { 326, 50 } }) },
		{ U"Sunset pass",
			PAINT(Pattern::Burst{ ColorF{ U"#FFA563" }, ColorF{ U"#FF815E" }, 26, 0.48, { 305, 146 } }) },
		{ U"Shutter",
			PAINT(Pattern::Burst{ ColorF{ U"#FAE8AD" }, ColorF{ U"#195A61" }, 9, 0.68, { 210, 52 }, 9_deg }) },
		{ U"Starlight",
			PAINT(Pattern::Burst{ ColorF{ U"#6EA7FA" }, ColorF{ U"#191B4C" }, 52, 0.11, { 345, 51 } }) },
		{ U"Canopy",
			PAINT(Pattern::Burst{ ColorF{ U"#F26155" }, ColorF{ U"#FFF3DA" }, 6, 0.5, { 120, 5 }, 15_deg }) },
		{ U"Footlights",
			PAINT(Pattern::Burst{ ColorF{ U"#BCD0FF" }, ColorF{ U"#6555CC" }, 36, 0.22, { 210, 240 } }) },
		{ U"Aperture",
			PAINT(Pattern::Burst{ ColorF{ U"#F7C957" }, ColorF{ U"#29143F" }, 20, 0.48, { 210, 52 } }),
			PAINT(Pattern::Burst{ ColorF{ U"#FD6C53" }, ColorF{ 0, 0 }, 20, 0.19, { 210, 52 }, 6_deg }) },
		{ U"Comet",
			PAINT(Pattern::Burst{ ColorF{ U"#793178" }, ColorF{ U"#231841" }, 32, 0.47, { -120, 50 } }),
			PAINT(Pattern::Halftone{ ColorF{ U"#FF9BAA" }, ColorF{ 0, 0 }, 10, 0, 4, 45_deg, {}, { 180, 52 }, { 430, 52 } }) },
	};

	// Foregrounds are independent of the patterns. All coordinates are local to the swatch.
	constexpr ColorF C(StringView hex) { return ColorF{ hex }; }

	void Gem(const ArtworkFonts& fonts)
	{
		fonts.hud(U"Rare crystal").draw(31, 26, 20);
		for (int i = 0; i < 3; ++i)
			Shape2D::Star(10, { 38.0 + 25 * i, 73 }).draw(C(U"#FFDE6C"));
		for (auto p : { Vec2{ 267, 24 }, Vec2{ 375, 66 }, Vec2{ 367, 15 } })
			Shape2D::NStar(4, 8, 2, p).draw(C(U"#FFF3B5"));
		const Vec2 a{ 280, 40 }, b{ 302, 16 }, c{ 350, 16 }, d{ 372, 40 }, e{ 326, 88 };
		Triangle{ a, d, e.movedBy(0, 5) }.draw(C(U"#45239D"));
		Quad{ a, b, c, d }.draw(C(U"#C8FFFF"));
		Triangle{ a, d, e }.draw(C(U"#23A7F0"));
		Triangle{ a, { 307, 40 }, e }.draw(C(U"#76DFFF"));
		Triangle{ { 345, 40 }, d, e }.draw(C(U"#1573DB"));
		Triangle{ { 307, 40 }, { 345, 40 }, { 326, 16 } }.draw(C(U"#60E4FF"));
		Triangle{ a, { 307, 40 }, b }.draw();
		Triangle{ { 345, 40 }, d, c }.draw(C(U"#83EDFF"));
	}

	void Sunset(const ArtworkFonts& fonts)
	{
		Circle{ 305, 53, 30 }.draw(C(U"#FFE59C"));
		Triangle{ { 90, 89 }, { 204, 37 }, { 340, 89 } }.draw(C(U"#BC5360"));
		Triangle{ { 189, 89 }, { 259, 59 }, { 386, 89 } }.draw(C(U"#9D4560"));
		Quad{ { 251, 89 }, { 375, 35 }, { 420, 58 }, { 420, 89 } }.draw(C(U"#733653"));
		Quad{ { 0, 67 }, { 66, 54 }, { 239, 91 }, { 0, 91 } }.draw(C(U"#66304E"));
		RectF{ 0, 79, 420, 25 }.rounded(12).draw(C(U"#3D2B47"));
		RectF{ 0, 79, 420, 13 }.draw(C(U"#3D2B47"));
		fonts.hud(U"STAGE   03").draw(18, 22, 15, C(U"#632943"));
		fonts.title(U"SUNSET   PASS").drawAt(13, 210, 91, C(U"#FFE5D0"));
	}

	void TimeTrial(const ArtworkFonts& fonts)
	{
		Quad{ { 29, 12 }, { 305, 12 }, { 259, 92 }, { 12, 92 } }.draw(C(U"#FDD949"));
		for (int x : { 316, 341 })
			Quad{ { x, 12 }, { x + 14, 12 }, { x - 32, 92 }, { x - 46, 92 } }.draw(C(U"#FC514B"));
		fonts.display(U"TIME TRIAL").drawAt(33, 151, 52, C(U"#141930"));
	}

	void Radar(const ArtworkFonts& fonts)
	{
		const Vec2 center{ 302, 52 };
		Circle{ center, 48 }.drawPie(24_deg, 53_deg, C(U"#58E3B05E"));
		Line{ center, center.movedBy(46, -11) }.draw(2, C(U"#70F6C3"));
		for (auto p : { Vec2{ 333, 32 }, Vec2{ 277, 65 }, Vec2{ 296, 18 } })
			Circle{ p, 3.5 }.draw(C(U"#D7FF8E"));
		fonts.hud(U"03").draw(40, 23, 9, C(U"#AAFFDE"));
		fonts.title(U"SIGNALS").draw(13, 26, 65, C(U"#AAFFDE"));
	}

	void Honey(const ArtworkFonts& fonts)
	{
		const auto dark = C(U"#502736");
		fonts.display(U"Honey Rush").drawAt(36, 125, 52, dark);
		for (int x : { 307, 335 })
			Circle{ x, 32, 15 }.draw(C(U"#FFF9D8")).drawFrame(3, dark);
		Ellipse{ 323, 59, 37, 24 }.draw(C(U"#FFB723")).drawFrame(4, dark);
		Line{ 304, 39, 304, 79 }.draw(8, dark);
		Line{ 320, 36, 320, 82 }.draw(8, dark);
		Circle{ 343, 55, 4 }.draw(dark);
	}

	void Record(const ArtworkFonts& fonts)
	{
		Circle{ 334, 52, 30 }.draw(C(U"#F6726B"));
		Circle{ 334, 52, 24 }.drawFrame(1, C(U"#FFCFA9"));
		Circle{ 334, 52, 5 }.draw(C(U"#19192E"));
		fonts.title(U"NOW PLAYING").draw(12, 26, 20, C(U"#FFA099"));
		fonts.hud(U"Night Drive").draw(31, 24, 43);
	}

	void Combo(const ArtworkFonts& fonts)
	{
		const Transformer2D tilt{ Mat3x2::Rotate(-5_deg, { 210, 52 }) };
		const auto text = fonts.display(U"PERFECT!");
		text.drawAt(48, 213, 55, C(U"#FA5488"));
		text.drawAt(48, 210, 51, C(U"#1B1948"));
	}

	void Regatta(const ArtworkFonts& fonts)
	{
		Circle{ 340, 39, 26 }.draw(C(U"#FFCA62"));
		Triangle{ { 318, 11 }, { 318, 65 }, { 277, 65 } }.draw();
		Triangle{ { 323, 28 }, { 351, 65 }, { 323, 65 } }.draw(C(U"#FC6E5E"));
		Quad{ { 272, 70 }, { 358, 70 }, { 342, 83 }, { 288, 83 } }.draw(C(U"#19364C"));
		fonts.display(U"Island Hop").draw(36, 24, 27, C(U"#153453"));
	}

	const Preset ShowcasePresets[] =
	{
		{ U"Item reward", BurstPresets[0].base, none, Gem },
		{ U"Stage select", BurstPresets[1].base, none, Sunset },
		{ U"Race mode", CheckerPresets[1].base, none, TimeTrial },
		{ U"Radar",
			PAINT(Pattern::Grid{ ColorF{ U"#1B494D" }, ColorF{ U"#0B262F" }, 18, 0.1 }),
			PAINT(Pattern::Ripple{ ColorF{ U"#348477" }, ColorF{ 0, 0 }, 20, 1.4, { 302, 52 } }), Radar },
		{ U"Title screen",
			PAINT(Pattern::HexGrid{ ColorF{ U"#ECA635" }, ColorF{ U"#FFDB68" }, 21, 0.18 }), none, Honey },
		{ U"Music player", RipplePresets[0].base, none, Record },
		{ U"Combo bonus",
			PAINT(Pattern::Halftone{ ColorF{ U"#BB50B1" }, ColorF{ U"#FFE883" }, 13, 0, 6.5, 45_deg, {}, { 160, 50 }, { 12, 0 } }),
			PAINT(Pattern::Halftone{ ColorF{ U"#FB784C" }, ColorF{ 0, 0 }, 13, 0, 6.5, 45_deg, {}, { 260, 50 }, { 408, 104 } }), Combo },
		{ U"World map",
			PAINT(Pattern::Wave{ ColorF{ U"#87DBE2" }, ColorF{ U"#C3F6EE" }, 25, 6, 5, 68 }), none, Regatta },
	};

# undef PAINT

	struct Collection
	{
		StringView name;
		std::span<const Preset> presets;
		size_t preview = 0;
		Vec2 cropOrigin{ 0, 0 };
	};

	const Collection Collections[]{
		{ U"Halftone", HalftonePresets },
		{ U"PolkaDot", PolkaDotPresets },
		{ U"Stripe", StripePresets },
		{ U"Grid", GridPresets },
		{ U"DashedGrid", DashedGridPresets, 4 },
		{ U"Checker", CheckerPresets, 1 },
		{ U"Triangle", TrianglePresets },
		{ U"HexGrid", HexGridPresets, 3 },
		{ U"Wave", WavePresets },
		{ U"Ripple", RipplePresets, 5, { 229, 32 } },
		{ U"Weave", WeavePresets },
		{ U"Truchet", TruchetPresets },
		{ U"Layers", LayersPresets, 0, { 255, 0 } },
		{ U"Burst", BurstPresets, 2, { 164, 19 } },
		{ U"Showcase", ShowcasePresets, 0, { 280, 17 } },
	};
	constexpr size_t Count = std::size(Collections);
	constexpr size_t CardsPerPage = 8;

	PatternParameters Animate(PatternParameters p, const double time, const Float2 scroll)
	{
		if (p.type == PatternType::Burst)
		{
			// In pattern space the center is (0, 0), even if it's outside the swatch.
			p.uvTransform = p.uvTransform.rotated(-time * 8_deg);
		}
		else if (p.type == PatternType::Ripple)
		{
			p.param1 += static_cast<float>(std::fmod(time * 0.35, 1.0));
		}
		else
		{
			auto& m = p.uvTransform;
			const Float2 shift{ m._11 * scroll.x + m._21 * scroll.y, m._12 * scroll.x + m._22 * scroll.y };
			m._31 -= shift.x;
			m._32 -= shift.y;
			if (p.type == PatternType::Halftone)
			{
				// Keep the radius field fixed while moving the lattice.
				p.extraParams.z += (p.extraParams.x * shift.x + p.extraParams.y * shift.y);
			}
		}
		return p;
	}

	String BackgroundCode(const Preset& preset)
	{
		String result = U"{\n    const auto panel = RectF{ 0, 0, 420, 104 }.rounded(12);\n";
		const auto append = [&](const Paint& layer)
		{
			result += U"    panel.draw(";
			result += layer.code;
			result += U");\n";
		};
		append(preset.base);
		if (preset.overlay) { append(*preset.overlay); }
		return result + U"}\n";
	}

	constexpr ColorF Light = C(U"#F3F5FA");
	constexpr ColorF Muted = C(U"#A4AEC2");
	constexpr ColorF Mint = C(U"#83E5C8");

	bool Button(const Font& ui, StringView text, const RectF& rect, bool active, bool capture)
	{
		const bool hovered = (!capture && rect.mouseOver());
		if (hovered) { Cursor::RequestStyle(CursorStyle::Hand); }
		rect.rounded(8).draw(active ? Mint : C(hovered ? U"#3A4052" : U"#262C3B"));
		ui(text).drawAt(15, rect.center(), active ? C(U"#102022") : Light);
		return (hovered && MouseL.down());
	}

	void Sidebar(const Font& ui, const Font& title, size_t& index, size_t& page, bool capture)
	{
		Rect{ 0, 0, 190, 700 }.draw(C(U"#1A1E29"));
		for (int i = 0; i < 3; ++i)
			Line{ 24 + 8 * i, 43, 32 + 8 * i, 25 }.draw(5, i == 1 ? Light : Mint);
		title(U"Patterns").draw(23, 61, 16, Light);
		for (size_t row = 0; row < Count; ++row)
		{
			const size_t i = ((row + Count - 1) % Count); // Showcase first. Keep capture indices stable.
			const RectF rect{ 10, 69 + row * 41, 170, 37 };
			const bool hovered = (!capture && rect.mouseOver());
			if (hovered)
			{
				Cursor::RequestStyle(CursorStyle::Hand);
				if (MouseL.down()) { index = i; page = 0; }
			}
			const bool active = (index == i);
			if (active || hovered) { rect.rounded(8).draw(C(active ? U"#304443" : U"#272D3B")); }
			const auto& collection = Collections[i];
			const auto& sample = collection.presets[collection.preview];
			{
				const Transformer2D thumbnail{ Mat3x2::Translate(-collection.cropOrigin).scaled(0.35).translated(20, rect.y + 7) };
				const RoundRect crop{ collection.cropOrigin, 92, 66, 13 };
				crop.draw(sample.base.pattern);
				if (sample.overlay) { crop.draw(sample.overlay->pattern); }
				if (sample.artwork) { Shape2D::Star(25, crop.center()).draw(C(U"#FFDE6C")); }
			}
			ui(collection.name).draw(15, 64, rect.y + 7, active ? Mint : Light);
		}
	}
}

void Main()
{
	Window::Resize(1112, 700);
	Window::SetTitle(U"Pattern collection");
	Scene::Configure(SceneConfig::Fixed({ 1112, 700 }));
	Scene::SetBackground(C(U"#11141D"));
	const ArtworkFonts fonts;
	const Font ui{ FontMethod::MSDF, 28, Typeface::Medium };
	const auto& args = System::GetCommandLineArgs();
	const bool captureAll = args.contains(U"--capture-all");
	const bool capture = (captureAll || args.contains(U"--capture"));
	bool animate = args.contains(U"--animate"), artwork = !args.contains(U"--plain");
	double time = 0, noticeUntil = 0;
	size_t index = Count - 1, page = 0;
	int32 frames = 0;
	for (const auto& arg : args)
	{
		for (size_t i = 0; i < Count; ++i)
		{
			if (arg == Format(U"--collection=", Collections[i].name)) { index = i; }
		}
		if (arg.starts_with(U"--page="))
		{
			if (const auto n = ParseOpt<uint32>(arg.substr(7)); n && (*n > 0)) { page = (*n - 1); }
		}
	}
	page = Min(page, (Collections[index].presets.size() - 1) / CardsPerPage);
	if (captureAll) { index = page = 0; }

	while (System::Update())
	{
		if (capture && ScreenCapture::HasNewFrame())
		{
			ScreenCapture::GetFrame().save(Format(U"pattern-collection-", index, U"-", page, U".png"));
			if (!captureAll) { return; }
			if (++page * CardsPerPage >= Collections[index].presets.size())
			{
				page = 0;
				if (++index == Count) { return; }
			}
			frames = 0;
			time = 0;
		}

		if (!capture && KeyLeft.down()) { index = (index + Count - 1) % Count; page = 0; }
		if (!capture && KeyRight.down()) { index = (index + 1) % Count; page = 0; }
		Sidebar(ui, fonts.title, index, page, capture);
		const auto& collection = Collections[index];
		fonts.title(collection.name).draw(27, 218, 15, Light);
		const size_t pages = (collection.presets.size() + CardsPerPage - 1) / CardsPerPage;
		if (pages > 1)
		{
			const bool prev = Button(ui, U"<", { 330, 20, 32, 32 }, false, capture);
			const bool next = Button(ui, U">", { 426, 20, 32, 32 }, false, capture);
			if (prev || (!capture && KeyPageUp.down())) { page = (page + pages - 1) % pages; }
			if (next || (!capture && KeyPageDown.down())) { page = (page + 1) % pages; }
			ui(page + 1, U" / ", pages).drawAt(15, 394, 36, Muted);
		}
		if (collection.name == U"Showcase")
		{
			if (Button(ui, U"Artwork", { 816, 20, 94, 32 }, artwork, capture) || (!capture && KeyA.down()))
				artwork = !artwork;
		}
		if (Button(ui, animate ? U"Pause" : U"Play", { 920, 20, 76, 32 }, animate, capture)
			|| (!capture && KeySpace.down())) { animate = !animate; }
		if (Button(ui, U"Reset", { 1006, 20, 76, 32 }, false, capture)
			|| (!capture && KeyR.down())) { animate = false; time = 0; }
		if (animate) { time += capture ? (1.0 / 60.0) : Scene::DeltaTime(); }
		const Float2 scroll{ static_cast<float>(28.0 * std::sin(time * 0.55)),
			static_cast<float>(18.0 * std::sin(time * 0.31)) };

		const auto visible = collection.presets.subspan(page * CardsPerPage,
			Min(CardsPerPage, collection.presets.size() - page * CardsPerPage));
		for (size_t i = 0; i < visible.size(); ++i)
		{
			const auto& preset = visible[i];
			const Transformer2D local{ Mat3x2::Translate(218 + (i % 2) * 444, 73 + (i / 2) * 146), TransformCursor::Yes };
			const RoundRect panel{ 0, 0, 420, 104, 12 };
			panel.draw(Animate(preset.base.pattern, time, scroll));
			if (preset.overlay) { panel.draw(Animate(preset.overlay->pattern, time, scroll)); }
			if (artwork && preset.artwork) { preset.artwork(fonts); }
			if (!capture && panel.mouseOver())
			{
				Cursor::RequestStyle(CursorStyle::Hand);
				panel.drawFrame(0, 2, Mint);
				if (MouseL.down())
				{
					Clipboard::SetText(BackgroundCode(preset));
					noticeUntil = Scene::Time() + 1.5;
				}
			}
			ui(preset.name).draw(15, 1, 110, Light);
			const auto& base = preset.base.pattern;
			Circle{ 412, 122, 6 }.draw(ColorF{ base.backgroundColor }).drawFrame(1, ColorF{ 1, 0.22 });
			Circle{ 395, 122, 6 }.draw(ColorF{ base.primaryColor }).drawFrame(1, ColorF{ 1, 0.22 });
			if (preset.overlay)
			{
				const bool same = (base.type == preset.overlay->pattern.type);
				ui(preset.base.type, same ? U" \u00D7 2" : U" + ", same ? U"" : preset.overlay->type)
					.draw(13, Anchor::MiddleRight, 360, 122, Muted);
				Circle{ 378, 122, 6 }.draw(ColorF{ preset.overlay->pattern.primaryColor }).drawFrame(1, ColorF{ 1, 0.22 });
			}
			else if (preset.artwork)
			{
				ui(preset.base.type).draw(13, Anchor::MiddleRight, 377, 122, Muted);
			}
		}
		const bool copied = Scene::Time() < noticeUntil;
		ui(copied ? U"Background code copied" : U"Click a swatch to copy its background code").draw(14, 218, 661, copied ? Mint : Muted);
		ui(U"Space   Play / Pause      R   Reset").draw(14, 859, 661, Muted);
		if (capture && (++frames == (animate ? 90 : 3))) { ScreenCapture::RequestCurrentFrame(); }
	}
}
```
