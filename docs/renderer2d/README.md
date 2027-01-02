# Renderer2D

The 2D renderer backend is fixed per platform: Direct3D 11 on Windows
(`SIV3D_SET(EngineOption::D3D11Driver::...)`) and Metal on macOS.
[`PlatformShaderDesc`](../../Siv3D/include/Siv3D/PlatformShaderDesc.hpp) holds the
HLSL and MSL settings. The build target determines which settings are used
when converting the descriptor to a `VertexShader` or `PixelShader`.

On Windows, the [HLSL compiler](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/HLSL/HLSLCompiler.cpp)
produces Shader Model 4.0 bytecode independently of the renderer. The backend
owns GPU shader creation and lifetime. Keep `CompileHLSLFromFile` specific to
source text. Shader creation also accepts precompiled DXBC, so loading a
compiled asset must bypass the compiler and entry point lookup.
See [HLSL tests](../../Test/Test_HLSL.cpp).

## Implementation guides

- **Draw path** [Shared and backend responsibilities](#development-boundaries) |
  [Windows device requirements](#windows-device-requirements) |
  [Draw submission](#draw-submission) |
  [Profiling](#profiling) |
  [D3D11 and Metal input latency and frame pacing](frame-pacing.md) |
  [State changes and resource lifetime](#state-update-coalescing-and-transforms)
- **Resources & targets** [DynamicTexture](dynamic-texture.md) |
  [RenderTexture, MSRenderTexture & MRT](render-texture.md) |
  [Layer2D](render-texture.md#layer2d) |
  [RenderTextureOps](render-texture-ops.md) |
  [GlowLayer2D](render-texture-ops.md#glowlayer2d) |
  [ShadowLayer2D](render-texture-ops.md#shadowlayer2d) |
  [Scene config & render resolution](scene-high-resolution.md)
- **Geometry & scopes** [NinePatch](nine-patch.md) |
  [Shape shadows and glows](#shape-shadows) |
  [Vertex-ID triangles](draw-triangles.md) |
  [ScopedQuadWarp2D](quad-warp.md) |
  [Scoped 2D culling](culling.md) |
  [Color scopes](color-scopes.md) |
  [Triangle/Quad GPU joins](gpu-joins.md)
- **Shaders & patterns** [Built-in shader registration](patterns.md#backend-shader-maintenance) |
  [Custom textures](#custom-textures) | [Custom constant buffers](#custom-constant-buffers) |
  [MSDF font rendering](msdf-font.md) |
  [TextStyle units and migration](msdf-font.md#textstyle-units-and-migration) |
  [MTSDF alpha and custom shaders](msdf-font.md#mtsdf-alpha-and-custom-shaders) |
  [Procedural patterns](patterns.md) |
  [Mesh brush coordinates](patterns.md#mesh-coordinates) |
  [Multi-stop gradients](patterns.md#multi-stop-gradients)
- **Text** [Rich text, single lines and paragraph layout](text-line.md) |
  [Vertical paragraphs](text-line.md#縦書きの段落) |
  [Hit testing, selection and text reveal](text-line.md#位置照会と文字送り) |
  [Unicode boundaries, Japanese line breaking and BudouX](text-boundaries.md) |
  [Inline icons and font weights](text-icons.md)
- **Particle effects** [ParticleSystem2D](particle-system-2d.md)

## Validation and proposals

- **Effect quality** [Comparing 2D effects](#comparing-2d-effects) |
  [Shadow and glow gallery](../../Test/Manual/Renderer2DShadow.md)
- **Text layout** [Anchors, wrapping and glyph geometry](text-layout.md) |
  [Glyph generation and extrusion](text-layout.md#グリフの生成と再利用) |
  [Text API migration](text-layout.md#テキスト描画-api-の移行) |
  [HarfBuzz and long text measurements](text-rendering-baseline.md) |
  [Metal and D3D11 comparison](text-rendering-baseline.md#metal-と-d3d11-の比較) |
  [Text rendering proposals](proposals/text-rendering.md) |
  [Bidirectional paragraph proposal](proposals/text-rendering.md#段落内の双方向処理)
- **Upload performance** [CPU writes to upload buffers](#measuring-cpu-writes-to-upload-buffers) |
  [D3D11 constant updates](#measuring-d3d11-constant-updates)
- **Manual galleries** [Particle studies and Twin Pulsars](../../Test/Manual/ParticleSystem2D.md) |
  [Particle flow fields](../../Test/Manual/ParticleSystem2D.md#particle-flow-fields) |
  [RenderTextureOps](../../Test/Manual/RenderTextureOps.md) |
  [ScopedCustomShader2D](../../Test/Manual/ScopedCustomShader2D.md) |
  [TextStyle](../../Test/Manual/TextStyle.md) |
  [PatternCollection](../../Test/Manual/PatternCollection.md) |
  [Gradient placement and moving prints](../../Test/Manual/GradientMapping.md) |
  [Halftone](../../Test/Manual/Halftone.md) |
  [PatternTransforms](../../Test/Manual/PatternTransforms.md) |
  [Renderer2DRMSScaling](../../Test/Manual/Renderer2DRMSScaling.md) |
  [Renderer2DGeometryExtensions](../../Test/Manual/Renderer2DGeometryExtensions.md)
- **Proposals and measurements** [Texture processing](proposals/texture-processing.md) |
  [OKLab gradients](../image/proposals/oklab.md#図形の塗りとグラデーション) |
  [Shadows and glows](proposals/shadow-and-glow.md) |
  [Shader optimization](proposals/shader-optimization-plan.md)

## Comparing 2D effects

- **Isolate the source.** Compare the source alone, the effect alone and
  the composite at the same position. For example, the [glow coverage test](../../Test/Test_GlowLayer2D.cpp)
  compares a white triangle drawn directly with scene MSAA against
  `glow.draw(radius, 0)` on black. This exposes detail lost during capture.
  Check the [visible edge](#checking-the-edge-under-an-opaque-shape) again
  with an opaque body over the effect.
- **Vary one input at a time.** Sweep through zero and either side of a
  geometry or filter transition at fixed positions. Then move the same
  shape in subpixel steps at a fixed blur. The maximum pixel difference
  between frames catches local seams. Summing the light on black helps
  distinguish changes in brightness from light moving between pixels.
- **Check intermittent changes.** Repeat identical frames with fixed inputs.
  On a mismatch, save the first image before redrawing. For a retained
  [MSAA target](render-texture.md), reread the resolved image, then resolve
  again and compare. If available, inspect the individual samples in the
  affected area. Record the actual adapter and driver when comparing devices.
- **Match the workload.** Check the [overlap and draw order](../../app-dev/guides/shadow-and-glow.md#重なりと描画順)
  before comparing timings. Measure fresh and cached draws separately.
  Distinguish draw counts, CPU submission, GPU time and elapsed time that
  includes a blocking readback.

## Direct textured and curved drawing helpers

- **[Shape2D masks](../../Siv3D/src/Siv3D/Texture/SivTexture.cpp)**:
  Center the local origin, not the bounding box. Re-centering a five-point
  star by its bounds moves its pivot when a particle rotates. Overwriting
  transparent black with white interpolates all four channels by coverage,
  so the edge already contains premultiplied white. A second alpha multiply
  darkens it. For an sRGB texture, encode the covered RGB values before
  upload so sampling decodes them back to linear coverage. This shortcut
  depends on the two colors and `Overwrite` blending.
- **[TextureRegion](../../Siv3D/include/Siv3D/TextureRegion.hpp) transforms**:
  Both `Texture` and `TextureRegion` use the long side for `resized(s)`.
  Use `resized(s, s)` for a square. Cropping uses signed coordinates from
  the drawing origin. Keep UV interpolation in double precision and preserve
  the stored endpoints when cropping a full axis. Like [NinePatch](nine-patch.md),
  `stretched()` measures visible edges in current drawing units. To add margins
  in source pixels, stretch at native size before scaling.
  [RenderTextureOps](render-texture-ops.md) addresses physical pixels separately.
- **`Texture` / `TextureRegion::drawCover()` & `drawClipped()` / `drawAtClipped()`**:
  Computed in CPU helpers by cropping UVs and emitting one ordinary textured
  quad (no intermediate `TextureRegion`, scissor, viewport, or sampler changes).
  `drawCover()` preserves current `TextureRegion` aspect ratio; `Anchor` refers
  to the visible image after UV/signed-size reflection. `drawClipped()` clips in
  **drawing coordinates** (rotating/scaling with `Local`/`Camera`/`QuadWarp` and
  needing no scene-resolution conversion; use `ScopedScissorRect2D` for
  render-target-pixel clipping).
- **`TexturedCircle` & `TexturedRoundRect` gradients**: Interpolate tint colors
  along the shape's local axes independently of UV cropping/flipping, sharing
  tessellation and the standard texture shader (compile-time specialization
  omits gradient math from single-color paths). A negative drawing dimension
  reflects both the texture and the gradient. Keep the corner fans of
  `TexturedRoundRect` wound consistently by swapping the corresponding UV and
  color endpoints when normalizing the geometry. `TexturedCircle::drawPie()`
  keeps texture UV placement fixed to the full circle while sharing arc samples
  and fan emission with `Circle::drawPie()`.
- **Rotated `Ellipse` & independent arc caps**: `Ellipse::drawRotated()` /
  `drawFrameRotated()` specialize vertex writers at compile time (local gradients
  rotate with the ellipse; patterns keep their coordinate space).
  `Ellipse::drawArc()` and `drawPie()` take angles of rays from the center.
  A pair of nearly coincident rays can describe a tiny sweep or nearly a
  full turn. Use the requested sweep to distinguish them before rounding
  the ellipse parameters to vertex precision. Keep caps on partial arcs
  even when their span rounds to one turn. Pies have no caps and use the
  filled ellipse when the requested sweep rounds to a full turn in float.
  `Ellipse::drawArc()` measures width along the ellipse normal, merging
  parameter-spaced and normal-angle-spaced samples within `252` body intervals
  to keep flat-ellipse tips smooth without Boolean union (wide inward offsets
  can fold). Both `Circle` and `Ellipse` support independent `(startCap, endCap)`
  that stay attached to start/end even on negative sweeps. Zero total width
  emits no geometry. At positive width a zero sweep draws only the caps, and
  a full sweep omits both caps. The along-arc gradient spans the entire turn,
  so different endpoint colors meet at the start angle. On partial circle arcs
  a wide inward stroke can put the centerline past the center. Keep the signed
  radius for placement and use the distance along that centerline for color
  interpolation, including the lengths of the two caps.

## Shape shadows

`Circle`, `Rect`, `RectF`, `RoundRect`, and `Line` apply the offset and spread before
submitting a common shadow. A collapsed shape emits nothing. With zero or
negative blur the filled path draws the solid shape and the hollow path
emits nothing. For positive blur the target Gaussian has σ = `blur / 6`.
Its support extends about three standard deviations on either side of the
contour. A narrow shape can have no solid interior to skip with `fill = false`.
For text, sprites or several overlapping objects casting one shadow, use
[ShadowLayer2D](render-texture-ops.md#shadowlayer2d).

The five shapes implement `drawGlow()` as a filled, zero-offset shadow under
`BlendState::Additive`. Scale the tint's alpha by the intensity so the standard
shader scales both the premultiplied RGB and the caller's additive color.
The target alpha is preserved. Grouping the glows before the bodies allows
the renderer to batch across calls, but puts every body in front of every
glow. See the [drawing guide](../../app-dev/guides/shadow-and-glow.md).

[Line shadows](../../Siv3D/src/Siv3D/Line/SivLine.cpp) use the same `Float2`
endpoints as the stroke to keep their directions aligned near zero length.
Axis-aligned lines use the ordinary box or capsule path. To keep diagonal
lines in the same batch across changes of direction, reuse CPU vertex
storage for one shadow, rotate positions during upload and write the indices
directly. This relies on a
single allocation per shadow, including the two masks of a subpixel capsule.
Under perspective, bound the unblurred rotated box in drawing coordinates.
Compare the `Shadow_Line` cases in the [upload benchmark](#measuring-cpu-writes-to-upload-buffers)
to isolate the extra CPU work.

For [rounded rectangles](../../Siv3D/src/Siv3D/RoundRect/SivRoundRect.cpp),
adding the full positive spread to an arbitrarily small corner would make
the radius jump at zero. Scale the increase by `1 − (1 − t)³`, where `t`
is the absolute radius divided by the smaller of the spread and the original
short half-side, capped at 1. This preserves both square corners and capsules.

- [ShadowTexture.cpp](../../Siv3D/src/Siv3D/Renderer2D/ShadowTexture.cpp)
  generates one 320 × 256 linear RGBA8 atlas of premultiplied white at
  renderer initialization (320 KiB of texels). Mipmaps would mix adjacent
  profiles. Corner profiles with radius ≥ 3.75σ subtract the linear filter's
  variance of `step² / 6` per axis before sampling the Gaussian.
- [Vertex2DBuilder_Shadow.cpp](../../Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder_Shadow.cpp)
  selects corner patches, arcs or radial profiles by radius relative to σ.
  Small disks and thin rectangles account for overlapping edges. For very
  narrow blurs the mesh transitions from the solid outline to the soft
  profile. For this transition use the same compensated contour as the
  [fill](../geometry2d/rounded-drawing.md#shared-quality-rules) and adjust the
  arc UVs with its radial scale. Above 31 intervals per quadrant, a separate
  half-angle table supplies the direction needed by the curved profile.
  Both axis-aligned and rotated shadows use the bound target's
  sample count. Query the scene count when drawing to the scene because it
  can change independently of target bindings. At 4× MSAA the transition ends
  between 1.625 and 3 raster pixels according to shape size and anisotropy.
  The 2× and 1× thresholds are 1.625 and 0.625 pixels, respectively.
- [Renderer2DTransformState.hpp](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DTransformState.hpp)
  uses RMS scale for contour detail and the narrowest projected scale for
  the MSAA transition. Cache the minimum singular value for affine transforms.
  With perspective, bound it per shape over the unblurred box so varying
  blur alone does not change the box.
- [Renderer2DDrawSubmission.hpp](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DDrawSubmission.hpp)
  temporarily uses `ClampLinear` at PS slot 0 for the standard texture shader.
  The inner fan can extend past the last row. Consecutive shadows can cancel
  the pending sampler restore and batch together. A custom PS retains its
  sampler and must handle the atlas UVs itself.

When both sides are shorter than the blur, a single corner tile misses
the other three rounded cutouts. This makes the center visibly darker
just before a rounded rectangle becomes a disk. Equal-area square cutouts
give a separable estimate of the missing Gaussian mass at the existing
vertices. Fade the correction over the last 0.5σ before the longer
half-side reaches 3σ to meet the one-axis case.

For a rounded corner patch, sample each overlapping axis at four intervals
per half, sharing the center. This bounds the grid at 9 × 9 vertices for
two short axes and 9 × 4 for one. Keep the same spacing on the remaining
short axis as the longer side crosses the blur width. When tuning this cost,
compare the center and the edge at subpixel offsets on both sides of the
patch transition.
Include diagonal capsules and measure their rotation during upload.

The transition for a subpixel disk or capsule can composite a sharp and a
soft mask. Use the default 2D blend for shadows and additive blending for
glows. With `BlendState::Opaque` the second mask overwrites the first even
where it is transparent.

### Checking the edge under an opaque shape

MSAA covers individual samples, but the standard texture shader evaluates
the mask at the pixel center. An opaque shape at the same position can
leave too much shadow visible on partially covered pixels. For a straight
edge and a sample displaced by `d` along its normal, the visible Gaussian
integral per unit length is `I(d) = σ φ(d/σ) − d Φ(−d/σ)`, where φ and Φ are
the standard normal density and CDF. The ratio `I(0) / mean(I(d))` estimates
the compensation. With offsets ±0.125 and ±0.375 px it is about 0.68 at
a width of 1.625 px and 0.87 at 3 px. These are tuning points for the
transition. Sample positions, edge orientation and curvature affect the
residual error. A fixed 3 px transition spreads the shadow too far on the
long axis under nonuniform scaling and can consume a small disk's interior.

Run [Renderer2DShadow tests](../../Test/Test_Renderer2DShadow.cpp) with
`--test-case=Renderer2DShadow.*`. Use the [shadow gallery](../../Test/Manual/Renderer2DShadow.md)
to compare the isolated mask and its visible edge through zero blur.
For public draw costs, run the [preparation benchmarks](../../Test/Test_Renderer2DPreparation.cpp)
`Renderer2DPreparation.closed_frames_benchmark` (circle shadows) and
`Renderer2DPreparation.line_shadows_benchmark` (equal-length horizontal and
diagonal lines) separately in Release.
The [upload benchmark](#measuring-cpu-writes-to-upload-buffers)
prints `Shadow_` rows for the current builder. Compare the same shape, blur
and fill setting on RAM and the backend's upload memory.

## Trimmed circle arcs

`Circle::drawTrimmedArc()` displaces each radial side inward perpendicular to
that side by `trim` (drawing-coordinate distance from the original boundary rays,
not extended lines across the circle; gallery:
[CircleTrimmedArc.md](../../Test/Manual/CircleTrimmedArc.md)):

- Nearly full sweeps retain one endpoint gap; when `innerRadius` is small,
  sweeps `<= 180_deg` meet at a sharp tip while sweeps `> 180_deg` join via an
  inner arc of radius `trim` around the center for continuous animation. Exact
  `360_deg` sweeps omit trim and close the ring (`<= 0` trim and full turns
  delegate to ordinary arc/pie builders).
- Splits at the sector bisector, samples exact line/circle junctions (`<= 512`
  vertices), and writes directly into one write-only upload reservation.

## Development boundaries

| Layer | Responsibility |
| --- | --- |
| Public shape methods | Normalize arguments and preserve documented geometry/color contracts |
| Shared `ISiv3DRenderer2D` (`CRenderer2D`) | Prepare reusable contours (Bezier, SuperEllipse) and backend-independent assets (shadow texture) |
| Shared [drawing methods](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DDrawing.hpp) | Connect geometry builders, procedural draws and state accessors to each backend's command manager |
| `Vertex2DBuilder` | Choose bounded detail ([tessellation budgets](../geometry2d/rounded-drawing.md)) and emit directly through backend upload cursors (`outer()` / `asPolygon()` stay independent of draw scale) |
| Shared [state commands](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DStateCommands.hpp) | Record drawing state and transforms for the command manager |
| Shared [command manager](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DCommandManager.hpp) | Order draws and state changes, preserve constant snapshots, and retain resources through replay |
| Backend | Own GPU resources, buffer growth, indexed batch boundaries, and execution |

Do not merge custom-shader and texture state helpers (their resource retention
rules differ), and keep `EngineShader` IDs distinct from scoped user shaders.

## Windows device requirements

[Device selection](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/Device/D3D11Misc.cpp)
requests feature level 11_0 or higher and checks each candidate for
`ID3D11DeviceContext1` and `D3D11_FEATURE_DATA_D3D11_OPTIONS::ConstantBufferOffsetting`.
This keeps compatible 11_0 devices eligible. A failed query or a missing
capability rules out that candidate. The default adapter, WARP and Reference
must meet the same requirements.

After initialization, `D3D11Device::getContext()` exposes the immediate
`ID3D11DeviceContext1` directly. The [D3D11 runtime](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/ns-d3d11-d3d11_feature_data_d3d11_options#remarks)
sets `ConstantBufferOffsetting`, `CopyWithOverlap`, `ClearView`,
`ConstantBufferPartialUpdate` and `MapNoOverwriteOnDynamicConstantBuffer`
together. This lets [same-image copies](render-texture-ops.md#workspace-ownership-and-intermediate-precision)
use the context without a separate capability check. Driver support for
discard and update/copy flags belongs to a separate group. Measure their
effect on the target hardware.

## Draw submission

- **Shared drawing methods**. `Renderer2DDrawing<Renderer>` implements the virtual
  `add*` methods, including [shadows](#shape-shadows) and procedural draws,
  and forwards state changes and queries to the same command manager.
  The concrete renderer supplies buffer allocation and access to the scene
  sample count, and owns the command manager and shaders.
  Pass the current raster scale to curved shape builders. Pass the callable
  from `bufferCreator()` directly to the builder because `BufferCreatorFunc`
  borrows it only for that call. Procedural draws need no geometry allocation.
  Compare changes with the [draw submission benchmark](../development/README.md#draw-submission-benchmark).
- **Indexed draws**. Check render-target feedback before reserving geometry
  for a caller-supplied texture, including a textured mesh. The internal
  shadow atlas cannot be a render target. Keep polygon and mesh
  index counts at 32 bits even when individual indices are 16 bits.
  Skip submission for a zero index count. An empty build must leave shaders,
  [brush parameters](patterns.md#brushes) and texture bindings untouched.
- **Mesh subsets**. [Mesh2D](../../Siv3D/src/Siv3D/Mesh2D/SivMesh2D.cpp)
  checks the referenced index range for partial draws of at most 128 triangles
  on a mesh with at least 256 vertices and at least 16 vertices per requested
  triangle. If the range covers at most half the vertices, upload that span
  and rebase the indices in local storage. A custom vertex shader keeps the
  full vertex range so the optimization cannot change its vertex IDs.
- **Stroke submission**. For straight lines, `AddStyledLine` selects fitted
  round-dot UVs and the matching shader pair together. Polyline, arc and
  rounded-frame builders already split dashes into geometry. Only their round
  dots need the round-dot shader. The [pipeline tests](../../Test/Test_Renderer2DPipelineState.cpp)
  compare mixed strokes with and without intermediate flushes.
  For arrows and small polygon frames, only `none` requests fallback.
  A present index count of zero consumes the request without drawing.
- **`Vertex2DBuilder` shared writers**: Closed strips
  emit consecutive indices for body segments and close the final
  segment separately (avoiding per-index modulo arithmetic; indexed copies keep
  32-bit element counts independently of 16-bit vertex indices).
- **Polyline & frame strokes**: Reuse CPU scratch for simplified points, source
  color indices, and unit directions. Miter offsets use the unnormalized
  bisector (length cancels in the offset ratio). Sharp polyline turns insert a
  small auxiliary segment whose endpoint is advanced by one `float` step along
  its dominant axis if zooming/translation would otherwise collapse it in `Float2`
  ([Test_Vertex2DBuilderPolyline.cpp](../../Test/Test_Vertex2DBuilderPolyline.cpp)).
- **Command registration**:
  [Renderer2DDrawSubmission.hpp](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DDrawSubmission.hpp)
  registers nonzero-index draws via inline templates using cached shader IDs
  ([Renderer2DEngineShaders.hpp](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DEngineShaders.hpp),
  [Renderer2DCustomShaders.hpp](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DCustomShaders.hpp)).
- **Opt-in CPU benchmarks**:
  ```sh
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Vertex2DBuilder.indices_cpu_benchmark'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Vertex2DBuilder.indices_rounded_cpu_benchmark'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Vertex2DBuilder.ellipse_vertices_cpu_benchmark'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Renderer2DPreparation.closed_frames_benchmark'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Renderer2DPreparation.gradient_lines_benchmark'
  ```
  See also [draw submission benchmark](../development/README.md#draw-submission-benchmark).

### Profiling

Count draws at issue time in both Renderer2D and [RenderTextureOps](render-texture-ops.md).
One operation can expand into several passes, and an exception can interrupt
replay after earlier draws have taken effect. Publish each partial or complete
total once during cleanup. Keep presentation outside
[FrameMetrics](../../Siv3D/include/Siv3D/FrameMetrics.hpp) so changing the
window size cannot add a draw just because D3D11 switches from copying to scaling.
An on-screen counter drawn with `Print` contributes to the next reported totals.

For [GPU memory](../../Siv3D/include/Siv3D/GPUMemoryInfo.hpp), retain the
optional DXGI interface from the device's actual adapter. Query usage and
budget together on demand. Neither value is synchronized to the previous
frame. Run `Profiler.gpu_memory_benchmark` in Release to measure the CPU
cost of one query per frame on the target device. Compare the median and
upper tail without using hardware timings as test thresholds.

### Measuring CPU writes to upload buffers

Metal vertex/index upload buffers use `MTLCPUCacheModeWriteCombined`, where
accidental CPU reads incur severe penalties; D3D11 builds into CPU arrays and
copies into `D3D11_MAP_WRITE_*` buffers at submission.

- **Write-only boundary**:
  [Vertex2DBufferPointer.hpp](../../Siv3D/src/Siv3D/Renderer2D/Vertex2DBufferPointer.hpp)
  (`WriteOnlyPointer` / `WriteOnlyReference`) hides raw destination pointers and
  returns `void` from all stores/setters (`copyFrom()` handles bulk spans).
  Compute offsets, UVs, winding, and colors in CPU locals (for example,
  `CopyIndicesWithOffset` adds `indexOffset` while reading source indices, and
  `setColor()` writes a CPU `Float4` to each vertex rather than chaining field
  assignments). Keep buffer-growth copies inside backend storage management, and
  extend compile-time rejection checks in
  [Test_Renderer2DUpload.cpp](../../Test/Test_Renderer2DUpload.cpp) when
  touching this boundary.
- **Validation**: Run `Renderer2DUpload.*` and affected geometry tests, inspect
  Windows codegen via
  [D3D11 disassembly](../development/README.md#inspecting-d3d11-upload-code-generation),
  run `Renderer2D.arc_caps_upload_benchmark` (`Test_Renderer2DCircleArc.cpp`),
  and compare RAM vs. Metal default/write-combined cache modes with
  [renderer2d-index-upload.mm](../../tools/benchmarks/renderer2d-index-upload.mm) (test both
  `-Os` and `-O3` outside the sandbox):
  ```sh
  xcrun clang++ -std=c++23 -Os -DNDEBUG \
      -I Siv3D/include -I Siv3D/include/ThirdParty -I Siv3D/src \
      -framework Foundation -framework Metal -Wl,-dead_strip \
      tools/benchmarks/renderer2d-index-upload.mm \
      Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder_StraightEdged.cpp \
      Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder_Rounded.cpp \
      Siv3D/src/Siv3D/Renderer2D/Vertex2DBuilder_Shadow.cpp \
      Siv3D/src/Siv3D/Renderer2D/ShadowTexture.cpp \
      Siv3D/src/Siv3D/QuarterArcTable/SivQuarterArcTable.cpp \
      Siv3D/src/Siv3D/RectF/SivRectF.cpp \
      -o /tmp/siv8-index-upload && /tmp/siv8-index-upload
  ```

## State update coalescing and transforms

- **State coalescing**. The [state recorder](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DStateCommands.hpp)
  shares one pending-change mask with the resource commands. Restoring
  the last recorded value before the next draw or flush cancels that change.
  Sampler slots are independent for each shader stage. Preserve the same order
  when starting a command list and when flushing changes, with the combined
  transform after the shader bindings. See the
  [batching and pixel tests](../../Test/Test_Renderer2DPipelineState.cpp).
- **Draw order**. Finish the previous indexed draw before applying pending
  bindings. Each procedural draw starts its own vertex ID sequence and leaves
  the next indexed batch intact. D3D11 defers buffer switching until an indexed
  draw uses the new batch. Metal keeps the batch's base vertex across draws
  and advances the index read position during replay. See the
  [mixed draw tests](../../Test/Test_Graphics2DDrawTriangles.cpp).
- **Resource retention**. The [update helpers](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DStateUpdate.hpp)
  skip retention for unchanged texture IDs, whereas custom-shader updates retain
  the shader whenever a change is already pending. Command-manager `flush()`
  records pending commands and keeps their owners alive. `Graphics2D::Flush()`
  replays the list. Cleanup calls `reset()` to release those references and
  rebind active custom shaders, scoped textures and constant snapshots. See the
  [ownership tests](../../Test/Test_Renderer2DResourceStateUpdate.cpp).
- **GPU lifetime**. Each backend must keep submitted resources valid until
  the GPU finishes using them. A flush alone does not establish completion.
  When testing [short-lived textures](../../Test/Test_RenderTexture.cpp),
  submit several draws and release their sources before the first readback.
  An intermediate readback can introduce a wait that hides premature reuse.
- **State equality** must agree at compile time and runtime, including the
  sign of zero in `minLOD`. Apple Clang cannot evaluate `std::bit_cast` on
  these bit-fields in a constant expression. When adding a blend, sampler or
  depth setting, update the compile-time comparison and the
  [state tests](../../Test/Test_Renderer2DStateUpdate.cpp).
- **Transform state**
  ([Renderer2DTransformState.hpp](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DTransformState.hpp)):
  `affine = Local * Camera`; `combined = affine * QuadWarp`. RMS scaling uses
  `affine`, and raster scaling uses `affine * sceneResolutionScale`; `QuadWarp`
  contributes to neither scaling metric.

## Custom textures

[ScopedTexture2D](../../Siv3D/include/Siv3D/ScopedTexture2D.hpp) keeps a handle
to the sampled image. Only explicit bindings persist across command lists.
PS slot 0 is reserved for each [textured draw](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DDrawSubmission.hpp),
including glyphs and shadows. Carrying its last value across a flush could
bind an image that is about to become an output. Shapes and procedural draws
must use explicit slots for all their texture inputs.

Check [feedback](render-texture.md#multisample-resolve-mrt-and-operation-ordering)
both when binding an input and before flushing for a new target set. Nest
texture and target scopes so restoring the previous binding is valid.
The [pixel tests](../../Test/Test_ScopedTexture2D.cpp) and
[mask example](../../Test/Manual/ScopedCustomShader2D.md#using-a-second-texture)
exercise the same bindings across passes.

## Custom constant buffers

[ScopedConstantBuffer2D.hpp](../../Siv3D/include/Siv3D/ScopedConstantBuffer2D.hpp)
binds user slots `2..13` (`0` and `1` are engine-reserved; on Metal, vertex
buffer `0` holds vertices and `1` holds standard VS constants). Pack shader
structures explicitly with `Float4` members/arrays.

- **Snapshot & `activeSize()` semantics**: Scope construction snapshots the
  active byte prefix (`activeSize()`, defaulting to full `size()`) into
  drawing-thread ref-counted size-class storage (`16 B..64 KiB`). Subsequent
  mutations/destruction of the caller's `ConstantBuffer` do not alter live
  scopes; active bindings survive `Graphics2D::Flush()` and frame boundaries
  while their scope lives, and nested scopes for the same stage/slot unwind in
  reverse order via ref-count + change-mask restoration (zero API calls if
  overridden or returned to the recorded snapshot before a draw).
- **D3D11.1 upload**. [Replay](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer2D/D3D11/CRenderer2D_D3D11.cpp)
  packs finalized VS and PS snapshots in command order into reusable 64 KiB
  pages. Each snapshot copies only its active bytes. Round the binding up to
  256 B, regardless of the CPU type's capacity. The offset and count passed to
  [`VSSetConstantBuffers1`](https://learn.microsoft.com/en-us/windows/win32/api/d3d11_1/nf-d3d11_1-id3d11devicecontext1-vssetconstantbuffers1)
  and its PS counterpart use units of 16 B and require multiples of 16 units.
  Shaders must stay within the active prefix even when padding is visible.
  Clearing a slot consumes no page space.
- **Page lifetime**. One `WRITE_DISCARD` supplies a page of consecutive bindings.
  Consume those bindings before uploading the next page. A discard affects
  the entire buffer, so every page still bound to any VS or PS slot must
  survive a page change. At most one page per live slot plus one new page is
  needed, regardless of the number of draws.
- **Metal upload**. For variable-length prefixes on Metal,
  declare `constant float4*` plus an explicit count (a fixed-array struct
  reference requires the full struct size). Metal uses `setBytes` up to `4096` active bytes and
  `256`-byte-aligned `64 KiB` frame-slot upload pages above `4096` bytes
  (`CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=ConstantBuffer.Metal.active_size_benchmark'`).
- **Renderer isolation**. Each `Renderer2D` execution establishes all VS/PS
  constant-buffer bindings from scratch. D3D11 bulk-sets slots including
  `null`s and replays active ranges. Metal creates a fresh render command
  encoder. External renderers should establish their own bindings on return.
  Saving a D3D11 binding requires the buffer, first constant and count.

## Measuring D3D11 constant updates

Run each [benchmark](../../Test/Test_ConstantBuffer.cpp) in a fresh process.
Both report medians in microseconds per batch. `record_us` covers draw
registration, `replay_us` covers `Graphics2D::Flush()`, and `total_us` uses
their sum per sample. `gpu_us` spans the same replay on the
[GPU timeline](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/ne-d3d11-d3d11_query)
and can include idle gaps. Disjoint intervals are excluded from `gpu_samples`.
Query waits, readback and presentation are outside the timers.

### Standard constants

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=ConstantBuffer.D3D11.standard_benchmark'
```

Compare each state change with `fixed` at the same draw count. Alternating
two scissor widths that both cover the 2 × 1 target keeps the rectangles
in separate draws. Only `batched` leaves the scissor unchanged and merges
the rectangles into one draw. All modes use the same pattern shader.

The [standard constants](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DCommon.hpp)
occupy VS b0 (transform and color multiplier), PS b0 (color multiplier,
additive color and SDF parameters) and PS b1 (pattern). `mixed8` and `mixed`
change translation, multiplication, addition and pattern every eight draws
and every draw respectively. Replay time includes transform calculations,
state commands and range bindings.

[D3D11 replay](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer2D/D3D11/CRenderer2D_D3D11.cpp)
counts draws that consume changed constants, including the first draw of each
flush. Indexed and procedural draws share the count. Unchanged draws reuse
the bindings. Several changes before a draw count once. Keep the pending
check at both draw sites. Moving it into the binding routine can add a
function call and register saves to every unchanged draw. Use `fixed` and
[Release disassembly](../development/README.md#inspecting-d3d11-upload-code-generation)
to check this path.

- The first 16 updates each use one `WRITE_DISCARD` on a 768 B buffer.
  All three values fit in three prebound 256 B ranges. This keeps short runs
  free of lookahead and range changes.
- For longer runs, scan ahead through the finalized commands into a separate
  64 KiB page. Resolve transforms with the current target, viewport and scene
  scale. Emit one mask per updated draw and bind the corresponding ranges in
  draw order. Bind adjacent PS ranges together when both change.
- Start each page with all three values because discarding it invalidates
  even unchanged slots. Subsequently copy only changed values. Stop when
  fewer than three ranges remain so one draw never straddles two pages.
  Each full page fits 85 updates of all three slots. For 4,096 such draws
  this gives 16 small maps plus 48 page maps. The custom pages are independent.

### Measuring D3D11 custom constants

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=ConstantBuffer.D3D11.submission_benchmark'
```

One PS scope per batch and one per draw issue the same number of procedural
draws to a 1 × 1 target. The shader reads only the first vector. `capacity` is
the CPU type size and `active` is the copied prefix. For this uniform workload,
divide 64 KiB by the aligned range size and round down to get updates per map.
For example, 4,096 updates of 16 B each require 16 maps and occupy 1 MiB
of aligned ranges across those maps. The 64 KiB `payload` measures bytes
copied by the CPU. Driver allocation and physical GPU traffic can differ.
Registration time includes snapshot creation.
