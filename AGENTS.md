# Repository instructions

## Choose the task

- **Game, demo, or app** — Start with the [app guide](app-dev/README.md), the [siv8-app skill](.agents/skills/siv8-app/SKILL.md), and the relevant public header. For a new standalone game, use a file such as `MyGame/Main.cpp`. For app-only work, leave the engine, platform projects, and their entry points unchanged. The full engine test suite is unnecessary.
  - [Check syntax](app-dev/README.md#maincpp-の構文検査) with `python3 app-dev/check.py <Main.cpp-or-manual.md>`.
  - [Build and run](app-dev/README.md#単独作例をビルドして実行) with `python3 app-dev/run.py <Main.cpp>` outside the sandbox on Apple Silicon. On Windows, run either command with `python` in a VS x64 developer shell.
- **Engine development** — Use the [engineering index](docs/README.md) and the task-specific rules below. The [siv8-context skill](.agents/skills/siv8-context/SKILL.md) covers architecture and implementation idioms. When a demo reveals a gap, distinguish the working caller code from any proposed engine change.

## Fresh clones and worktrees

Git ignores the Boost 1.90.0 headers, so fresh clones and worktrees lack them.
Before the first engine build on macOS or Windows, including tests and standalone
sample builds, check for `Dependencies/boost_1_90_0/boost/version.hpp`.
If it is missing, follow [Set up Boost](README.md#set-up-boost). Only the headers are required.

## Siv3D design priorities

Siv3D is used to create games and other interactive applications in C++. Preserve
its emphasis on expressing useful operations in a small amount of clear code,
with runtime performance suitable for repeated use in a real-time frame loop.

- Start API design with realistic caller code. Favor readable expressions, useful defaults, and operations that compose naturally with Siv3D's existing types. Before finalizing related APIs, compare working examples side by side for consistent names, argument order, and behavior. Include both one-off calls and reuse across frames where relevant.
- When a sample suggests a new API, compare it with a small helper built from existing operations. Add conveniences that meaningfully simplify common tasks across different uses. An editable example can be the complete solution.
- Make ease of use and efficiency work together. Consider the cost of the whole caller operation, including intermediate objects and repeated preparation. Simple drawing calls should have efficient direct paths where worthwhile, and repeated work should be able to reuse storage or prepared data.
- Judge drawing APIs by their visible results as well as their contracts and measured cost. Handle boundaries reached naturally during animation, such as zero size or short paths. Balance visual quality with bounded work and document practical limits.
- Prefer effect defaults that preserve the detail of the original drawing. Make any loss of detail in faster settings explicit.
- Keep API documentation useful for creating things: clear conditions and outcomes, concise explanations, and concrete examples. Let implementation and verification details live in development guides.

## Repository layout

Use this map to locate existing work and choose where new files belong.

| Location | Role |
|---|---|
| `Siv3D/include/Siv3D/` | Public headers and Doxygen, with inline definitions in `detail/*.ipp`. Search for a symbol here or [look up a feature](app-dev/README.md#api-の探し方) using the Japanese descriptions in [Siv3D.hpp](Siv3D/include/Siv3D.hpp). |
| `Siv3D/src/Siv3D/` | Shared engine implementations and internal helpers, organized by subsystem. |
| `Siv3D/src/Siv3D-Platform/` | Platform-specific implementations and backend integrations. |
| `macOS/`, `WindowsDesktop/` | Platform projects, build/test runners, application entry points, and app resources. |
| `Test/` | Automated tests and shared test support. `Test/data/` holds read-only fixtures; the runner manages `Test/output/`. |
| `Test/Manual/` | Self-contained Markdown programs for visual or interactive checks, with an English description, execution steps, expected results, and complete sample code. |
| [app-dev/](app-dev/README.md) | Task guides in `guides/`, [complete games and apps](app-dev/samples/README.md) in `samples/`, and tools for checking and running standalone programs. |
| [docs/](docs/README.md) | Engine design, implementation, and validation by subject. Unadopted designs belong in the subject's `proposals/`. |
| [tools/](tools/README.md) | Routine repository validators at the top level, specialized utilities in `testing/`, `benchmarks/`, or `preview/`. |
| `Siv3D/include/ThirdParty/`, `Siv3D/src/ThirdParty*/`, `Test/ThirdParty/` | Bundled external headers, sources, and dependency packages. |
| `Dependencies/` | Locally installed [Boost headers](README.md#set-up-boost). The bundled `Siv3D/src/ThirdParty/boost/` contains only a geometry extension. |
| Root `README.md`, `AGENTS.md`, `TODO.md` | Project introduction, contributor instructions, and unfinished work respectively. |

## Repository care

- Preserve the user's uncommitted changes; do not revert unrelated diffs.
- For ZIP handoffs between Windows and macOS in either direction, commit the relevant changes first. Give the full commit hash in the instructions as the starting point for the receiving side. Include a Git bundle if the recipient cannot fetch the commit from the remote.
- When handing off shared engine changes for verification, group related commits into one full run on the receiving host. Include any required checks and reserve further measurements for specific risks or failures. Before relying on the [results](docs/development/README.md#validation-evidence), check the tested revision, coverage of the intended changes, and the impact of later edits.
- Use and verify LF in every modified source file. Byte-exact fixtures are exempt: mark them binary in the nearest `.gitattributes`, do not normalize them, and verify their bytes.
- Prefer [Siv3D integer aliases](Siv3D/include/Siv3D/Types.hpp) such as `int32`, `uint32`, `int64`, and `uint64` in engine code, tests, documentation, and samples. Keep `size_t` and `ptrdiff_t` where appropriate, and retain native types when their exact identity matters to C++, an external API, or a test.
- In public classes, keep declarations and Doxygen in `.hpp`, ordinary inline bodies in the corresponding `.ipp` files. Keep non-public class implementations, internal helpers, and hidden friends in `.hpp`; keep `= default` / `= delete` on their declarations.
- Treat `Siv3D/src/ThirdParty/` as vendored. Edit it only when the task requires it; suppress third-party warnings through target- or file-scoped build settings.

## Design and public APIs

- Examine callers, callees, and responsibilities before adding local complexity. Prefer fixes at its source; propose broader refactoring when justified and split it into reviewable stages.
- Treat runtime performance as a real-time constraint. Inspect nearby patterns; avoid unnecessary allocations, copies, and repeated work. Reuse storage/state, and make value-returning conveniences wrap a canonical destination-writing implementation when both forms fit.
- Get the user's explicit approval before adding runtime overhead (branches or extra arithmetic) to a frequently called function to defend against infinities, NaNs, extreme values, or similarly exceptional inputs.
- For public API changes, update concise Doxygen contracts and add focused normal, boundary, and failure or round-trip tests as applicable. Share common contracts instead of duplicating them.
- When a common use has a non-obvious cost, add a short public-header `@remark` explaining when a concrete alternative saves work and what it trades off (e.g. drawing fewer pixels may require more CPU work or change edge quality). Verify both paths in the implementation. Keep shared advice in one place and hardware-specific timings in development guides.
- Treat pre-implementation API documentation as provisional. If a guarantee or permissive precondition requires unusually complex or costly code, ask the user whether to revise the contract instead of silently preserving it.
- Treat GPU upload destinations as write-only. Compute positions, UVs, colors, index offsets, and winding from source data or CPU locals; do not read back, use read/modify/write operations, or chain assignments through destination elements. Keep necessary buffer-growth copies inside backend storage management.
- Preserve the write-only cursors from [Vertex2DBufferPointer](Siv3D/src/Siv3D/Renderer2D/Vertex2DBufferPointer.hpp) throughout geometry helpers. Do not expose raw destination pointers or readable conversions to bypass them. Extend the compile-time rejection checks in [Test_Renderer2DUpload.cpp](Test/Test_Renderer2DUpload.cpp) when changing this boundary.

## Tests and test output

- Keep tests focused on their feature. Add a dedicated `Test/Test_<Feature>.cpp` for a new feature. Store visual or interactive checks in `Test/Manual/` as described above. Keep temporary tests out of platform `Main.cpp` files.
- Prefer in-memory validation unless file I/O is under test. Use `Test::OutputPath()` for files under `Test/output/`; keep `Test/data/` read-only. Let the runner own output setup and cleanup, and restore process state changed by a test. Retained artifacts belong in manual tests or tools with documented output locations.
- Configure tests through explicit arguments, not ambient environment variables. Limit environment-variable use to platform/tool requirements or environment-handling tests, scoped to the relevant process or restored afterward.

## Validation

- Determine the host OS first; never run another OS's build/test workflow. After shared-code changes, run the full host suite from the repository root: `./macOS/run-tests.sh` on macOS or `./WindowsDesktop/run-tests.ps1` on Windows. If no host workflow is documented, report unverified work rather than substituting another platform's workflow.
- For focused iteration, use `./macOS/run-tests.sh '--test-case=<pattern>'` or, on Windows, `./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=<pattern>'`. Preserve the `--test-only` early-exit block in `macOS/Main.cpp`; keep test-only logging and configuration in `Test/`.
- Run Xcode and Metal builds outside the sandbox. A sandboxed Metal Toolchain lookup failure does not establish that the toolchain is missing.
- When building [temporary checkouts or project copies on macOS](docs/development/README.md#temporary-macos-builds), keep a separate Xcode DerivedData directory for each copy within the experiment's working directory. Use `--derived-data-path` with `macOS/run-tests.sh` or `-derivedDataPath` with `xcodebuild`.
- For Windows build/test failures, preserve build logs and the reports from `WindowsDesktop/Intermediate/TestReports/` and follow the [diagnosis guide](docs/development/README.md#windows-incremental-build-failures) before retries or source attribution. Treat MSVC `C1001` as a likely toolchain issue; document reusable workarounds, not incident histories.
- For GPU upload-path changes, run `Renderer2DUpload.*` and affected geometry/image tests, then the full host suite. Compare Release performance in ordinary CPU memory and the actual backend's upload memory; a heap-array benchmark alone is insufficient. Follow the [upload guide](docs/renderer2d/README.md#measuring-cpu-writes-to-upload-buffers), including generated-code inspection when destination access is uncertain. Keep hardware timing thresholds out of correctness tests.
- When adding, removing, or renaming shared sources, public headers, or tests, update the Xcode project, Visual Studio project, and `.filters`; add public headers to `Siv3D/include/Siv3D.hpp` when appropriate. Validate changed projects with `./macOS/validate-projects.sh`; report any platform project the host cannot validate.
- Run `git diff --check` before finishing code or documentation changes. For documentation changes, also run `python3 tools/check_docs.py` and update affected links. Documentation-only changes do not require an engine rebuild; verify executable examples if changed.
- At feature completion, follow [docs/AGENTS.md](docs/AGENTS.md) to consolidate durable knowledge and remove superseded galleries, completed handoffs, obsolete proposals, and temporary artifacts within scope. Keep one canonical gallery per feature, separate manual programs only for distinct validation needs, and use Git history instead of archival copies.

## Task-specific rules

Read and follow the applicable sections before the listed work; unrelated sections need not be loaded.

| Work | Required guidance |
|---|---|
| Writing or revising public API documentation | [API documentation](docs/development/api-documentation.md) |
| Adding or changing tests or visual programs | [Test authoring](docs/development/README.md#test-authoring) and [output/configuration](docs/development/README.md#test-output-and-configuration) |
| Building or running tests | [Build and test](docs/development/README.md#build-and-test), using the host's section |
| Preparing or updating third-party static libraries for the Windows SDK | [Windows x64 static library defaults and verification](docs/development/third-party.md#windows-x64-static-libraries) and the library's own section in the same guide |
| Windows Release benchmarks or MSVC toolset updates | Keep `Siv3D-Test` at `/O2` with LTCG off for routine development. Follow [Windows Release test optimization](docs/development/README.md#windows-release-test-optimization) for benchmark comparisons and reassessment. |
| GPU upload paths in shared code or platform backends | [Upload rules and validation](docs/renderer2d/README.md#measuring-cpu-writes-to-upload-buffers) |
| Documentation, tool, or skill changes and feature completion | [Documentation ownership and cleanup](docs/AGENTS.md) |

Optimize this file for reliable work and low lookup cost, not minimum length. Keep frequent decisions, approval conditions, key paths, and routine commands here. Detailed guidance may move to subject guides with direct task-specific links; preserve the underlying knowledge and verify that it remains discoverable. Consolidate repetition without removing useful context or adding unnecessary navigation.
