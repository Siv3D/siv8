# Spline paths

[Spline2D.hpp](../../Siv3D/include/Siv3D/Spline2D.hpp) stores a connected
sequence of `Bezier3` segments;
[Spline2DMeasure.hpp](../../Siv3D/include/Siv3D/Spline2DMeasure.hpp) precomputes
arc-length tables for distance-parameterized motion and queries (interactive
gallery: [Spline2D.md](../../Test/Manual/Spline2D.md)).

## Construction, parameterization, and ownership

- **Builders**: `Spline2D::FromCatmullRom(points, ...)` (or `lineString.toSpline(...)`)
  defaults to centripetal parameterization
  ([CatmullRomParameterization.hpp](../../Siv3D/include/Siv3D/CatmullRomParameterization.hpp));
  open-path endpoint tangents always use the first and last edges regardless of
  parameterization mode. `FromBezierSegments()` accepts explicit `Bezier3`
  handles with matching shared endpoints. Note that Catmull-Rom splines are
  $C^1$, not $G^2$ curvature-continuous, so constant speed alone does not yield
  continuous lateral acceleration.
- **Authored contours**. [Spline2DBuilder](../../Siv3D/include/Siv3D/Spline2DBuilder.hpp)
  connects each segment to the previous endpoint by construction. It can
  transfer the segment storage, including reserved capacity, to the spline.
  Keep the spline in drawing order for projection, dashes and paired edges.
  Only the sampled outer ring needs clockwise order for [Polygon validation](README.md#validation-of-generated-polygons).
  Validation applies to that approximation. A coarse chord can span a gap
  or hide a small loop. Check the [animated outline](../../Test/Manual/Spline2DBuilder.md)
  at the largest intended scale and at both extremes of deformation.
- **Closed paths**. Closing a spline alters geometry, whereas
  [DistanceMode](../../Siv3D/include/Siv3D/DistanceMode.hpp) controls clamping or
  wrapping of out-of-range query distances.
- **Snapshot ownership & integration**: `Spline2DMeasure` owns an immutable
  geometry snapshot (`std::move(path)` transfers segment storage; copying copies
  precomputed tables without re-integrating; replace the measure object after
  editing the spline). Arc-length integration (shared with `Bezier3`) starts
  from 32 intervals per segment **split additionally at coordinate extrema** so
  speed reversals cannot hide near quadrature endpoints, refines with bounded
  5-point quadrature, and inverts distance via bracketed Newton iteration
  (allocation-free at query time).

## Point projection

[`Spline2D::computeClosestPoint()`](../../Siv3D/src/Siv3D/Spline2D/SivSpline2D.cpp)
can run without arc-length tables. Keep its
[`SplineClosestPoint2D`](../../Siv3D/include/Siv3D/SplineClosestPoint2D.hpp)
independent of the measured result so simple proximity checks skip integration
and tangent evaluation. [`Spline2DMeasure::project()`](../../Siv3D/src/Siv3D/Spline2DMeasure/SivSpline2DMeasure.cpp)
uses one such search and evaluates the tangent and arc length only at the chosen
location. The search visits all segments and can skip solving for the closest
point on segments whose bounds exclude a better or equal result.

Preserve the winning segment even at a join. For the path below, both locations
at B have arc length 10, so converting the distance back to a location loses
which side of the corner supplied the tangent.

```text
A (0, 0) ─────────→ B (10, 0)   { 0, 1 }  →  project(B)
                    │           { 1, 0 }  ↓  sampleAtDistance(10)
                    ↓
                    C (10, 20)
```

Projection keeps the earlier segment on a tie, including a zero-length one.
Distance inversion skips zero-length segments at interior joins. At a closed
seam the first and last locations also have different distances (zero and the
full length). See the [caller guide](../../app-dev/guides/paths.md#点から経路上の進行距離を求める)
and [spline tests](../../Test/Test_Spline2D.cpp).

## Drawing and outline caching

- **Direct GPU & Image drawing**: `draw()` and `paint()`/`overwrite()` use the
  shared [density tessellation](bezier-drawing.md) (`0.5`-pixel default target,
  `maxSegmentsPerCurve = 256` **per `Bezier3` interval**; `1` keeps only knot
  endpoints) and emit a single joined stroke (closed splines join the seam; open
  Image strokes default to `Round` caps while closed paths ignore caps). Arrow
  placement spans intervals on the original cubics (see
  [path arrows](bezier-drawing.md#linestring-and-spline2d-arrows)).
- **Caching unchanged paths**: `toLineStringAdaptive(outline, targetError, maxSegmentsPerCurve)`
  evaluates `targetError` in path coordinates (retaining `outline` capacity and
  omitting the duplicate closing endpoint—pair with `drawClosed()` or
  `paintClosed()`, and see
  [spline integration costs](bezier-drawing.md#spline-and-image-integration-costs)
  and [Image curve reuse](image-writing.md#reusing-sampled-curves)).
- **Rendering vs. arc length**: Tessellation count does not reflect parameter
  speed nonlinearity—for example, `Bezier3{ {0,0}, {0,0}, {0,0}, {100,0} }`
  (`x = 100 * t^3`) renders accurately as a single 2-vertex segment but still
  requires `Spline2DMeasure` inversion for constant-speed motion.
- **Benchmark**:
  `CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Spline2DMeasure.Benchmark'`
  ([Test_Spline2D.cpp](../../Test/Test_Spline2D.cpp)).
