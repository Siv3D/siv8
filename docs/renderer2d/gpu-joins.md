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

## Direct convex mesh vs. topology fallback

[ClosedLineString.cpp](../../Siv3D/src/Siv3D/Polygon/ClosedLineString.cpp)
probes `tryAddSmallConvexFrame` (`Vertex2DBuilder::TryBuildSmallConvexFrame` in
[Vertex2DBuilder_Rounded.cpp](../../Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder_Rounded.cpp))
with distinct ring vertices and `(innerWidth, outerWidth)` (`width / 2` each for
centered frames), bypassing polyline `Float2` simplification/miter-splitting so
unlimited `Miter` geometry stays exact:

1. **Eligibility**: Nonnegative widths (`sum > 0`) and a strictly convex 3- or
   4-corner ring (duplicate edges, collinear corners, concavity, or crossings
   reject to fallback).
2. **Inset check**: Intersect adjacent offset lines in `double` and require
   **every inset edge to have strictly positive projection onto its original
   edge direction**, rejecting both collapsed holes and short `Quad` edges
   vanishing before the hole closes.
3. **Disjoint emission**: Emit edge trapezoids + inset-anchored corner fans in
   one write-only buffer reservation using fixed stack storage (interiors are
   disjoint, so translucent alpha applies once; `BufferCreatorFunc` returning
   `none` signals unsupported topology for fallback, whereas an engaged `0`
   means handled buffer allocation failure without fallback retry).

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

- **Exact Boost orientation**: Fallback buffer generation uses a local span view
  selecting Boost's adaptive exact `side_robust` (`fp_equals_policy`) strategy
  scoped exclusively to this GPU fallback—default approximate collinearity is
  non-transitive and triggers libc++ strict-weak-ordering assertions on cases
  such as `Quad{{61,93}, {22,119}, {7,208}, {221,152}}`, width `160`, `Bevel`.
- **Pre-Earcut kink removal**: An in-place pass removes roundoff collinear kinks
  (`area <= 32 * DBL_EPSILON * maxAdjacentEdgeLengthSq`, preserving reversals) so
  sliver triangles cannot double-blend MSAA boundary samples.
- **Inner/outer fallback**: Normalizes the original contour, intersects the
  inner stroke with that filled region, subtracts the region from the outer
  stroke, and unions all resulting polygons (including disconnected lobes of
  inward-only crossed `Quad`s) before Earcut triangulation (equal positive
  widths reuse the centered buffer). Focused checks:
  `./macOS/run-tests.sh '--test-case=Renderer2D.join_style*'`
  ([Test_Renderer2DJoinStyle.cpp](../../Test/Test_Renderer2DJoinStyle.cpp)).
