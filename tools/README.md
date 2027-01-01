# Development tools

For normal builds and engine tests, use the [platform runners](../docs/development/README.md#build-and-test).
The linked guides cover prerequisites, commands, and output locations.

## Routine repository checks

| When | Tool |
|---|---|
| [Editing documentation](../docs/development/README.md#documentation-checks) | [check_docs.py](check_docs.py) |
| [Changing test sources or project membership](../docs/development/README.md#build-and-test) | [check_test_projects.py](check_test_projects.py) |

## Task-specific checks and previews

| Task and procedure | Tool |
|---|---|
| [Instrument Array on macOS](../docs/array/testing.md#isolated-instrumentation-on-macos) | [run-array-checks.sh](testing/run-array-checks.sh) |
| [Isolate Image checks on macOS](../docs/development/README.md#isolated-image-checks-on-macos) | [run-image-checks.sh](testing/run-image-checks.sh) |
| [Check macOS cache paths at startup](../docs/filesystem/README.md#macos-のキャッシュ保存先) | [test_macos_cache.py](testing/test_macos_cache.py) |
| [Inject binary write failures](../docs/filesystem/binary-file-io.md#検証) | [macOS](testing/run-binary-writer-checks.sh) · [Windows](testing/binary-writer-checks/run.ps1) |
| [Inject mapping failures on Windows](../docs/filesystem/memory-mapping.md#windows-の検証) | [memory-mapping-checks](testing/memory-mapping-checks/run.ps1) |
| [Check the Windows test runner](../docs/development/README.md#windows) | [test_windows_runner.py](testing/test_windows_runner.py) |
| [Regenerate Unicode properties and boundary tests](../docs/renderer2d/text-boundaries.md#unicode-データの更新) | [generate_text_boundary_data.py](testing/generate_text_boundary_data.py) |
| [Regenerate Arabic joining test fonts](../docs/renderer2d/text-rendering-baseline.md#連結する文字の代替) | [generate_arabic_test_fonts.py](testing/generate_arabic_test_fonts.py) |
| [Regenerate the Japanese BudouX model and phrase boundaries](../docs/renderer2d/text-boundaries.md#budoux-モデルの更新) | [generate_budoux_model.py](testing/generate_budoux_model.py), [generate_budoux_tests.py](testing/generate_budoux_tests.py) |
| [Compare Box2D joint reactions](../docs/physics2d/box2d-behavior.md#反力と破断判定) | [box2d-joint-checks.c](testing/box2d-joint-checks.c) |
| [Preview Mesh3D OBJ exports](../docs/mesh3d/preview.md) | [mesh3d_preview.py](preview/mesh3d_preview.py) |
| [Regenerate Latin and Japanese game font specimens and kanji coverage](preview/game-fonts/README.md) | [generate.py](preview/game-fonts/generate.py) · [Main.cpp](preview/game-fonts/Main.cpp) · [Japanese.cpp](preview/game-fonts/Japanese.cpp) |

## Benchmarks and reports

| Measurement and procedure | Tool |
|---|---|
| [Sustained audio playback and output changes](../docs/audio/README.md#measuring-real-output) | [audio-playback](benchmarks/audio-playback/Main.cpp) · [macOS](benchmarks/audio-playback/build.py) · [Windows](benchmarks/audio-playback/build.ps1) |
| [First playback, stream load, long seeks and recovery](../docs/audio/README.md#first-playback-stream-load-and-recovery) | [startup.py](benchmarks/audio-playback/startup.py) · [load and seek](benchmarks/audio-playback/Load.hpp) · [recovery](benchmarks/audio-playback/Main.cpp) |
| [Stream startup, live seeks and underruns](../docs/audio/README.md#first-playback-stream-load-and-recovery) | [wait.py](benchmarks/audio-playback/wait.py) · [wait probe](benchmarks/audio-playback/Wait.hpp) |
| [Bézier tessellation study](../Test/Manual/BezierTessellationStudy.md#run-on-macos) | [bezier_tessellation_report.py](benchmarks/bezier_tessellation_report.py) |
| [Windows file readers](../docs/development/binary-file-reader-benchmark.md) | [build.ps1](benchmarks/binary-file-reader-benchmark/build.ps1) · [run.py](benchmarks/binary-file-reader-benchmark/run.py) |
| [Image strokes and frames](../docs/geometry2d/image-writing.md#validation-and-measurement) | [image-stroke-profile](benchmarks/image-stroke-profile/run.sh) |
| [Renderer2D joins](../docs/development/renderer2d-join-benchmark.md) | [renderer2d-join-profile](benchmarks/renderer2d-join-profile/run.sh) |
| [CPU writes to upload buffers](../docs/renderer2d/README.md#measuring-cpu-writes-to-upload-buffers) | [renderer2d-index-upload.mm](benchmarks/renderer2d-index-upload.mm) |
| [Metal input latency and presentation intervals](benchmarks/metal-frame-pacing/README.md) | [metal-frame-pacing](benchmarks/metal-frame-pacing/run.py) |
| [Metal texture processing experiment](../docs/renderer2d/proposals/texture-processing.md) | [texture-processing-metal-bench.mm](benchmarks/texture-processing-metal-bench.mm) |
