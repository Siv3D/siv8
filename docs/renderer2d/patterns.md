# Procedural 2D patterns

All `Pattern::*` types share a 64-byte effect-buffer layout across D3D11
([2d.hlsl](../../WindowsDesktop/App/engine/shader/d3d11/2d.hlsl)) and Metal
([2d.metal](../../macOS/App/engine/shader/metal/2d.metal)). Interactive
galleries live in [PatternCollection.md](../../Test/Manual/PatternCollection.md),
[PatternTransforms.md](../../Test/Manual/PatternTransforms.md),
[GradientMapping.md](../../Test/Manual/GradientMapping.md), and
[Halftone.md](../../Test/Manual/Halftone.md).

## Brushes

Shape fills, frames and lines accept a single `const Brush2D&` for patterns
and multi-stop gradients. Solid and per-vertex colors retain their direct paths.
[Brush2D](../../Siv3D/include/Siv3D/Brush2D.hpp) owns either the converted
pattern parameters or a gradient placement with shared, immutable stops.
Reusing a prepared brush avoids repeating the pattern conversion or
rebuilding the stop data.
Geometry builders use the primary color or placement as the vertex payload.
Shader selection stays in [draw submission](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DDrawing.hpp).

The converting constructor accepts any pattern implicitly convertible to
`PatternParameters` so a direct `draw(Pattern::Grid{})` needs just one
user-defined conversion. `PatternParameters` remains a constexpr aggregate
for editing, packing and custom shaders. For repeated draws, convert it to
a brush once.
Code naming the old pattern member-function signatures must use the new
parameter type. Give designated initializers an explicit `PatternParameters`
type and rebuild callers against the new headers.

## Coordinate model

- By default, patterns live in **common drawing coordinates before `Local * Camera`
  transforms** (no implicit per-shape origin). Adjacent shapes in the same
  coordinate space share a continuous pattern: moving a shape's center moves
  geometry *through* the pattern, whereas `Transformer2D` transforms geometry
  and pattern together.
- For `Checker`, `Grid`, `HexGrid`, `PolkaDot`, `Stripe`, and `Triangle`,
  the material coordinates are `Rotate(-angle) * (pos - origin) / scale - offset`.
  Use `origin` to anchor the pattern to a corner in drawing coordinates.
  Use `offset` to slide a second layer by a fraction of a cell, even as the
  pattern rotates or changes size. For example, a grid intersection or dot
  center lands on `origin` with `offset = { 0.5, 0.5 }`. Both translations
  share the existing UV transform and require no additional shader parameters.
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
  coordinates in `uv`, or the original UVs for a mapped mesh.

### Mesh coordinates

[Mesh2D](../../Siv3D/include/Siv3D/Mesh2D.hpp) can anchor a brush to the
same UVs as a texture. Both brush modes keep the original UVs and replace
vertex color with the brush payload during the usual vertex upload.
With a mapping rectangle, the renderer folds the UV-to-rectangle
transform into the pattern matrix once per draw and selects `VS_Shape`
to interpolate UVs. No inverse is needed, even for a collapsed axis.
In this mode a mesh offset moves the geometry and keeps the same UVs.
When one pattern coordinate is constant, the checker uses the parity of
that cell and still filters the other axis. Band and dot filters use a
small positive minimum footprint so constant UVs can sample an edge.

For mapped multi-stop ramps, linear projection needs three coefficients.
Radial distance needs four (two scales and two offsets) on a non-square
map. Separate vertex entry points leave all four components available and
share the ordinary ramp PS. Interpolate the radial displacement and
compute its length in the PS. With the same ramp, different rectangles,
axes or centers can share a draw within each mode. Switching between
linear and radial UV mapping changes the VS and splits the draw, while
the [palette snapshot](#multi-stop-gradients) stays reusable. See the
[mesh checks](../../Test/Test_Mesh2DBrush.cpp) and the moving prints in
[Night Garden](../../Test/Manual/GradientMapping.md).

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
| `48` | `[3]` | `patternExtraParams` | Motif-specific extras listed below, otherwise zero |

`Pattern_UVTransform` evaluates `translation + pos.x * basisX + pos.y * basisY`
(`Stripe` and `LinearGradient` consume only `.x`). Normalized parameter encodings
are shown below.

| Pattern | Packed fields | Meaning |
| --- | --- | --- |
| `LinearGradient` | `uvTransform` | X projects onto the axis from start (0) to end (1) |
| `RadialGradient` | `uvTransform` | UV relative to the center in units of the radius |
| `PolkaDot` | `param0 = normalizedRadius` | Radius in `[-1, 1]` centered cell coordinates |
| `Stripe` / `Grid` | `param0 = thicknessScale / 2` | `Grid` applies symmetrically to X and Y |
| `DashedGrid` | `param0 = thickness / P`, `param1 = dashRatio`, `extra.x = dashesPerCell` | Flat-ended dashes centered on crossings |
| `Checker` | `param0, param1 = axisIntensity` | `x` = vertical intensity, `y` = horizontal intensity |
| `HexGrid` | `param0 = 0.5 - thicknessScale * 0.25` | Threshold on hex-cell metric |
| `Halftone` | `param0,1 = 2 * {min,max}Radius / P`; `extra.xyz = (gx, gy, bias)` | Linear radius field in lattice space (`extra.w = 0`) |
| `Wave` | `param0 = thickness / P`; `param1 = amp / P`; `extra.x = 2*pi*amp / wavelength` | Sine wave + slope-width factor (`extra.yzw = 0`) |
| `Ripple` | `param0 = thickness / P`; `param1 = radiusOffset / P` | Concentric bands (`extra = 0`) |
| `Burst` | `param0 = rayCount / (2*pi)`, `param1 = rayRatio` | Equal angular periods around `center` |
| `Weave` | `param0 = thickness / P`; `param1 = (thickness + 2*gap) / P` | Band width & gap clearance (`extra = 0`) |
| `Truchet` | `param0 = thickness / P`; `extra.xy = {lo16, hi16}(seed)`; `extra.z = layout` | Connected quarter-arcs (`Random=0, Uniform=1, Alternating=2`) |
| `Zigzag` | `param0 = verticalWidth / P`, `param1 = amplitude / P` | Triangle wave with slope compensation |
| `Brick` | `param0,1 = thickness / size.xy`; `extra = (lo16, hi16, rowOffset, variation)` | Seeded joint and brick colors |
| `PixelTile` | `param0 = popcount / 64`; `extra.xyzw` each hold two rows | One UV unit per dot, even row in the low byte |
| `Motif` | `param0 = size / (2 * P)`, `param1 = shape`; `extra = (cos, sin, rowOffset, mean)` | Local rotation within a staggered square lattice |
| `Spiral` | `param0 = bandRatio`, `param1 = ±armCount / (2*pi)` | Positive sign for clockwise winding |
| `Scales` | `param0 = ringCount`, `param1 = ringRatio`; `extra.x = mean` | UVs in units of the outer radius |
| `PolarGrid` | `param0 = thickness / P`, `param1 = rayCount`; `extra.xy = (1 / a, a)` | Angular pitch `a = 2*pi / rayCount` |

## Color composition

`VS_Pattern` multiplies foreground by `ColorMul` and converts to PMA;
`Pattern_BackgroundColorPMA` does the same for background in PS. Shaders `mix`
those two **PMA** colors by coverage first (interpolating straight RGB before
multiplying by interpolated alpha would misweight unequal alphas), then call
`s3d_applyColorAdd` **once** after mixing (`A(C) = C + ColorAdd * C.a` is linear,
so `mix(A(P), A(B), t) == A(mix(P, B, t))`).

## Two-color gradients

The start or inner color travels as the foreground. The end or outer color
occupies the background slot. Both shaders interpolate from foreground to
background **after** premultiplication. This differs from sampling
[`ColorGradient`](../../Siv3D/include/Siv3D/ColorGradient.hpp), which interpolates
straight RGBA components. For example, fully transparent blue contributes
no blue to a gradient from opaque red in the pattern shaders.

For the linear axis `d = end - start`, pack `k = d / dot(d, d)` and
`-dot(start, k)` into the X component of the transform. For a radial fill,
pack the transform for `(pos - center) / radius`. Both conversions use
double precision until writing the matrix. A zero-length axis or zero radius
maps every position to `(1, 0)`, selecting the last color on either path.

Use the interpolated drawing position or [mesh UV](#mesh-coordinates)
with the pattern transform to evaluate `saturate(uv.x)` or
`saturate(length(uv))` per pixel. Clamping at vertices would lose constant
regions inside triangles that span an endpoint. Interpolating vertex
distances would also distort circles. This keeps the original tessellation
and requires no texture. Changes of axis, center, radius or end color can
split batches because the effect constants change.

## Multi-stop gradients

[GradientRamp](../../Siv3D/include/Siv3D/GradientRamp.hpp) separates immutable
stops from the placement returned by `linear()` or `radial()`. Both use the
same drawing coordinates and zero-size rules as the two-color patterns.
The prepared data contains a pair of `float4` values per stop. The first
holds the two adjacent positions in xy and the stop count in z. The second
holds the premultiplied coordinates and alpha. At 128 stops the active prefix is 4096 bytes,
within Metal's [inline binding range](README.md#custom-constant-buffers).
Keep the HLSL array capacity in sync with `GradientRamp::MaxStops`. Metal
takes a pointer to accommodate short prefixes.

[Ramp construction](../../Siv3D/src/Siv3D/Renderer2D/SivGradientRamp.cpp)
selects the interpolation space. The default `ColorInterpolation::RGB` uses
the supplied RGB values. `ColorInterpolation::OKLab` converts straight sRGB
to [OKLab](../../Siv3D/include/Siv3D/OKLab.hpp) once per stop. Both modes
weight the three coordinates by alpha so that a transparent stop adds no
color. For a segment fraction `t` and interpolated alpha `α > 0`, this is
equivalent to interpolating the straight coordinates at `t * α1 / α`, where
`α1` is the alpha of the second stop.

The two pixel shaders share placement, search and interpolation. Only the
OKLab shader removes alpha weighting, converts to linear sRGB, clips each
component to [0, 1], encodes sRGB and premultiplies again before tint and
composition. Zero alpha yields transparent black. The render target format
does not select the color space. Keep the inverse transform in
[Metal](../../macOS/App/engine/shader/metal/2d.metal) and
[HLSL](../../WindowsDesktop/App/engine/shader/d3d11/2d.hlsl) consistent with
[the CPU conversion](../../Siv3D/src/Siv3D/OKLab/OKLabConversion.hpp).

For drawing-space fills the shared shape builders write placement into the
four color components. The VS passes these as flat data and interpolates
drawing position and the premultiplied global tint as usual.
For linear fills the payload is `(kx, ky, bias, 0)`. For radial fills it is
`(1/r, -cx/r, -cy/r, 1)`. The pixel shader evaluates the coordinate before
binary search and PMA interpolation. Evaluating a narrow ramp only at the
pixel center can cause subpixel bands to flicker. Precomputing a uniformly
sampled texture can lose an entire band between samples.

[Submission](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DDrawSubmission.hpp)
selects the pixel shader from the brush and temporarily binds the shader
pair and PS slot 2 after a nonempty build.
The caller's custom shaders and slot are restored together. The
[command manager](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DCommandManager.hpp)
holds one immutable ramp and its snapshot until replacement or reset.
Reapplying the same snapshot before the next draw cancels the pending
restore. In drawing coordinates, linear and radial fills can share a draw
even across changes of axis or center. [Mapped meshes](#mesh-coordinates)
have different VS requirements. A draw using the outer binding
requires its restoration. A new replay requires fresh bindings. Neither
case permits reordering translucent shapes. Mutable user buffers retain
their ordinary snapshot semantics.

Compare the [mapping gallery](../../Test/Manual/GradientMapping.md) with
[pixel and draw-count tests](../../Test/Test_GradientRamp.cpp). Inspect
[command records](../../Test/Test_ConstantBuffer.cpp) separately from
backend page maps, since one map can serve many bindings.

## Coverage and filtering

The shared `Pattern_BandCoverage` filter integrates a one-dimensional periodic
band. In units of one period, let `w` be the band width,
`d` twice the distance to the nearest centerline, and `f` the pixel footprint.
For `0 < f <= 1` the overlap fraction is a linear ramp centered at `d = w`.
Its upper bound is `min(1, w / f)` and its lower bound is
`max(0, 1 - (1 - w) / f)` because neither the ink nor the gap can contribute
more than its own width. Moving the threshold inward for antialiasing made
one-pixel lines nearly disappear when centered on pixel boundaries.

Footprints above one period use the mean band fraction. Curvature, shear,
overlapping arcs and crossings are approximate. `Grid`, `DashedGrid` and `Weave` retain the
maximum of the two band coverages at crossings. For `Checker` and the
crossing parity in `Weave`, integrate each axis over its own footprint. Using
the larger footprint for both can erase vertical stripes on a Y-only reduction.

`PolkaDot` and `Halftone` differentiate continuous UVs. A symmetric 2×2 fragment
quad can sample four equal distances, and the Halftone radius can change
between cells. The footprint is `sqrt(dot(dx, dx) + dot(dy, dy))`, where
`dx` and `dy` are the screen derivatives of UV. Rotating the lattice leaves
this norm unchanged. The shared filter fades dots smaller than the footprint
so that a zero radius gives zero coverage even at a pixel center.

## Motif-specific math and invariants

### HexGrid

Keep the existing threshold encoding. The distance to the nearest edge is
`0.5 - Pattern_Hex(uv)`, so the full width in cell units is
`w = 1 - 2 * param0`. Shifting the threshold to antialias the edge used to
erase thin lines, especially when centered between pixels. The corrected
coverage can make existing artwork look bolder. Between four and two pixels
per cell, fade to the area fraction `1 - (1 - w)^2` from the similar interior
hexagon. A one-dimensional band alone would converge to `w`.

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
`bias = dot(origin - start, g) - 0.5 * (gx + gy)`.

### Wave

Centerlines `q.y = amplitude * sin(2*pi * q.x / wavelength) + n * pitch` (`UV = (q.x / wavelength, q.y / pitch)`).
To keep steep slopes from looking thin without iterative closest-point search,
vertical half-width scales by the first-order normal approximation
`sqrt(1 + slope^2)` where `slope = (2*pi * amplitude / wavelength) * cos(2*pi * q.x)`.
Applies the `Stripe` derivative filter to unwrapped phase before wrapping
(`amplitude == 0` matches `Stripe` filtering; note `Wave` packs `thickness / pitch`
whereas `Stripe` packs `thicknessScale / 2`).

### Zigzag

The slope magnitude `4 * amplitude / wavelength` is constant, so the CPU can
project the perpendicular thickness onto Y once. Project the continuous UV
derivatives onto the current segment's normal in the shader. Differentiating the
folded wave instead can give a zero slope on a quad straddling a peak.

### Brick and Motif

Compute the footprint before shifting each row by `floor(uv.y) * rowOffset`.
This also defines the layout for negative rows. Brick multiplies the uncovered
fractions along both axes, then tints the interior with the same deterministic
cell hash as Truchet. Motif places the origin at a cell center, rotates the
sample locally and evaluates only the current cell. All silhouettes fit in a
unit disk. Folding by reflection keeps star and flower centers well defined.
When adding a shape, keep its normalized area in [Motif.ipp](../../Siv3D/include/Siv3D/Pattern/Motif.ipp)
consistent with its shader silhouette for the transition to subpixel cells.

### PixelTile

The upper-left dot is the high bit of row zero. Pack two rows per numeric
float as for the seed halves below. Wrap in floating point before converting
to unsigned coordinates so negative positions tile correctly. A box spanning
up to two dots along either axis can overlap three rows and three columns.
Integrating these bits with separable weights preserves both colors at aligned
1:1 scale and keeps the result continuous during subpixel movement. For larger
footprints, blend toward the population mean to limit aliasing.

### Ripple

Concentric bands around `center` (`uv = (pos - center) / pitch`). Phase is
`fract(length(uv) - radiusOffset / pitch + 0.5)` so `radiusOffset == 0` centers a
filled disk at `r = 0`. Differentiating `length(uv)` at the origin can produce
`0` across a symmetric `2x2` pixel quad, so edge filtering uses continuous
`length(fwidth(uv))` instead.

### Burst

With `q = Rotate(-angle) * (pos - center)`, the ray phase is
`atan2(q.x, -q.y) * rayCount / (2*pi)`. The first ray points up at zero angle
and rotates clockwise. An integer ray count keeps the phase periodic across
the angle wrap, even when the center lies outside the shape.

Differentiating the wrapped angle would blur a seam. Take the screen
derivatives of continuous `q` before branching and project them onto
`t = (-q.y, q.x)`. The first-order footprint in periods is
`span / dot(q, q)`, where `span = param0 * (abs(dot(t, ddx(q))) + abs(dot(t, ddy(q))))`.
Use the mean `rayRatio` when `span >= dot(q, q)`. This also handles the exact
center without dividing by zero or evaluating `atan2(0, 0)`.

### Spiral and PolarGrid

Spiral adds radial distance to a signed angular phase. Its gradient combines
the unit radial direction with the angular derivative used by Burst. At the
center use the mean band ratio. PolarGrid instead measures perpendicular
distance to the nearest ray and filters relative to the local arc pitch.
At the pole take the angular mean at half a pixel's radius.
A single ray has no backward extension. Combine ring and ray coverage before
mixing the colors so the intersections inherit the same opacity.

### Scales

Each row advances by half a radius vertically and one radius horizontally.
Evaluate front to back, including a row whose antialiased outer edge can
reach above its crest. The next three rows cover every point, independently
of the ring count. At small radii approximate the visible fraction by the
annular area in a full disk. Summing the areas of `n` rings of relative
width `d` gives `d * (1 + (1 - d) / n)`. Occlusion by neighboring disks
makes this an approximation, particularly for a single thick arc.

### DashedGrid

Crossings are at integer lattice coordinates like `Weave`. An integer number
of dash periods per cell keeps both directions centered on every crossing
even when the pitch changes. Filter the width across a line in cell units
and the dashes along it in dash periods. This lets fine dashes fade to their
mean while the grid lines remain distinct. The solid limit matches `Grid`
after accounting for its half-cell phase and relative width.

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

**Deterministic random layout** uses IEEE-754 binary32 bits of half-integer
cell centers, unifying `+0.0` and `-0.0` without signed float-to-int casts.
Opposite cells differ only in their two sign bits. Odd multiplication
preserves each bit-31 difference, so XOR alone forced 180° symmetry for
every seed. Folding the Y sign into its low bit before multiplication breaks
that symmetry. For existing seeds, only `Random` tiles with negative local
row indices can change orientation. The origin, angle, and nonnegative rows
keep their existing interpretation.

The fixed vectors in `Pattern.truchet_packing` use this unsigned 32-bit sequence.

```text
key = bitcast_uint2(floor(uv) + 0.5f)
key.y ^= key.y >> 31
h = (key.x * 0x9E3779B9u) ^ (key.y * 0x85EBCA6Bu) ^ seed
h ^= h >> 16
h *= 0x7FEB352Du
h ^= h >> 15
h *= 0x846CA68Bu
h ^= h >> 16
flip = (h & 1u) != 0
```

`uint32 seed` is packed as **two numeric `float` 16-bit halves** (`extra.x = lo16`,
`extra.y = hi16`) and reconstructed via `uint` casts + shift—never bit-cast an
arbitrary `uint32` into `float`, which can produce `NaN`s and break float
render-state equality checks.

## Backend shader maintenance

Keep the effect layouts in `2d.metal` and `2d.hlsl` synchronized with
`PSEffectConstants2D`. When adding a built-in shader, update the
[engine IDs](../../Siv3D/src/Siv3D/EngineShader/IEngineShader.hpp),
[Windows HLSL tables](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/EngineShader/HLSLEngineShaders.hpp)
and [Metal registrations](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/EngineShader/Metal/CEngineShader_Metal.cpp)
in the same enum order. Keep `Count` last. The
[2D renderer](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DEngineShaders.hpp)
treats every pixel shader before `ProcessingResample` as a standard shader,
including fonts and fitted round dots. This boundary affects MRT write masks.

After HLSL edits, run the Windows tests to regenerate tracked `.vs` and `.ps`
files at [startup](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/EngineShader/D3D11/CEngineShader_D3D11.cpp).
Review the binary diff alongside the source changes. Use `fxc /dumpbin` to
inspect reflected cbuffer offsets and
[the registration tests](../../Test/Test_Renderer2DEngineShaders.cpp) to check
shader selection.

## Validation

Batching repeated mesh draws still transfers geometry for each call and
shades overlapping pixels repeatedly. To isolate the cost of [UV mapping](#mesh-coordinates),
compare identical flat grids with matching brush coordinates. Vary vertex
count at fixed coverage, then coverage at fixed vertex count. Check
alignment separately on a bent mesh using a recognizable mark shared by
the texture and brush.

[Test_Pattern.cpp](../../Test/Test_Pattern.cpp) covers CPU packing, field and
hash vectors, 64-byte state transitions, PMA and `ColorAdd` composition,
shape entry points, transforms, clipping and custom shader pairing. It uses
a double-precision integral independent of the shader ramp for band coverage.

For split geometry, interpolation rounding can change a filtered edge by
one RGB level. The `Grid`, `Ripple` and `Truchet` tests use power-of-two
triangle widths for byte-exact comparisons. With irregular widths they
allow this difference only at opaque intermediate grayscale pixels.
Repeated frames and draw counts still match exactly. `Halftone` also allows
one RGB level at antialiased edges on D3D11.

```sh
./macOS/run-tests.sh '--test-case=Pattern*,GradientRamp.*,Mesh2DBrush.*'
```

On Windows use `./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=Pattern*,GradientRamp.*,Mesh2DBrush.*'`.
