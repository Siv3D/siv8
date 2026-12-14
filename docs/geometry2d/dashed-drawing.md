# Styled curve and path drawing

`LineString` (`draw` / `drawClosed`), `Bezier2`, `Bezier3`, and `Spline2D`
accept [LineStyle.hpp](../../Siv3D/include/Siv3D/LineStyle.hpp) as their first
`draw()` argument. `Solid` delegates directly to ordinary stroke rendering.

| Pattern | Visible lengths / gaps (in stroke-width units) | Period `P` |
| --- | --- | ---: |
| `Dotted` | `1 / 1` | `2` |
| `Dashed` | `2.4 / 1.6` | `4` |
| `LongDash` | `7 / 3` | `10` |
| `DashDot` | `6 / 1.5 / 1 / 1.5` | `10` |
| `RoundDot` | Diameter `1`, nominal center spacing `2` | `2` |

- **Coordinates & phase**: Distances are measured in source coordinates (on the
  adaptively sampled polyline for curves) before `Local * Camera` transforms.
  Positive `dotOffset` advances the pattern and wraps modulo period.
- **Caps and seams**: On patterned open paths, `Flat` clips at the endpoints.
  `Square` and `Round` extend the **entire path** by half the stroke width and
  anchor the dash pattern at the extended start. Closed paths ignore caps,
  merge visible stroked runs across the seam, and keep whole `RoundDot`s within
  one cycle (seam spacing can differ from regular pitch).
- **Open non-`Flat` round dots**: At zero phase, a path of length `L >= w`
  places full dots of diameter `w` at both endpoints. The pitch is
  `L / round(L / (2w))`. A shorter path with positive length centers a single
  dot at its midpoint with pitch `2w`. Each unit of `dotOffset` moves the
  centers by half the pitch, so shifted dots can be clipped by the extended
  ends. The dot count changes discretely as the path grows. Use `RoundDotFlat`
  for fixed spacing during animation. The built-in `Line` shader and sampled
  paths share this placement rule. The built-in `Line` path uses one quad,
  including for gradients. Its dedicated vertex shader unpacks the side and
  pitch-to-diameter ratio from the signed V coordinate. Selecting a custom
  vertex or pixel shader on a straight line preserves the original UV range
  and spacing behavior, which can stretch or compress the dots.
- **Piece budget**: Paths/arcs/frames enforce a **`4096`-piece limit** before
  closed-seam merging; exceeding it draws nothing rather than a truncated prefix.

## Circle and ellipse arcs

`Circle::drawArc(LineStyle, ...)` and `Ellipse::drawArc(LineStyle, ...)` take
single-color styles with nominal dash width `w = innerWidth + outerWidth`
measured along the midpoint offset curve (`Circle` analytic; `Ellipse` uses an
offset-aware 4-entry bounded arc-length table while evaluating final vertices
and normals analytically on the ellipse):

- **Full-circumference period fitting**: Even on partial sweeps, repeat count is
  fitted to the **full circumference `C`** via `max(1, round(C / (P * w)))`,
  yielding `pitch = C / count` (`RoundDot` keeps diameter `w` and adjusts only
  center spacing). Phase uses `pitch / P` anchored at `startAngle` independently
  of sweep and cap, so animating sweep reveals/clips a stationary pattern
  without shifting dashes at `360_deg`.
- Non-`Flat` patterned caps extend arc ends by `min(w / 2, remainingGap / 2)`.
  Two seam fragments of a split `RoundDot` share one fixed center and count once
  toward the `4096` budget. Existing `drawDashedFrame()` APIs retain their
  explicit dash-count/ratio contract.

## Rounded frames

`RoundRect::drawFrame(LineStyle, ...)` (centered or `inner, outer` widths) treats
the four sides and four quarter arcs as one closed midpoint perimeter, fitting
an integer repeat count by the same rule as styled arcs. Phase starts at the
upper-left top contact and advances clockwise without restarting at segment
junctions; caps are ignored, and radius normalization / collapsed-interior fill
fallback match solid `RoundRect` frames. (`drawDashedFrame(RectangularDashStyle, ...)`
remains separate; four-radius `Rect`/`RectF` frames and `Polygon` outlines are
not part of this overload.)

## Rendering limits

- Distance-cut dashes emit flat-ended GPU strokes without Boolean overlap
  removal; `RoundDot` emits tangent-oriented `4`-vertex/`6`-index shader quads
  (dots crossing corners stay circular rather than bending).
- At a polyline corner (even `90_deg`), a dash ending shorter than the miter
  projection past the vertex can fold over itself and double-blend when
  translucent. Tight inward ellipse offsets, self-intersections, and neighboring
  dots on sharp bends likewise blend without union masks.

## Implementation and measurement

- **Shared builders**:
  [DashPattern.hpp](../../Siv3D/src/Siv3D/Geometry2D/DashPattern.hpp) provides
  the distance/fitted-period cursor for paths, arcs, and `RoundRect` frames.
  [DashedPath.hpp](../../Siv3D/src/Siv3D/Geometry2D/DashedPath.hpp) builds a
  cumulative-distance table (stripping exact duplicate vertices and excluding
  join auxiliary vertices from distance placement) into renderer-owned scratch
  arrays without per-dash heap allocations. Arc and `RoundRect` builders emit
  directly into one backend reservation via write-only upload cursors.
- **Validation & benchmarks**: Interactive preset/seam/arc/frame comparison
  lives in [DashedPathDrawing.md](../../Test/Manual/DashedPathDrawing.md). Run
  opt-in CPU submission benchmarks in Release (and isolated RAM vs. Metal
  write-combined checks in
  [renderer2d-index-upload.mm](../../tools/benchmarks/renderer2d-index-upload.mm) per
  [upload rules](../renderer2d/README.md#measuring-cpu-writes-to-upload-buffers)):
  ```sh
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=DashedPath.submission_benchmark'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=StyledArc.submission_benchmark'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=StyledRoundRect.submission_benchmark'
  ```
