# Rounded drawing tessellation

`Circle::draw()` prioritizes bounded per-frame rendering work over fixed pixel
error at arbitrary zoom: full contours stop at **`252` segments**. Use this as
the reference GPU budget across circle-, ellipse-, and rounded-corner builders
([Vertex2DBuilder_Rounded.cpp](../../Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder_Rounded.cpp)),
and track **curve intervals**, **GPU vertices/triangles**, and **CPU lookup
samples** separately.

## Shared quality rules

- `CalculateCircleQuality(R)` maps effective radius `R` (under composed
  `Local * Camera * sceneRenderResolution` raster RMS scale) to quadrant quality
  `Q in [2, 63]`: for `R >= 8`, `Q = min(5 + floor((R - 8) / 8), 63)`, saturating
  at `R = 472` (`4 * Q = 252` full-circle intervals).
- `CalculateCircleArcQuality(R, angle)` computes
  `clamp(ceil((angle / (2 * pi)) * (4 * Q)), 1, 4 * Q)` intervals plus `1`
  endpoint (for `angle in [0, 2 * pi]`), keeping partial arcs/pies at ordinary
  circle angular density (`1` triangle for tiny pies, `2` for tiny flat arcs, no
  forced 4-interval floor).
- **Round caps** use `2 * Q` intervals at the effective half-width. Counting
  both endpoints gives `2 * Q + 1` rim samples, including the tip. This keeps
  the two caps of a zero-length line aligned with a circle and reduces
  contour changes when a [line shadow](../renderer2d/README.md#shape-shadows)
  starts to blur. For solid `Line` strokes, share both diameter endpoints
  with the body and keep the diameter as one edge on both sides. An extra
  midpoint on only the cap can snap off that edge during rasterization,
  exposing a gap or double coverage under MSAA.
- **Circular segments** retain a separate 4-interval minimum. Collapsing a
  thin segment to 1–2 intervals loses all or a quarter of its area.
- Public geometry generators (`outer()`, `asPolygon()`, `Shape2D` factories) and
  [Bezier/Spline tessellation](bezier-drawing.md) are independent of renderer
  transform state and this budget.

## Budget inventory

| Drawing path | Detail criterion and limit | Notes |
| --- | --- | --- |
| `Circle` fill / frame; `TexturedCircle` | Radius / outer radius; `4 * Q`, `8..252` intervals (`252` fill / `504` frame triangles max) | Reflects quadrant unit-vector table without per-vertex trig |
| `Circle` crescent / teardrop | Crescent `<= 252` ray pairs (`504` verts); teardrop `<= 252` arc intervals (`254` verts) | Single ordered boundary; see [circular shapes](circular-shapes.md#geometry-and-upload-construction) |
| `Ellipse` fill / frame (incl. rotated) | Larger axis (+ max inner/outer width); `4 * Q <= 252` | Uniform parameter spacing |
| `Circle` pie / arc; `Ellipse` pie; `TexturedCircle` pie | Radius or larger axis + sweep; `1..252` intervals | Full `Ellipse` pie delegates to ordinary fill |
| `Ellipse` arc | Merges parameter-angle and normal-angle samples within `252` body intervals (caps separate) | Preserves smooth offset bands at high-curvature tips |
| `Circle` segment | Chord-fill quality, `4..252` intervals | Preserves thin chord-to-arc area |
| `Circle` arc arrow | Outer shaft radius + remaining sweep; `<= 252` centerline intervals + head + cap | Analytic head placement |
| `Circle` dashed frame | Same arc quality per dash (`1, 2, ...` intervals) | Total work scales with requested dash count |
| `Ellipse` dashed frame | Collapses short dash to `2` endpoints when arc length `<= C / fullQuality` and both parameter span and outward-normal turn `<= 2 * pi / fullQuality`; else `>= 5` equal-distance points | Stack bitmask pre-counts exact allocation while protecting elongated tips |
| `RoundRect` fill / frame / textured fill | `<= 63` intervals/corner + 4 sides (`<= 258` fill / `512` frame triangles) | Shared corner traversal |
| `RoundRect` balloon fill / frame | `<= 63` intervals/corner + 3 tail points (`<= 259` contour points) | Non-overlapping body fan + tail triangle |
| `RoundRect` dashed frame | Proportional corner subdivision (`<= 63`/full corner), 2-point straight runs | No 5-point floor on short dashes |
| [Shape shadows](../renderer2d/README.md#shape-shadows) | Choose corner patches, arc sectors or a radial profile from the radius relative to σ | Near zero blur, match the solid contour and blend in the soft edge |
| `Round` caps on solid `Line` strokes | `4..126` intervals per cap | A strip from the body to the tip adds `2 * Q - 1` vertices and as many triangles per cap |
| `Round` caps on polylines, arrows and arcs | `4..126` intervals per cap | Each cap adds one fan center and `5..127` rim vertices |
| `Round` joins (`Triangle` / `Quad` & fallback) | Arc quality per corner turn (`>= 2` points) | Small turns emit 2 endpoints |
| `SuperEllipse` fill / frame | Octant max-heap chord-error split, `<= 256` contour intervals | Priority-scheduled across reflected octants |

## Independent-corner rectangles

`Rect` and `RectF` provide `drawRounded` and `drawRoundedFrame` with `(tl, tr, br, bl)`
radii (centered or `inner, outer` widths; gallery:
[RectRoundedDrawing.md](../../Test/Manual/RectRoundedDrawing.md)):

- Base radii clamp negatives to `0` and scale neighboring pairs to fit side
  lengths (matching `rounded(tl, tr, br, bl)`). Outer frame radii add
  `outerThickness`; inner radii subtract `innerThickness`, clamp to `0`, and
  **proportionally re-shrink if neighboring sums exceed the contracted inner
  rectangle** (nonpositive inner dimensions fill the outer shape).
- Emits directly into one reservation (`<= 256` verts / `254` tris fill fan;
  `<= 512` verts / `512` tris paired-arc frame, fanning collapsed inner corners
  around a square corner and leaving touching-endpoint degenerate triangles in
  place rather than running a compaction pass). Equal radii delegate to
  `RoundRect`; all-zero fill delegates to `Rect`.

## Progress bar fills

The [progress bar](../../Siv3D/src/Siv3D/SimpleGUI/SimpleProgressBar.cpp)
fills the part of a rounded track to the left of a vertical cut. Shortening
the rounded rectangle itself would round the moving end and change the fixed
end at small values. Keep the track's local outline across progress changes.
The draw offset handles position and anchor changes independently.

Clipping a convex outline adds at most one vertex overall. A single triangle
fan sized for that maximum covers every progress value using a prefix of its
indices. The [clipper](../../Siv3D/src/Siv3D/SimpleGUI/ProgressBarFill.hpp)
checks turns after conversion to `Float2`. A cut next to a rounded corner can
otherwise reverse a tiny triangle and blend a translucent fill twice.

When profiling, separate the [immediate call](../../Siv3D/src/Siv3D/SimpleGUI/SivSimpleGUI.cpp)
from a retained bar whose progress changes and a retained bar with a clean
cache. Retained bars keep the array capacity even at zero progress. See the
[geometry and image tests](../../Test/Test_SimpleProgressBar.cpp).

## Rounded speech balloons

`RoundRect::drawBalloon` and `drawBalloonFrame`
([RoundRectBalloon.hpp](../../Siv3D/src/Siv3D/Renderer2D/RoundRectBalloon.hpp);
gallery: [RoundRectBalloon.md](../../Test/Manual/RoundRectBalloon.md)) choose a
straight side from the center-to-tip ray (discrete side switching; missing tail
delegates to `RoundRect`):

- Four quarter arcs + three tail landmarks fit in a `259`-point stack buffer.
  Fill emits one center-fanned body plus one non-overlapping tail triangle in a
  single write-only reservation (`<= 260` verts / `259` tris, no triangulation).
- Frame omits the tail base edge and forwards the single closed contour to the
  reusable closed-`LineString` stroke builder (no global Boolean stroke union).

## Ellipse dash arc-length tables

`Ellipse` dashed frames build a CPU arc-length table of
`min(2016, max(64, 8 * fullQuality))` intervals (keep this angular density so
equal-distance dashes do not drift near elongated tips). Only the first quadrant
(`<= 504` trig/sqrt evaluations) is integrated in `double` before reflecting into
`float` entries. Ordered samples advance from the previous interval, using
binary search at wraparound or across gaps longer than 16 intervals.
Keep both endpoints of short dashes among the first 256 dashes during
the count pass. Recompute any later endpoints when writing the mesh.
Four tables (~32 KiB fixed renderer-thread
storage, zero heap allocations) are cached by `(a, b, intervalCount)` with
cyclic replacement (`CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Renderer2D.ellipse_dashed_frame_vertices_benchmark'`).

## SuperEllipse implementation

`SuperEllipse::draw()` and `drawFrame()` share a private octant max-heap
tessellator in [CRenderer2D.cpp](../../Siv3D/src/Siv3D/Renderer2D/CRenderer2D.cpp)
(gallery: [SuperEllipseTessellation.md](../../Test/Manual/SuperEllipseTessellation.md)):
axis vertices are retained and the octant interval with largest chord error
(evaluated across both reflected octants under axes + raster RMS scale; frames
include `width / 2`) is split next (`0.25` render-px target, `<= 16` levels,
`<= 32` octant intervals -> `<= 256` full contour in fixed stack storage; `n = 1`
emits an exact 4-point diamond). Max-heap scheduling prevents spending the
budget on one end of an octant, though error evaluation costs more CPU than a
fixed angle table on small shapes—benchmark both ordinary and budget-saturated
sizes when modifying it.
