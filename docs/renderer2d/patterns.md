# Procedural 2D patterns

All eleven `Pattern::*` types (`PolkaDot`, `Halftone`, `Stripe`, `Wave`,
`Ripple`, `Weave`, `Truchet`, `Grid`, `Checker`, `Triangle`, `HexGrid`) share one
coordinate space, vertex path, and 64-byte effect-buffer payload across D3D11
([2d.hlsl](../../WindowsDesktop/App/engine/shader/d3d11/2d.hlsl)) and Metal
([2d.metal](../../macOS/App/engine/shader/metal/2d.metal)). Interactive
galleries live in [PatternCollection.md](../../Test/Manual/PatternCollection.md),
[PatternTransforms.md](../../Test/Manual/PatternTransforms.md), and
[Halftone.md](../../Test/Manual/Halftone.md).

## Coordinate model

- Patterns live in **common drawing coordinates before `Local * Camera`
  transforms** (no implicit per-shape origin). Adjacent shapes in the same
  coordinate space share a continuous pattern: moving a shape's center moves
  geometry *through* the pattern, whereas `Transformer2D` transforms geometry
  and pattern together.
- `VS_Pattern` (`2d_pattern.vs` on D3D11) copies the untransformed drawing
  position into the existing `float2 uv` varying while transforming vertex clip
  position with the standard homogeneous `Mat3x3`
  ([ScopedQuadWarp2D](quad-warp.md#vertex-shader-interface)), giving
  perspective-correct drawing positions in the pixel shader with zero extra
  vertex attributes, interpolators, or inverse matrices.
- Pattern packing in
  [PatternParameters.ipp](../../Siv3D/include/Siv3D/Pattern/PatternParameters.ipp)
  applies **no RMS scaling** (RMS remains strictly for geometry subdivision and
  line width). Custom VS paired with a built-in pattern PS must forward drawing
  coordinates in `uv`.

## Parameter payload

`PatternParameters` packs into `std::array<Float4, 4>` (64 bytes, mapped via
`PSEffectConstants2D::setPattern` in
[Renderer2DCommon.hpp](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DCommon.hpp);
D3D11 PS `b1`). Foreground color travels per-vertex; unused `extraParams`
default to `0`, and command managers compare/restore all four `Float4`s.

| Offset | `Float4` record | Shader field | Contents |
| ---: | --- | --- | --- |
| `0` | `[0]` | `patternUVTransform` (`0..31`) | `(m11, m12, m31, m32)` (`basisX`, `translation`) |
| `16` | `[1]` | `patternUVTransform` | `(m21, m22, param0, param1)` (`basisY`, primary params) |
| `32` | `[2]` | `patternBackgroundColor` | Straight RGBA background color |
| `48` | `[3]` | `patternExtraParams` | Motif-specific extras (`Halftone`, `Wave`, `Truchet`; `0` otherwise) |

`Pattern_UVTransform` evaluates `translation + pos.x * basisX + pos.y * basisY`
(`Stripe` consumes `.x` only). Normalized parameter encodings:

| Pattern | Packed fields | Meaning |
| --- | --- | --- |
| `PolkaDot` | `param0 = normalizedRadius` | Radius in `[-1, 1]` centered cell coordinates |
| `Stripe` / `Grid` | `param0 = thicknessScale / 2` | `Grid` applies symmetrically to X and Y |
| `Checker` | `param0, param1 = axisIntensity` | `x` = vertical intensity, `y` = horizontal intensity |
| `HexGrid` | `param0 = 0.5 - thicknessScale * 0.25` | Threshold on hex-cell metric |
| `Halftone` | `param0,1 = 2 * {min,max}Radius / P`; `extra.xyz = (gx, gy, bias)` | Linear radius field in lattice space (`extra.w = 0`) |
| `Wave` | `param0 = thickness / P`; `param1 = amp / P`; `extra.x = 2*pi*amp / wavelength` | Sine wave + slope-width factor (`extra.yzw = 0`) |
| `Ripple` | `param0 = thickness / P`; `param1 = radiusOffset / P` | Concentric bands (`extra = 0`) |
| `Weave` | `param0 = thickness / P`; `param1 = (thickness + 2*gap) / P` | Band width & gap clearance (`extra = 0`) |
| `Truchet` | `param0 = thickness / P`; `extra.xy = {lo16, hi16}(seed)`; `extra.z = layout` | Connected quarter-arcs (`Random=0, Uniform=1, Alternating=2`) |

## Color composition

`VS_Pattern` multiplies foreground by `ColorMul` and converts to PMA;
`Pattern_BackgroundColorPMA` does the same for background in PS. Shaders `mix`
those two **PMA** colors by coverage first (interpolating straight RGB before
multiplying by interpolated alpha would misweight unequal alphas), then call
`s3d_applyColorAdd` **once** after mixing (`A(C) = C + ColorAdd * C.a` is linear,
so `mix(A(P), A(B), t) == A(mix(P, B, t))`).

## Motif-specific math and invariants

### Halftone

Circular dots (`radius <= P / 2`, so each fragment tests only its own cell) on a
square lattice (`origin + Rotate(a) * (P * int2)`, default `a = 45_deg`) modulated
by an **independent** drawing-space linear field from `start` to `end`
(`d = end - start`, `t = clamp(dot(C - start, d) / dot(d, d), 0, 1)`, smoothstep
`f = t^2 * (3 - 2*t)`). Radius is sampled at the **cell center** `C` so dots stay
circular (dots centered beyond `start` can extend across the `start` line).

CPU packs `q = Rotate(-a) * (pos - origin) / P + (0.5, 0.5)` (`cellCenter = floor(q) + 0.5`,
`repeat = 2 * (q - cellCenter)` in `[-1, 1]`) and transforms `g = d / dot(d, d)`
into lattice gradient `gx = P * (c*g.x + s*g.y)`, `gy = P * (-s*g.x + c*g.y)`,
`bias = dot(origin - start, g) - 0.5 * (gx + gy)`. PS filters continuous `q`
(`fw = length(fwidth(q))` in doubled coordinates) via
`coverage = (1 - smoothstep(r - fw, r + fw, length(repeat))) * clamp(r / fw, 0, 1)`,
fading subpixel dots so `radius == 0` yields exact `0` coverage even at dot centers.

### Wave

Centerlines `q.y = amplitude * sin(2*pi * q.x / wavelength) + n * pitch` (`UV = (q.x / wavelength, q.y / pitch)`).
To keep steep slopes from looking thin without iterative closest-point search,
vertical half-width scales by the first-order normal approximation
`sqrt(1 + slope^2)` where `slope = (2*pi * amplitude / wavelength) * cos(2*pi * q.x)`.
Applies the `Stripe` derivative filter to unwrapped phase before wrapping
(`amplitude == 0` matches `Stripe` filtering; note `Wave` packs `thickness / pitch`
whereas `Stripe` packs `thicknessScale / 2`).

### Ripple

Concentric bands around `center` (`uv = (pos - center) / pitch`). Phase is
`fract(length(uv) - radiusOffset / pitch + 0.5)` so `radiusOffset == 0` centers a
filled disk at `r = 0`. Differentiating `length(uv)` at the origin can produce
`0` across a symmetric `2x2` pixel quad, so edge filtering uses continuous
`length(fwidth(uv))` instead.

### Weave

Crossing centers at integer `q = Rotate(-angle) * (pos - origin) / pitch`
(2-pitch period; even `col + row` parity puts vertical over horizontal, odd swaps).
Lower bands stop `gap` units (`gap <= (pitch - thickness) / 2`) from the upper
band's edges, isolated by subtracting standard `Stripe` band masks from expanded
`thickness + 2 * gap` masks (`gap == 0` yields an exact continuous grid). Parity
uses filtered `Pattern_CheckersFiltered` rather than integer parity to avoid
hard cut seams at cell boundaries when `gap` is maximized.

### Truchet

Two radius-`0.5` quarter-circle arcs per unit tile `q = uv - floor(uv)` at
`(0, 0)` & `(1, 1)` (or `q.x` reflected to `(1, 0)` & `(0, 1)`), meeting tile
midpoints tangentially. `PS_PatternTruchet` compares squared distances to the two
centers **before** taking a single `sqrt` and `abs(d - 0.5)` (valid because the
two radius-`0.5` disks are disjoint: for `a <= b < 0.5`, `a + b >= sqrt(2) > 1`
implies `0.5 - a < b - 0.5`), filtered with `length(fwidth(uv))`.

**Deterministic random layout**: Hashes IEEE-754 binary32 bits of half-integer
centers `key = bitcast_uint2(floor(uv) + 0.5f)` (unifying `+0.0` and `-0.0`
without signed-int float casts):

```text
h = (key.x * 0x9E3779B9u) ^ (key.y * 0x85EBCA6Bu) ^ seed
h ^= h >> 16; h *= 0x7FEB352Du; h ^= h >> 15; h *= 0x846CA68Bu; h ^= h >> 16
flip = (h & 1u) != 0
```

`uint32 seed` is packed as **two numeric `float` 16-bit halves** (`extra.x = lo16`,
`extra.y = hi16`) and reconstructed via `uint` casts + shift—never bit-cast an
arbitrary `uint32` into `float`, which can produce `NaN`s and break float
render-state equality checks.

## Backend shader maintenance

`2d.metal` and `2d.hlsl` must stay synchronized with `PSEffectConstants2D` and
the loader order in
[IEngineShader.hpp](../../Siv3D/src/Siv3D/EngineShader/IEngineShader.hpp)
(`Halftone` follows `FontPrint`, then `Wave`, `Ripple`, `Weave`, `Truchet`).
After HLSL edits, regenerate tracked `.vs`/`.ps` bytecode assets on Windows via
the startup compilation block in
[CEngineShader_D3D11.cpp](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/EngineShader/D3D11/CEngineShader_D3D11.cpp)
(keep shader binaries binary in Git; `fxc /dumpbin` inspects reflected cbuffer
offsets).

## Validation

[Test_Pattern.cpp](../../Test/Test_Pattern.cpp) validates CPU packing, field/hash
vectors, 64-byte `extraParams` state transitions, PMA + `ColorAdd` composition,
all 20 pattern shape entry points, transforms, viewports, split-geometry
continuity (allowing `1/255` RGB at AA edge pixels on D3D11 `Halftone` split
geometry for ULP interpolation differences), and custom VS/PS pairing:

```sh
./macOS/run-tests.sh '--test-case=Pattern*'
```

(Run `--test-case=Pattern*` via `./WindowsDesktop/run-tests.ps1` on Windows.)
