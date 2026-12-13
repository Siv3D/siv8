# Geometry2D

Public contracts live in the headers, including
[Raycast.hpp](../../Siv3D/include/Siv3D/Geometry2D/Raycast.hpp),
[Distance.hpp](../../Siv3D/include/Siv3D/Geometry2D/Distance.hpp), and
[SignedDistance.hpp](../../Siv3D/include/Siv3D/Geometry2D/SignedDistance.hpp).

- [Writing 2D shapes to Image](image-writing.md): CPU rasterization, compositing,
  CPU/GPU differences, and profiling conclusions.
- [Dashed drawing](dashed-drawing.md): `LineStyle` on paths, curves, arcs, and
  `RoundRect` frames, perimeter period fitting, and corner/seam limits.
- [Spline paths](splines.md): `Spline2D` and `Spline2DMeasure` ownership,
  arc-length inversion, and outline caching.
- [Bezier and Spline drawing](bezier-drawing.md): density tessellation, curved
  and double-headed arrows, algorithm tradeoffs, and spline integration costs.
- [Rounded drawing tessellation](rounded-drawing.md): `252`-interval reference
  budgets, [independent-corner rectangles](rounded-drawing.md#independent-corner-rectangles),
  [rounded speech balloons](rounded-drawing.md#rounded-speech-balloons), ellipse
  dash length caches, and `SuperEllipse` octant subdivision.
- [Crescents, lenses, and teardrops](circular-shapes.md): direct `Circle` fills,
  `Shape2D` builders, and cancellation-free boundary construction.
- [Trail and TrailMotion](trail.md) covers time-based samples, variable-width
  joins, and texture coordinates along a moving path. See the
  [effect gallery](../../Test/Manual/TrailEffects.md) for layered trails and
  [Infinity Rally](../../Test/Manual/Trail.md) for interactive checks.
- [Drawing extension proposals](proposals/drawing-extensions.md) covers unadopted
  style, arrow, shape-generation, variable-width stroke, and compound-path designs.

## Continuing a ray after contact

`Raycast(ray, shape, minDistance, maxDistance)` continues searching the same
target beyond a prior hit while keeping all distances relative to the original
`ray.origin` (see [RaycastContinuation.md](../../Test/Manual/RaycastContinuation.md)
and [Test_Geometry2D_Raycast.cpp](../../Test/Test_Geometry2D_Raycast.cpp)):

- Choose `minDistance` from the scene's coordinate scale and smallest relevant
  feature; there is no universal safe epsilon.
- A positive `minDistance` reaches later boundaries of the same `Polygon` or
  `MultiPolygon` without relocating `ray.origin` or altering the travel budget,
  but it also skips other geometry inside `[0, minDistance)`. Charge each hit to
  the remaining travel budget and cap contacts per update.
- Numerical hit coordinates can sit slightly off a boundary (restarting can
  yield `0`, a tiny positive hit, or a miss). Normal displacement requires
  knowing which side is valid (container interior vs. obstacle exterior), and
  tangent displacement can stay inside a curved boundary's contact band.
- Range filtering is not collision response: sliding along an edge still
  intersects that edge, and reflecting against only one normal at a corner or
  touching vertex can exit a container or enter an adjacent obstacle.

## Reflection and sliding

[RaycastResponse.md](../../Test/Manual/RaycastResponse.md) demonstrates bounded
point motion against axis-aligned rectangles: query from distance `0`, collect
**all** simultaneous blocking faces before updating velocity (reflecting every
blocked axis for bounce, or zeroing it for slide), skip departing/tangent convex
contacts on the current segment, and recheck all walls after each direction
change. Do not copy its rectangle-specific face logic verbatim to arbitrary
polygons, curves, or finite-radius bodies.
