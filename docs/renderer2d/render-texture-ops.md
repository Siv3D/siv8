# RenderTextureOps

[RenderTextureOps](../../Siv3D/include/Siv3D/RenderTextureOps.hpp) processes images
on the GPU and writes the results to a caller-supplied `RenderTexture`.
An `MSRenderTexture` input provides its last resolved image.
The [gallery](../../Test/Manual/RenderTextureOps.md) compares blur methods,
scrolls the history with `CopyWithin` and appends a new strip with `Copy`.
See the [backend research](proposals/texture-processing.md) for alternatives.

## Operations and kernel semantics

| Operation | Behavior and kernel details |
| --- | --- |
| `Copy` | Native blit transfer (`same size` & `same format`), no filtering or color conversion. |
| `CopyWithin` | Copies a rectangle to another position in the same image. Even overlapping regions read the original texels. |
| `Resample` | Single Nearest/Linear raster pass (resize and/or color-format conversion; large reductions alias). |
| `Downsample` | Staged reduction taking `max(dstAxis, ceil(curAxis / 2))` (`<= 2x`/axis/stage). Exact `1x`/`2x` axes use 1 linear tap; other ratios average 4 linear taps at `+-1/4` output footprint along reduced axes (`1`-px and odd sizes valid). |
| `GaussianBlur` | Two separable passes using normalized discrete weights through `ceil(3 * sigma)` (`sigma <= 32`), bilinear tap pairing, and cached coefficients for unchanged `sigma`. |
| `DualKawaseBlur` | Down/up pyramid with `log2(radius + 1)` levels (`radius <= 256`, `ceil(axis / 2)` down to `1x1`). Down passes share `Downsample`'s footprint-aware filter to prevent odd-size bright-pixel bias; up passes weight 4 axial (`+-2` texels, weight `1`) + 4 diagonal (`+-1` texel, weight `2`) taps `/ 12`. Fractional levels blend the first up pass with the preserved parent for continuous transitions (note: Kawase `radius = 7` has ~`11`-px RMS width, comparable to Gaussian `sigma ~ 12`, not `sigma = 7`). |

- **Physical regions & clamping**: `Rect` and `TextureRegion` inputs address
  physical mip-0 pixels. The display size of a `TextureRegion` is ignored.
  Cropped inputs take a `destinationRect` except for `CopyWithin`, which takes
  the destination's top-left pixel and derives its size. Filter taps clamp to the active input
  rectangle so atlas tiles never bleed during processing—note that subsequent
  `TextureRegion::draw()` with linear sampling still obeys normal sampler rules
  at tile edges.

## Workspace ownership and intermediate precision

- **Slot separation & growth**: `Workspace` keeps separate Gaussian,
  downsample-pyramid, Kawase-pyramid, and alias/transition textures so chained
  `Downsample -> GaussianBlur` calls do not thrash sizes (`<= 2x` cross-texture
  `Downsample` allocates nothing). Growing axes add `25%` slack (resetting to
  exact size on extreme aspect-ratio swings) and never auto-shrink; avoid calling
  `release()` per frame, and use separate workspaces for pipelines with
  incompatible formats.
- **In-place copies.** `Copy` rejects distinct rectangles of the same GPU image,
  including disjoint ones. `CopyWithin` shares the same-image path with equal-size
  `Downsample` and zero-strength blurs. Valid empty and same-position copies skip
  allocation and submission. For other regions the backend can allow a single
  copy before the workspace is touched. Only shared texels count as overlap,
  so rectangles touching at an edge or corner are disjoint. The fallback submits
  two copies together through a reusable texture in the original format.
  Both paths preserve stored texels, including sRGB and floating-point data.
- **Metal.** Disjoint regions of mip 0 use a single blit. [Metal does not
  guarantee the result for overlapping regions](https://developer.apple.com/documentation/metal/mtlblitcommandencoder/copy%28from%3Asourceslice%3Asourcelevel%3Asourceorigin%3Asourcesize%3Ato%3Adestinationslice%3Adestinationlevel%3Adestinationorigin%3A%29),
  so even a one-texel overlap requires the workspace fallback.
- **D3D11.1.** The [Windows device requirements](README.md#windows-device-requirements)
  guarantee `CopyWithOverlap`, which is required even for disjoint regions of
  one subresource. A single [`CopySubresourceRegion1`](https://learn.microsoft.com/en-us/windows/win32/api/d3d11_1/nf-d3d11_1-id3d11devicecontext1-copysubresourceregion1#remarks)
  handles both cases without workspace storage.
- **Format & filtering rules**: Filter intermediates use `16`-bit float, or `32`-bit
  float if either endpoint `isFloat32()`. Channel count stays `1` or `2` when
  both endpoints share it, otherwise `RGBA` (preserving missing-channel defaults
  while saving bandwidth on masks/fields). Arithmetic is PMA with native sRGB
  decode/encode (so `16`-bit UNORM endpoints experience `16`-bit float
  intermediate rounding). Passes that sample linearly require hardware filtering on
  sampled formats (`supports32BitFloatFiltering` on Metal, cached
  `D3D11_FORMAT_SUPPORT_SHADER_SAMPLE` on D3D11), throwing `Error` before
  writing if unsupported.

## GlowLayer2D

[GlowLayer2D](../../Siv3D/include/Siv3D/GlowLayer2D.hpp) captures selected
draws into a private light image. Keeping it separate from the blur output
allows a single callback to draw both the sharp trails and their halos in the
[Trail gallery](../../Test/Manual/TrailEffects.md). The last blur can be reused
across placements and intensities until the next capture or size change.

- **Source coverage.** `draw()` composites a resolved source texture. Scene
  MSAA cannot recover detail lost during capture. Both the default
  [GlowQuality](../../Siv3D/include/Siv3D/GlowQuality.hpp) (`Balanced`) and
  `High` capture at full resolution with 4× MSAA. `Fast` halves both axes
  before capture and disables MSAA. The numeric scale overload uses the
  same resolution for source and halo, with MSAA off unless specified.
  Use `quality()` to retain all three settings when recreating a layer.
- **Halo storage.** `Balanced` keeps the same Kawase levels and final
  eight samples as `High`, writing the last pass at half width and height
  (rounded up). Integer texel offsets let linear interpolation at composition
  reproduce the filter in the interior at pixel-aligned 1:1 placement, up to
  rounding. Clamping at the edges and transformed draws can differ, especially
  at small radii. Below one internal pixel, mix the filtered halo with the
  full source using `log2(1 + radius)` as the filtered weight. Cache the
  weight with the halo so intensity and source visibility can change freely.
  The [layer tests](../../Test/Test_GlowLayer2D.cpp) check source coverage
  against direct drawing and halo continuity across small radii and odd sizes.
- **Blur timing.** Glow keeps the source at a fixed resolution, so a new
  radius only needs another blur. [ShadowLayer2D](#shadowlayer2d) uses the
  blur width to choose the capture resolution and takes it in `render()`.
- **Light accumulation.** A transparent black target can contain nonzero RGB
  with zero alpha because the standard 2D blend preserves destination alpha.
  Both the filter and the final additive draw use the stored RGB directly.
  Reapplying texture alpha would erase the light. RGBA16F at both ends retains
  additive peaks above 1 and dim halo gradients before composition.
- **Coordinate spaces.** Round up the internal dimensions independently and
  scale capture by the resulting per-axis ratios. Scale the nominal Kawase
  radius by the requested resolution factor. Apply the caller's transforms
  and clipping once at composition. The private [target scope](render-texture.md)
  switches back to a different target, submitting queued draws before resolve.
- **Performance checks.** Compare warmed Release frames against the equivalent
  manual capture, blur, and additive draws with matching formats, MSAA and
  resolution. Time cached composition separately. Compare GPU timestamps and
  CPU submission without including readback or GPU waits in CPU timing.

## ShadowLayer2D

[ShadowLayer2D](../../Siv3D/include/Siv3D/ShadowLayer2D.hpp) records source-over
alpha from one paint callback. The standard texture shader suppresses the
mask's RGB and applies the tint through the additive color term, weighted
by alpha. Both `drawShadow()` (default 2D blend) and `drawGlow()` (additive)
sample this filtered mask directly and preserve the target alpha. Changing
placement, tint or intensity needs no new filter pass or intermediate target.
Draw the original content separately. Use [GlowLayer2D](#glowlayer2d) when
the light must retain the source colors.

The [filter plan](../../Siv3D/src/Siv3D/ShadowLayer2D/SivShadowLayer2D.cpp)
skips filtering below `blur = 1.5` where neighboring Gaussian weights round
to zero in RGBA8. The other widths use these paths.

| Quality | Capture and filtering |
| --- | --- |
| Fast | Single sample. Below 6, shift by a fractional texel and reverse the shift at composition. From 6, average four bilinear samples per output pixel using a 4×4 box as the reference footprint. |
| Balanced | 4× MSAA. At 16 and above, capture directly at half resolution. |
| High | 4× MSAA at full resolution. At 16 and above, average 2×2 texels before filtering to retain thin features. |

Fast increases the spacing of mask texels in steps and adjusts the sample
offsets within each step. At `blur = 8 × pitch` the weights form a uniform
4×4 box. This bounds the number of draws even for full-screen updates.
Thin features can disappear when the grid changes. Use Balanced or High
for animated blur widths where those changes are distracting.

Balanced and High target Gaussian σ = `blur / 6`. At half resolution, subtract
the estimated coverage and resampling variance (3/4 and 11/12 respectively)
from σ², then halve the resulting standard deviation.

Round the working extents up while keeping the requested sample spacing.
Capture through the active viewport and crop the final UVs to the logical
size. Fast averaging and final composition use a transparent border. Clear
unused output texels when the active extent changes so that reusing a larger
texture preserves edge coverage. The [layer tests](../../Test/Test_ShadowLayer2D.cpp)
compare fresh and reused layers across width changes. For performance checks,
time cached composition separately and compare local and full-screen updates.
Check moving thin strokes across pitch changes as well as static images.

## Backend execution and benchmarks

- Flushes preceding 2D draws without modifying logical `Renderer2D` state or
  waiting for GPU completion. Common constants use an `80`-byte
  `ConstantBuffer` at VS/PS slot `0`; Gaussian weights use a `49`-element array
  at PS slot `1` uploaded via `setActiveSize()`.
- Each filter has whole-input and bounded-input shaders selected per pass from
  whether the active input covers the physical input texture (a partial output
  alone still uses hardware clamp without extra shader region clamps).
- Metal uses blit encoders for copies and render encoders (`Load` on partial
  output, `DontCare` on full overwrite/scratch) for filters.
  [D3D11.1](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Texture/D3D11/CTexture_D3D11.cpp)
  uses `CopySubresourceRegion1` both between textures and [within a texture](#workspace-ownership-and-intermediate-precision).
  Filters draw a fullscreen triangle using vertex IDs. Unbind RTVs and SRVs
  between passes so the next `Renderer2D` flush replays logical state cleanly.
- **Validation & Release benchmarks**:
  ```sh
  ./macOS/run-tests.sh '--test-case=RenderTextureOps.*' '~[benchmark]'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=RenderTextureOps.Metal.benchmark'
  CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=RenderTextureOps.Metal.processing_cost_benchmark'
  ```
  On Windows, check filter output and constant-buffer restoration separately
  from the [upload benchmarks](README.md#measuring-d3d11-constant-updates).

  ```powershell
  ./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=~[benchmark]RenderTextureOps.*,~[benchmark]ConstantBuffer.*'
  ```
