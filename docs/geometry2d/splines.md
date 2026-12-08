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
- **Locations vs. distances**: `computeClosestPoint()` returns a
  [SplineClosestPoint2D](../../Siv3D/include/Siv3D/SplineClosestPoint2D.hpp)
  holding `{ SplineLocation{ segmentIndex, t }, position, distanceSq }`; pass
  its `SplineLocation` to `Spline2DMeasure::distanceAt()` to obtain arc-length
  progress. Closing a spline alters geometry, whereas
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
