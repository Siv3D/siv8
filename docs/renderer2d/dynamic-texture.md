# Dynamic texture updates

[DynamicTexture.hpp](../../Siv3D/include/Siv3D/DynamicTexture.hpp) updates a
reusable GPU texture from CPU memory or solid colors.

## Inputs, auto-creation, and row pitch

- **Typed & color inputs**: `Grid<uint16>` maps directly to `R8G8_Unorm`
  (`CreateR8G8_Unorm()`); `Grid<uint32>` requires an explicit `TextureFormat`
  (before `rect` on regional updates). Whole-texture `Image`/`Grid` `fill()` on
  an empty `DynamicTexture` auto-creates it with default texture settings,
  whereas color, raw-byte, and `fillRegion*` calls require an existing texture.
  In [SivDynamicTexture.cpp](../../Siv3D/src/Siv3D/DynamicTexture/SivDynamicTexture.cpp),
  preserve packed `std::pair` adapter checks (they do not satisfy
  `Grid::bytesPerRow()`'s trivially-copyable constraint).
- **Raw byte spans**: `fill(bytes, sourceRowPitch)` and
  `fillRegion(bytes, sourceRowPitch, rect)` copy only active row pixels (no
  trailing padding required after the last row; contiguous rows use one
  `memcpy`) directly into upload storage without temporary `Image`/`Grid`
  repacking (avoiding ~2x CPU copy overhead on padded Full-HD frames).

## Flush ordering, busy behavior, and Metal command splitting

- **Explicit `Graphics2D::Flush()`**: Updates and `generateMips()` do **not**
  flush queued `Renderer2D` draws (nor do updates auto-regenerate lower mips).
  Flush explicitly before updating when earlier draws must sample previous
  texels.
- **Waiting vs. `IfNotBusy`**: `fill` / `fillRegion` block if upload storage is
  still in flight on the GPU; `*IfNotBusy` returns `false` without copying,
  splitting the frame, or modifying the texture (can occur even at 1 update/frame
  when CPU leads GPU).
- **Metal mid-frame submission**: Within an active frame, a successful update
  appends a buffer-to-texture blit, **submits** the current command buffer so
  upload storage can recycle upon completion, and continues recording in a new
  command buffer while retaining the frame slot and vertex/CB cursors (cancelling
  a partially submitted frame waits for the submitted segment before releasing
  the slot; `generateMips()` records without submitting). Note that an update
  after `Graphics2D::Flush()` on Metal includes the submission cost of those
  encoded draws inside the `fill()` call window.

## Write-only color-fill hazard on MSVC / D3D11

When modifying block color fills (`FillColorRow`), always inspect Release x64
machine code via
[D3D11 upload disassembly](../development/README.md#inspecting-d3d11-upload-code-generation):
without the MSVC compiler barrier in `FillColorRow`, MSVC can seed the first
64-byte block into mapped write-combined staging memory and emit `rep movs`
**reading back from that mapped destination** (~16 ms vs. ~0.18 ms on 1920x1080
RGBA8, invisible in ordinary heap-memory benchmarks). Verify both contiguous and
pitched narrow-region loops on actual D3D11 staging textures.

## Benchmarks

```sh
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=DynamicTexture.frame_upload_benchmark'
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=DynamicTexture.Metal.raw_upload_benchmark'
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=DynamicTexture.typed_and_color_upload_benchmark'
```

(Pass the cross-platform filters via `-Configuration Release -TestArguments` on
Windows; compare alternating before/after Release runs on an idle machine.)
