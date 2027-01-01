# Mesh3D modeling guide

Use Mesh3D factories for individual shapes, Mesh3DBuilder for direct composition,
and Mesh3DAssembly for named parts sharing shapes and materials. Finish a Builder
with `obtainMesh()`; it transfers storage and leaves an empty reusable Builder.
`getMesh()` borrows the current mesh, while `clear()` discards content and keeps
capacity. API contracts live in the [public headers](../../Siv3D/include/Siv3D/Mesh3D.hpp).

Assembly and OBJ usage is described in [assembly and export](mesh3d-assembly.md).
Changing sections is described in [Loft](mesh3d-loft.md). Use the [preview tool](../../docs/mesh3d/preview.md)
for geometric inspection; it is not a final renderer.

## Transform argument types

Translation takes Vec3; uniform scale takes double and per-axis scale takes Vec3,
matching shape dimensions and Mesh3DPlacement. Arguments are converted once to
float/Float3 in the mutating implementation. Vertex storage and calculations
remain float; accepting Vec3 does not increase geometric precision. Zero/sign
behavior for scale is determined after conversion. Quaternion and Mat4x4 inputs
remain unchanged. See the public header for the transform contracts.

```cpp
const Vec3 offset{ 1.5, 0.25, -2.0 };
Mesh3D mesh = Mesh3D::Box().scaled(1.25).translated(offset);
mesh.scale(Vec3{ 2.0, 1.0, 0.5 }).translate(Vec3{ 0.0, 0.1, 0.0 });
```

## Height fields

Use `Mesh3D::HeightField(heights, sizeXZ)` with a `Grid<float>` for an
existing elevation map. For a procedural surface, a callable can return a
height for each column and row. For example, this creates a 64 × 32 terrain
with one unit between neighboring vertices.

```cpp
const PerlinNoiseF noise{ 42 };
const Mesh3D hill = Mesh3D::HeightField(Size{ 65, 33 }, SizeF{ 64, 32 },
    [&](Point p) { return 8.0f * noise.noise0_1(Float2{ p } / 32.0f); });
```

For adjacent tiles, supply the height derivatives too. The normal at a
shared vertex can then be computed from that point alone. Return a
`HeightFieldSample` from the callable or fill a reusable grid in one batch.
Multiply the noise gradient by the change in input coordinates per grid
step and the height multiplier. The mesh accounts for the physical spacing
and the direction of its Z axis.

```cpp
const PerlinNoiseF noise{ 42 };
constexpr float step = 1.0f / 32, amplitude = 8.0f;
Grid<HeightFieldSample> samples{ Size{ 65, 33 } };
noise.batchNoise0_1WithGradient(samples.begin(), samples.size(),
    0, 0, step, step, [](const auto& s)
    {
        return HeightFieldSample{ s.value * amplitude, s.gradient * (step * amplitude) };
    });
const Mesh3D hill = Mesh3D::HeightField(samples, SizeF{ 64, 32 });
```

Start the next tile at the last column of this one, here `64 * step`.
Use the same input coordinates at the shared vertices. With different
resolutions, adjust the step for each tile. Matching normals at coincident
vertices still leaves any gaps from unmatched geometry to the caller.
See [lighting across terrain tiles](../../Test/Manual/Mesh3DHeightField.md)
for a comparison using the generated meshes.

## Extruded text

Use [Font](../../Siv3D/include/Siv3D/Font.hpp) for a single glyph. Its origin
is the pen position on the baseline. Keep the polygon if the depth changes,
or keep the finished mesh if only its placement changes.

```cpp
const Font font{ 128, Typeface::Bold };
const auto glyph = font.generateMeshGlyph(U'海', 20);
const auto letter = font.generatePolygonGlyph(U'B');
const auto smooth = letter.toMeshGlyph(22);
const auto hard = letter.toMeshGlyph(22, { .smoothingAngle = 0.0 });
```

Use `generateMeshGlyphs(text, depth)` for independent meshes. To keep the
positions of a horizontal label in one mesh, collect its placed polygons
before extruding them. The resulting mesh uses the label's top left as its
origin. Overlapping letters remain separate solids.

```cpp
PolygonGlyph title;
for (auto& polygons : font(U"Siv3D 8").renderPolygons())
{
    title.polygons.append(std::move(polygons));
}
const Mesh3D mesh = title.toMeshGlyph(24).mesh;
```

The text reads from the −Z side with +Y up. In the [OBJ preview](../../docs/mesh3d/preview.md)
use `--view back` to look at this side. The [glyph example](../../Test/Manual/Glyph.md)
compares the front face to the original glyph and shows the side walls.

## Existing API inventory

- `Circle::outer()` already produces a circular point array.
- `Circle::pieAsPolygon()` and `arcAsPolygon()` already produce sectors and thick
  arcs. Full turns produce a disk or a ring with a hole. These are Polygon
  outputs; no new sector generator is required for Extrude.
- Circle angle zero is screen-up; positive angles are screen-clockwise. For a
  contour written as `(r*cos(t), r*sin(t))`, the corresponding Circle start
  angle is `t + Pi/2`. Extrude/Loft then map `(x,y)` to local `(x,0,-y)`.
- `PointsPerCircle` describes the full circle, not the number of segments in a
  partial arc. `CurveQuality::toPointsPerCircle(radius)` is a radius-based
  quality heuristic, not a maximum geometric-error guarantee.
- The current Circle generators use FastMath::SinCos. Replacing a recipe's
  std::sin/std::cos sampling may change point positions, ordering, or count.
  Use them where their contract is sufficient; do not promise byte-identical
  replacement of an independently sampled contour.
- `Quaternion::FromUnitVectorPairs()` already expresses frame orientation;
  `SweepOptions::initialXAxis` already controls the initial section axis.

## Attachment frames returned by recipes

Frames are returned alongside the geometry and derived from the same inputs.
Column/beam mating logic contains no duplicate height/depth arithmetic. A
transformed parent exercises the local/world distinction and nonuniform scaling.
Four probe points test each frame's origin and axes, not only its translation.

The pipe recipe is deliberately a planar XY sweep. Its specified section X axis
is +Z, which stays constant under transport along that plane. Endpoint directions
come from the sampled endpoint segments, not the ideal arc tangents. The extension
uses the same 13-sided contour; explicit section orientation avoids relying on
automatically chosen Tube frames or a polygon's rotational symmetry. The test
compares both caps' transformed vertex sets, selected by cap plane and normal.
For these matching convex contours this checks the actual polygonal join as well
as frame alignment. It is not a general intersection or watertight-union test.

These examples support keeping attachment data in ordinary recipe structs.
They do not justify a universal AnchorID, frame inference from bounds, automatic
constraint evaluation, or a new axis-frame factory. Spatial curves would need
an explicit transport policy or returned frames; do not generalize the planar
recipe's constant +Z axis to them.

For complete executable recipes and their expected results, see the
[attachment and surface manual test](../../Test/Manual/Mesh3DModelingStudies.md).
The open-grid prototype's design status is recorded [separately](../../docs/mesh3d/proposals/open-grid-surface.md).
