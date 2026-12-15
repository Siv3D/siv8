---
name: siv8-app
description: >-
  Write, port, debug, or review C++ games, interactive demos, visual effects,
  and utilities using the public APIs in this Siv3D v0.8 (siv8) checkout.
  Use for Main.cpp samples and v0.6 migrations. Use siv8-context for changes
  to the engine, its public contracts, or its test infrastructure.
---

# Building an app with siv8

1. Identify the requested interaction, visual result, or file output. Start with
   the relevant row in the [app guide](../../../app-dev/README.md). If the type
   is known, go straight to its [public header](../../../Siv3D/include/Siv3D/).
2. Check the active includes in [Siv3D.hpp](../../../Siv3D/include/Siv3D.hpp),
   the exact overloads, units, lifetimes, and a current usage example.
   Check the app guide's development caveats before relying on media support.
   When porting from v0.6, verify the behavior even if the old name still compiles.
   For benchmarks, timeouts, pause handling, or ports of `Stopwatch` and `Timer`,
   [choose the clock](../../../app-dev/guides/time.md#時計の選び方) first.
   Use `RealtimeStopwatch` to time work within one frame. Using `Stopwatch`
   here still compiles, but elapsed time stays at zero until the scene advances.
3. For a short sample, prefer one self-contained `Main.cpp` with `# include <Siv3D.hpp>`
   and `void Main()`. Prepare resources once. Update state once per simulation
   step and reuse the result across drawing passes. Check the
   [time guide](../../../app-dev/guides/time.md) for animation and the
   [physics guide](../../../app-dev/guides/physics2d.md) for fixed steps and contacts.
4. For standalone sources and [manual checks](../../../Test/Manual/), use
   [check.py](../../../app-dev/README.md#maincpp-の構文検査) with the source or
   Markdown path. It checks each program separately and reports original lines.
   Use the app's own target when available. For a standalone sample use
   [run.py](../../../app-dev/README.md#単独作例をビルドして実行) in a VS x64 developer
   shell on Windows or outside the sandbox on Apple Silicon.
   Check assets, controls, and output paths before launching trusted code.
   Use `--build-only` for link checks or `--timeout` to bound unattended runs.
   For visual checks, [capture selected frames](../../../app-dev/README.md#指定したコマを撮影して終了する)
   with `--fixed-fps 60 --capture 0,60` or use `--frames N` to stop after N frames.
   For [offline recording](../../../app-dev/README.md#動画または連番-png-を収録する), use
   `--record 15s --format png` for a sequence or `--record 15s` for silent MP4 on macOS.
   Inspect the requested media and `siv8-capture/result.json` before reporting success.
   Keep platform test entry points intact.
5. Report what was compiled, run, and seen. For interactive work check at least
   the requested action and its visible outcome when execution is available.
   Flag missing capabilities and describe any adaptations. If the task includes
   engine changes, switch to the [engine workflow](../siv8-context/SKILL.md) for that part.
