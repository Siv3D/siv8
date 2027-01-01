# RenderTexture, MSRenderTexture, and target scopes

- [RenderTexture.hpp](../../Siv3D/include/Siv3D/RenderTexture.hpp): Single-sample
  color target (`clear`, `generateMips`, CPU `read`/`readAsImage`, and `Texture`
  sampling).
- [MSRenderTexture.hpp](../../Siv3D/include/Siv3D/MSRenderTexture.hpp): Owns a
  `2x` or `4x` (default `4x`) MSAA drawing image plus a separate single-sample
  resolved image (unsupported format/sample combinations yield an empty handle
  without silent fallback).
- [ColorRenderTarget.hpp](../../Siv3D/include/Siv3D/ColorRenderTarget.hpp):
  Non-copying shared handle accepting either `RenderTexture` or
  `MSRenderTexture` (`getTexture()` returns the sampling handle—the resolved
  image for MSAA; use the concrete type for CPU readback).
- [ScopedRenderTarget2D.hpp](../../Siv3D/include/Siv3D/ScopedRenderTarget2D.hpp):
  Binds `1..8` `ColorRenderTarget` attachments sharing size and sample count
  (`none` / disengaged `Optional` selects `Scene`; default constructor is inert;
  empty handle or empty span/list throws `Error` before flushing).

Depth targets and per-output MRT blend states remain deferred to
[TODO.md](../../TODO.md#rendertexture--depthtexture).

## Formats, mip sizes, and readback

- **Initialization & sRGB**: `Grid<uint16>` maps to `R8G8_Unorm`
  (`CreateR8G8_Unorm()`); packed formats such as `R10G10B10A2_Unorm` use named
  factories or `(size, span, format)`. `clear()` takes linear colors, whereas
  `Image`/`Grid`/span initialization and `read()` transfer stored (sRGB-encoded)
  values unchanged. CPU readbacks stall the GPU; reuse destination `Image`/`Grid`
  storage.
- **Mip & row-byte queries**: `Texture::mipSize(level)` checks allocated levels
  (halving axes with truncation, matching
  `ImageProcessing::CalculateMipmapSize`), unlike rounding-up Kawase pyramids.
  `TextureFormat::packedRowBytes()` / `packedDataSize()` report tightly packed
  sizes (including BCn block rounding), whereas legacy `bytesPerRow()` retains
  4-byte alignment for uncompressed formats. `isFloat32()` flags 32-bit float
  precision without implying device filter or MSAA support.

## Multisample resolve, MRT, and operation ordering

Creation initializes both MSAA and resolved images (plus allocated mips, which
live only on the single-sample image). Thereafter, **`resolve()` is strictly
explicit and never flushes queued draws, waits for the GPU, or generates mips**:

```text
draw -> Graphics2D::Flush() -> target.resolve() [-> target.generateMips()] -> sample / read
```

| Operation | `RenderTexture` | `MSRenderTexture` | Issues queued 2D draws | Waits for GPU |
| --- | --- | --- | --- | --- |
| `clear()` | Updates mip `0` | Updates **only** MSAA image | Yes | No |
| `resolve()` | No-op | Updates resolved mip `0` from MSAA (retains MSAA samples) | **No** | No |
| `generateMips()` | Updates lower mips from mip `0` | Updates lower mips from **resolved** mip `0` | Yes | No |
| `read()` / `readAsImage()` | Reads requested mip | Reads requested **resolved** mip | Yes | **Yes** |
| Target switch / scope exit | Preserves contents | Preserves both images (no resolve) | Yes (if target set changes) | No |

- **Scope environment**: Inside `ScopedRenderTarget2D`,
  `Graphics2D::GetDrawingSize()` and `GetRenderTargetSize()` both return the
  target's pixel size; `Scene` display-resolution scaling is disabled while
  `Local`, `Camera`, and `QuadWarp` apply. Re-entering the identical ordered
  target set can keep pending draws batched (so nested scopes for the same
  target do **not** replace `Graphics2D::Flush()` before `resolve()`). Even
  then the scope starts with the full viewport and [culling](culling.md) disabled.
  Scopes restore target set, viewport and culling rectangle even on encoding failure (logging rather than
  masking if exiting during exception unwinding) and may span frame boundaries.
- **Feedback rules**: Sampling any active single-sample output (including via
  copied handles, `TextureRegion`, or MRT slots) throws `Error` before geometry
  allocation. An active [texture scope](README.md#custom-textures) also prevents
  that image from becoming a single-sample output. Use a nested `none` binding
  for the duration of the output scope if necessary.
  Sampling an active `MSRenderTexture` is **allowed** and reads its
  previous resolved image until the next explicit `resolve()` (flush queued
  sampling draws before resolving if they must observe the old resolved image).
- **MRT rules**: Attachments must match in pixel size and sample count (no
  mixing `1x`/`2x`/`4x`), while formats/bit depths may differ (`SV_Target0..7` /
  `[[color(0..7)]]`). Standard engine shaders write slot `0` only; custom pixel
  shaders must write every bound output on all fragment-producing paths.

## Layer2D

[Layer2D](../../Siv3D/include/Siv3D/Layer2D.hpp) records premultiplied color
and source-over alpha on transparent black. For a stored pixel `(C, A)` and
a straight tint `(T, f)`, the standard texture shader supplies `(f T C, f A)`
to blending with the default color scopes. Use `ColorF{ 1.0, f }` for a fade alone.
Premultiplying the tint's RGB by `f` would darken the artwork twice.
Keep the destination's blend at composition so a
parent layer records coverage and a default scene draw preserves its alpha.

[Layer capture](../../Siv3D/src/Siv3D/Renderer2D/ScopedLayerState.hpp)
isolates transforms, color and clipping. [ShadowLayer2D](render-texture-ops.md#shadowlayer2d)
uses the same blend to retain coverage. [GlowLayer2D](render-texture-ops.md#glowlayer2d)
can retain additive light with zero alpha. Its floating-point source and the
blur-dependent size of a shadow mask make these images distinct.

`getTexture()` shares the sampling handle. A successful `render()` already
resolves MSAA, so acquiring the handle adds no flush, resolve or pixel copy.
It throws `Error` during recording or when there is no completed recording,
including after a failed paint or a change in size. A saved handle sees
repaints of the same target. Keep it out of use during recording and after
a failed paint until a successful repaint. Changing size leaves old handles
on the previous target. They also survive destruction of the layer.

[`mesh.draw(layer.getTexture())`](../../app-dev/guides/paths.md#文字や飾りをまとめて曲げる)
uses the mesh's UVs and vertex colors and respects the active shaders and
rasterizer. `layer.draw()` selects the standard shaders and default 2D
rasterizer and skips an unrecorded layer.

At integer placement and unit scale, compare the [finished group](../../Test/Manual/Layer2D.md)
against direct drawing with matching MSAA over a uniform background.
At half opacity, expect the midpoint between that result and the background
in the blending color space, including at partially covered edges. For
transformed draws, account for resampling the resolved image. The
[pixel tests](../../Test/Test_Layer2D.cpp) exercise both nested and final composition.

## Backend execution notes

- **Feedback cache**: Target switches record active single-sample output texture
  IDs (`Scene` and `MSRenderTexture` record none) and cache the last validated
  input ID in fixed storage, invalidating on every target change (including
  Metal's frame-end `Scene` pass).
- **Metal**: Checks `supports32BitMSAA` for 32-bit float MSAA resolve; loads and
  stores all target attachments (store-and-resolve on `resolve()` preserves MSAA
  samples); pipeline cache keys include ordered formats, count, sample count,
  blend state, and write mask. Mid-frame `read()` pre-allocates a continuation
  command buffer, submits and waits on the copy segment, and resumes recording
  without losing the acquired frame slot or vertex/index cursors.
- **D3D11**: Validates format render/sample/resolve/mip/quality capabilities
  upfront, unbinds RTVs at execution end, and clears conflicting VS/PS SRVs
  around target binding.
- **Focused validation**:
  `./macOS/run-tests.sh '--test-case=MRT.*,ColorRenderTarget.*,RenderTexture.*,MSRenderTexture.*,ScopedRenderTarget2D.*,MetalRenderPipelineState.*'`
  (and corresponding Windows `-TestArguments`).
