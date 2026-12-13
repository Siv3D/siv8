---
name: siv8-context
description: >-
  Architectural map, v0.8 subsystem implementation matrix, codebase idioms,
  and author design policies for the Siv3D v0.8 (siv8) repository. Read this
  skill at the start of planning, feature implementation, refactoring, or
  documentation/test review tasks in siv8.
---

# Siv3D v0.8 (`siv8`) Architecture & Context Map

 Note: Repository rules (`AGENTS.md`) are already injected in `<user_rules>`. Keep this skill compact (target ≤ 130 lines): record only cross-cutting architecture, toolchain limits, and author policies. Put class-local rationale in source comments or `docs/<subject>/`, and omit rules the compiler already diagnoses.

## 1. Baseline & Build Targets

| Item | macOS | Windows |
|---|---|---|
| Target / Arch | macOS 14.6+ (Apple Silicon `arm64`) | Windows 10/11 (`x64`) |
| Toolchain | Xcode 26.4 (`gnu++23`, `-Wall -Wextra`) | VS 2026 18.0 (`v145`, `stdcpplatest`, `/W4`, `/Zc:__cplusplus /utf-8`) |
| Graphics Backend | **Metal** (`metal-cpp`, `.metal` shaders) | **Direct3D 11** (`.hlsl` shaders, DirectXMath/DirectXMesh) |
| Projects | `macOS/OpenSiv3D.xcodeproj` (`Siv3D`, `Siv3D-Test`) | `WindowsDesktop/OpenSiv3D.slnx`, `Siv3D.vcxproj`, `Siv3D-Test.vcxproj` (+ `.filters`) |
| Test Runner | `./macOS/run-tests.sh` (run **outside sandbox** for Xcode/Metal) | `./WindowsDesktop/run-tests.ps1` (Release `/O2`, LTCG off due to MSVC v145 linker ICE on huge test binary) |

## 2. Internal Engine Architecture

- **Component Singleton (`Siv3DEngine`)**:
  - Defined in `Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp`. Owns a `std::tuple<Siv3DComponent<ISiv3D...>, ...>` of 40 engine subsystems, destroyed in reverse tuple order.
  - Accessed internally via `SIV3D_ENGINE(Component)` (e.g., `SIV3D_ENGINE(Renderer2D)` -> `ISiv3DRenderer2D*`).
  - Pattern per engine subsystem `<Sub>`:
    - Interface: `Siv3D/src/Siv3D/<Sub>/I<Sub>.hpp` + factory function `ISiv3D<Sub>* Create()`.
    - Shared implementation: `C<Sub>.hpp/.cpp` under `Siv3D/src/Siv3D/<Sub>/`, OR platform-dispatched `Siv3D/src/Siv3D-Platform/{macOS,WindowsDesktop,macOS_Linux}/Siv3D/<Sub>/` (`<Sub>Factory.cpp` + `C<Sub>_macOS` / `C<Sub>_D3D11` / `C<Sub>_Metal`).
    - Public facade: `Siv3D/include/Siv3D/<Sub>.hpp` (+ `detail/<Sub>.ipp`) calling into `Siv<Sub>.cpp`.
- **Engine-Independent Value Types**:
  - Foundations (Memory, Containers, String/Unicode, Format/Parse, Math/SIMD, Color, Geometry2D, Image/ImageView/ImageDraw, CPU-side `Mesh3D`/`Mesh3DBuilder`/`Mesh3DAssembly`) do **not** require `Siv3DEngine` startup.
  - Standalone ASan/UBSan runners exploit this for fast, engine-less verification on macOS (`./tools/run-image-checks.sh`, `./tools/run-array-checks.sh`, `./tools/run-binary-writer-checks.sh`).

## 3. v0.8 Subsystem Implementation Matrix

Check `Siv3D/include/Siv3D.hpp` for exact active vs commented-out headers and `TODO.md` for open design questions.

| Area | Implemented & Active in `siv8` | Stubbed / Commented Out / Not Yet Ported |
|---|---|---|
| **Core & Data** | `Types`, `Concepts`, `YesNo`, `NamedParameter`, `FunctionRef`, `Error`, `Result` (`std::expected`), `Optional`, `Array` (incl. addressable `Array<bool>`, `parallel_map`), `Grid`, `BTreeSet/Map`, `HashSet/Map`, `KDTree`, `DisjointSet` | — |
| **Text & Formats** | `String`/`StringView` (UTF-32), `Unicode` (`simdutf`), `Format` (`fmt`), `Parse` (`fast_float`), `RegExp` (Oniguruma), `JSON` (nlohmann), `INI`, `CSV`, `TOML`, `Compression` (Zstd), `MD5`, `Base64` | `XMLReader`, `HTMLWriter`, `GeoJSON`, `JSONValidator`, `Zlib`, `ZIPReader/Writer`, `FileArchive`, `Crypto` |
| **File & System** | `FileSystem`, `BinaryFileReader/Writer`, `TextFileReader/Writer`, `MemoryMappedFile(View)`, `DirectoryWatcher`, `ChildProcess(Pipe)`, `Clipboard`, `DragDrop`, `Dialog`, `Notifications`, `NativeShare`, `PowerStatus`, `System`, `MonitorInfo`, `Window` | — |
| **Math & 2D Geo** | `Point`, `Vec2/3/4`, `Mat3x2/3x3/4x4`, `Quaternion`, `SIMD`, `PRNG`, `PerlinNoise`, `Line`, `Rect/RectF`, `Circle`, `Ellipse`, `SuperEllipse`, `Triangle`, `Quad`, `RoundRect`, `Polygon/MultiPolygon`, `LineString`, `Bezier2/3`, `Spline2D`, `Shape2D`, `Ray2D`/Raycast, `Subdivision2D`, `RectanglePack` | `EasingAB`, `SimpleAnimation`, `Statistics`; variable-width GPU strokes/trails (`TODO.md`) |
| **Image & PDF** | `Image`, `ImageView`, `MutableImageView`, full CPU shape rasterization (`ImageDraw` / `ImagePixel`), `AnimatedImage`, PNG/JPEG/BMP/GIF(decode)/BCn/SVG/TGA, `Exif`, `PDFDocument` (PDFium) | Classical `Image` filters (grayscale/mosaic/blur/ROI/floodFill/threshold — planned next in `TODO.md`), WebP/TIFF/PPM/GIFEncoder, OpenCV `CascadeClassifier`/`GrabCut` |
| **2D Rendering** | Fixed D3D11 + Metal backends; `Scene` (`SceneConfig` high-DPI scaling), `Texture`, `DynamicTexture`, `RenderTexture`, `MSRenderTexture`, `RenderTextureOps` (Copy/Resample/Blur + `Workspace`), `NinePatch`, 11 procedural `Pattern`s, `ScopedCustomShader2D`, `ScopedQuadWarp2D`, `Camera2D`, `ScreenCapture` | Additional RT effects & per-draw built-in effect shaders (`TODO.md`), `DepthTexture` |
| **Font & GUI** | `Font` (Bitmap/SDF/MSDF, FreeType + HarfBuzz, vertical text, Variation axes, ColorEmoji, Material Icons, `TextEffect`), `Print`, `Effect`, `Theme`, `SimpleGUI` (`SimpleGUILayer`, `Button`, `CheckBox`, `Tooltip`, `ProgressBar`, `HueSlider`) | Remaining v0.6 `SimpleGUI` widgets (Slider, TextBox, TextArea, RadioButtons, ListBox, etc.) |
| **Input** | `Cursor`, `Keyboard`, `Mouse`, `Pentablet`, `Input`/`InputGroup` | `Gamepad`, `XInput`, `JoyCon`, `ProController`, `DeadZone`, `Leap`; macOS JIS/US symbol key refinement (`TODO.md`) |
| **Audio & Media** | `Wave`, `WaveSample`, `AudioDecoder/Encoder` (WAV, MP3, AAC encode), `MicrophoneInfo`, `TextToSpeech` (minimal) | **`Audio` playback engine** (`CAudio` is currently a stub), AAC decode, OggVorbis/Opus/FLAC/MIDI, `Say`/`KlattTTS`, `VideoReader/Writer`, `Webcam`, `QR` |
| **Network** | `URL`, `IPv4Address/Endpoint`, `Network::HasInternetConnectivity`, `OSC`, `Serial`, `Twitter` | `SimpleHTTP` / `AsyncHTTPTask`, `TCPServer` / `TCPClient` |
| **Physics2D** | Box2D 3.2 in cm. `P2World`, owning `P2Body`, collision rules, step events, sensors, queries, joints and drawing. See [API choices](../../../docs/physics2d/README.md) and the [playable example](../../../Test/Manual/Physics2D.md). | Automatic joint break notifications |
| **3D & App** | CPU-side `Mesh3D`, `Mesh3DBuilder`, `Mesh3DAssembly`, `Material`, `Box`, `Sphere`, `Vertex3D` (procedural modeling + OBJ/MTL export) | **Entire 3D rendering pipeline** (`Graphics3D`, `Camera3D`, GPU `Mesh`, `Model`, `Mesh3D::draw()`, OBJ import), 3D collision primitives, `Asset` high-level managers, `SceneManager`, `Script` (AngelScript), `NavMesh` |

## 4. Codebase Idioms & Engineering Patterns

1. **Header / Inline Split & Style**:
   - `# pragma once` (space after `#` is traditional Siv3D style in headers).
   - `////` 64-slash section comment blocks separate member groups in `.hpp`, `.ipp`, and `.cpp`.
   - `[[nodiscard]]` on value constructors, factories, conversions, and pure queries.
   - Declarations + Doxygen in `Siv3D/include/Siv3D/Foo.hpp`; inline bodies in `Siv3D/include/Siv3D/detail/Foo.ipp`.
   - **Overload & C++23 toolchain limits**: Prefer non-template view parameters (e.g., `StringView`) over custom `*ViewLike` concept templates (keep `const underlying_type&` only where `const Owner&`/`Owner&&` also exist and the underlying type converts to both). Do **not** use C++23 Deducing `this` for `&`/`&&` compression on Apple Clang 21 (`SIV3D_LIFETIMEBOUND` emits false `-Wdangling` on value-returning `&&`, and non-dependent `requires` causes hard errors instead of SFINAE).
2. **Real-Time API Ergonomics + Zero-Overhead Core**:
   - Canonical implementation writes into a destination buffer or reuses caller-owned `Workspace`/scratch capacity; value-returning overloads wrap the destination-writing core.
   - Ergonomic public geometry/modeling parameters typically take `double` (`Vec2`, `Vec3`, `SizeF`) and convert once at the implementation boundary to `float` (`Float2`, `Float3`) for vertex/GPU storage.
   - Compile-time specialization (`template <bool ...>`) keeps extra math (rotations, gradients, UV transforms) off simple common-case draw paths.
   - **Never** add defensive NaN/Inf/extreme-value branches to hot-path functions without explicit author approval.
   - **Never** read from `Vertex2DBufferPointer` or mapped GPU upload buffers (`WriteOnlyPointer` / `WriteOnlyReference`).
3. **Failure Representation Patterns Currently in Use**:
   - `Optional<T>` / pointer (`nullptr`): valid "absent / no hit / out-of-range lookup" outcomes (`get_if`, `ClosestPoints`, `Raycast`).
   - `Result<T, SpecificError>` (`std::expected`): structured recoverable errors where callers inspect reason codes (`ParseInt`, `Mesh3DBuilder::add*`, `AnimatedImageDecoder`).
   - `bool` (+ `LOG_FAIL` internally): I/O save/open and state transition requests (`save`, `Window::Resize`).
   - `throw Error{ ... }`: violated API/resource preconditions (`RenderTextureOps`, `Test::OutputPath`).

## 5. Fast Validation & Maintenance Checklist (macOS Host)

- **Project registration**: Any added/removed/renamed `Test/Test_*.cpp` MUST be registered unconditionally in all three:
  1. `macOS/OpenSiv3D.xcodeproj/project.pbxproj` (`Siv3D-Test` Sources phase)
  2. `WindowsDesktop/Siv3D-Test.vcxproj`
  3. `WindowsDesktop/Siv3D-Test.vcxproj.filters`
  Shared engine `.cpp`/`.hpp`/`.ipp` additions must likewise update `OpenSiv3D.xcodeproj` (`Siv3D` target) and `WindowsDesktop/Siv3D.vcxproj` (+ `.filters`), plus `Siv3D/include/Siv3D.hpp` for public headers.
  Verify immediately with: `./macOS/validate-projects.sh`.
- **Docs & formatting**: Every file under `docs/` MUST be reachable via links starting from `docs/README.md` (enforced by `python3 tools/check_docs.py`). Always run `git diff --check` and confirm LF line endings.
- **Test execution**:
  - Focused: `./macOS/run-tests.sh '--test-case=<Catch2Pattern>'` (run with `BypassSandbox: true`).
  - Full host suite (required after shared-code changes): `./macOS/run-tests.sh` (`BypassSandbox: true`).
  - Hidden tags excluded from default suite: `[.window-ui]`, `[.fullscreen]`, `[.screen-coordinates]`, `[.benchmark]`.

## 6. Author Policies & Strategic Direction

Established directly with the author of Siv3D (Ryo Suzuki):

1. **AI-Native Era API & Error Philosophy**:
   - `siv8` looks ahead to AI agents developing or co-developing games alongside humans. Surfacing clear, actionable error information—without making caller code verbose—is high value.
   - **Return values are the baseline for failure handling**; actively consider `Result<T, E>` (`std::expected`) where structured failure reasons help callers/agents diagnose issues. Use `Optional<T>` for natural absence ("not found / no hit") and `bool` where binary success suffices. Retain exceptions (`throw Error`) only where genuinely advantageous rather than as the default.
2. **Development Pace & Near-Term Priorities**:
   - Built bottom-up from lower layers according to current architectural focus, prioritizing quality and clean design over rushing deadlines.
   - **Current phase**: Proactively audit, surface issues in, and refactor existing Codex-authored code, bloated docs, and over-grown tests using Gemini's engineering judgment.
   - **Near-term feature targets**:
     1. `Image` (filters, `ImageView` / `MutableImageView` integration, v0.6 restoration & v0.8 additions)
     2. Game Controllers (`Gamepad`, `XInput`, controller abstractions)
     3. Text Input / IME
     4. `SimpleGUI` (remaining widgets, building atop text input & rendering foundations)
3. **Platform Roadmap (Ubuntu 26 on Horizon)**:
   - Immediate targets: **Windows (x64 / D3D11)** and **macOS (Apple Silicon / Metal)**.
   - **Near horizon (~1–2 months): Ubuntu 26 (Linux)**. Keep shared headers/interfaces (`I<Sub>.hpp`), `Siv3D-Platform/macOS_Linux`, GLFW hooks, and new subsystems (`Gamepad`, `TextInput`/IME, `FileSystem`, etc.) clean of unnecessary Windows/Apple-only coupling in shared layers.
4. **Doxygen & `docs/` Slimming Policy**:
   - **Doxygen language**: **Unify on Japanese only** (no `日本語 | English` bilingual requirement; English API docs can be machine-generated at release time). Keep Doxygen concise, visual, and contract-focused.
   - **`docs/` audience & diet**: `docs/` is **strictly internal notes for implementation AI agents** (not end-user manuals). Actively slim bloated guides by removing prose that merely re-narrates `.cpp` structs/algorithms or lists `Test_*.cpp` cases, **provided zero non-obvious design decisions, rejected alternatives, platform/GPU/math invariants, or measurement lessons are lost**.
5. **Test Suite Evolution**:
   - High-value test refactoring is encouraged: avoid combinatorial bloat in new tests (group by feature into ~6–10 `TEST_CASE`s, fold `constexpr`/`noexcept`/borrowing contracts into `static_assert`, compress multi-type and boundary loops with local helpers), and where worthwhile, consolidate fragmented per-PR `Test_*.cpp` files or separate `[.benchmark]` harnesses toward `tools/` to keep build/link cost (and Windows MSVC linker stability) healthy while preserving real boundary/regression coverage.
