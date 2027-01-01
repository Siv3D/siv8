# Geometry2D

Public contracts live in the headers, including
[Raycast.hpp](../../Siv3D/include/Siv3D/Geometry2D/Raycast.hpp),
[Distance.hpp](../../Siv3D/include/Siv3D/Geometry2D/Distance.hpp), and
[SignedDistance.hpp](../../Siv3D/include/Siv3D/Geometry2D/SignedDistance.hpp).

- [Writing 2D shapes to Image](image-writing.md): CPU rasterization, compositing,
  CPU/GPU differences, and profiling conclusions.
- [Dashed drawing](dashed-drawing.md): `LineStyle` on paths, curves, arcs, and
  `RoundRect` frames, perimeter period fitting, and corner/seam limits.
- [Spline paths](splines.md) covers ownership, arc-length inversion,
  [point projection](splines.md#point-projection), and outline caching.
- [Bezier and Spline drawing](bezier-drawing.md): density tessellation, curved
  and double-headed arrows, algorithm tradeoffs, and spline integration costs.
- [Variable-width strokes](#variable-width-strokes) on open polylines and
  Bézier curves. The [animated comparison](../../Test/Manual/VariableStroke.md)
  shows pressure, tapering, edge colors and the join shared with Trail.
- [Rounded drawing tessellation](rounded-drawing.md): `252`-interval reference
  budgets, [independent-corner rectangles](rounded-drawing.md#independent-corner-rectangles),
  [rounded speech balloons](rounded-drawing.md#rounded-speech-balloons), ellipse
  dash length caches, and `SuperEllipse` octant subdivision.
- [Crescents, lenses, and teardrops](circular-shapes.md): direct `Circle` fills,
  `Shape2D` builders, and cancellation-free boundary construction.
- [Trail and TrailMotion](trail.md) covers time-based samples, variable-width
  joins, texture coordinates and [segment culling](trail.md#区間カリングと再構築). See the
  [effect gallery](../../Test/Manual/TrailEffects.md) for layered trails and
  [Infinity Rally](../../Test/Manual/Trail.md) for interactive checks.
- [Drawing extension proposals](proposals/drawing-extensions.md) covers unadopted
  style, arrow, shape-generation and compound-path designs.
- [Boost.Geometry dependencies](proposals/boost-geometry.md) identifies the
  remaining uses and when to revisit the long-term alternatives.

## Variable-width strokes

[`drawStroke()`](../../Siv3D/src/Siv3D/Stroke/SivStroke.cpp) keeps width sampling
out of the fixed-width drawing path. A pressure trace can stream its original
points directly. A distance taper first measures the open path so it can emit
each section without storing an auxiliary array of positions and widths.
[Trail](trail.md#帯の接合と描画費用) retains its own history, timing and UV phase.
All three use the same [CPU mesh builder](../../Siv3D/src/Siv3D/Stroke/StrokeMeshBuilder.hpp)
for corners, caps and batch boundaries.

The [sample contract](../../Siv3D/include/Siv3D/Stroke.hpp) for Bézier curves
uses a fixed number of intervals in parameter space. A straight centerline can
have zero width at both ends and a wide middle, so centerline error alone
cannot guide tessellation. The [Splash jets](../../Test/Manual/ParticleSystem2D.md#particle-studies)
use this parameter to trace the time before each drop reached its current
position. At a stationary sample, the first nonzero derivative gives the
tangent direction. An even order reverses it across the sample, requiring a
break with the same attributes on both sides. An odd order keeps it continuous.

The maximum subdivision count must leave room for both caps and any breaks in
one batch. This lets the builder write the mesh as it samples without drawing
before all callbacks have returned. Nested calls need independent working storage.
The [render tests](../../Test/Test_Stroke.cpp) exercise this order.

## Band triangulation

[Mesh2D::Band and setBand](../../Siv3D/include/Siv3D/Mesh2D.hpp) take paired
points. Callers supply the correspondence, so two edges sampled independently
by arc length may fold even when the outer boundary looks simple. A local
crossing keeps its triangle slots for `drawSubset()`. There is no global
overlap removal. The interleaved vertices are not a polygon boundary.

For consecutive sections A→B and C→D, the boundary is A→B→D→C. A valid
diagonal fixes coverage but switching between AD and BC can abruptly change
the interpolation inside the cell. Compare the gold stripe and translucent
fill in [the split comparison](../../Test/Manual/Mesh2DBand.md) and the UV
probe in [the tests](../../Test/Test_Mesh2DBand.cpp).

The mean of the corners can leave the region from which all four edges
are visible. Instead, `WeightedFan` blends the two diagonal midpoints.
Each diagonal's weight comes from the product of its two signed triangle
areas, clamped below at zero. Reversing winding leaves these products
unchanged. Both midpoints are usable in a convex cell. As a cell becomes
concave the invalid diagonal's contribution reaches zero continuously.
The remaining midpoint sees all edges. At a pinched end both products
vanish, so the center falls back to the corner mean.

For the default UVs both diagonal midpoints map to the same value, so a fan
centered on one diagonal reproduces that diagonal's affine interpolation on
each side. Arbitrary vertex attributes need not share this property. Strong
deformation can still stretch the texture. If the original curves are
available, sampling more corresponding sections can improve the result.

## Discrete Fréchet distance

Exchanging the paths in [`DiscreteFrechetDistance`](../../Siv3D/include/Siv3D/Geometry2D/DiscreteDistance.hpp)
transposes the dynamic programming table. Reversing a path can change the
answer. The [implementation](../../Siv3D/src/Siv3D/Geometry2D/SivGeometry2D_DiscreteDistance.cpp)
therefore keeps one row along the shorter path, taking O(nm) time and
O(min(n, m)) space. The recurrence uses only minima and maxima, so applying
the square root once at the end preserves the ordering of distances.
When tuning the inner loop, compare smooth paths with irregular paths.
Branch prediction can make a change that helps one workload slower on the
other. Check accuracy against the [full-table reference](../../Test/Test_Geometry2D_DiscreteDistance.cpp).

## Discrete Hausdorff distance

[`DiscreteHausdorffDistance(a, b)`](../../Siv3D/include/Siv3D/Geometry2D/DiscreteDistance.hpp)
is directed. Exchanging the paths can change the answer. For finite coordinates,
reordering vertices within a path can change the search cost while preserving
the answer. Once a candidate in `b` is no farther from the current vertex in
`a` than the running maximum, that search cannot increase the maximum.
The [implementation](../../Siv3D/src/Siv3D/Geometry2D/SivGeometry2D_DiscreteDistance.cpp)
compares squared distances in groups of four to limit the cost of checking
for an early exit. It uses O(1) extra space and O(nm) time in the worst case.
Benchmark both directions of traversal on a path moving away from the target.
Successive new maxima require full searches, while the reverse traversal
can stop early. Check both against the [exhaustive reference](../../Test/Test_Geometry2D_DiscreteDistance.cpp).

## Pole of inaccessibility

[`PoleOfInaccessibility`](../../Siv3D/include/Siv3D/Geometry2D/PoleOfInaccessibility.hpp)
maximizes the distance to the boundary of a single ring. The
[search](../../Siv3D/src/Siv3D/Geometry2D/SivGeometry2D_PoleOfInaccessibility.cpp)
reads the vertices directly. Signed clearance is positive inside and changes
by at most the distance moved, so a square's center clearance plus its half
diagonal bounds the whole square. Half the shorter bounding-box side bounds
the whole ring. A better center is kept even if its square needs no subdivision.
When comparing implementations, check containment and clearance against
[known inradii](../../Test/Test_Geometry2D_PoleOfInaccessibility.cpp).
An elongated rectangle has many equally good centers.

## Validation of generated polygons

[`ComposePolygons`](../../Siv3D/include/Siv3D/Geometry2D/ComposePolygons.hpp)
assigns holes to outer rings using the original contour coordinates before
triangulation. The [glyph renderer](../../Siv3D/src/Siv3D/Font/GlyphRenderer/PolygonGlyphRenderer.cpp)
uses this path to build polygons from font outlines.
[Boolean operations](../../Siv3D/include/Siv3D/Geometry2D/PolygonBoolean.hpp)
combine regions of existing polygons and rectangles.

[Polygon validation](../../Siv3D/src/Siv3D/Polygon/PolygonValidation.cpp)
borrows the outer ring and holes. This also lets [simplification](../../Siv3D/src/Siv3D/Polygon/PolygonDetail.cpp)
check tentative edits directly on its output rings. Near collinearity, allow
for the rounding of each coordinate independently. For example, translating
a thin triangle along its horizontal base should not change the precision
of its height. Rotation can move a contact slightly off an edge, and gaps
within rounding error may be classified as contacts.

[Duplicate detection](../../Siv3D/src/Siv3D/Polygon/GeometryCommon.cpp)
uses exact vertex equality within each ring. Comparing up to 16 vertices
directly costs at most 120 comparisons and avoids a hash table allocation
for each small hole. In macOS Release measurements on Apple M2, direct
comparison and hashing cost about the same at 32 vertices on a regular
polygon. The lower cutoff leaves room for differences across CPUs.
When revisiting it, time both `Polygon::Validate()` and construction with
validation enabled. For a square with 16 square holes, direct comparison
reduced those times from 2.85 to 1.84 µs and from 10.97 to 9.82 µs,
respectively (medians of four alternating runs).

After excluding crossings, overlaps and nested holes, a cycle of rings
and distinct contact points separates the interior. Several rings meeting
at one point contribute only one contact node. Connecting every pair of
rings directly would spuriously reject this case. When measuring
[validation](../../Test/Test_PolygonValidation.cpp), include dense smooth
contours as well as shapes with many holes or long overlapping edge bounds.
The former benefit from merging ordered runs, while the latter can spend
most of their time in pairwise checks.

[LineString buffers](../../Siv3D/src/Siv3D/Polygon/LineStringBuffer.cpp)
and [`Or(MultiPolygon, Polygon)`](../../Siv3D/src/Siv3D/Geometry2D/SivGeometry2D_PolygonBoolean.cpp)
validate the [temporary output rings](../../Siv3D/src/Siv3D/Polygon/GeometryCommon.cpp)
before building a `Polygon`. Remove one repeated closing
point before checking each ring, so validation sees exactly the vertices
that will be triangulated. Only the line buffer also removes consecutive
duplicates and discards holes with fewer than three vertices. Applying that
cleanup to union results could turn a rejected component into an accepted one.

Keep [GeometryCommon.hpp](../../Siv3D/src/Siv3D/Polygon/GeometryCommon.hpp)
limited to the Boost.Geometry models and registrations shared by these paths.
Including the full library there makes even `ComposePolygons` parse the overlay
and buffer algorithms. Include algorithms at their call sites and use
[BoostGeometryBuffer.hpp](../../Siv3D/src/Siv3D/Polygon/BoostGeometryBuffer.hpp)
for the buffer strategies. The [join benchmark](../development/renderer2d-join-benchmark.md)
also compiles the closed-stroke implementation and needs its own validation headers.

## Polygon triangulation

[`Triangulate`](../../Siv3D/src/Siv3D/Polygon/Triangulate.cpp) accepts native
rings for [Polygon](../../Siv3D/src/Siv3D/Polygon/PolygonDetail.cpp) and
[Physics2D](../../Siv3D/src/Siv3D/Physics2D/P2Partition.cpp).
The [frame fallback](../../Siv3D/src/Siv3D/Polygon/ClosedLineString.cpp)
already owns Boost.Geometry rings. Both callers lend their existing storage
to [Earcut](../../Siv3D/src/Siv3D/Polygon/EarcutIndices.hpp) for the duration
of the call. Keep the ring type local to each caller to avoid converting
hole arrays or including Boost.Geometry in the native triangulation unit.
Earcut indices address the outer boundary followed by the holes in input
order. Flattening vertices for rendering must preserve that order.

## Closed LineString buffers

For [LineString buffers](../../Siv3D/src/Siv3D/Polygon/LineStringBuffer.cpp),
the distance is the radius on each side of the path. Repeating the first edge
to force a join at the seam can make a linear buffer select the hole as the
exterior or produce a self-intersection. With `CloseRing::Yes`, a simple ring
defines a region. Its stroke is the expanded region minus the inset. Since
the inset is contained in the expansion, its components can become holes
directly, preserving any holes the expansion created by closing narrow gaps.
Keep all inset components until this step. A single-polygon buffer cannot
distinguish an inset that splits from one that disappears.

Use the same simplified contour for both offsets. Simplifying each offset
independently can collapse a thin ring to a point. Preserve reversals when
removing straight subdivisions, and keep self-crossing or retraced paths as
lines so that repairing an area cannot erase part of the stroke. The public
Miter limit and Round quality differ from [GPU frame joins](../renderer2d/gpu-joins.md).
See [polygon tests](../../Test/Test_Polygon.cpp) for the boundary cases.

For an exact reversal, trace both sides of the line in opposite directions
and combine their signed edges in one Boost.Polygon set. The two sides share
a flat end at each reversal. Splitting the line and taking the union of two
buffers can lose coverage even when the resulting polygon passes validation.
Check points inside each edge's stroke as well as the area and holes.

Only the reversal path rounds coordinates to a local integer grid. Its origin
is the center of the input bounds. Choose a power-of-two spacing that keeps
offsets, including miter tips, within ±2²⁹ grid units. Gaps or strokes near
that spacing can collapse. For other self-crossing four-point paths,
overlap a non-crossing edge at the seam to avoid duplicating an intersection.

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
