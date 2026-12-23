# Triangle and Quad GPU joins

`Triangle::drawFrame` and `Quad::drawFrame` (centered and `inner, outer`
overloads) default to `Bevel` ([JoinStyle.hpp](../../Siv3D/include/Siv3D/JoinStyle.hpp)),
matching [Image frame joins](../geometry2d/image-writing.md#triangle-and-quad-innerouter-frames).
`Bevel` clips acute corners `< 60_deg` at half-width along the outward bisector
(`1e-12` dot-product / radian threshold bias stabilizes rotated equilateral
corners); `Miter` is unlimited; `Round` uses `Renderer2D` circle-pie quality
under raster RMS scale. Gallery:
[Renderer2DJoinStyle.md](../../Test/Manual/Renderer2DJoinStyle.md); CPU
benchmark: [renderer2d-join-benchmark.md](../development/renderer2d-join-benchmark.md).

## Direct meshes

[ClosedLineString.cpp](../../Siv3D/src/Siv3D/Polygon/ClosedLineString.cpp)
passes the original three or four vertices and both widths to
[TryBuildSmallPolygonFrame](../../Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder_Rounded.cpp).
Centered frames use half the width on each side. The builder intersects
offset lines in `double` and emits disjoint edge trapezoids and corner fans in
one write-only reservation. It needs no heap storage, polyline simplification,
or miter splitting. An empty optional requests fallback before reservation.
An engaged zero signals allocation failure and suppresses a second attempt.

- **Triangles** retain a similar triangular hole while the inner width is
  below the inradius (`2 * area / perimeter`). At or above that width, the
  three inset edges vanish together. The builder fills the same convex outer
  contour with a fan of `vertexCount - 2` triangles for all three join styles.
- **Convex quads** require every inset edge to project positively onto its
  original direction. Both a vanished hole and an individual short edge
  disappearing earlier require fallback.
- **Simple concave quads** have three strict turns of one sign and one of
  the other. At the reflex corner the outer intersection anchors an inward
  fan. Its join uses the inner width. To keep translucent coverage single,
  each corner must clear both nonincident segments by more than twice its
  full miter reach, computed with the larger width. This separates all
  corner disks and keeps unrelated edge strips apart. The bound is
  conservative even for clipped and rounded corners.
- Crossings, duplicate points, collinear corners and insufficient clearance
  take the topology fallback. Convex rings skip the clearance calculation.

## Common shapes and width limits

Rotation and winding never trigger fallback on eligible convex rings. Inset
collapse depends solely on **`innerWidth`** (`centeredWidth / 2`; outer-only
frames never collapse):

| Reference shape | Centered collapse width |
| --- | ---: |
| Equilateral triangle (side `200`) | `115.47` |
| `240 x 120` rectangle, `160/240 x 120` trapezoid, `200 x 120` parallelogram | `120.00` |
| Rhombus (diagonals `200 / 120`) | `102.90` |

(A narrow trapezoid's short base can vanish earlier, triggering fallback at its
first collapsed inset edge.)

## Fallback robustness

- **Exact Boost orientation**. Local stroke and ring types select Boost's
  adaptive exact `side_robust` (`fp_equals_policy`) strategy exclusively
  for this GPU fallback. Default approximate collinearity is
  non-transitive and triggers libc++ strict-weak-ordering assertions on cases
  such as `Quad{{61,93}, {22,119}, {7,208}, {221,152}}`, width `160`, `Bevel`.
- **Pre-Earcut kink removal**. An in-place pass removes roundoff collinear kinks
  (`area <= 32 * DBL_EPSILON * maxAdjacentEdgeLengthSq`, preserving reversals) so
  sliver triangles cannot double-blend MSAA boundary samples.
- **Simple concave quads** use the difference between the expanded and
  contracted filled rings. A zero offset uses the original area. Repeating
  the first edge of a linear buffer can lose the stroke and fill its hole,
  depending on the starting vertex and input translation. Closing the ring
  at a single vertex removes the overlapping segment. Keep all four strict
  corners during buffering so width-relative simplification cannot collapse
  a thin quad to a point.
- **Other inner/outer frames** normalize the original contour, intersect the
  inner stroke with that filled region, subtract the region from the outer
  stroke, and union all resulting polygons (including disconnected lobes of
  inward-only crossed `Quad`s) before Earcut triangulation (equal positive
  widths reuse the centered buffer). Focused checks:
  `./macOS/run-tests.sh '--test-case=Renderer2D.join_style*'`
  ([Test_Renderer2DJoinStyle.cpp](../../Test/Test_Renderer2DJoinStyle.cpp)).
