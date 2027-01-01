# Metal frame pacing benchmark

On Apple Silicon, run from the repository root outside the sandbox with Python 3.9+,
Xcode and the Metal toolchain. Build the **current Release** archives in this checkout
first. Rebuild after changing the engine or switching configurations. The benchmark
recompiles the cursor and renderer with measurement hooks and links them against
those archives. It leaves the platform app and ordinary engine builds unchanged.

```sh
CONFIGURATION=Release ./macOS/run-tests.sh
python3 tools/benchmarks/metal-frame-pacing/run.py --output /tmp/pacing --rounds 2 --hz 60
```

Use a new or empty output directory outside the checkout. Keep the screen unlocked
and the test window visible on one display. Specify `--hz` only for a known fixed
refresh rate. Omit it for ProMotion or other variable refresh rates.

Each mode starts in a fresh process. The default order is `baseline` (bypass the extra
presentation wait), `fixed2` (two pending drawables), `interval` (`LowLatency` without
work timings), `explicit` (`LowLatency` with work timings), and `default` (no startup
option, so `Smooth`). Even rounds reverse the order. All modes use the current
engine. To compare against an earlier release, build the same application at
that revision separately. Use `baseline` to isolate the effect of the
[presentation wait](../../../docs/renderer2d/frame-pacing.md#macos-の入力と-gpu-資源の寿命).

Use `--modes default explicit smooth --quick` to check startup with no selection and
both explicit settings. The `LowLatency` binary also sets the independent
`D3D11Driver` option, which has no effect on Metal. Short runs do not give
recovery enough time to settle. Use `--long-cooldown` to extend the
light phase after mixed load from 180 to 600 frames without changing the spacing
between the two heavy sections. Inspect the final `limit` before the next phase begins.

[Main.cpp](Main.cpp) draws a cursor marker and a moving circle. Each full run
takes about 23 seconds at 60 fps and covers light work, periodic and sustained
delays, recovery, overdraw, mixed load, and a VSync off/on cycle. The sleep durations
are requests. GPU costs vary with render resolution and clock speed. Compare runs on
the same display with the same window size.

- `frames.csv` pairs the cursor sample just before `glfwGetCursorPos` with the
  same drawable's presentation timestamp. Times ending in `_s` are host times in
  seconds. The remaining timing fields use milliseconds. `latency_ms` excludes
  physical input and panel response. `gpu_ms` covers the final command buffer.
  `limit` describes the input-side wait, while `vsync` describes submission.
  VSync changes after input sampling on the first frame of each switching phase.
  In-flight drawables may be dropped at that boundary.
- `summary.csv` groups visible latency and display gaps by mode, trial and
  phase. A zero presentation timestamp counts as unshown. Gaps span these frames
  but do not cross phase boundaries or hidden periods. The periodic delays start
  ten frames into the phase so the first long gap is counted. `nil` counts unavailable
  drawables. `missing` counts callbacks still pending after the drain frames.
  With `--hz`, `long_gaps` and `longest_streak` count intervals over 1.5 refresh
  periods and the longest consecutive run of such intervals.
- The runner removes its temporary app bundles. Delete the output directory when
  the CSVs, `build.log` and `run.log` are no longer needed.
