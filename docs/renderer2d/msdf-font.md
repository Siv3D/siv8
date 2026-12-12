# MSDF font rendering

[MSDFGlyphRenderer.cpp](../../Siv3D/src/Siv3D/Font/GlyphRenderer/MSDFGlyphRenderer.cpp)
encodes a `16`-texel distance range (`MSDF_PixelRange`), matched by
[2d.metal](../../macOS/App/engine/shader/metal/2d.metal) and
[2d.hlsl](../../WindowsDesktop/App/engine/shader/d3d11/2d.hlsl).

## Derivatives, `g_sdfParam`, and color composition

- For atlas size `T` and `F = fwidth(uv)`, `MSDF_Init` uses
  `s = max(1, sum(8 / (T * F)))`. Pairing dimensions with derivatives handles
  rectangular and non-power-of-two atlases under rotation and nonuniform
  scaling. The one-pixel lower bound keeps atlas padding with RGB median
  zero transparent under strong minification. `Glow` uses atlas alpha independently.
- The outer threshold must leave half a screen pixel for antialiasing before
  the encoded distance bottoms out. For a sampled RGB median `d`, capping
  coverage at `d * s` is equivalent to raising the threshold to at least
  `0.5 / s` without another division. This applies to the outline and its
  shifted shadow, including `Print` before the square root. Increasing glyph
  padding cannot extend the encoded range of ±8 texels.
- **Parameter packing**
  ([TextStyle.ipp](../../Siv3D/include/Siv3D/detail/TextStyle.ipp) -> `g_sdfParam`):
  - `Outline` / `OutlineShadow` (`xy`): `textThreshold`, `outlineThreshold`
    scaled by `fontBaseSize / 64` around `0.5`.
  - `Shadow` / `OutlineShadow` (`zw`): `shadowOffsetTexels` (scaled by
    `fontBaseSize / 64`, converted to UV via `invTextureSize`).
  - `Glow` (`x`): `glowExponent` (reciprocal of scaled glow parameter).
  - `Print`: Dedicated outline/shadow constants and `sqrt`-alpha grayscale
    composition (ignores style colors and `ColorAdd`).
- [CFont.cpp](../../Siv3D/src/Siv3D/Font/CFont.cpp) scopes the scaled parameters
  to the fallback glyph when MSDF base sizes differ. A shader binding alone
  cannot restore them, even if both fonts use the same pixel shader.
- Both outline shaders assign the fill its full coverage and the outline
  only the remaining coverage. Multiplying both by outer coverage would
  darken antialiased edges at zero width. The VS applies `ColorMul` to the
  fill. The PS premultiplies `g_patternBackgroundColorMul` to tint the PMA
  style colors and applies `ColorAdd` once to the composite.

## Vendored `msdfgen` and validation

- [src/ThirdParty/msdfgen](../../Siv3D/src/ThirdParty/msdfgen) bundles upstream
  `core/`, `msdfgen.h`, and `ext/resolve-shape-geometry.{h,cpp}` (`SkPathBuilder`
  adapter registered in both platform projects; FreeType owns outline loading).
  On updates, preserve local Skia include paths, `[[maybe_unused]]` attributes
  in `MSDFErrorCorrection.cpp`, `edge-segments.cpp`, and `edge-selectors.cpp`,
  and static/C++11/Skia settings in `msdfgen-config.h`, updating `ThirdParty.md`
  and `LicenseList.hpp`.
- Focused tests: `./macOS/run-tests.sh '--test-case=MSDFFont*'`
  ([Test_MSDFFont.cpp](../../Test/Test_MSDFFont.cpp)); regenerate Windows shader
  binaries per [backend shader maintenance](patterns.md#backend-shader-maintenance).
