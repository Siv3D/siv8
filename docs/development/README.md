# Development guide

[AGENTS.md](../../AGENTS.md) defines repository-wide rules;
[docs/AGENTS.md](../AGENTS.md) defines documentation ownership;
[API documentation](api-documentation.md) defines public-header Doxygen rules.
For file saves, see [how to document saving behavior](api-documentation.md#file-saves)
and [when to use AtomicFileWriter](../filesystem/binary-file-io.md#atomicfilewriter-の採用基準).
For bundled library patches and update rules, see [GLFW maintenance](glfw.md)
and [vendored third-party maintenance](third-party.md).
For isolated checks and performance experiments, use the
[development tool index](../../tools/README.md).

## Build and test

### Windows

Requires PowerShell 7, Python, and Visual Studio C++ tools. From the repository
root:

```powershell
./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=*Mesh3D*', '--durations', 'yes'
./WindowsDesktop/run-tests.ps1
python tools/check_test_projects.py --windows-only
```

[run-tests.ps1](../../WindowsDesktop/run-tests.ps1) validates Visual Studio test
registration, builds the x64 solution (default `Release`), and runs the app with
`--test-only` (requires the early-exit block in `WindowsDesktop/Main.cpp`). A
pass requires exit code 0, a complete Catch2 XML report with zero failures, and
at least one executed non-skipped test.

The runner prefers 64-bit MSBuild and falls back to `Bin/MSBuild.exe` when
the `amd64` executable is absent. Both projects set
`PreferredToolArchitecture=x64` so IDE and command-line builds prefer the
64-bit MSVC tools. The output target remains x64 with either host.

- Options: `-Configuration Debug`, `-Jobs 4`, `-SkipBuild` (binary must already
  match current sources/config), `-TimeoutSeconds 600` (excludes build time;
  kills app and child processes on timeout).
- Pass each Catch2 argument as a separate `-TestArguments` element, splitting
  short options from values (`'-d', 'yes'`); combined short options, `--`, and
  runner-reserved options (reporter/output/color/verbosity/listing/`--allow-running-no-tests`)
  are rejected.
- A file lock (`runner.lock`, which may remain empty afterward) blocks
  concurrent runner invocations in the same checkout. Console (`.txt`, including
  appended `TestCase/OverallResult` stdout/stderr) and XML reports are written
  to `WindowsDesktop/Intermediate/TestReports/`.
- After editing `run-tests.ps1`, run `python tools/testing/test_windows_runner.py`
  (requires .NET Framework C# compiler and PowerShell 7) in addition to the real
  suite.

### macOS

Run from the repository root, **outside the sandbox**:

```sh
./macOS/run-tests.sh '--test-case=*Mesh3D*'  # Focused iteration
./macOS/run-tests.sh                       # Full suite
./macOS/validate-projects.sh               # Project syntax and shared tests
```

`CONFIGURATION` selects the build configuration (default `Debug`). Preserve the
`--test-only` early-exit block in `macOS/Main.cpp`. `--test-verbose` restores
normal engine log levels; Xcode's automatic `-NSDocumentRevisionsDebugMode YES/NO`
argument is stripped before Catch2 parsing.

`--test-case=<pattern>` aliases Catch2's positional test filter (empty filters
and unknown options fail). Other flags use Catch2 v3.16.1 syntax (`--durations yes`,
`--list-tests` on macOS or direct executable invocations). `[.benchmark]` hides
opt-in benchmarks from the default run; prefix patterns with `~[benchmark]` to
exclude benchmarks during wildcard runs. For the public Renderer2D CPU pipeline
benchmark, see [Renderer2DPipelineState.md](../../Test/Manual/Renderer2DPipelineState.md).

### Temporary macOS builds

Xcode's default DerivedData can outlive a temporary checkout or project copy.
Keep each checkout's cache alongside it in the experiment's working directory.
From the root of a temporary checkout, pass `--derived-data-path PATH` before
any test arguments.

```sh
./macOS/run-tests.sh --derived-data-path "${PWD}.DerivedData"
```

This gives checkouts `A` and `B` separate sibling directories `A.DerivedData`
and `B.DerivedData`. For direct `xcodebuild` invocations, use
`-derivedDataPath "${PWD}.DerivedData"`.

Reuse the same directory when resuming an experiment. Once the build has
stopped and the cache is no longer needed, you can remove it independently
of the checkout and results. For normal development, omit the option to
keep Xcode's default location.

### Application and library configurations

In [Platform.hpp](../../Siv3D/include/Siv3D/Platform.hpp), `SIV3D_BUILD(DEBUG)`
describes the current translation unit. Use `SIV3D_LIBRARY_BUILD_DEBUG` for
configuration-dependent definitions shared between the engine and its callers.
Public inline functions and templates must have the same definition on both
sides of the link. Neither macro changes the application's `NDEBUG` setting.

- The macOS SDK ships one Release archive. Leave `SIV3D_LIBRARY_BUILD_DEBUG`
  at its default of `0` in both application configurations. For a local Debug
  archive, set it to `1` for the engine and all callers, as the repository's
  Xcode Debug targets do.
- Windows selects the matching Debug or Release libraries automatically.
  `SIV3D_LIBRARY_BUILD` separately identifies compilation of the engine itself
  and suppresses application autolinking.

Use `SIV3D_ASSERT(expression)` for engine checks, including in public headers.
A Debug library evaluates the expression once and reports a failure to standard
error before aborting. A Release library omits the expression entirely. Keep
required work outside the check, including iterator traversal that consumes input.

The Xcode and Visual Studio Release targets define `NDEBUG` for the engine and
its tests. An SDK application controls its own standard `assert` through
`NDEBUG`. Leave that choice to the application when including public headers.

To check both application configurations against one macOS Release archive,
run the [standalone integration test](../../app-dev/test_run.py) from the
repository root outside the sandbox.

```sh
python3 app-dev/test_run.py -v RunnerTests.test_macos_release_library
```

### Windows precompiled headers and parallel compilation

Keep [EnginePCH.hpp](../../WindowsDesktop/EnginePCH.hpp) limited to stable,
widely used standard headers. Every change to it rebuilds its consumers.
Keep each source's own includes so shared code also builds without this PCH.

In [Siv3D.vcxproj](../../WindowsDesktop/Siv3D.vcxproj), `SetEnginePCH` runs
after all source groups are loaded and before MSBuild resolves PCH dependencies.
It force-includes the header only for shared and Windows engine C++ sources
whose preprocessor definitions match the PCH creator's. Keep C sources,
vendored code and files with custom definitions out of this group.

The [test PCH](../../WindowsDesktop/pch.h) uses the
[shared test prefix](../../Test/Siv3DTestPCH.hpp) for Siv3D and Catch2.
Compile the [Catch2 implementation](#catch2) separately without forced includes.

The engine enables `MultiProcCL` so MSBuild can schedule files with different
compiler options together while respecting the PCH dependency. To compare with
MSVC's `/MP` batches, pass `/p:MultiProcCL=false` to MSBuild. Keep `/m` and
`/p:CL_MPCount` fixed across runs and compare elapsed times for both a clean
build and a one-file edit.

### Windows Release test optimization

Both x64 projects use `/O2` with `WholeProgramOptimization=false` in Release.
Keep `/GL` off for the distributed [static library](../../WindowsDesktop/Siv3D.vcxproj)
so consumers can link it across compatible MSVC toolsets. Only the library
uses `/Gw`, allowing the application's `/OPT:REF` to discard unused global
data even without LTCG. The [test executable](../../WindowsDesktop/Siv3D-Test.vcxproj)
explicitly enables `/OPT:REF` and `/OPT:ICF` with `/DEBUG`. Keep LTCG off for
routine builds because MSVC 14.52 (`v145`) can crash linking the full suite.

Keep the toolset, host architecture and LTCG settings identical on both sides
of performance comparisons. Repeat close comparisons or shipping-app LTCG claims with
`/p:WholeProgramOptimization=true` appended to the
[application-only rebuild command](#windows-incremental-build-failures), and
record compiler/linker versions and flags alongside timings. Reassess LTCG on
new VS 2026 Stable MSVC releases by comparing clean/incremental link times and
`-SkipBuild` full-suite XML reports.

### Windows Debug engine symbols

The SDK Debug library uses `/MTd` and `/O2` with assertions enabled. Omitting
compiler debug information keeps the archive small and avoids a compiler PDB
dependency at application link time. For local engine debugging, run the
following command from the repository root in a VS Developer PowerShell.

```powershell
MSBuild.exe WindowsDesktop/OpenSiv3D.slnx /m:4 /p:CL_MPCount=4 /p:Configuration=Debug /p:Platform=x64 /p:Siv3DEngineSymbols=true
```

This adds `/Zi` to the engine and isolates both projects' outputs under
`WindowsDesktop/Intermediate/EngineSymbols/`. Keep `siv3d/Siv3D_d.pdb` with
its matching library to avoid LNK4099. Debug the copied `Siv3D-Test(symbols).exe`
in Visual Studio with `WindowsDesktop/App/` as the working directory.
`run-tests.ps1 -Configuration Debug -SkipBuild` still runs the ordinary Debug
executable. Optimized code can hide locals. For a focused investigation,
temporarily use `/Od` on the affected file or `/Z7` to embed its symbols in
the object, then restore the file settings before building the SDK.

### Draw submission benchmark

[Test_Renderer2DDrawSubmission.cpp](../../Test/Test_Renderer2DDrawSubmission.cpp)
times CPU work inside public draw calls (vertex generation and command
registration, excluding `System::Update()`, replay, and presentation) with VSync
disabled and macOS interactive thread QoS:

```sh
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Renderer2D.draw_submission_cpu_benchmark'
```

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=Renderer2D.draw_submission_cpu_benchmark'
```

Reports wall `ns`/`p10`/`p90` and thread `cpu_ns` per draw across stable/alternating
state and custom VS/PS combinations. Compare alternating before/after Release
runs on an idle machine and inspect generated code when differences are close.

### Window UI tests

Tests that toggle fullscreen, maximize/minimize, move across monitors, or warp
the cursor carry `[.window-ui]` (with sub-tags `[.fullscreen]` and
`[.screen-coordinates]`) and are excluded from the default run. Keep test
bodies, restoration order, and 500 ms pauses intact when tagging.

```sh
./macOS/run-tests.sh '--test-case=[window-ui]'
./macOS/run-tests.sh '--test-case=~[window-ui]Scene*,~[window-ui]WindowSceneSync.*'
```

Repeat `~[window-ui]` before each comma-separated wildcard alternative so hidden
UI cases stay excluded; avoid bare `*` (which selects all hidden groups). Run
`ScreenCoordinates.Windows.initial_placement` alone in a fresh process to test
`SetPos()` on the initially hidden `HWND` before the first `System::Update()`
(see [window validation](../window/README.md#validation)).

### Validation evidence

Record host, backend, configuration, filter, report outcome, and skipped
conditions. For cross-host reports, include the tested commit and any local
changes that affected the build or tests. Distinguish synthetic/injected
input, native API calls, physical device input, and OS display/monitor hotplug
changes.

- For a returned ZIP, match the report's starting commit to the handoff and
  its tested revision to the changes being integrated. If the receiving host
  made fixes, verify that the returned bundle's tip descends from the starting
  commit and matches the revision tested after the fixes.
- When reusing a focused filter, check that new and renamed cases actually ran.
  Compare names and skips in the test report (Catch2 XML on Windows) or list
  the selected cases on macOS and check the run outcome. A passing total can
  hide an omitted test group.
- To verify [branch coverage within a case](#test-authoring), inspect its
  `TestCase` in the XML. Check nested `Section` paths, their occurrence counts
  and skips. Catch2 can emit the same parent once per child. Windows saves
  XML automatically. On macOS, append `--reporter console --reporter xml::out=PATH`
  to the runner arguments, replacing `PATH` with a fresh absolute file path.

### Inspecting D3D11 upload code generation

When changing CPU writes to mapped D3D11 buffers or textures, build Release x64
and inspect `Siv3D-Test.exe` alongside its matching PDB to confirm zero reads or
read-modify-write instructions against mapped write-combined memory:

```powershell
rg -n -- '->Map\(|D3D11_MAP_WRITE' Siv3D/src/Siv3D-Platform/WindowsDesktop
$exe = 'WindowsDesktop/Intermediate/Siv3D-Test/Release/Siv3D-Test.exe'
$out = 'WindowsDesktop/Intermediate/TestReports/d3d11-upload-' + (Get-Date -Format yyyyMMdd-HHmmss)
New-Item -ItemType Directory -Path $out | Out-Null
git rev-parse HEAD | Set-Content "$out/build.txt"
(Get-Item (Get-Command cl.exe).Source).VersionInfo.FileVersion | Add-Content "$out/build.txt"
$hash = (Get-FileHash $exe -Algorithm SHA256).Hash
if ($hash -ne (Get-FileHash 'WindowsDesktop/App/Siv3D-Test.exe').Hash) { throw 'Test executable differs from linked image.' }
$hash | Add-Content "$out/build.txt"
dumpbin /pdbpath:verbose $exe
$symbols = '^\?(commitBuffers@D3D11VertexBufferManager2D|flush@CRenderer2D_D3D11|_internal_update@ConstantBuffer_D3D11|fill(Region)?@D3D11Texture|FillWith(Color|Image)@s3d)|^(memcpy|memset)\w*:'
dumpbin /disasm:nobytes $exe | rg -A 1 $symbols | Tee-Object "$out/entries.txt"
```

Dump a symbol range from its first instruction hex address `$va`:

```powershell
$start = [Convert]::ToUInt64($va, 16)
dumpbin /disasm:nobytes ('/range:0x{0:X},0x{1:X}' -f $start, ($start + 0x7FF)) $exe | Tee-Object "$out/$va.asm"
```

| Upload path | Required Release trace (`Map` -> `Unmap`, `pData` + offsets/pitch) |
| --- | --- |
| `D3D11VertexBufferManager2D::commitBuffers` | Vertex/index `WRITE_DISCARD` and `WRITE_NO_OVERWRITE`: CPU arrays -> mapped buffer + write offset. |
| `ConstantBuffer_D3D11::_internal_update` | Caller data (`activeSize`) -> mapped constant buffer. |
| `StandardConstantBatch::bind` | [Standard constants](../renderer2d/README.md#standard-constants) -> prebound ranges or a 64 KiB page. Follow both `MapConstantPage` calls and check the 64, 80 and 64 B copies at 256 B strides. |
| `CustomConstantBatch::uploadPage` | [Custom constant snapshots](../renderer2d/README.md#custom-constant-buffers) -> mapped page + aligned byte offset. For an unnamed local function, follow the call after the 64 KiB capacity check in `CRenderer2D_D3D11::flush`. |
| `D3D11Texture::fill` / `fillRegion` (image) | `FillWithImage` contiguous copy and pitched row loop: input span -> mapped rows. |
| `D3D11Texture::fill` / `fillRegion` (color) | `FillWithColor` byte fill, repeated blocks, and tails: all color bytes from registers or CPU block (seeding mapped memory then reading it back, or `and dword ptr [dst], 0`, is a readback bug). |

In Windows x64 `memcpy`, `RCX` = dst, `RDX` = src, `R8` = size (`rep movs`:
`RDI` = dst, `RSI` = src). Re-measure affected paths per
[upload benchmarks](../renderer2d/README.md#measuring-cpu-writes-to-upload-buffers).

### Catch2

[catch_amalgamated.hpp](../../Test/ThirdParty/Catch2/catch_amalgamated.hpp) and
[catch_amalgamated.cpp](../../Test/ThirdParty/Catch2/catch_amalgamated.cpp) are
unmodified [Catch2 v3.16.1](https://github.com/catchorg/Catch2/releases/tag/v3.16.1)
(BSL-1.0), compiled with `CATCH_AMALGAMATED_CUSTOM_MAIN` (without engine PCH or
forced includes) and driven by `RunTest()`. Note: Catch2 3.16.0 had an
`_MSVC_VER` typo before `#pragma optimize("", on)` that left MSVC optimization
disabled after its benchmark header; account for this if comparing historical
3.16.0 timings.

[Siv3DTestFramework.hpp](../../Test/Siv3DTestFramework.hpp) defines `Test::Approx`
using `abs(a - b) < epsilon * (scale + max(abs(a), abs(b)))` (`scale = 1`,
`epsilon = 100 * FLT_EPSILON`), which is stricter and symmetric compared to
`Catch::Approx`. When updating Catch2, verify upstream SHA-256 digests, replace
both files together, update `ThirdParty.md`, validate `Test::*`,
`ImageDrawingTestHelper.*`, and `MetalFrameErrors.*` under `console` and `xml`
reporters (including failure, skip-only, and unmatched-filter runs), and run
[check_test_projects.py](../../tools/check_test_projects.py) (`--self-test`).

### Log assertions

Redirect `std::clog` inside RAII helpers that join worker threads and restore
the stream buffer **before** running Catch2 assertions (`CHECK`/`REQUIRE`),
because XML and other capturing reporters retarget streams during assertion
handling (see [Test_MetalFrameErrors.cpp](../../Test/Test_MetalFrameErrors.cpp)).
Do not run stream-redirecting tests concurrently. After changes to log capture,
verify both `console` and `xml` (`--reporter xml --out /tmp/out.xml`) before the
full suite.

### Isolated Image checks on macOS

Run [run-image-checks.sh](../../tools/testing/run-image-checks.sh) outside the sandbox:

```sh
./tools/testing/run-image-checks.sh [/tmp/out_dir] [arm64|x86_64]
```

Compiles `Image` sources, [Test_Image.cpp](../../Test/Test_Image.cpp),
[Test_ImageView.cpp](../../Test/Test_ImageView.cpp), and internal SIMD kernels
(`SivImage_SIMD.cpp` included directly; `x86_64` uses Rosetta with SSE4.2
baseline and function-scoped AVX2) with ASan, UBSan and Siv3D assertions enabled.
These checks run without starting the engine.
`SIV3D_IMAGE_ALLOCATION_TEST` interposes `posix_memalign` at link time to count
allocations and inject `ENOMEM` rollback checks.

### Clang warnings on macOS

Clean into a temporary `CONFIGURATION_BUILD_DIR` so tracked assets in
`macOS/App/` are untouched, then audit Debug and Release logs:

```sh
xcodebuild -quiet -project macOS/OpenSiv3D.xcodeproj -scheme Siv3D-Test \
    -configuration Release -destination "platform=macOS,arch=$(uname -m)" \
    CONFIGURATION_BUILD_DIR=/tmp/siv8-warning-clean CODE_SIGNING_ALLOWED=NO clean
CONFIGURATION=Release ./macOS/run-tests.sh > /tmp/siv8-warnings-release.log 2>&1
```

Embedded AGG headers under `Font/GlyphRenderer/agg/` are vendored. For
`-Wdangling` on `FunctionRef`, keep the callable object alive (never assign a
temporary lambda to a stored `FunctionRef`); for `-Wswitch`, handle sentinels
explicitly.

### MSVC warnings in tests

Audit clean Debug and Release `/W4` builds, tracing template instantiations to
distinguish engine vs. test narrowing:

- **C4244 / C4305**: Convert at the API boundary when arithmetic inputs are
  intended; otherwise match fixture types (`Optional<Int>{ Int{ -1 } }` avoids
  forwarding-constructor narrowing in stdlib headers).
- **C4389**: Compare file I/O counts in the API's signed count type while keeping
  negative-result checks.
- **C4702**: Remove unreachable `return` statements after Catch2 `FAIL`.
- **Engine warnings**: Rebuild the full solution in Debug and Release. Use
  `[[maybe_unused]]` for platform/template-conditional parameters and omit names
  only for permanently unused implementation parameters (keep names/warnings on
  planned unimplemented parameters). Never add unapproved runtime fallback
  branches just to silence uninitialized-variable diagnostics.

### Windows incremental build failures

Missing or incomplete Catch2 XML is a failure even if the process exits with 0.
Treat MSVC `C1001` as a likely toolchain ICE. Before rebuilding or editing
source, preserve `WindowsDesktop/Intermediate/TestReports/`, the build log, and
any Windows Application / WER crash event, and record the configuration,
toolset, LTCG setting, and last started test.

With no concurrent build or runner active, run a clean `Rebuild` from PowerShell 7
at the repository root:

```powershell
$siv3dVswhere = "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
$siv3dVs = & $siv3dVswhere -latest -products '*' -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if ($LASTEXITCODE -ne 0 -or -not $siv3dVs) { throw 'Visual Studio C++ tools were not found.' }
$siv3dMSBuild = Join-Path $siv3dVs 'MSBuild/Current/Bin/amd64/MSBuild.exe'
if (-not (Test-Path -LiteralPath $siv3dMSBuild -PathType Leaf)) {
    $siv3dMSBuild = Join-Path $siv3dVs 'MSBuild/Current/Bin/MSBuild.exe'
}
$siv3dWindowsDir = (Resolve-Path 'WindowsDesktop').Path + [IO.Path]::DirectorySeparatorChar
& $siv3dMSBuild (Join-Path $siv3dWindowsDir 'OpenSiv3D.slnx') /t:Rebuild /nologo /v:minimal /m:4 /p:CL_MPCount=4 /p:Configuration=Release /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw 'Clean rebuild failed.' }
./WindowsDesktop/run-tests.ps1 -Configuration Release -SkipBuild
```

If `Siv3D.lib` already matches the current sources, configuration, and toolset,
rebuild only the test application by replacing the `OpenSiv3D.slnx` call with:

```powershell
& $siv3dMSBuild (Join-Path $siv3dWindowsDir 'Siv3D-Test.vcxproj') /t:Rebuild /nologo /v:minimal /m:4 /p:CL_MPCount=4 /p:Configuration=Release /p:Platform=x64 /p:BuildProjectReferences=false "/p:SolutionDir=$siv3dWindowsDir"
```

- For **`C1001`**, preserve the compiler command line and any failing PCH before
  rebuilding. Use `/v:normal` to check the path to `cl.exe`. If it contains
  `HostX86/x64`, check that the x64-hosted tools are installed and that no
  build override selects x86. Confirm `HostX64/x64` on the clean rebuild.
- For an **MSBuild access violation**, check the path to MSBuild itself. If it
  fell back to the 32-bit executable, check the Visual Studio installation for
  `MSBuild/Current/Bin/amd64/MSBuild.exe`.

## Performance experiments

- [nanobench](third-party.md#nanobench) for CPU microbenchmarks and paired comparisons.
- [Renderer2D JoinStyle benchmark](renderer2d-join-benchmark.md): polygon
  buffering, triangulation, vertex conversion, and direct mesh emission.
- [Windows BinaryFileReader benchmark](binary-file-reader-benchmark.md): Win32
  reader vs. historical `ifstream` and buffer sizes (standalone executable).
- [TextFileReader benchmark](text-file-reader-benchmark.md): opt-in UTF-8
  whole-file, line, and JSON reading workloads.

### Decimal formatting

For [precision-based formatting](../../Siv3D/src/Siv3D/FloatFormatter/SivFloatFormatter.cpp),
preserve rounding of the original binary value. Scaling in floating point can
turn a value just below a decimal midpoint into an exact tie. Use the
[regression cases](../../Test/Test_FloatFormatter.cpp) and compare both
neighbors of odd multiples of `2^(-p-1)` at precision `p`. Plain floating-point
`to_chars` rounds exact ties to even.

When comparing implementations, time buffer conversion and the complete
`String` operation separately. Include mixed precisions and signed zeros among
ordinary coordinates. For MSVC x64, check the 4/5 and 18/19 digit boundaries
before changing the integer arithmetic. A wide multiply can inline while
general 128-bit division may call a helper.

### Morton coding

Compare [Morton](../../Siv3D/include/Siv3D/detail/Morton.ipp) against the
[bit-by-bit reference](../../Test/Test_Morton.cpp) before timing. The 3D
encoder interleaves three bytes at a time using one shared table. The last
group is partial, so check the highest bit of every axis separately. In
particular, bit 63 of a 3D code belongs to x. Older lookup-table decoders
could discard that bit even when the encoder had set it. Measure encoding
and decoding separately with nonconstant inputs.

### Levenshtein distance

The [UTF-32 implementation](../../Siv3D/src/Siv3D/String/Levenshtein.cpp)
trims equal ends before selecting the shorter input. Up to 64 remaining
code points fit in one bit vector. For larger inputs the longer string is
split into blocks. Only the change in distance at each row crosses the
block boundary, so a signed byte per row suffices. The final block can be
partial and only its valid bits contribute to the result.

Use the [matrix reference](../../Test/Test_Levenshtein.cpp) around block
boundaries. When measuring, vary the alphabet and shared prefix and suffix
lengths independently. Random UTF-32 data alone misses repeated characters
and the cost of small edits to otherwise identical strings.

### Comparing Perlin noise

For [PerlinNoise](../../Siv3D/include/Siv3D/detail/PerlinNoise.ipp), keep the
seed and serialized permutation identical across builds. Interpolating the two
Z planes first on a fixed slice changes rounding. Compare absolute errors before
quantization and count changed pixels separately after `Color::ToUint8()`.
For height maps, inspect a cross section or the slope around a known peak.
Conversion to 8-bit color already saturates, so identical pixels can hide a
flat summit. Compare raw noise separately when the output mapping changes.
Include a warped field such as [Smoke](../../Siv3D/src/Siv3D/ParticleImage/SivParticleImageFields.cpp),
where a sample changes the coordinates of later samples.

Run [the regression tests](../../Test/Test_PerlinNoise.cpp) with
`--test-case=PerlinNoise.*`. For timing, reuse the generator and output buffer,
include batch setup, and measure single points and whole grids separately.
Compare fine and coarse X steps (e.g. 1/64 and 1) at one and four octaves.
Adjacent points share less work as the step doubles at each octave. Check the
optimized inner loop for per-point calls if performance varies by build mode.
The fixed-slice coefficient table uses four scalar slots per entry to keep
paired loads aligned. This costs one extra scalar per entry (256 in total)
per floating-point type. When changing the layout, check several link layouts
as well as the instructions. A wide load crossing a page boundary can make
identical inner loops time differently.

#### Preserving peaks in the unit interval

`noise0_1` and `octaveMean0_1` map the final value using a fixed bound of
1.04. Clipping at ±1 would flatten real peaks. For example, with the default
permutation at `(12 + t, 187.5, 5.5)`, the raw value is
`1 + Fade(t) * (0.5 - t)` for `0 <= t <= 1`. The entire first half of that
cell would map to 1. A mean with nonnegative weights inherits the single-layer
bound. Negative weights can exceed it, so the final conversion also clamps.
`octaveSumClamped0_1` intentionally saturates the unnormalized sum at ±1.

Recheck the bound if the gradients or fade function change. For the current
gradients, each corner's absolute dot product is at most the sum of the two
largest absolute displacement components. Sort the distances to the nearest
grid planes as `0 <= a <= b <= c <= 0.5`. Along each axis the interpolation
weights select distance `t` or `1 - t` with far-side weight `F(t) = Fade(t)`.
The weighted distance `D(t) = t + (1 - 2t) F(t)` is at most 0.5.

Write `A = F(a)` and `B = F(b)`. The weighted minimum displacement is
`(1 - A)a + A(1 - B)b + AB D(c)`. Subtract it from `D(a) + D(b) + D(c)`
and use `D(c) <= 0.5` to bound the absolute noise by
`1 + A(0.5 - a) + (0.5 - b)(A(1 - B) - 1 + 2B)`.

To verify the whole domain, cover `a, b` with intervals of width 1/128
indexed by `0 <= i <= j < 64`. In each box use the right endpoints for
`A, B`, the left endpoints for `a, b`, and replace the last parenthesis by
its maximum with zero. This bounds each term from above by monotonicity.
The largest of these 2,080 rational bounds is below 1.039.

#### Checking analytic gradients

Differentiate the corner dot products and the interpolation weights. A blend
along one axis adds `(b - a) * Fade'(t)` to that component of the interpolated
gradient. For octave `i`, the chain rule contributes a factor of `2^i` on
each explicit coordinate. Normalize by the sum of amplitudes even when the
derivative weights grow. This explains why the finer ridges in the
[gradient example](../../Test/Manual/PerlinNoise.md) remain visible at
persistence 0.5. Fixed coordinates on implicit slices stay fixed.

Check each component against centered differences of the double-precision
value API at the same input coordinates. Vary the difference step independently
of the grid spacing and avoid straddling a clamp threshold. For timing, include
the center value and both offsets per axis. Also time reusing neighbors on a
regular grid with a one-sample border. This cheaper approximation depends on
the grid spacing and needs two extra slices to estimate the Z derivative.

## Checking application samples

Use the [app checker](../../app-dev/README.md#maincpp-の構文検査) for a standalone
source file or programs in Markdown. A syntax check does not launch the program,
link the engine, or cover the [host tests](#build-and-test).

- Use `--all-samples` for the [game and app catalog](../../app-dev/samples/README.md)
  and `--all-guides` for complete programs in `app-dev/guides/`. The latter skips
  prose and code fragments. Pass multiple batch options together to share PCH setup.
- In `Test/Manual/`, put each complete program in its own `cpp` or `c++`
  fence with a top-level `void Main()`. The batch check requires a program in
  each document and catches a missing entry point even in a second fence.
  For a platform dependency, add `macos` or `windows` after the language as in
  [the Trash check](../../Test/Manual/FileSystemRemoveContentsTrash.md).
  The other host reports the skipped program. Quoted includes can refer to
  files next to the Markdown source.
- Both hosts build a PCH from `Siv3D.hpp` alone. The test target's prefix
  header includes Catch2. Reuse depends on the checkout, public header
  contents, toolchain, SDK, architecture, compiler flags and include search
  order. Clang also checks its inputs. Checking header contents takes time
  even on a cache hit, so pass several files together to share that work.
- On Windows, MSVC creates the PCH with `/c /YcSiv3D.hpp` and a temporary
  object file. Checks use `/Zs` with `/YuSiv3D.hpp` and `/Fp` for reuse.
  MSVC skips directives before the precompiled include. For Markdown,
  restore the original file and line with `#line` immediately after that
  include, counting any leading blank lines. The Markdown directory is
  searched before `INCLUDE`. If a local name could hide a system header,
  the checker uses the plain path for that directory.
- If the cache is unavailable or the compiler rejects the PCH, the checker
  falls back to a plain check. MSVC source errors and `C1001` during PCH
  creation or use are failures and do not trigger a retry. Use `--no-pch`
  to reproduce a diagnostic independently.
- The default parallelism is capped at four. The checker removes extracted
  programs when it exits. It keeps the PCH in a checkout-specific
  `siv8-check-*` directory under the system temporary directory or
  `--cache-dir PATH`. Use `-v` to locate the cache. It can be removed
  between runs. On Windows the checker locks generation, publishes only
  completed files and removes obsolete entries after a successful build.
- After changing [check.py](../../app-dev/check.py), run
  [the regression checks](../../app-dev/test_check.py) with
  `python3 app-dev/test_check.py`, then
  `python3 app-dev/check.py --all-samples --all-guides --all-manual`.
  Use `python` on Windows. After changing PCH handling, compare the same
  batch with `--no-pch`. For timings, keep `-j` fixed and measure the first
  invocation with an empty cache separately from reuse.

### Running application samples

Follow the [app runner examples](../../app-dev/README.md#単独作例をビルドして実行)
in a graphical session. The [runner](../../app-dev/run.py) shares the checker's
compiler settings and Markdown handling. It compiles the caller without optimization
and links the Release engine for quick iteration. Use a dedicated Release target
for performance measurements.

The `Engine` line identifies a checkout-specific `siv8-run-*` cache separate
from test builds. It lives under `%LOCALAPPDATA%` on Windows (MSBuild can
miss dependencies in temporary directories) and in the system temporary
directory on macOS. Remove it between runs
to force a clean engine build. `--reuse-engine` requires a successful build with
a compatible marker and skips the build system's dependency checks. Omit it
after engine, dependency or toolchain changes.

- **Windows x64** uses the VS 2026 x64 developer environment. MSBuild targets
  only [Siv3D.vcxproj](../../WindowsDesktop/Siv3D.vcxproj). Keep the cached
  `siv3d/Siv3D.lib` first in the search path for
  [Libraries.hpp](../../Siv3D/include/Siv3D/Windows/Libraries.hpp).
  Reuse checks the compiler and public-header key, project contents, and
  library size and modification time. It cannot detect edits to engine sources
  or private headers. The runner retains the matching `/Yc` object with its own
  MSVC PCH for linking. It compiles [Resource.rc](../../WindowsDesktop/App/Resource.rc)
  for each app and embeds the [UTF-8 manifest](../../WindowsDesktop/codepage.manifest).
  The runner compiles and links the [Media Foundation writer](../../app-dev/record_windows.cpp)
  only for MP4 recording. The Windows SDK libraries come from `Libraries.hpp`.
  Keep both `engine/` (including D3D11 shaders) and `example/` beside the executable.
- **Apple Silicon** uses Xcode and Metal outside the sandbox. The runner shares
  the checker's Clang PCH. Xcode builds the `Siv3D` scheme into the cache.
  The runner uses the `Siv3D-Test` target's link order and Metal sources, rebuilds
  the shader library and links the AVFoundation writer only for MP4 recording.
  Keep `example/` beside the app bundle.
  If a sample times out before `Main()` and the main thread is waiting in
  AppKit's `promptToIgnorePersistentState`, append `-- -ApplePersistenceIgnoreState YES`
  to skip window restoration for that launch. If the sample already takes
  arguments after `--`, append the two extra arguments after them. They are
  visible to the sample, so check its argument handling first.

Use `--no-pch` to compile the sample independently. Compilation and link failures
return `1` with a summary and the build log path. Invalid arguments return `2`.
The runner passes through the app's exit status, including `System::Exit(code)`.
A timeout stops the launched process tree on Windows or process group on macOS
and returns `124`. A keyboard interrupt during launch returns `130`.
For [frame capture](../time/frame-capture.md), a zero exit also requires a matching
completion record and the requested media. Missing or inconsistent output returns `1`.
Delete the output directory once the app, logs and generated files are no longer needed.

After runner changes, run [the integration checks](../../app-dev/test_run.py)
from the repository root with `python app-dev/test_run.py -v` on Windows or
`python3 app-dev/test_run.py -v` on macOS. They briefly open windows and clean
up their output directories. Unexpected Windows exit statuses preserve logs
in the reported `siv8-run-failure-*` temporary directory.

## Test authoring

Keep tests focused on their feature; add a dedicated `Test/Test_<Feature>.cpp`
rather than forcing cases into an unrelated file. Store visual/interactive
programs under `Test/Manual/` as self-contained Markdown (description, steps,
expected results, complete sample code) rather than leaving temporary code in
`Main.cpp`.

Catch2 discovers sibling `SECTION`s as execution reaches their declarations.
Returning from the test inside an early section can silently omit later ones.
Set up each input in its section and branch on the expected outcome after
all siblings, as in the [MP3 reader tests](../../Test/Test_MP3Reader.cpp).

Keep renderer tests for pixels, state, and ordering usable across backends.
On Windows, use [GetD3D11Renderer](../../Test/D3D11TestHelper.hpp) to guard
only the native checks in a mixed test. Use `RequireD3D11Renderer()` before
changing state when the entire case needs the active D3D11 device. Tests
using only scripted objects can run independently of the active renderer.
For optional MSAA combinations, query the device independently of the
operation under test. Without a probe, exercise the positive case and
add a probe before exempting unsupported combinations. An empty texture
or a failed scene change alone cannot establish lack of support.

Run [`Clocks.frame_time`](../../Test/Test_Stopwatch.cpp) alone with
`--test-case=Clocks.frame_time`. It starts clocks before the first frame and
advances the engine through several fixed frame rates.

Run [`Profiler.main_to_first_update`](../../Test/Test_Profiler.cpp) alone with
`--test-case=Profiler.main_to_first_update`. It needs the first `System::Update()`
in a fresh process to verify the timing interval that starts at `Main()`.

Run the hidden [default audio output test](../audio/README.md#checking-the-default-output)
alone. Opening the engine's output changes the initial state for other tests.

Run the hidden [System exit tests](../../Test/Test_SystemExit.cpp) one at a
time in fresh processes. Each stops the engine permanently. Use the host's
focused runner with the exact test name, for example
`--test-case=Shutdown.explicit_exit_captures_final_frame`. Run the
[automation shutdown cases](../../Test/Test_AppAutomation.cpp) separately with
`--test-case=Shutdown.automation_captures_final_frame` and
`--test-case=Shutdown.automation_replays_user_actions` on each renderer. The ordinary
suite exercises termination trigger selection without stopping the engine.

## Test output and configuration

Prefer in-memory checks unless testing file I/O; restore any modified process
state; configure via explicit arguments rather than ambient environment
variables.

The [test runner](../../Test/Siv3DTest.cpp) restores the asset monitor's initial
state after each Catch2 test case. This keeps the repeated asset creation warning
(W100) active within a case and prevents unrelated tests from accumulating
30 consecutive frames of asset creation and release.

[RunTest](../../Test/Siv3DTest.cpp) requires the working directory to be
`macOS/App/` or `WindowsDesktop/App/` and clears `Test/output/` before and after
the session (run only one engine suite per checkout). Keep `Test/data/`
read-only and write temporary files exclusively under
`Test::OutputPath(U"feature/file.bin")`. Retained outputs belong in tools or
manual tests with documented locations (such as
[Array instrumentation](../array/testing.md#isolated-instrumentation-on-macos),
[Mesh3D preview](../mesh3d/preview.md), and
[FileSystemRemoveContentsTrash.md](../../Test/Manual/FileSystemRemoveContentsTrash.md)).

## Documentation checks

```sh
python3 tools/check_docs.py
python3 tools/check_docs.py --self-test  # When changing the checker
git diff --check
```

[check_docs.py](../../tools/check_docs.py) checks local file links in root
Markdown files, `app-dev/`, `docs/`, `tools/`, `Test/Manual/`, and `.agents/skills/`,
skipping dependencies installed in `node_modules/`.
Every Markdown file in `app-dev/`, `docs/`, and `tools/` must be reachable from
that area's own `README.md` without leaving the area. Check heading fragments,
paths in command examples, and executable permissions separately after moves.
