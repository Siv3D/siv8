---
name: siv8-context
description: >-
  Plan, implement, refactor, or review the Siv3D v0.8 (siv8) engine, its public
  APIs, platform backends, tests, development tools, or engineering guides.
  Use siv8-app for games, demos, and utilities written against public APIs.
---

# Working on the siv8 engine

## Find the relevant layer

1. Start with a realistic caller. Go straight to the relevant [public header](../../../Siv3D/include/Siv3D/)
   or search that tree for a declaration, alias or distinctive member.
   For an unfamiliar feature, [look up its purpose](../../../app-dev/README.md#api-の探し方)
   or consult the subject guide. Follow aliases to the definition.
   When checking exposure through [Siv3D.hpp](../../../Siv3D/include/Siv3D.hpp),
   account for nested includes and platform guards. Check the relevant overload
   and its contract against callers, implementation and tests on the target
   platform. Flag discrepancies before changing behavior.
2. Follow the [repository rules](../../../AGENTS.md) and open only the relevant
   [subject guide](../../../docs/README.md). Check [unfinished work](../../../TODO.md)
   for pending decisions when planning. A proposal describes a possible design.
3. Trace the facade through `Siv<Sub>.cpp`. A subsystem interface in `<Sub>/I<Sub>.hpp`
   usually has a `Create()` factory selecting a shared or
   [platform implementation](../../../Siv3D/src/Siv3D-Platform/).
   [Siv3DEngine](../../../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp) owns the components.
   Keep member declarations, typed getters and explicit reverse release in sync.
   Check initialization dependencies separately and release the logger last.
   Internally, `SIV3D_ENGINE(Renderer2D)` retrieves its interface.
4. For renderer changes, inspect both D3D11 on Windows x64 and Metal on Apple
   Silicon. Trace [2D draws](../../../docs/renderer2d/README.md#development-boundaries)
   from shared drawing methods through state recording to backend replay.
   Review [Windows device requirements](../../../docs/renderer2d/README.md#windows-device-requirements)
   before adding a capability check or fallback. Keep [public behavior tests](../../../docs/development/README.md#test-authoring)
   independent of native resource checks.
5. Keep value operations such as geometry, image processing, and CPU mesh construction
   usable without engine startup. Keep shared interfaces portable for Linux,
   especially around GLFW, input, IME, and filesystem boundaries.
   Plan bottom-up, keeping Image and its views aligned, controller support behind
   shared interfaces, and text input and IME ready before dependent GUI widgets.

## Match the surrounding API

- Use `# pragma once`, the existing 64-slash member separators, Japanese Doxygen,
  and `[[nodiscard]]` on value constructors, factories, conversions, and pure queries.
- Prefer a concrete view such as `StringView` to a custom view-like template.
  An exact overload for the underlying type can resolve ambiguity when it converts
  to both a view and an owner.
- Keep separate `&` and `&&` overloads where needed. On Apple Clang 21, deducing
  `this` with `SIV3D_LIFETIMEBOUND` can produce false dangling warnings for returned
  values. Non-dependent requirements can cause hard errors during overload resolution.
- Favor return values. Use `Optional` or a nullable pointer for ordinary absence,
  `Result<T, E>` for actionable diagnostics, and `bool` for simple success.
  Reserve `throw Error` for cases where exceptions help the caller.
- Public geometry usually takes `double` coordinates. Convert once at the vertex
  storage boundary and specialize common draw paths to skip unused math.
  Review the [upload rules](../../../docs/renderer2d/README.md#measuring-cpu-writes-to-upload-buffers)
  before working on destination buffers.

## Validate at the right layer

Use the [host workflow](../../../docs/development/README.md#build-and-test).
Group related boundary cases, use `static_assert` for compile-time contracts,
and keep meaningful regression coverage when consolidating tests.
For [audio playback](../../../docs/audio/README.md#checking-playback-changes),
trace the request through the first affected mix frame. Check PCM and state
with controlled output. Use a real device for backend behavior and latency
measurements, keeping startup waits separate from underruns.
For text changes, trace [source ranges, graphemes and glyphs](../../../docs/renderer2d/text-line.md#原文の位置を保持する)
through wrapping, truncation and hit testing. Compare reflow with a fresh
layout at the same width, height and line limit. For [vertical paragraphs](../../../docs/renderer2d/text-line.md#縦書きの段落),
vary height to test wrapping and width to test how many columns fit.
Compare source ranges and glyph positions before [comparing pixels](../../../docs/renderer2d/text-rendering-baseline.md#縦書き段落の画面比較).
Use the [shaping checks and benchmarks](../../../docs/renderer2d/text-rendering-baseline.md#再現手順)
to separate initial construction from reuse.
For [2D effects](../../../docs/renderer2d/README.md#comparing-2d-effects),
compare source coverage and the final composite separately. Vary position
and effect parameters independently to isolate motion artifacts.
For [quantization and animated image I/O](../../../docs/image/README.md#減色とアニメーション画像の検証),
check unchanged regions across frames and compare composited output with
an independent decoder when changing frame handling.
Check [specialized tools](../../../tools/README.md) for isolated instrumentation,
fault injection, or benchmarks. Use the [app guide](../../../app-dev/README.md)
to check the caller experience after changing a public API.
