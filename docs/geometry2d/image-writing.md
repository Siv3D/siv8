# Writing 2D shapes to Image

Shape methods delegate rasterization to [ImageDraw.hpp](../../Siv3D/include/Siv3D/ImageDraw.hpp)
and compositing to [ImagePixel.hpp](../../Siv3D/include/Siv3D/ImagePixel.hpp).
Keep geometry, coverage accumulation, and color compositing separate: multi-part
strokes, joins, and caps must combine coverage **before** applying color so
translucent overlaps never composite twice.
`ImageProcessing::ShapeMask` reuses the contour fill and frame paths.
Overwriting transparent black with white yields a premultiplied mask,
including at partially covered edges.

## Compositing and coordinates

- Shape methods and `ImageDraw` accept an `Image` or a `MutableImageView`.
  A call such as `circle.paint(sheet(region), ink)` uses the clipped region's
  top left as its origin and only writes inside that region. Preserve the
  parent row pitch, even when the view starts at an unaligned pixel.
- Every `paint*` method takes an [ImagePaintTarget](../../Siv3D/include/Siv3D/ImagePaintTarget.hpp)
  by value. Passing an image or view selects premultiplied storage. Use
  `{ image, IsAlphaPremultiplied::No }` for straight storage. Both modes
  composite straight ink with Source Over and update alpha. A transparent
  source leaves the pixel unchanged. The target borrows a `MutableImageView`
  even for a whole image. Recreate it after resizing or replacing the image,
  or whenever the view is invalidated.
- `ImageDraw::Fill(image, circle, ink)` and `circle.paint(image, ink)` both
  default to `ImagePixel::BlendMode::SourceOverPremultipliedDst`. This mode
  rounds coverage-adjusted alpha to 8 bits, then rounds each RGB channel
  once after summing both contributions. For a straight destination, pass
  `ImagePixel::BlendMode::SourceOverStraightDst` explicitly to `ImageDraw`.
- Forward the target intact between shape methods. At the rasterizer boundary,
  pass `target.view()` and `target.blendMode()` together to preserve the
  caller's storage format.
- `ImageDraw::DstAlpha::UseStored` uses the actual destination alpha for either
  storage format. `AssumeOpaque` requires all affected pixels to have alpha
  `255`. Neither setting affects `overwrite*`, which replaces stored RGBA at
  full coverage and interpolates stored channels at partial coverage. Supply
  ink in the destination format for these methods.
- **Pixel addressing & AA switches**:
  - Integer `Rect` uses half-open pixel ranges; `Point` addresses one pixel;
    `Vec2` and `Float2` address a `1x1` pixel square centered at the coordinate.
  - `RectF` (fill/frame) and ordinary `Rect` frames always compute fractional
    edge coverage and expose no AA parameter.
  - Non-AA `Circle` fill intentionally retains its integer raster (center and
    radius rounded to nearest integer, ties toward `+inf`) to avoid per-row
    square roots on small circles. `Circle` frames with an inner hole, partial
    sweeps, and round line caps (even at zero length) use pixel centers; frames
    whose inner hole disappears and full pies/segments/arcs delegate to the
    corresponding fill or frame path.
- **CPU vs. GPU parity**: Distance coverage and 4x4 sample coverage are distinct
  approximations, and `Triangle`/`Quad` fills use even-odd contour coverage
  (including concave and crossed Quads). CPU output and GPU `.draw()` are **not**
  required to be pixel-identical: image-writing throughput takes priority over
  matching GPU tessellation or blending details.

## Pixel compositing

`ImagePixel` composites one ink color over one or more pixels. For Source Over,
`src` is always a straight color. The `Dst` suffix describes both the existing
pixels and the result. For example, `ImagePixel::SourceOverPremultipliedDst(src, dst)`
takes straight ink and a premultiplied pixel and returns a premultiplied pixel.

Use the dedicated function when the mode is fixed. When the caller selects
the mode, pass it first, as in `ImagePixel::Apply(target.blendMode(), src, dst)`.

| Pixels | Premultiplied destination | Straight destination | Caller-supplied mode |
|---|---|---|---|
| One pixel or contiguous span | `SourceOverPremultipliedDst` | `SourceOverStraightDst` | `Apply` |
| Same, with coverage | `SourceOverPremultipliedDstWithCoverage` | `SourceOverStraightDstWithCoverage` | `ApplyWithCoverage` |
| Strided rows | `SourceOverPremultipliedDstRows` | `SourceOverStraightDstRows` | `ApplyRows` |
| Strided rows with coverage | `SourceOverPremultipliedDstWithCoverageRows` | `SourceOverStraightDstWithCoverageRows` | `ApplyWithCoverageRows` |

For [image-to-image compositing](../image/README.md#アルファと色空間), use
`ImageProcessing::SourceOver`. Both images must use the same representation,
premultiplied by default or straight with `IsAlphaPremultiplied::No`.

## Coverage and shape-specific invariants

- **4x4 supersampling**: Sampled paths map `0..16` hits to `0..255` via
  `ConvertSampleCounts4x4ToCoverage`. Joined frames, capped arrows, and partial
  arcs/ellipses merge horizontal sample intervals per row and use
  `WriteAndClearSampleSpans4x4` so only touched spans are converted, composited
  once, and cleared; contour samplers (`Polygon`, `Circle` segment, `Ellipse`
  pie, `SuperEllipse` fill) clear the clipped row. Half-open `[left, right)`
  rules (in both X and Y) mean boundary ties can differ from distance-AA paths.
- **Rounded, crescent, teardrop, and balloon shapes**: Four-corner radii
  `(TL, TR, BR, BL)` clamp negatives to `0` and scale adjacent sums to fit the
  rectangle identically to GPU drawing; inner/outer frame widths measure from
  that normalized boundary. Crescents scan equal-radius disk differences,
  teardrops scan disk + tangent-triangle unions, and balloons combine analytic
  body/tail intervals (frame uses rounded stroke joins; a missing tail falls
  back to normalized `RoundRect`) without temporary `Polygon` construction.
- **Ellipses (rotated frames, partial arcs, and pies)**:
  - Normalizing coordinates to the unit circle yields conservative boundary
    distance bounds `min(a, b) * abs(rho - 1)` and `max(a, b) * abs(rho - 1)`.
    Squared thresholds cull empty and fully covered pixels so only edge bands
    invoke the exact closest-point solver. Keep thresholds conservative and
    verify exact RGBA bytes on subpixel bands, collapsed holes, eccentric axes,
    rotation, and clipping when modifying them.
  - `Ellipse` **arc** angles parameterize `(a * sin(t), -b * cos(t))` (not polar
    ray angles). Partial arcs subdivide normal offsets adaptively (`0.125` px
    target, `4096`-interval cap) and stop inward offsets at the medial axis to
    prevent folding (equal axes delegate to `Circle` arcs; full sweeps reuse the
    distance-AA frame). Negative sweeps exchange independent cap endpoint roles;
    at zero sweep, swapping two distinct caps flips which tangent half is covered.
  - `Ellipse` **`paintPie` / `overwritePie`** instead uses geometric center-ray
    angles (`0` upward, clockwise positive) and requires positive radii (GPU
    `drawPie()` takes magnitudes). Minor sectors intersect radial half-planes;
    major sectors union spans before compositing.
- **Arrows (`Line` and curve/path)**: `headSize.x` is width added to the shaft
  and `headSize.y` is head chord length. `Line` arrows scale both components
  proportionally when shorter than the head; curve/path arrows fall back to a
  headless stroke when the terminal cross-section cannot fit inside the head
  base. Closed `Spline2D` arrows still follow first-to-last stored point; full
  `Circle` arrows preserve exact start/end equality (`0.125` px target, `4096`
  cap). `Line` arrows default to `Flat` tails (legacy `Float2` `Shape2D` path),
  while `Square`/`Round` tails use `double` geometry (`Round` adds only the
  outward semicircle; coincident endpoints draw nothing on CPU, whereas GPU
  `Round` arrows draw a disk).
- **`Circle` frames, arcs, trimmed arcs, and segments**:
  - AA `Circle` frames split rows into untouched hole, solid bulk-written ring,
    and inner/outer distance-AA bands (rounded to bytes independently before
    subtraction; tiny frames scan the outer span directly).
  - Partial `Circle` arcs default to `Flat` caps, clamp inner radius at `0`
    (using visible radial width for caps), union overlapping caps once, and drop
    caps on full sweeps via the frame path. GPU `Circle` arcs also omit caps on
    full sweeps. They keep the full specified thickness past the center and can
    composite overlapping caps repeatedly on partial sweeps.
  - `paintTrimmedArc` / `overwriteTrimmedArc` follow
    [`drawTrimmedArc()`](../renderer2d/README.md#trimmed-circle-arcs): sectors
    wider than half a turn split into two forward quadrants plus a middle sector
    using `max(innerRadius, trim)` so backward ray extensions are not cut.
  - `paintSegment` / `overwriteSegment` (and `FromAngles`, using `sin^2` height
    conversion to avoid small-angle cancellation) require positive radius
    (matching GPU `drawSegment()`, while GPU `drawSegmentFromAngles()` uses
    `|r|`).
- **`SuperEllipse`**: Fills use analytic horizontal cross-sections (`n == 2`
  delegates to `Ellipse`). Frames subdivide one quadrant by max chord deviation
  (`0.125` px target, max `16` levels), reflect across both axes (`n == 1`
  emits 4 diamond vertices directly), and delegate to closed `LineString`
  stroking—including `n == 2`, avoiding per-pixel ellipse distance solving.

## API inventory and GPU differences

Both `paint` and `overwrite` forms exist unless noted; pending extensions are
tracked in [TODO.md](../../TODO.md).

| Shape | Image families | Additional GPU drawing features / differences |
| --- | --- | --- |
| Point, Vec2, Float2 | Pixel / centered square | No direct `.draw()` family |
| Rect, RectF | Fill, centered and inner/outer frame, four-radius rounded fill/frame | Dashed frame, shadow, gradients, patterns; `Rect` image frame has integer and floating thickness forms |
| Circle | Fill, frame, pie, arc with independent caps, trimmed arc, segment (height / angles), crescent, teardrop, arc arrow / double-headed arc arrow | Dashed frame, shadow, gradients, patterns |
| Ellipse | Fill, frame, pie, rotated fill/frame, arc with independent caps | Dashed frame, gradients, patterns; GPU pie uses absolute radii |
| SuperEllipse | Fill, centered frame | Gradients, patterns |
| Triangle, Quad | Fill, centered and inner/outer frames with `JoinStyle` | Vertex colors, patterns |
| RoundRect | Fill, frame, balloon fill/frame | Dashed frame, shadow, gradients, patterns |
| Line | Stroke with independent end caps, arrow with tail cap, double-headed arrow | Gradients and line styles |
| LineString | Open stroke with independent end caps, closed stroke, arrow / double-headed arrow | Vertex colors, gradients, patterns, vertex markers |
| Bezier2, Bezier3 | Adaptive stroke, arrow / double-headed arrow, quality/budget controls | GPU quality includes renderer transforms and render-target resolution |
| Polygon, MultiPolygon | Fill, frame, offsets | Transformed drawing, wireframe, patterns |
| Shape2D | Fill, frame, offsets | Wireframe, patterns; CPU uses vertex contour (even-odd, matching `mouseOver()`); GPU fill uses triangle indices |
| Spline2D | Adaptive open / closed stroke, independent open end caps, arrow / double-headed arrow, per-curve quality/budget controls | GPU quality includes renderer transforms and render-target resolution; open GPU paths default to `Square` caps |

- **`MultiPolygon` vs. `Polygon` frames**: `MultiPolygon` paints members
  sequentially (overlapping members composite repeatedly). `Polygon` frames
  combine the outer ring and all holes via maximum coverage before compositing
  once, grouping active intervals so disjoint contours do not rescan each
  other's bounds.
- **`Shape2D`**: Passes `Float2` vertices directly as a closed contour without
  reading triangle indices; indexed triangle-union rasterization is separate API
  work, not part of contour painting.

## Triangle and Quad centered frame joins

[JoinStyle.hpp](../../Siv3D/include/Siv3D/JoinStyle.hpp) defines corner geometry
shared across CPU and GPU: omitting `JoinStyle` selects `Bevel` everywhere.
`Miter` extends to the offset-line intersection without a length limit; `Bevel`
clips acute corners below `60` degrees at half-width along the outward bisector
(not a simple chord bevel); explicit `Round` preserves historical rounded-stroke
and distance-band behavior.

Adjacent duplicate vertices and repeated closing points are stripped (`< 3`
remaining points draw nothing); collinear continuations/reversals add no
`Bevel`/`Miter` corner (leaving flat ends on collapsed lines, whereas `Round`
keeps vertex disks). `SpanCursor` retains the two active crossing edges per
piece across sample rows while computing X from original endpoints and slopes so
row clipping never introduces incremental drift.

## Triangle and Quad inner/outer frames

```cpp
triangle.paintFrame(image, 6.0, 0.0, color); // Inward only, Bevel default.
quad.overwriteFrame(image, JoinStyle::Round, 2.0, 8.0, color.premultiplied());
```

Geometrically, the frame is the union of a centered joined stroke of radius
`innerThickness` clipped inside the even-odd interior and one of radius
`outerThickness` clipped outside (supporting concave/crossed Quads and collapsed
holes without moving vertices, composited once). Duplicate vertices and
collinear backtracking are stripped identically to the
[GPU fallback](../renderer2d/gpu-joins.md). Equal positive widths on
`Bevel`/`Miter` reuse the centered scan directly; explicit `Round` uses signed
boundary-distance subtraction (whose non-AA boundary ties can differ from
half-open fills).

## Open stroke caps

`Line`, `LineString`, `Bezier2`, `Bezier3`, and open `Spline2D` accept a single
cap or independent `(startCap, endCap)` after `image`. **Omitting caps selects
`Round` for Image writing, whereas GPU `draw()` defaults to `Square`**—specify
caps explicitly when comparing CPU and GPU output.

- Collapsed geometry: a zero-length `Line` or `>= 2` coincident-point open
  `LineString` draws the union of both caps (`Square` -> square, `Round` ->
  disk, two `Flat` caps -> nothing). Empty/1-point `LineString`s and
  all-coincident `Bezier`/`Spline2D` curves (which adaptively sample to 1 point)
  draw nothing.
- On a short mixed `Round`/`Flat` segment, the `Round` disk is clipped at the
  opposite `Flat` endpoint plane so it cannot protrude past the `Flat` end.
- Wide multi-part AA strokes (`width >= 2` px, span `>= 8` px) skip already
  saturated (`255`) prefixes/suffixes, and row buffers grow geometrically before
  `assign()` to avoid repeated libc++ allocations and double zero-fills.

## Reusing sampled curves

`Bezier2/3` and `Spline2D` Image methods share the
[adaptive tessellation kernel](bezier-drawing.md) (`targetError = 0.5` Image px,
`maxSegments = 256`—applied **per `Bezier3` interval** on `Spline2D`, independent
of renderer transforms). After sampling, `< 2` open points or `< 3` closed
points draw nothing.

For repeated draws of unchanged curves, sample the whole connected path once and
reuse the `LineString` (painting individual cubics separately adds internal caps
and double-composites knots; closed conversion omits the repeated endpoint, so
pair it with `paintClosed` / `overwriteClosed`):

```cpp
LineString outline; // Retain across frames to reuse capacity.
path.toLineStringAdaptive(outline, 0.5, 256);
if (path.isClosed())
{
    outline.paintClosed(image, 6.0, color);
}
else
{
    outline.paint(image, LineCap::Round, LineCap::Flat, 6.0, color);
}
```

## Validation and measurement

- **Automated & visual checks**:
  [ImageDrawingTestHelper.hpp](../../Test/ImageDrawingTestHelper.hpp) provides
  independent scalar compositing/sampling oracles and `ImageEquals` (keep test
  oracles independent of `ImageDraw`/`ImagePixel` internals, and never replace a
  distance oracle with sample coverage or widen tolerances silently).
  [ImagePaintTarget tests](../../Test/Test_ImagePaintTarget.cpp) cover both
  storage formats, pixel and row rounding, and antialiased edges through
  `WarpAffine` and `SourceOver`. Interactive CPU-vs-GPU and alpha inspection lives in
  [ImageWriting.md](../../Test/Manual/ImageWriting.md).
- **Commands (macOS, outside sandbox)**:
  ```sh
  ./macOS/run-tests.sh '--test-case=ImagePaintTarget.*,ImageDrawingTestHelper.*,~[benchmark]ImageDraw.*,~[benchmark]ImageShapeExtensions.*,~[benchmark]ImagePolygonFrame.*,~[benchmark]ImageJoinStyle.*,~[benchmark]Spline2DImage.*'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=ImageDraw.benchmark*'
  ./tools/benchmarks/image-stroke-profile/run.sh {timing|allocations|frames-timing|frames-allocations} /tmp/siv8-stroke-out
  ```
- **Design conclusions from profiling**
  ([profile.cpp](../../tools/benchmarks/image-stroke-profile/profile.cpp) and opt-in
  `[.benchmark]` suites):
  1. **No public rasterizer context yet**: Point normalization and fresh scratch
     setup are much cheaper than rasterization on long paths; reusing a sampled
     `LineString` helps, whereas a public retained rasterizer context is not
     justified without concrete application bottlenecks
     (see [curve integration costs](bezier-drawing.md#spline-and-image-integration-costs)).
  2. **Within-draw scan state beats cross-draw geometry caches**: In
     `Triangle`/`Quad` frames, edge/corner preparation is sub-microsecond while
     rasterization/compositing dominates, justifying per-draw `SpanCursor` edge
     retention rather than cross-draw caches.
  3. **Ellipse frame distance bounds**: Normalized-radius culling cuts rotated
     and unrotated frame time by ~6–7x (though exact distance frames remain
     costlier than stroking a cached `Polygon`). Always check exact RGBA bytes
     alongside timings when touching those bounds.
  4. **Opaque-convergence pitfall**: Repeated `paint()` benchmarks into an
     uncleared destination converge destination alpha toward `255`; measure
     fresh translucent destinations separately when changing alpha compositing,
     and keep timing thresholds out of automated correctness tests.
