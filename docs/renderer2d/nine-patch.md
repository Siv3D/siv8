# NinePatch

[NinePatch.hpp](../../Siv3D/include/Siv3D/NinePatch.hpp) stretches or tiles the
edges and center of a `Texture` / `TextureRegion` while preserving corner
proportions (gallery: [NinePatch.md](../../Test/Manual/NinePatch.md)).

## Coordinates, small destinations, and tiling

- **Slices & border scale**: `Slice{ .top, .right, .bottom, .left }` (matching
  `RectF::stretched()`) is measured in the source `TextureRegion`'s current
  drawing size, referring to visible sides after any mirror/flip/signed-size
  reflection. `borderScale` independently scales displayed border widths;
  `innerRect(dst)` returns actual center placement, and `minimumSize()` reports
  the threshold below which borders shrink.
- **Small destinations**: When planned borders `(L, R, T, B)` exceed `(W, H)`,
  all four borders scale uniformly by `min(1, W / (L + R), H / (T + B))`
  (ignoring zero denominators) to preserve corner aspect ratios. Zero side widths
  yield 3-slice or center-only panels; `borderScale == 0` stretches only the
  center even if tiling is enabled.
- **Bounded tiling**: `setTiling({ .leftRight, .topBottom, .center })` repeats
  selected regions from each region's top-left and crops trailing right/bottom
  tiles (natural tile size = `sourceCenterSize * effectiveBorderScale`). Active
  axes cap at **`128` tiles** (`<= 16,900` total quads): exceeding `128` scales
  the tile pattern up uniformly while preserving center aspect ratio and border
  widths (`drawFrame()` uses the identical pattern scale, including center
  contribution).
- **Atlas & sampler filtering**: UVs are never silently inset by half a texel.
  Linear filtering and mipmaps can sample across adjacent atlas entries or
  internal slice borders, and `SamplerState` wrapping applies to the whole
  texture rather than an atlas subregion—use compatible slice border texels /
  extruded padding, or `NoMipmap` + `Nearest` for crisp pixel art.

## Implementation and migration from v0.6

- **Mesh emission**: Stretch mode emits `<= 16` vertices / `18` triangles (`16`
  for `drawFrame`) in fixed stack storage via `addMesh2D()`; tiling submits
  batches of `<= 128` quads through write-only upload cursors without heap
  allocations. Adjacent stretched and tiled regions share subdivision vertices to
  prevent T-junction gaps/double-alpha seams, and a stretched center bordered by
  two tiled axes emits boundary triangle fans (`O(Nx + Ny)` instead of
  `O(Nx * Ny)`). Bounded geometry emission avoids separate repeat-texture copies,
  cache invalidation on [DynamicTexture](dynamic-texture.md) updates, and custom
  atlas-derivative shaders.
- **v0.6 migration**: `fallbackToSimple` is replaced by proportional border
  shrinking; per-call filter arguments use `ScopedRenderStates2D`; `Slice` order
  is `{top, right, bottom, left}`; `setTiling()` replaces the v0.6 repeat-texture
  cache.
- **Validation & benchmark**:
  ```sh
  ./macOS/run-tests.sh '--test-case=~[benchmark]NinePatch.*,Renderer2DUpload.*'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=NinePatch.submission_benchmark'
  ```
