# Crescents, lenses, and teardrops

`Circle` provides direct single-color fills (`drawCrescent`, `drawTeardrop`),
and `Shape2D` provides stored meshes (`Shape2D::Crescent`, `Shape2D::Teardrop`,
`Shape2D::Lens`; gallery: [CircularShapes.md](../../Test/Manual/CircularShapes.md)):

- **Definitions**:
  - **Crescent**: Subtracts an equal-radius circle shifted toward the opening by
    `width` (remaining thickness along the opening axis through the center, not
    a lunar phase or area ratio).
  - **Teardrop**: Convex hull of the circle and external `tip` with straight
    tangent sides.
  - **Lens**: Two equal circular arcs through `from` and `to` with perpendicular
    midpoint semi-thickness `halfWidth` (circle at
    `halfWidth == from.distanceFrom(to) * 0.5`; wider, `<= 0`, or coincident
    endpoints return an empty `Shape2D`).
- **Direct vs. stored usage**: Direct `Circle` fills adapt detail to the
  renderer's raster RMS scale each draw; `Shape2D` factories default to
  `CurveQuality{ 1.0 }` (`CurveQuality::FromSceneScaling()` opts into current
  display scale) and avoid per-frame trig when cached. Direct crescents and
  teardrops use the same `CurveQuality` subdivision as their stored meshes
  at equal scale. A shape that reduces to a full disk uses the standard
  [circle fill budget](rounded-drawing.md#shared-quality-rules). There are no direct
  crescent/teardrop frame methods or direct `Lens` fill (`Shape2D` owns
  frame/pattern/Image/`Mesh2D` operations, and `Polygon{ shape }` copies its
  `float`-derived vertices and existing triangulation without recovering
  `double` boundaries).

## Geometry and upload construction

[CircularShapes.hpp](../../Siv3D/src/Siv3D/Geometry2D/CircularShapes.hpp) emits
a clockwise boundary and deterministic triangle indices directly into either
`Shape2D`'s owned arrays or one backend write-only upload reservation (no
Boolean clipping or general triangulation):

- **Crescent**: Casts paired rays from the shared chord midpoint to both circles
  at outer-circle angular density (`<= 252` ray intervals -> `504` boundary
  vertices / `502` triangles), using a rationalized inner-ray quadratic to avoid
  catastrophic cancellation near the full-circle limit and keeping paired inner
  samples so thin outer chords are never crossed.
- **Teardrop**: Samples the exposed arc between tangent points (`<= 252`
  intervals -> `254` vertices / `252` triangles) and fans directly from `tip`.
  Every vertex lies on the outer boundary so `Shape2D::drawFrame()` and Image
  contour painting see no internal fan spokes (full-circle direct draws delegate
  to `Circle::draw()`, whereas stored full-circle teardrops use a boundary fan).
- **Lens**: With half-length `a` and half-width `h`, circular half-angle is
  `alpha = 2 * atan(h / a)`. Quarter-outline coordinates are evaluated via
  half-angle sine ratios (avoiding subtraction of huge radius/center values as
  `h -> 0`) and reflected to include both tips and both max-width points
  explicitly. Angular density scales `Circle` quality at radius `a` by
  `alpha / sqrt(sin(alpha))` (`4..252` vertices, fanned from one tip in
  `vertexCount - 2` triangles).

## Validation and measurement

Automated geometry/render checks and opt-in submission benchmarks live in
[Test_CircularShapes.cpp](../../Test/Test_CircularShapes.cpp) (and the lens
benchmark in [CircularShapes.md](../../Test/Manual/CircularShapes.md)); isolated
RAM vs. Metal write-combined builder verification lives in
[renderer2d-index-upload.mm](../../tools/benchmarks/renderer2d-index-upload.mm) (follow
[upload measurement rules](../renderer2d/README.md#measuring-cpu-writes-to-upload-buffers)).
