---
name: siv8-app
description: >-
  Write, port, debug, or review C++ games, interactive demos, visual effects,
  and utilities using the public APIs in this Siv3D v0.8 (siv8) checkout.
  Use for Main.cpp samples and v0.6 migrations. Use siv8-context for changes
  to the engine, its public contracts, or its test infrastructure.
---

# Building an app with siv8

1. Open a known [public header](../../../Siv3D/include/Siv3D/) directly.
   Otherwise search that tree for a declaration, alias or distinctive member.
   For example, from the repository root, run
   `rg -n -g '*.hpp' '^\s*(class|struct|enum class|using)\s+DefaultRNG\b' Siv3D/include/Siv3D`.
   If the name is unfamiliar or has changed, try a [task example](../../../app-dev/README.md#目的から選ぶ)
   or a Japanese keyword such as `軌跡` in [Siv3D.hpp](../../../Siv3D/include/Siv3D.hpp).
2. Follow aliases to the full definition. Read the matching overload and nearby
   Doxygen for units, lifetimes and failure behavior. Check a current example
   in the header or [manual programs](../../../Test/Manual/).
   If availability is unclear, check transitive includes, platform guards and
   [development caveats](../../../app-dev/README.md#開発版で迷いやすい点).
   A type may be included indirectly. Commented-out includes mark future plans.
   When porting from v0.6, verify the behavior even if the old name still compiles.
   For settings, save files, or stage editors, the [JSON guide](../../../app-dev/guides/json.md)
   shows how to read optional keys without inserting them, keep independent
   values, and use schema diagnostics to locate edits.
   For benchmarks, timeouts, pause handling, or ports of `Stopwatch` and `Timer`,
   [choose the clock](../../../app-dev/guides/time.md#時計の選び方) first.
   Use `RealtimeStopwatch` to time work within one frame. Using `Stopwatch`
   here still compiles, but elapsed time stays at zero until the scene advances.
   For [effects and music](../../../app-dev/guides/audio.md),
   decide whether each trigger adds a voice or controls one shared playhead.
   For [music-driven visuals](../../../app-dev/guides/audio.md#再生の準備と状態の確認),
   follow the track position even during fixed-step replays.
3. Keep personal projects in the user's chosen folder, such as `MyGame/`.
   Add only shared examples to `app-dev/samples/` and the
   [sample catalog](../../../app-dev/samples/README.md#作例を追加する).
   For a short sample, prefer one self-contained `Main.cpp` with `# include <Siv3D.hpp>`
   and `void Main()`. Prepare resources once. Update state once per simulation
   step and reuse the result across drawing passes. Check the
   [time guide](../../../app-dev/guides/time.md) for animation and the
   [physics guide](../../../app-dev/guides/physics2d.md) for fixed steps and contacts.
   If no aspect ratio is specified, consider 16:9 when it suits the game.
   This makes it easier to use gameplay footage directly in a widescreen trailer.
   For [editable contours](../../../app-dev/guides/paths.md#閉じた輪郭を塗りつぶす),
   split curves where features need to move independently. For a
   [deforming mesh](../../../app-dev/guides/paths.md#変形するメッシュの塗り方),
   decide which marks follow the shape and which stay in drawing coordinates.
   Check their alignment at rest and at the strongest bend.
   For [particle effects](../../../app-dev/guides/procedural-image.md#作例をゲームに組み込む),
   adapt one self-contained effect to the game's events and clock. Check the
   result at gameplay size over both light and dark backgrounds.
   For titles, dialogue, and HUDs, pick a scene from the
   [Latin and number examples](../../../app-dev/guides/game-fonts.md#書体を主役にした作例)
   or [Japanese examples](../../../app-dev/guides/japanese-game-fonts.md#書体を主役にした作例).
   Open its PNG and linked drawing function before adapting the typography.
   Try a display face for hits and scores, and M+ for mixed labels.
   Check digit widths, kanji coverage, fallback, and vertical punctuation
   with the game's own text at gameplay size. For unbundled faces,
   [fetch the selected weights](../../../tools/preview/game-fonts/README.md#外部素材の取得と検証)
   and ship their licenses with the font files.
   For [dialogue](../../../Test/Manual/RichTextLayout.md), keep a label for
   fixed text. For [text reveal and selection](../../../Test/Manual/TextSelection.md),
   lay out the whole message once to keep line breaks stable. Use the same
   origin and reveal endpoint for drawing and hit testing.
   For [vertical text](../../../docs/renderer2d/text-line.md#縦書きの段落),
   `font(ReadingDirection::TopToBottom, text).draw(area)` starts at the top right.
   Use `TextLayout` for vertical rich text. To keep its right edge fixed,
   recompute the top-left origin from the actual width after reflow.
   For [shadows and glows](../../../app-dev/guides/shadow-and-glow.md),
   choose between drawing each shape and recording a layer based on how
   overlaps should blend and whether the glow should retain source colors.
4. For standalone sources and [manual checks](../../../Test/Manual/), use
   [check.py](../../../app-dev/README.md#maincpp-の構文検査) with the source or
   Markdown path. It checks each program separately and reports original lines.
   Use `--all-samples` for catalog entries and `--all-guides` for complete programs
   in application guides. The batch options can be combined.
   Use the app's own target when available. For a standalone sample use
   [run.py](../../../app-dev/README.md#単独作例をビルドして実行) in a VS x64 developer
   shell on Windows or outside the sandbox on Apple Silicon.
   Check assets, controls, and output paths before launching trusted code.
   Use `--build-only` for link checks or `--timeout` to bound unattended runs.
   For visual checks, [capture selected frames](../../../app-dev/README.md#指定したコマを撮影して終了する)
   with `--fixed-fps 60 --capture 0,60` or use `--frames N` to stop after N frames.
   For [offline recording](../../../app-dev/README.md#動画または連番-png-を収録する), use
   `--record 15s` for silent MP4 or `--record 15s --format png` for a PNG sequence.
   Inspect the requested media and `siv8-capture/result.json` before reporting success.
   For [animated image export or conversion](../../../app-dev/guides/time.md#アニメーション画像の保存と変換),
   choose the writer by transparency and timing needs. Read back the animation
   to check frame count and duration. Loading an `Image` shows only the first frame.
   Keep platform test entry points intact.
5. Report what was compiled, run, and seen. For interactive work check at least
   the requested action and its visible outcome when execution is available.
   Flag missing capabilities and describe any adaptations. If the task includes
   engine changes, switch to the [engine workflow](../siv8-context/SKILL.md) for that part.
