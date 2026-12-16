# Scene configuration and render resolution

[Scene.hpp](../../Siv3D/include/Siv3D/Scene.hpp) and
[SceneConfig.hpp](../../Siv3D/include/Siv3D/SceneConfig.hpp) decouple logical
scene coordinates from render-target resolution and window size.

## Six common uses

| Use | Configuration | Scene size `L` | Render resolution `R` |
| --- | --- | --- | --- |
| Fixed scene | `SceneConfig::Fixed({800, 600})` | `800 x 600` | `800 x 600` |
| Fixed at display resolution | `SceneConfig::Fixed({800, 600}, SceneResolutionMode::Display)` | `800 x 600` | Fitted display area (`>= L`) |
| Follow window (default) | `SceneConfig::Window()` | Window virtual size (excl. DPI) | `L` |
| Follow window at display resolution | `SceneConfig::Window(SceneResolutionMode::Display)` | Window virtual size (excl. DPI) | Fitted display area (`>= L`) |
| Pixel art | `SceneConfig::PixelArt({200, 150})` | `200 x 150` | `200 x 150` (`Nearest`, non-integer scale allowed) |
| Window pixels | `SceneConfig::WindowPixels()` | Client framebuffer pixels | `L` (follows fullscreen framebuffer too) |

- `Scene::GetConfig().resolutionMode` returns the selected [resolution mode](../../Siv3D/include/Siv3D/SceneResolutionMode.hpp).
  `Scene::RenderResolution()` returns the current render size in pixels.
  Applying a factory replaces all presentation fields (including `scalingFilter`).
- In fullscreen, `FullscreenSceneMode::KeepSize` (default for `Window()`)
  freezes `L` at transition time, whereas `FollowWindow` tracks fullscreen
  geometry immediately.

## Background color

`System::Update()` presents the completed frame and then begins the next frame.
Calling `Scene::SetBackground()` inside the main loop therefore colors the
**next** iteration's clear (`SceneStyle` snapshots the frame's clear color in
`beginFrame()` so mid-frame resize/MSAA clears reuse the same color; see
[SceneBackground.md](../../Test/Manual/SceneBackground.md)). For a background
that changes on the **same** frame as foreground draws, draw an opaque
`Scene::Rect()` first before applying camera transforms.

## Scene MSAA and coordinate/pixel getters

- **MSAA**: `Scene::SetMSAASampleCount()` (`NoMSAA`, `X2MSAA`, default `X4MSAA`)
  persists across resizes/configs, throws `Error` if unsupported (no silent
  fallback), and never alters `Scene::RenderResolution()` or `ScreenCapture`
  dimensions.
- **Size getters**:
  - `Scene::Size()` / `Graphics2D::GetDrawingSize()` (outside RT scopes):
    logical scene coordinates (`Camera2D` default view size).
  - `Scene::RenderResolution()` / `Graphics2D::GetRenderTargetSize()`:
    render-target pixels (used by viewports, scissors, PS raster coords, and
    `ScreenCapture`).
  - `Window::GetState().frameBufferSize`: full client framebuffer pixels
    including letterbox bars.

## Rendering design

- **Scaling & rounding**: For framebuffer `F` and scene `L`, presentation scale
  is `s = min(F.x / L.x, F.y / L.y)` (minimized/zero windows retain last usable
  geometry). `SceneResolutionMode::Display` rounds `R` to `L * max(1, s)` (never
  `< L`). Presentation letterboxing and cursor mapping use exact `L` and `F`
  while rendering scales by `R / L`, preventing rounding drift.
- **Transform chain**:
  `Local -> Camera -> QuadWarp -> Scene resolution scale -> Viewport projection`.
  Recorded commands store `Local / Camera / QuadWarp` and resolve scene scaling
  at execution against the active target. `Graphics2D::GetRMSScaling()` reports
  `Local * Camera` only, while internal curve tessellation includes the raster
  resolution scale at draw recording time.
- **Atomic replacement & pending vs. executed draws**: Replacement buffers
  allocate before committing config/MSAA changes (allocation failure preserves
  prior state; see
  [window-to-scene boundaries](../window/README.md#applying-window-changes-to-scene)).
  Resizing or changing MSAA **does not flush**: pending un-flushed commands
  survive and execute into the new buffer, whereas pixels from **already
  executed/flushed draws** are cleared when `L`, `R`, or MSAA changes (filter-only
  or no-op calls preserve executed pixels). Configure `Scene` before issuing a
  frame's draws.

## Validation

- Run the startup frame-count case in its own fresh process (`[.startup]`):
  ```sh
  ./macOS/run-tests.sh '--test-case=SceneBackground.before_first_update'
  ./macOS/run-tests.sh '--test-case=~[startup]SceneBackground.*,SceneConfig.*,SceneHighResolution.*,ScenePresentation.*,SceneMSAA.*,SceneAllocationFailure.*'
  ```
- For native fullscreen/monitor transitions (`[window-ui]`) and interactive OS
  DPI checks, see [window-ui-tests](../development/README.md#window-ui-tests),
  [window validation](../window/README.md#validation),
  [validation evidence](../development/README.md#validation-evidence), and
  [SceneHighResolution.md](../../Test/Manual/SceneHighResolution.md).
