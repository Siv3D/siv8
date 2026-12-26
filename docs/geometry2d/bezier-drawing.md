# Bezier and Spline drawing

`Bezier2`, `Bezier3`, and `Spline2D` share density-based vertex placement
([BezierTessellation.hpp](../../Siv3D/src/Siv3D/Geometry2D/BezierTessellation.hpp))
for adaptive conversion, fixed-width GPU drawing, and Image writing.
For `drawStroke()` see [variable-width strokes](README.md#variable-width-strokes).
GPU `draw()` defaults to
a **`0.5` render-target-pixel** target deviation and `maxSegments = 256`
(`1..4096` precondition; `1` draws the endpoint chord; budget takes priority over
`targetError`).

- **Metric & gradients**: `targetError` is an approximate centerline visual
  target (not a strict Hausdorff bound) evaluated under `Local * Camera` and
  scene render-resolution scaling, excluding `QuadWarp` and custom VS
  deformation. Named `Arg::start` / `Arg::end` gradients interpolate by drawn
  polyline length (including cap extensions), not Bezier parameter `t`.
- **Static curves**: Use `toLineString(n)` (uniform `t`) or
  `toLineStringAdaptive(outline, ...)` when caching unchanged curves across
  frames. Visual study and legacy comparison (`BezierTessellationLegacy.hpp`)
  live in [BezierTessellationStudy.md](../../Test/Manual/BezierTessellationStudy.md).

## Curved arrows

`Bezier2::drawArrow`, `Bezier3::drawArrow`, `Circle::drawArcArrow`,
`LineString::drawArrow`, and `Spline2D::drawArrow` share one convention
(interactive gallery: [BezierArrow.md](../../Test/Manual/BezierArrow.md)):

- **Dimensions & placement**: `headSize = {addedWidth, chordLength}` (tip = path
  endpoint; base center = last path root at `chordLength` from the tip; head
  points along that base-to-tip chord without bending the curve). Placement is
  computed in source coordinates independently of tessellation and transforms
  ([BezierArrowGeometry.hpp](../../Siv3D/src/Siv3D/Geometry2D/BezierArrowGeometry.hpp)
  checks Bernstein signs before bounded root refinement / fixed-storage extrema
  search, without flattening the curve). On reversing curves, the last eligible
  root can jump as `headSize` or control points cross a fold.
- **Fallback & overlaps**: If the terminal shaft segment cannot fit inside the
  head base (including under very small segment budgets) or meets the head
  facing backward, the head is omitted and the full path is drawn with a `Flat`
  end. Ordinary joins cut the shaft at the triangle base; short terminal bends
  and self-intersections do not perform global Boolean outline union.

### Circle arc arrows

[CircleArcArrow.hpp](../../Siv3D/src/Siv3D/Renderer2D/CircleArcArrow.hpp) solves
head placement analytically: on sweeps `< 180_deg` the start point is furthest
from the tip; on sweeps `>= 180_deg` the antipodal point is furthest (a head
shrunk to the antipodal point can face across the shaft and trigger the headless
fallback). Full turns reuse the exact start coordinate for the tip. The shaft
uses [Circle's bounded angular density](rounded-drawing.md) (`<= 252` intervals)
via the shared polyline arrow mesh builder, so its offset edges are not
pixel-identical to concentric `drawArc()`.

### LineString and Spline2D arrows

[PathArrowGeometry.hpp](../../Siv3D/src/Siv3D/Geometry2D/PathArrowGeometry.hpp)
searches backward from the final endpoint in constant auxiliary storage:

- `LineString` has no implicit closing edge (repeat the start point at the end
  for a one-turn loop); segment squared distance is convex, so oversized heads
  check vertex distances.
- `Spline2D` includes its closing interval when `isClosed()` (tip meets start),
  searches original cubic intervals (including interior extrema on earlier
  intervals for oversized heads), and splits the base interval before adaptive
  tessellation (`maxSegmentsPerCurve` per retained interval).

### Double-headed curves and paths

`drawDoubleHeadedArrow` (`Bezier2`, `Bezier3`, `LineString`, `Spline2D`) and
`drawArcDoubleHeadedArrow` (`Circle`) use a shared `SizeF` at both ends and take
no cap argument
([DoubleHeadedArrowGeometry.hpp](../../Siv3D/src/Siv3D/Geometry2D/DoubleHeadedArrowGeometry.hpp)):

- Searches inward from both endpoints without allocating a reversed path. When
  roots cross, both heads meet at a common root and shrink together while
  keeping shaft thickness (common-root search on short/oversized paths can cost
  more CPU than single-head placement despite emitting fewer triangles).
- If **either** end cannot connect, **both** heads are omitted and the full path
  draws with `Flat` ends.

Opt-in CPU submission benchmarks (Release, outside sandbox; upload checks in
[renderer2d-index-upload.mm](../../tools/benchmarks/renderer2d-index-upload.mm) per
[upload rules](../renderer2d/README.md#measuring-cpu-writes-to-upload-buffers)):

```sh
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=CircleArcArrow.submission_benchmark'
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=PathArrow.submission_benchmark'
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=DoubleHeadedArrow.submission_benchmark'
```

## Implementation boundaries

- `BezierTessellation.hpp` takes a source curve plus a translation-stripped
  affine metric curve, evaluating counts/placement in metric space while writing
  source-space vertices in fixed stack workspace. `CRenderer2D` reuses one
  vertex buffer across D3D11 and Metal.
- `toLineStringAdaptive(destination, ...)` evaluates `targetError` in curve
  coordinates, retains `destination` capacity, and appends connected `Spline2D`
  intervals directly (omitting the duplicate final endpoint on closed splines
  while preserving internal knots).
- `paint()` / `overwrite()` evaluate `targetError` in **Image pixels** (`0.5` px,
  `256` segments default—per `Bezier3` interval on `Spline2D`) and forward to
  `ImageDraw` (see [Image writing](image-writing.md#reusing-sampled-curves)).
  Fixed-count `toLineString`, `Spline2DMeasure`, Walkers, and distance/intersection
  queries use separate algorithms.

## Algorithms and selection rationale

| Candidate | Count and placement | Key limitation |
| --- | --- | --- |
| Legacy recursion (`depth = 5`) | Midpoint splits, `<= 32` segments | Saturates on large arches (~4.4 px error at `0.5` target); multiple leaves jump together (up to 4 segments/step) |
| Wang's formula ([Skia](https://skia.googlesource.com/skia/%2B/50f5e68b7cac24bfa83b3ce03dc55075f0c6db92/src/gpu/tessellate/GrWangsFormula.h)) | `N = ceil(sqrt(d(d-1) D / (8 tol)))`, uniform `t` | Cheapest CPU math, but tangential acceleration causes huge jumps across the straight-chord shortcut (1 -> 17/31 segments; 25–43 segments on collinear reversals vs. 5 for Density) |
| **Adopted: Density** ([Levien](https://raphlinus.github.io/graphics/curves/2019/12/23/flatten-quadbez.html) / Kurbo family) | Integrated parabola curvature density + inverse placement | ~12–14% fewer vertices than legacy/Wang at `0.5` px and `<= 1`-segment steps on smooth deformations; higher cubic setup cost |

Both Wang and Density shortcut to a single chord when all control points lie
within tolerance of the **finite endpoint segment**. Cubics approximate into at
most 64 quadratic pieces (reserving 10% of `targetError` for that fit and
evaluating final output points on the original cubic; exceeding 64 pieces or
near-constant quadratic derivatives falls back to bounded Wang).

Three geometric invariants prevent animation jumps and collapsed turns:

1. **Split cubics at inflections**: Prevents an intermediate quadratic fit from
   becoming spuriously straight and jumping during inverse-density placement.
2. **Analytic collinear-reversal limit**: For a reversing quadratic (`a = P1 - P0`,
   `b = P2 - P1`, `v = a - b`, `A = dot(a, v)`, `B = dot(b, v)`), evaluate the
   limiting integral coordinates `sign(A) * sqrt(abs(A))` and
   `sign(B) * sqrt(abs(B))` with inverse `x * abs(x)` directly rather than
   falling back to Wang's 5–8x higher segment count.
3. **Explicit chord-projected cubic extrema**: Retain up to two cubic extrema
   projected onto the endpoint chord (or control-point axis when endpoints
   coincide) within the output budget so sharp turns survive near-zero-density
   lead-ins and rank-one affine transforms.

## Spline and Image integration costs

While Density is faster or comparable to legacy recursion on single moderate/large
Beziers (and cuts Bezier Image-writing time by ~8–15% median via fewer stroke
segments), **long chains of short, nearly straight Catmull-Rom intervals** show
the opposite CPU tradeoff (`CurveAdaptive.Benchmark` /
`CurveAdaptive.SubmissionBenchmark` in
[Test_CurveAdaptive.cpp](../../Test/Test_CurveAdaptive.cpp)):

- On 32–128 short sinusoidal intervals at `targetError = 0.5`, Density cuts
  points and GPU triangles by ~23–26%, **but cubic-to-quadratic density setup
  costs ~2–3x more CPU conversion time than simple midpoint recursion** (even
  with endpoint derivatives shared across adjacent intervals).
- Consequently, fewer vertices do not automatically reduce CPU draw submission
  on dense multi-interval splines. Retain a `toLineStringAdaptive` buffer when
  drawing unchanged multi-interval splines repeatedly at a known zoom scale.
