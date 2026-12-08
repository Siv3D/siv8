# MSDF font rendering

[MSDFGlyphRenderer.cpp](../../Siv3D/src/Siv3D/Font/GlyphRenderer/MSDFGlyphRenderer.cpp)
encodes a `16`-texel distance range (`MSDF_PixelRange`), matched by
[2d.metal](../../macOS/App/engine/shader/metal/2d.metal) and
[2d.hlsl](../../WindowsDesktop/App/engine/shader/d3d11/2d.hlsl).

## Derivatives, `g_sdfParam`, and color composition

- **Non-square atlas footprint (`MSDF_Init`)**: Reads bound atlas size `T` and
  `F = fwidth(uv)`, computing `coverageScale = sum(8 / (T * F))`—the exact
  component-wise reduction of `(16 / T) * (0.5 / F)` across rectangular /
  non-power-of-two atlases, rotation, and nonuniform scale—plus
  `invTextureSize = 1 / T` (`Glow` skips `MSDF_Init` and samples alpha rather
  than the RGB median).
- **Parameter packing**
  ([TextStyle.ipp](../../Siv3D/include/Siv3D/detail/TextStyle.ipp) -> `g_sdfParam`):
  - `Outline` / `OutlineShadow` (`xy`): `textThreshold`, `outlineThreshold`
    scaled by `fontBaseSize / 64` around `0.5`.
  - `Shadow` / `OutlineShadow` (`zw`): `shadowOffsetTexels` (scaled by
    `fontBaseSize / 64`, converted to UV via `invTextureSize`).
  - `Glow` (`x`): `glowExponent` (reciprocal of scaled glow parameter).
  - `Print`: Dedicated outline/shadow constants and `sqrt`-alpha grayscale
    composition (ignores style colors and `ColorAdd`).
- **Color composition**: VS applies `ColorMul` to fill color; `Outline`,
  `Shadow`, and `OutlineShadow` PS multiply `g_sdfOutlineColorPMA` /
  `g_sdfShadowColorPMA` by `(r*a, g*a, b*a, a)` from straight
  `g_patternBackgroundColorMul`, composite fill and decoration, and apply
  `ColorAdd` once.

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
