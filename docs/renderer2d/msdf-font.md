# MSDF font rendering

[MSDFGlyphRenderer.cpp](../../Siv3D/src/Siv3D/Font/GlyphRenderer/MSDFGlyphRenderer.cpp)
packs two distance fields into one RGBA8 atlas. Keep the decoding in
[2d.metal](../../macOS/App/engine/shader/metal/2d.metal) and
[2d.hlsl](../../WindowsDesktop/App/engine/shader/d3d11/2d.hlsl) in sync.

## Choosing the distance range

The [msdfgen range](../../Siv3D/src/ThirdParty/msdfgen/core/Range.hpp) is the
**full** width `R`. Keep ±8 texels for RGB (`MSDF_PixelRange = 16`).
Increasing it trades precision on every glyph for extra reach on wide strokes.
For example, a 4% outside stroke at base size 60 needs only 2.4 texels. At
1:1 the shader reserves half a pixel for antialiasing, so ±4 leaves little
room at larger base sizes (4% at 96 already needs 3.84 texels).

- With RGBA8, adjacent decoded values differ by `R / 255` texels before
  filtering. At 4× magnification that represents about 0.25 screen pixels for
  `R = 16` and 0.50 for `R = 32`. Bilinear interpolation smooths the steps.
  To isolate packing error, compare coverage against the same clamped float
  field before packing, filtering RGB **before** taking the median. Sample
  fractional positions and measure partially covered pixels separately from
  solid areas. RGB packing truncates `256 × value` and saturates,
  which differs from [msdfgen's rounding](../../Siv3D/src/ThirdParty/msdfgen/core/pixel-conversion.hpp).
- Range alone leaves glyph dimensions unchanged. Vary padding separately when
  timing uncached glyph generation. Include acute tips in visual checks.
  A sharp RGB outline can project much farther than its nominal width at a
  corner. The MTSDF alpha channel stores true distance and gives round corners.
- The `Print` offset of 0.04 represents 0.64 texels at the current RGB range.
  Verify this shader separately when changing RGB.

## MTSDF alpha and custom shaders

For [MSDFGlyph](../../Siv3D/include/Siv3D/MSDFGlyph.hpp) and the MSDF atlas
returned by [Font](../../Siv3D/include/Siv3D/Font.hpp), sample normalized
channels as linear data. Positive distances are inside the glyph.

| Field | Distance in atlas texels | Use |
|---|---|---|
| RGB | `16 × median(r, g, b) − 8` | Sharp fill, inner edges, original outlines and hard shadows, Print |
| A | `24 × a − 16` | True signed distance for round outer edges, soft shadows and glow |

**Migration.** Replace `16 × a − 8` in custom shaders and regenerate saved
glyphs that use A. Their clipped values cannot recover the extended range.
The edge is now byte 170. Existing `Glow` feeds `saturate(3 × a − 1)` to
its original exponent to preserve the 8-texel falloff. Quantization and
filtering near the previous cutoff can still change the result slightly.

Repack A from the **unclamped** float returned by `generateMTSDF`, before
conversion to bytes. This preserves RGB error correction and gives the
outer edge 16 texels of reach with a single glyph generation. Rounding to
the nearest byte gives a step of 0.094 texels versus 0.125 for ±16. Keeping
8 texels inside lets a symmetric soft shadow of radius 8 reach full opacity.
An inside limit of 4 would cap it at `smoothstep(-8, 8, 4) = 0.84375`.

## TextStyle units and migration

[TextStyle](../../Siv3D/include/Siv3D/TextStyle.hpp) expresses inner and outer
widths, shadow offsets, blur and outer glow radii as percentages of the
requested font size. Changing the draw size scales them together when reusing a
style across fonts with different atlas base sizes. Local and camera transforms
then apply to the whole result.

**Breaking change for existing styles.** The C++ signatures still accept the
old numbers, so builds alone cannot detect missed conversions. To preserve
the previous appearance, multiply each outline width (including a single
total width) by `25` and each shadow component by `100 / 64` (1.5625).
Apply the same conversion to stored values and direct member assignments.
For example, `Outline(0, 0.16)` becomes `Outline(0, 4)`, and a shadow
offset of `{ 0, 3 }` becomes `{ 0, 4.6875 }`. Glow and spacing retain their
units.

For an atlas base size `B`, [TextStyle.ipp](../../Siv3D/include/Siv3D/detail/TextStyle.ipp)
converts one percentage point to `B / 100` texels. The shadow offset in
`g_sdfParam.zw` uses these texels directly. For `xy`, use the following
units with inner width `i`, outer width `o` and radius `r` in texels.

| Style family | x | y |
|---|---|---|
| Sharp outline, with or without shadow | `0.5 + i / 16` | `0.5 − o / 16` |
| Round outline, with or without shadow | `0.5 + i / 16` | `o`, limited to 16 |
| SoftShadow, OuterGlow | `r`, limited to 8 and 16 respectively | reciprocal of the limited radius, zero at zero |
| Glow | `1 / (strength × B / 64)` | unused |

### Choosing glyph padding

Allow for the translated outline on the side towards the shadow. A starting
estimate for `bufferThickness` in atlas texels is
`ceil(B × (outer + max(abs(offset.x), abs(offset.y))) / 100) + 1`
with one extra texel for filtering. Substitute the radius for `outer` for
soft shadows and outer glow. Check small draw sizes, sharp corners
and shears visually. A smaller base size permits a larger relative outline
before distance saturation, at the cost of detail in complex glyphs.
Increasing padding alone cannot extend the encoded distance.

Choose padding when constructing each [Font](../../Siv3D/include/Siv3D/Font.hpp),
including fallbacks. [GlyphCacheManager](../../Siv3D/src/Siv3D/Font/GlyphCache/GlyphCacheManager.cpp)
retains existing glyphs when the setting changes. Padding affects atlas area.
[`drawAt()` centers the layout](text-layout.md#横書きの計測と描画), which excludes
texture padding. Use a fixed `drawBase()`
origin and identical cache insertion order for pixel comparisons. A change in
atlas coordinates can introduce small differences even with identical RGB.
Padding cannot prevent adjacent letters from covering each other at very
large widths. Check character spacing separately.

## Derivatives, `g_sdfParam`, and color composition

- For atlas size `T` and `F = fwidth(uv)`, `MSDF_Init` uses
  `s = max(1, sum(8 / (T * F)))`. Pairing dimensions with derivatives handles
  rectangular and non-power-of-two atlases under rotation and nonuniform
  scaling. The one-pixel lower bound keeps atlas padding with RGB median
  zero transparent under strong minification. For A, use the same screen
  pixels per texel computed **before** the lower bound and apply the bound
  independently for the 24-texel range.
- The outer threshold must leave half a screen pixel for antialiasing before
  the encoded distance bottoms out. For a sampled RGB median `d`, capping
  coverage at `d * s` is equivalent to raising the threshold to at least
  `0.5 / s` without another division. This applies to the outline and its
  shifted shadow, including `Print` before the square root. Apply the same
  cap using A and its own scale for round edges.
- RGB and A can disagree at acute corners. Limit round coverage to the sharp
  glyph coverage plus the outer width in screen pixels, keeping at least the
  sharp coverage. This preserves the fill and avoids a pop at zero width.
  Use the same rule for the shifted silhouette. SoftShadow and OuterGlow
  use distance falloff per glyph. Below one screen pixel of radius they
  fade to a hard shadow and plain text respectively.
- `Print` uses `sqrt`-alpha grayscale composition and ignores style colors
  and `ColorAdd`.
- [DrawableTextDrawing](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp) updates
  the scaled parameters when a fallback changes the MSDF base size and restores
  the outer parameters after a nested draw. Two fonts can use the same pixel
  shader and still need different parameters.
- All outline shaders assign the fill its full coverage and the outline
  only the remaining coverage. Multiplying both by outer coverage would
  darken antialiased edges at zero width. The VS applies `ColorMul` to the
  fill. The PS premultiplies `g_patternBackgroundColorMul` to tint the PMA
  style colors and applies `ColorAdd` once to the composite.

## Vendored `msdfgen` and validation

- [src/ThirdParty/msdfgen](../../Siv3D/src/ThirdParty/msdfgen) bundles upstream
  `core/`, `msdfgen.h`, and `ext/resolve-shape-geometry.{h,cpp}` (`SkPathBuilder`
  adapter registered in both platform projects). FreeType loads the outline.
  The [Skia PathOps subset](../development/third-party.md#skia) resolves
  intersecting contours before MSDF generation.
  On updates, preserve local Skia include paths, `[[maybe_unused]]` attributes
  in `MSDFErrorCorrection.cpp`, `edge-segments.cpp`, and `edge-selectors.cpp`,
  and static/C++11/Skia settings in `msdfgen-config.h`, updating `ThirdParty.md`
  and `LicenseList.hpp`.
- Focused tests: `./macOS/run-tests.sh '--test-case=MSDFFont*'`
  ([Test_MSDFFont.cpp](../../Test/Test_MSDFFont.cpp)). Compare the
  [TextStyle gallery](../../Test/Manual/TextStyle.md) on both backends.
  Regenerate Windows shader binaries per
  [backend shader maintenance](patterns.md#backend-shader-maintenance).
