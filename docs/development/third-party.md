# Vendored third-party maintenance

This note records non-obvious local patches, build macros, license nuances, and
update hazards for bundled dependencies other than [GLFW](glfw.md) and
[Catch2](README.md#catch2). Release versions are tracked in
[ThirdParty.md](../../ThirdParty.md) and runtime attributions in
[LicenseList.hpp](../../Siv3D/src/Siv3D/LicenseManager/LicenseList.hpp).

## Common update checklist

1. Diff the existing bundled files against the exact upstream release recorded
   in `ThirdParty.md` before replacing anything so local patches are preserved.
2. Normalize line endings to LF and strip newly introduced trailing whitespace
   (`git diff --check`).
3. Update the version in `ThirdParty.md` as plain text. Link the library name
   to its upstream project. Add a link in the Version column only when
   readers need important context, such as local fixes that change behavior.
   In that case, link the descriptive note. Keep any release and build links
   needed for maintenance in this guide.
4. Verify `LicenseList.hpp` against the bundled headers and upstream license
   files. For generated tables, trace the input data to its source and check
   for separate notices. Consider redistribution in both the SDK and the
   applications linked against it. Use the years in the copyright notices.
   For `BSD_3_LICENSE`, pass the exact name after “Neither the name of”
   in clause 3. Use the original text
   if any other wording differs, including the disclaimer (as in
   [libjpeg-turbo](../../Siv3D/lib/Windows/libjpeg-turbo/LICENSE.md) and
   [Zstandard](../../Siv3D/src/ThirdParty/zstd/LICENSE)).
5. If added, removed, or renamed files affect engine targets, update both
   platform projects and `.filters` (`./macOS/validate-projects.sh`).
6. Rebuild the engine and test targets together—upstream libraries generally do
   not guarantee ABI compatibility across releases—and run the library's focused
   filter followed by the [host test suite](README.md#build-and-test).

## Windows x64 static libraries

Use these defaults for [prebuilt libraries](../../Siv3D/lib/Windows/) shipped
with the Siv3D SDK for Windows. Follow the library-specific instructions below
for exceptions. Verify the official release version and archive SHA-256 before
extraction. Prepare both configurations outside the checkout, normally under
`../Lib8/<name>-<version>/` relative to the repository root. Use a Visual
Studio 2026 x64 developer shell with the x64-hosted v145 toolset.

| Configuration | MSVC options in order | Assertions | MSVC STL `_ITERATOR_DEBUG_LEVEL` | Default output |
|---|---|---|---:|---|
| Release | `/MT /O2 /Ob2 /DNDEBUG` | Off | 0 | `name.lib` |
| Debug | `/MTd /O2 /Ob0` | On (`_DEBUG`, no `NDEBUG`) | 2 | `name_d.lib` |

Keep Debug optimized for interactive use. Match the engine's CRT and C++ ABI
in each configuration. Preserve existing names in [Libraries.hpp](../../Siv3D/include/Siv3D/Windows/Libraries.hpp),
including the `d` suffix for zlib and OpenCV.

- Omit `/RTC*`, `/Zi`, `/ZI` and `/Z7` in both configurations. Ship compact
  archives without embedded debug information or a compiler PDB dependency.
  Keep `/GL` and LTCG off to limit application link time and retain
  [MSVC toolset compatibility](README.md#windows-release-test-optimization).
- With CMake, select the static target and set `CMAKE_MSVC_RUNTIME_LIBRARY` to
  `MultiThreaded$<$<CONFIG:Debug>:Debug>`. Clear `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT`
  and `CMAKE_MSVC_RUNTIME_CHECKS` where supported. Check the actual C and C++
  compiler commands in the build log for upstream overrides.
- Preserve required features, runtime performance and the SDK's CPU baseline.
  Use matching bundled dependencies and avoid new DLL requirements. Exclude
  unused features, tools, examples and test code from the shipped libraries.

### Verification and size

1. Check each archive member with `dumpbin /headers` (x64), `/directives`
   (Release `LIBCMT`, Debug `LIBCMTD`) and `/symbols` (external references).
   Verify that the build produced no compiler PDB. Link and run a
   minimal caller in **both** configurations using the matching headers and
   dependencies. Exercise a required API and check the executable with
   `dumpbin /dependents` for unexpected DLLs.
2. Where practical, compare old and new archive sizes, compressed SDK and Git
   pack sizes, and the same application's executable size, clean build time
   and relink time. Hold the toolset, configuration and build parallelism fixed.
   Investigate large increases. Prefer upstream's build layout. If a unity
   build saves substantial space, check for duplicate definitions and measure
   how combining object files affects executable size and link time.
3. Keep the build script, source and output SHA-256 hashes, effective options,
   logs, results and reasons for deviations in the external build directory.
   When integrating the verified pair, follow the [common update checklist](#common-update-checklist).

## Basis Universal (bc7f)

- **Source**: [bc7f.cpp](../../Siv3D/src/ThirdParty/bc7f/bc7f.cpp) records the upstream revision
  and contains the scalar RGB/RGBA partial-analytical encoders from `transcoder/basisu_transcoder.cpp`.
  Keep the [LICENSE](../../Siv3D/src/ThirdParty/bc7f/LICENSE) and [NOTICE](../../Siv3D/src/ThirdParty/bc7f/NOTICE).
- **Updates**: Preserve unaligned buffer support and upstream's mode 5 solid-color tie order
  (first exact low/high endpoint pair at weight 21). Compare 16-byte blocks with the pinned encoder
  on solid, opaque and mixed-alpha inputs, including small mips.
- **Performance and quality**: [BC7 preset comparison](../image/README.md#bc7-圧縮).

## Boost

Use the [official headers](../../README.md#set-up-boost) unchanged. The Windows
engine defines `BOOST_PROCESS_USE_STD_FS` for both configurations so that
Boost.Process v1 uses `std::filesystem` for executable lookup. Keep this
setting consistent across translation units. Neither platform links Boost.Filesystem.

Siv3D carries [dissolve.hpp](../../Siv3D/src/ThirdParty/boost/geometry/extensions/algorithms/dissolve.hpp)
separately. It uses Boost.Geometry's internal overlay traversal to repair
self-intersecting rings. Review that traversal on upgrades and check the
resulting components and holes. Exercise [closed line buffers](../geometry2d/README.md#closed-linestring-buffers)
and crossed frame joins with the standard library's Debug checks enabled.

Use parentheses for `Array<boost::polygon::point_data<int32>> contour(Arg::reserve = n)`
in [LineStringBuffer.cpp](../../Siv3D/src/Siv3D/Polygon/LineStringBuffer.cpp).
On MSVC, Boost.Polygon's implicit converting constructor makes the initializer-list
overload viable with braces, so the compiler tries to convert the reserve tag to a point.

## Box2D

- Import `LICENSE` and the files in `BOX2D_SOURCE_FILES` and `BOX2D_API_FILES`
  from the release's [src/CMakeLists.txt](https://github.com/erincatto/box2d/blob/v3.2.0/src/CMakeLists.txt)
  into [box2d](../../Siv3D/src/ThirdParty/box2d). Rename `src/shape.c` to
  `src/b2_shape.c` to avoid an object name collision with msdfgen's `Shape.cpp`
  on case-insensitive filesystems.
- Keep Box2D's include path private to its C17 sources and the Physics2D
  implementation. Match precision and assert settings across that boundary.
  The library uses single precision. The C sources and C++ callers share the
  [target's assertion settings](README.md#application-and-library-configurations).
  A mismatch can leave calls to `b2InternalAssert` unresolved.
- Keep the initial value of `b2_lengthUnitsPerMeter` at `100.0f` in the bundled
  [core.c](../../Siv3D/src/ThirdParty/box2d/src/core.c). Box2D's length scale
  is process-wide. Hull and chain preparation can read it before any world or
  engine exists, including during static initialization. Setting it when the
  first world is created would leave those shapes with different tolerances.
  Leave the setting alone at runtime. The [public units](../../app-dev/guides/physics2d-v06.md#単位と換算)
  use centimeters, with density in kg/m² converted at the shape boundary.
- Preserve the local [per-surface restitution threshold](../physics2d/performance.md#部品ごとの反発閾値)
  when updating Box2D. The material callback lacks the contact point velocities.
  Keep the public Box2D material and its 64-bit ID intact. Initialize the private
  shape field on every allocation, including reuse, and account for the field in
  the snapshot layout hash even when it fits in padding. Refresh the contact flag
  with the material after edits. Both wide and overflow solvers must test each
  point independently and preserve the raw approach speed for Hit events.
  Snapshots retain the field, but Box2D's API recording cannot replay writes
  made through the private Siv3D setter. Account for this before exposing replay.
  Check [surface tests](../../Test/Test_Physics2DSurface.cpp) with each solver.
- In [timer.c](../../Siv3D/src/ThirdParty/box2d/src/timer.c), the Windows
  worker resolves `SetThreadDescription` once at startup. This local patch
  removes the unsynchronized shared lookup cache in 3.2.0. Also initialize
  Box2D's timer before the first world starts workers on Windows and macOS
  to avoid a race in the lazy initialization of `s_invFrequency`.
- The 3.2.0 sources include only these upstream backports. Check for equivalent
  fixes before carrying them to another release.
  - [#1137](https://github.com/erincatto/box2d/pull/1137) in `motor_joint.c`,
    `distance_joint.c` and `solver_set.c`. Clear unused impulses before warm
    starting and verify the move event still belongs to the body going to sleep.
  - [#1139](https://github.com/erincatto/box2d/pull/1139) in `revolute_joint.c`,
    only the `b2GetRevoluteJointTorque` calculation. Include the spring impulse
    without changing the joint definition or solver. This does not fix
    [threshold events](../physics2d/box2d-behavior.md#反力と破断判定).
- The [prismatic reaction force](../../Siv3D/src/ThirdParty/box2d/src/prismatic_joint.c)
  has a local one-line fix. Include `springImpulse` in the axial sum, matching
  the joint's warm start. Drop the patch once the upstream getter does so.
  The threshold calculation is independent of this getter.
- When a dynamic body locks the last free rotation of a joint, the Siv3D
  [bridge](../../Siv3D/src/Siv3D/Physics2D/P2Box2D.c) clears cached angular
  impulses. On upgrades, check the joint edge encoding, zero inertia for fixed
  bodies and the angular fields, especially `prismaticJoint.impulse.y`.
  Compare [Box2D alone](../physics2d/box2d-behavior.md#反力と破断判定)
  with the [axis](../../Test/Test_Physics2DAxisJoint.cpp) and
  [motor](../../Test/Test_Physics2DMotorJoint.cpp) tests.
- [P2Box2D.c](../../Siv3D/src/Siv3D/Physics2D/P2Box2D.c) is the only engine
  translation unit that includes private Box2D headers. Match its C flags to
  the vendored sources. On upgrades, verify unfiltered dynamic tree traversal
  for positive groups with zero masks and review contact transfer on waking
  and the `b2_simRelativeTransformValid` cache flag. For contact partner queries,
  check that the touching flag and the correspondence between contact edges
  and shape A/B still agree with `b2Body_GetContactData`. For [ground queries](../../Test/Test_Physics2DGround.cpp),
  check the primary shape order in [`b2_contactRegistry`](../../Siv3D/src/ThirdParty/box2d/src/contact.c)
  and confirm that the local manifold still uses frame A and surface midpoints. For world queries,
  verify that each touching contact has one island link with both body IDs
  and that the awake and disabled contact simulation arrays together hold
  exactly the non-touching contacts outside a step. For [sensor queries](../../Test/Test_Physics2DSensor.cpp),
  verify that `overlaps2` still holds the latest visitors, sorted and deduplicated
  by shape index. Check generation as well as index for visitors destroyed or
  replaced between steps. Rerun the sensor tests along with
  [teleport](../../Test/Test_Physics2DTeleport.cpp) and
  [surface](../../Test/Test_Physics2DSurface.cpp) tests as well as
  [contact queries](../../Test/Test_Physics2DContact.cpp) and
  [world contact pairs](../../Test/Test_Physics2DContactPairs.cpp) before relying
  on those internals. Prefer public operations when equivalent ones become available.
- Keep `-ffp-contract=off` for Clang and `/fp:precise` for MSVC. On MSVC x64,
  compile only `contact_solver_w8.c` with `/arch:AVX2`. The same binary must run
  on SSE2-only x64. Xcode excludes this empty translation unit on arm64 only.
  Preserve the [dispatch checks](../physics2d/performance.md#x64-の配布条件)
  when upgrading and validate on a host without AVX2.

## cgif

Copy `inc/cgif.h`, `inc/cgif_raw.h`, `src/cgif_raw.c` and `LICENSE` from the
[release](https://github.com/dloebl/cgif/tree/v0.5.3) into
[`ThirdParty/cgif`](../../Siv3D/src/ThirdParty/cgif/). Compile only the raw C
encoder. It consumes indexed pixels synchronously, avoiding the high-level
frame queue's extra copy. Its internal API can change on upgrades.

Keep the local allocation checks in [`LZW_GenerateStream`](../../Siv3D/src/ThirdParty/cgif/cgif_raw.c)
until upstream handles failures for the state, dictionary, codes and packed
bytes. All partial allocations must be released before returning `CGIF_EALLOC`.
The upper bound for the number of codes, including dictionary resets, is
`pixels + 2 + pixels / (4096 - 256 - 2)`. At 16,384 × 16,384, multiplying this
by 12 still fits the encoder's 32-bit intermediate. Recheck the bound if the
image limits change.

## Expat

- Copy `COPYING` and the required files from the release's `lib/` directory into
  [expat](../../Siv3D/src/ThirdParty/expat). Preserve the private
  [expat_config.h](../../Siv3D/src/ThirdParty/expat/expat_config.h). The release
  archive's generated header reflects the machine used to package it.
- Check the [upstream source list](https://github.com/libexpat/libexpat/blob/R_2_11_0/expat/CMakeLists.txt#L411-L468)
  when updating. Compile `xcs.c`, `xmlparse.c`, `xmlrole.c` and `xmltok.c` as C17.
  `xmltok.c` includes `xmltok_impl.c` and `xmltok_ns.c` directly. Add one entropy
  source per platform, `random_arc4random_buf.c` on macOS, `random_rand_s.c` on
  Windows and `random_getrandom.c` on Linux with `getrandom` support. Match
  upstream's `-fno-strict-aliasing` on Clang and GCC. On Windows, define
  `XML_STATIC` for both Expat and its caller. Recheck the file-local C4703
  suppression in [Siv3D.vcxproj](../../WindowsDesktop/Siv3D.vcxproj) on updates.
  In `processEntity` all callers pass one of the three handled enum values,
  but the default arm's `assert(0)` can appear to fall through to MSVC.
- Keep UTF-8 callbacks, `XML_GE=1` for Expat's allocation tracking and
  `XML_DTD` undefined. Disabling parameter entities still allows a DOCTYPE.
  [XMLParser.cpp](../../Siv3D/src/Siv3D/XML/XMLParser.cpp) rejects it before
  Expat processes the subset. Verify this with [Test_XML.cpp](../../Test/Test_XML.cpp)
  when changing parser settings.

## fast_float

- **Location & callers**: Unmodified single-header distribution at
  [fast_float.h](../../Siv3D/src/ThirdParty/fast_float/fast_float.h), used by
  [SivParseFloat.cpp](../../Siv3D/src/Siv3D/ParseFloat/SivParseFloat.cpp),
  [SivBigFloat.cpp](../../Siv3D/src/Siv3D/BigFloat/SivBigFloat.cpp) and
  [SivXML.cpp](../../Siv3D/src/Siv3D/XML/SivXML.cpp).
- **Verification**: Compare the release asset against
  `python3 script/amalgamate.py > fast_float.h` from an upstream tag checkout
  (retains all three upstream license notices; `LicenseList.hpp` uses MIT).
- Keep the **rounding-mode check** enabled by omitting
  `fast_float::performance_hints::assume_round_to_nearest`. Siv3D callers may
  change the rounding mode, and parsing must still round to nearest with ties
  to even.
- **Focused tests**: `--test-case=ParseFloat*,BigFloat*,XML.scalarConversions`
  ([Test_ParseFloat.cpp](../../Test/Test_ParseFloat.cpp) tests all four standard
  rounding modes and restores the FP environment).

## fmt

- **Location**: Subset of headers in
  [include/ThirdParty/fmt](../../Siv3D/include/ThirdParty/fmt) plus compiled
  [format.cc](../../Siv3D/src/ThirdParty/fmt/format.cc) and relocated
  [format-inl.h](../../Siv3D/src/ThirdParty/fmt/format-inl.h) (mapped from
  upstream `src/format.cc` and `include/fmt/`; optional headers such as
  `compile.h` and `std.h` are omitted).
- **Local patch**: Preserve `#include <ThirdParty/fmt/format.h>` in
  `format-inl.h` in place of upstream `#include "format.h"`.
- **Focused tests**: `--test-case=FmtExtension*,*Formatter`
  ([Test_FmtExtension.cpp](../../Test/Test_FmtExtension.cpp) includes the
  `size_t`-overflow `std::bad_alloc` buffer-preservation regression).

## FreeType

Use the [release tarball](https://freetype.org/download.html) for the version in
[ThirdParty.md](../../ThirdParty.md). For 2.15.0 the SHA-256 of
`freetype-2.15.0.tar.xz` is
`93cd47eb719c325107f2d3cf087d06299e944c3b48a40b55537302304dea1dd5`.
Copy the upstream `include/freetype/` and `include/ft2build.h` to
[the shared headers](../../Siv3D/src/ThirdParty-prebuilt/freetype). Omit
`include/dlg/` and keep the platform-specific generated configuration in the
build tree. Check the attribution year against the release and the license
text against `docs/FTL.TXT`.

For the arm64 archive, set `src` to the extracted source and `build` to a fresh
build directory outside the repository. Run from the repository root with
Xcode, CMake and Ninja. Keep the existing minimum OS version of the archive.
FreeType uses the project's zlib. HarfBuzz calls FreeType through hb-ft,
so keep the reverse dependency disabled.

```sh
cmake -S "$src" -B "$build" -G Ninja -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=13.3 -DBUILD_SHARED_LIBS=OFF \
  -DFT_REQUIRE_ZLIB=ON -DZLIB_INCLUDE_DIR="$PWD/Siv3D/src/ThirdParty-prebuilt/zlib" \
  -DZLIB_LIBRARY="$PWD/Siv3D/lib/macOS/zlib/libz.a" \
  -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_HVF=ON
ZERO_AR_DATE=1 cmake --build "$build" --target freetype
```

Compare the archive members and external references with `ar -t` and `nm`
before replacing [libfreetype.a](../../Siv3D/lib/macOS/freetype/libfreetype.a).
Use the [Windows x64 defaults](#windows-x64-static-libraries) with the bundled
libpng for embedded glyphs and FreeType's internal gzip implementation.
Check both archive configurations and the [hb-ft link probes](#harfbuzz)
when rebuilding HarfBuzz.

Run `TextShaping.library_versions`, `FontGlyph.embedded_bitmaps` and
`FontGlyph.bitmap_only` on both platforms and repeat the
[shaping and rendering checks](../renderer2d/text-rendering-baseline.md#再現手順).
FreeType 2.14 and later can load bitmap-only TrueType glyphs even with
`FT_LOAD_NO_BITMAP`. An empty outline must preserve the advance and have
zero dimensions. The [bitmap-only fixture](../../Test/data/font/bitmap-only.ttf)
was made from [strikes.ttf](../../Test/data/font/strikes.ttf) with fontTools
`TTFont`, removing `glyf` and `loca` with timestamp and bounds recalculation
disabled.

## HarfBuzz

Update the [shared headers](../../Siv3D/src/ThirdParty-prebuilt/harfbuzz/),
[macOS archives](../../Siv3D/lib/macOS/harfbuzz/) and [Windows libraries](../../Siv3D/lib/Windows/harfbuzz/)
together. Use the installed headers, including the generated `hb-features.h`.
Build static `harfbuzz` and `harfbuzz-raster` from the same source, with the
bundled FreeType and zlib. The [15.2.0 distribution](https://github.com/harfbuzz/harfbuzz/releases/download/15.2.0/harfbuzz-15.2.0.tar.xz)
has SHA-256 `e2ec49090744383cdbe7df808c1cedaafba06a97be8dc4211fe546ba585f12cb`.

Use a fresh CMake build with `BUILD_SHARED_LIBS=OFF`, `HB_HAVE_FREETYPE=ON`,
`HB_BUILD_RASTER=ON` and `CMAKE_DISABLE_FIND_PACKAGE_PNG=ON`. Disable
`HB_BUILD_{SUBSET,GPU,VECTOR,UTILS}`. Point both `FREETYPE_INCLUDE_DIR_ft2build`
and `FREETYPE_INCLUDE_DIR_freetype2` at the vendored FreeType include root.

- **macOS arm64** uses Release with deployment target 13.4. Disable
  `HB_HAVE_CORETEXT`, set `FREETYPE_LIBRARY_RELEASE` to the FreeType archive
  and set `CMAKE_REQUIRED_LIBRARIES` to the bundled `libz.a`.
- **Windows x64** uses the [common defaults](#windows-x64-static-libraries).
  Set `CMAKE_DEBUG_POSTFIX=_d` for both targets. Keep CMake's separate
  translation units. Point `FREETYPE_LIBRARY_RELEASE`
  and `FREETYPE_LIBRARY_DEBUG` at `freetype.lib` and `freetype_d.lib`.
  Set `CMAKE_TRY_COMPILE_CONFIGURATION=Release` and supply the bundled
  `libpng16.lib` and `zlib.lib` in `CMAKE_REQUIRED_LIBRARIES`. FreeType's link
  probes need these even with PNG decoding disabled in HarfBuzz.

Check that `hb-features.h` enables only `HB_HAS_FREETYPE` and `HB_HAS_RASTER`.
Check that CMake detects `FT_Get_Transform`,
`FT_Done_MM_Var` and both `FT_Get_Var_Blend_Coordinates` and
`FT_Set_Var_Blend_Coordinates` before installing. Missing transitive
dependencies during these probes can silently disable variable font support.

Keep [FreeType](#freetype), font files, language and load flags fixed
when comparing releases. The [reference tests](../renderer2d/text-rendering-baseline.md#再現手順)
use the linked hb-ft, so the reference and engine can change together. Compare
old and new glyph IDs, source ranges, advances, offsets and break flags as well.
Check wrap points and caret positions where a ligature just fits. If HarfBuzz
updates its Unicode data, check newly assigned characters against siv8's
[separately generated boundary tables](../renderer2d/text-boundaries.md#unicode-データの更新).

Alternate Release builds when comparing [long text](../renderer2d/text-rendering-baseline.md#短い区間の一括形成).
Measure initial shaping separately from drawing a retained label. [FontFace](../../Siv3D/src/Siv3D/Font/FontFace.cpp)
relies on hb-ft to cache vertical advances and origins. Compare [repeated and
distinct glyphs](../renderer2d/text-rendering-baseline.md#harfbuzz-1520-への更新)
and check origins with embedded bitmaps enabled and disabled. [HarfBuzz 15.2.0](https://github.com/harfbuzz/harfbuzz/releases/tag/15.2.0)
fixed a vertical origin regression in 15.1.0 for off-center bearings.

## JSON for Modern C++

In C++17 and later, the bundled [json.hpp](../../Siv3D/include/ThirdParty/nlohmann/json.hpp)
checks floating-point values before converting them to integers in `ordered_json`.
Keep both numeric conversion paths covered when updating the library. Array
elements and engine serializers can call the library's `get` or `get_to`
directly, bypassing the Siv3D wrapper.

Check the truncated value against an exclusive upper bound of 2 raised to the
number of value bits. Converting the largest 64-bit integer to `double` can
round it up to that bound. Run [JSON.floatToInteger](../../Test/Test_JSON.cpp)
and the [serialization tests](../../Test/Test_JSONSerialization.cpp) after updates.

## jsoncons

- **Import** the [upstream release](https://github.com/danielaparker/jsoncons/releases/tag/v1.10.0)
  under [src/ThirdParty/jsoncons](../../Siv3D/src/ThirdParty/jsoncons). Copy
  `LICENSE` and the transitive headers from `include/` starting with
  `jsoncons/json.hpp` and `jsoncons_ext/jsonschema/jsonschema.hpp`. Follow
  every `jsoncons/` and `jsoncons_ext/` include, including conditional ones
  for other platforms. Keep this include root private to the engine.
  Retain the Boost Software License and the embedded MIT notices for
  `jsoncons/nonstd/a5hash.hpp` and `jsoncons/utility/detail/grisu3.hpp`.
- Preserve **integer precision** by retaining the original `multipleOf`
  operand in the [validator factory](../../Siv3D/src/ThirdParty/jsoncons/jsoncons_ext/jsonschema/common/keyword_validator_factory.hpp).
  In the [keyword validators](../../Siv3D/src/ThirdParty/jsoncons/jsoncons_ext/jsonschema/common/keyword_validator.hpp)
  use unsigned magnitudes for integer operands, including the most negative
  signed value. Converting either operand to `double` can corrupt the remainder
  above 2⁵³. Fractional operands still use the upstream floating-point tolerance.
- Support **embedded NUL** by retaining lengths for property and keyword lookups in
  Draft 7 and 2020-12, regular expression searches and diagnostics.
  [URI encoding](../../Siv3D/src/ThirdParty/jsoncons/jsoncons/utility/uri.hpp)
  must emit two hex digits even for the last two bytes of a fragment.
- In **diagnostics**, retain the keyword URI for `type`, original matching
  indices for `oneOf`, and the property location and nested errors for
  `additionalProperties`. Propagate a request to stop from
  [boolean schemas](../../Siv3D/src/ThirdParty/jsoncons/jsoncons_ext/jsonschema/common/schema_validator.hpp)
  so first-error validation can stop at a `false` subschema.
- Keep **content annotations** consistent across dialects. In the Draft 7
  factory skip the content decoding and media type validators, as in 2020-12.
- Track **active references** in the [evaluation context](../../Siv3D/src/ThirdParty/jsoncons/jsoncons_ext/jsonschema/common/eval_context.hpp).
  A target already active for the same instance signals a non-terminating cycle.
  Propagate this as a processing error even inside `not` and `anyOf`. Recursive
  schemas that descend into a child instance remain valid. Reference frames are
  scoped to the recursive evaluation call.
- Run the [schema tests and benchmark](../json/schema-validation.md#検証と計測) when updating.

## libcpprime

- **Location & wrapper**:
  [include/ThirdParty/libcpprime](../../Siv3D/include/ThirdParty/libcpprime)
  from [sortA0329/libcpprime](https://github.com/sortA0329/libcpprime) (formerly
  `Rac75116/libcpprime`), wrapped by
  [IsPrime.hpp](../../Siv3D/include/Siv3D/IsPrime.hpp) and
  [IsPrime_impl.ipp](../../Siv3D/include/Siv3D/detail/IsPrime_impl.ipp)
  (`Math::IsPrime` -> `cppr::IsPrimeCompact`, `constexpr bool(uint64) noexcept`,
  no signed overload).
- **Subset invariant**: Import only the 7-file compact closure
  (`IsPrimeCompact.hpp`, `internal/Environment.hpp`,
  `internal/IsPrimeCommon.hpp`, `internal/Utils.hpp`,
  `internal/IsPrimeTable10.txt`, `internal/IsPrimeBases32.txt`,
  `internal/IsPrimeBases64Compact.txt`, plus `LICENSE`). Do **not** switch to
  upstream's large-table `cppr::IsPrime`. Preserve the wrapper's scoped warning
  suppression.
- **Licenses**: Retain all three notices in `LicenseList.hpp`: main MIT, Bradley
  Berg's algorithm notice, and libdivide's Boost Software License 1.0 (using
  header-specific copyright end years where they differ from root `LICENSE`).
- **Focused tests**: `--test-case=IsPrime.*`
  ([Test_IsPrime.cpp](../../Test/Test_IsPrime.cpp)). On algorithm updates, also
  verify a deterministic 64-bit spread (strong pseudoprimes, prime squares,
  32-bit/Montgomery/`UINT64_MAX` boundaries) against an independent reference.

## libcurl

**Windows x64** links `curl/libcurl_d.lib` (Debug, `/MTd`) or `curl/libcurl.lib`
(Release, `/MT`) from [Siv3D/lib/Windows](../../Siv3D/lib/Windows/curl/).
[The engine project](../../WindowsDesktop/Siv3D.vcxproj) sets `CURL_STATICLIB`
and the [private Windows include path](../../Siv3D/src/ThirdParty-prebuilt/Windows/curl/)
only for the two translation units that call libcurl. The test app and
[standalone runner](../../app-dev/run.py) use the same [library paths](../../Siv3D/include/Siv3D/Windows/Libraries.hpp).
Normal builds do not download or compile curl. The curl script overrides
the [Windows x64 defaults](#windows-x64-static-libraries) for Debug with
`/MTd /O2 /Ob2 /DNDEBUG`. Rebuild curl separately with symbols to step
through its implementation.

**Maintainers** regenerate both libraries on Windows 11 with the v145 x64 toolset
and CMake 4.2+ for the [VS 2026 generator](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html).
Run from the repository root in an x64 developer shell.

```powershell
cmake -P WindowsDesktop/build-curl.cmake
```

- [The script](../../WindowsDesktop/build-curl.cmake) checks the SHA-256 of the
  [official source](https://curl.se/download/curl-8.24.0.tar.xz) before extraction.
  It uses a disposable directory under `WindowsDesktop/Intermediate/` to avoid
  MSBuild's restrictions on `TEMP`. If CMake cannot establish TLS, download the
  archive with `curl.exe -fSL` and use the same offline option as for a local copy,
  `-DARCHIVE:FILEPATH=C:/temp/curl-8.24.0.tar.xz` before `-P`.
- Check the configure output for HTTP/HTTPS only, Schannel, AsynchDNS and
  threadsafe. Siv3D collects headers via callbacks and sends explicit request
  headers. Revisit the disabled curl features before adding automatic
  authentication, cookies, MIME or the separate header lookup API.
- Verify `LIBCMTD` / `LIBCMT` in each archive with `dumpbin /directives`.
  Use `dumpbin /dependents` on both test executables and the standalone sample
  to rule out curl or OpenSSL DLL dependencies. Run the [HTTP checks](../network/README.md#検証)
  and compare [ThirdParty.md](../../ThirdParty.md) and the
  [runtime notice](../../Siv3D/src/Siv3D/LicenseManager/LicenseList.hpp) before
  distributing both archives, the matching headers and [license](../../Siv3D/lib/Windows/curl/LICENSE).
- On updates, check [upstream advisories](https://curl.se/docs/security.html),
  match the pinned version and SHA-256 to the [upstream release](https://github.com/curl/curl/releases/tag/curl-8_24_0),
  review `CURL_LIBS`, header changes and the runtime license, and relink all Windows consumers.

**macOS** uses the system libcurl. The app target links SDK `usr/lib/libcurl.tbd`
and the standalone runner passes `-lcurl`. Check the linked system path with
`otool -L`, then verify TLS and asynchronous DNS on the minimum supported OS.

## libFLAC, libogg and libvorbis

Use the [Xiph release checksums](https://www.xiph.org/downloads/) to verify
[FLAC](https://downloads.xiph.org/releases/flac/flac-1.5.0.tar.xz),
[libogg](https://downloads.xiph.org/releases/ogg/libogg-1.3.6.tar.xz) and
[libvorbis](https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz).
Keep each archive's matching headers under
[ThirdParty-prebuilt](../../Siv3D/src/ThirdParty-prebuilt/) and limit the
include paths to the codec sources. Use the generated `ogg/config_types.h`
from the install tree. Keep `COPYING.Xiph` for libFLAC and `COPYING` for
each of the other two libraries alongside their archives. The Xiph license
texts differ from the common BSD macro in the disclaimer.

For macOS arm64, run these commands under zsh in a fresh working directory
containing the extracted releases.

```sh
common=(-G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
        -DCMAKE_OSX_DEPLOYMENT_TARGET=14.6 -DBUILD_SHARED_LIBS=OFF)
cmake -S flac-1.5.0 -B flac-build "${common[@]}" -DWITH_OGG=OFF -DENABLE_MULTITHREADING=OFF \
  -DBUILD_CXXLIBS=OFF -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_TESTING=OFF -DBUILD_DOCS=OFF
ZERO_AR_DATE=1 cmake --build flac-build --target FLAC --parallel 4
cmake -S libogg-1.3.6 -B ogg-build "${common[@]}" -DBUILD_TESTING=OFF -DINSTALL_DOCS=OFF \
  -DCMAKE_INSTALL_PREFIX="$PWD/ogg-install"
ZERO_AR_DATE=1 cmake --build ogg-build --target install --parallel 4
cmake -S libvorbis-1.3.7 -B vorbis-build "${common[@]}" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DOGG_INCLUDE_DIR="$PWD/ogg-install/include" -DOGG_LIBRARY="$PWD/ogg-install/lib/libogg.a"
ZERO_AR_DATE=1 cmake --build vorbis-build --target vorbisenc --parallel 4
```

Package `flac-build/src/libFLAC/libFLAC.a`, `ogg-install/lib/libogg.a` and
`vorbis-build/lib/{libvorbisenc,libvorbis}.a` under [macOS](../../Siv3D/lib/macOS/).
The [audio codecs](../audio/README.md#codec-io) use native FLAC streams.
Vorbis and Opus share the same libogg build.

For [Windows x64](#windows-x64-static-libraries), use the same codec options
and a separate Ogg install for each CRT. Point `OGG_LIBRARY` at its `ogg.lib`.
Set `CMAKE_POLICY_VERSION_MINIMUM=3.15` so the older CMake projects honor
`CMAKE_MSVC_RUNTIME_LIBRARY`. The Windows `vorbis` target already contains
`vorbisenc.c`. Package just `libFLAC/FLAC.lib`, `libogg/ogg.lib` and
`libvorbis/vorbis.lib` plus their `_d` counterparts. Keep `FLAC__NO_DLL`
defined before including the FLAC headers in static library consumers.

## libopus and libopusenc

Verify the [published checksums](https://opus-codec.org/downloads/) for
[Opus](https://downloads.xiph.org/releases/opus/opus-1.6.1.tar.gz) and
[libopusenc](https://downloads.xiph.org/releases/opus/libopusenc-0.3.tar.gz).
Keep the float API enabled. The [decoder](../audio/README.md#ogg-vorbis-and-opus)
uses the existing libogg and libopus directly. libopusenc includes its own Ogg
writer and Speex resampler. Preserve both COPYING files and the separate source
notices for the encoder and resampler in the runtime license list.

Build in a fresh directory with both archives extracted. On macOS arm64 use
pkg-config to locate the local static Opus installation.

```sh
export MACOSX_DEPLOYMENT_TARGET=14.6
prefix="$PWD/install"
cmake -S opus-1.6.1 -B opus-build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DBUILD_SHARED_LIBS=OFF -DCMAKE_INSTALL_PREFIX="$prefix" \
  -DOPUS_BUILD_TESTING=OFF -DOPUS_BUILD_PROGRAMS=OFF
cmake --build opus-build --target install --parallel 6
(
  cd libopusenc-0.3
  PKG_CONFIG_PATH="$prefix/lib/pkgconfig" CFLAGS="-O3 -DNDEBUG -arch arm64" \
    ./configure --prefix="$prefix" --disable-examples --disable-doc --disable-shared --enable-static
  make -j5 install
)
```

Package `install/lib/libopus.a` and `install/lib/libopusenc.a` under their respective
[macOS](../../Siv3D/lib/macOS/) directories. Copy `opus.h`, `opus_defines.h` and
`opus_types.h` to [libopus](../../Siv3D/src/ThirdParty-prebuilt/libopus/) and
`opusenc.h` to [libopusenc](../../Siv3D/src/ThirdParty-prebuilt/libopusenc/) from
`install/include/opus/`. Keep the include paths local to the codec sources.

For [Windows x64](#windows-x64-static-libraries) set `OPUS_STATIC_RUNTIME=ON`
to prevent Opus from selecting the DLL CRT. Use the source list and resampler
defines in libopusenc's `win32/VS2015` project with the current toolset and SDK
settings. Link against the matching Opus build. Package `libopus/opus.lib` and
`libopusenc/opusenc.lib` plus their `_d` counterparts.

## libtiff

Use the [4.7.2 release archive](https://download.osgeo.org/libtiff/tiff-4.7.2.tar.gz)
(SHA-256 `672bd7d10aee4606171afb864f3570b83340f6a33e2c186dc0512f7145ffdf6a`).
For the [TIFF codecs](../image/README.md#tiff-画像の読み込みと保存), keep only
CCITT, PackBits, LZW and Deflate. Explicitly disable optional libraries, since
CMake can otherwise enable codecs based on the build host. Use the repository's
[zlib](#zlib) for Deflate. For macOS, from the checkout with the extracted
source in a fresh `$work` directory:

```sh
cmake -S "$work/tiff-4.7.2" -B "$work/build" -G "Unix Makefiles" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=14.6 \
  -DZLIB_INCLUDE_DIR="$PWD/Siv3D/src/ThirdParty-prebuilt/zlib" \
  -DZLIB_LIBRARY="$PWD/Siv3D/lib/macOS/zlib/libz.a" \
  -DBUILD_SHARED_LIBS=OFF -Dtiff-static=ON -Dtiff-cxx=OFF -Dtiff-tools=OFF \
  -Dtiff-tests=OFF -Dtiff-contrib=OFF -Dtiff-docs=OFF -Dtiff-install=OFF \
  -Dtiff-opengl=OFF -Dccitt=ON -Dpackbits=ON -Dlzw=ON -Dzlib=ON \
  -Dlibdeflate=OFF -Dpixarlog=OFF -Djpeg=OFF -Dold-jpeg=OFF -Djbig=OFF \
  -Dlerc=OFF -Dlzma=OFF -Dzstd=OFF -Dwebp=OFF -Dthunder=OFF -Dnext=OFF \
  -Dlogluv=OFF -Dmdi=OFF
ZERO_AR_DATE=1 cmake --build "$work/build" --target tiff --parallel 4
```

Check CMake's codec summary and the archive's target and imports. Package
`build/libtiff/libtiff.a` and the upstream `LICENSE.md` (including the Berkeley
LZW notice) under [libtiff](../../Siv3D/lib/macOS/libtiff/).
Keep `libtiff/tiff.h` and `libtiff/tiffio.h` from the source and
`libtiff/tiffconf.h` and `libtiff/tiffvers.h` from the build in the
[private headers](../../Siv3D/src/ThirdParty-prebuilt/libtiff/).
Compare the generated headers across platforms before sharing them. Both
targets are little-endian with 64-bit signed TIFF buffer sizes.

On Windows x64 use the same codec switches, `-Dwin32-io=OFF` for the
`void*` client handle, and the matching static CRT and zlib for each
configuration. Set `CMAKE_POLICY_DEFAULT_CMP0091=NEW` when using
`CMAKE_MSVC_RUNTIME_LIBRARY` with this release. Package the archives as
`libtiff/tiff.lib` and `libtiff/tiff_d.lib` under `Siv3D/lib/Windows`
for the [link directives](../../Siv3D/include/Siv3D/Windows/Libraries.hpp).

## libwebp

Use the [1.6.0 release archive](https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.6.0.tar.gz)
with SHA-256 `e4ab7009bf0629fd11982d4c2aa83964cf244cffba7347ecd39019a9e38c4564`.
The [still image codecs](../image/README.md#webp-静止画の読み込みと保存),
[animation decoder](../image/README.md#アニメーション-webp-の読み込み) and
[animation encoder](../image/README.md#アニメーション-webp-の出力) share the
combined `webp` target and its `sharpyuv` dependency. Building only this target
avoids shipping a second decoder, mux/demux libraries or CLI tools. Keep
SIMD enabled for the target architecture. The wrapper uses neither the worker
threads nor the near-lossless mode. When updating libwebp, verify that
`WebPEncode` still emits a single VP8L or VP8 image, with optional VP8X
and ALPH chunks. The animation writer reuses the padded image chunks in
each ANMF and reads the VP8L alpha flag written by this encoder.
[AnimatedWebPDecoder](../../Siv3D/src/Siv3D/ImageFormat/WebP/AnimatedWebPDecoder.cpp)
reads one ANMF at a time. Check that `WebPGetFeatures` can still read the VP8
and VP8L chunk headers and that `WebPDecode` accepts the corresponding fragments
(including ALPH + VP8) with external RGBA storage. Use libwebpdemux only as
an independent reference when testing composition.

On macOS, extract the verified archive under `$work` and use a fresh build tree.

```sh
cmake -S "$work/libwebp-1.6.0" -B "$work/build" -G "Unix Makefiles" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=14.6 -DBUILD_SHARED_LIBS=OFF -DWEBP_LINK_STATIC=ON -DWEBP_ENABLE_SIMD=ON \
  -DWEBP_USE_THREAD=OFF -DWEBP_NEAR_LOSSLESS=OFF -DWEBP_BUILD_LIBWEBPMUX=OFF \
  -DWEBP_BUILD_CWEBP=OFF -DWEBP_BUILD_DWEBP=OFF -DWEBP_BUILD_VWEBP=OFF \
  -DWEBP_BUILD_WEBPINFO=OFF -DWEBP_BUILD_WEBPMUX=OFF -DWEBP_BUILD_ANIM_UTILS=OFF \
  -DWEBP_BUILD_GIF2WEBP=OFF -DWEBP_BUILD_IMG2WEBP=OFF -DWEBP_BUILD_EXTRAS=OFF
ZERO_AR_DATE=1 cmake --build "$work/build" --target webp --parallel 4
```

Copy `libwebp.a` and `libsharpyuv.a` from the build directory, plus `COPYING`
and `PATENTS` from the source root, into [libwebp](../../Siv3D/lib/macOS/libwebp/).
Keep the release's `src/webp/{decode,encode,types}.h` together in the
[private headers](../../Siv3D/src/ThirdParty-prebuilt/libwebp/webp/).
The disclaimer in `COPYING` uses “HOLDER” where the shared BSD macro uses
“OWNER”, so preserve the original wording in the runtime license list.

For [Windows x64](#windows-x64-static-libraries), use the same WebP switches
and package `libwebp.lib` and `libsharpyuv.lib` (Debug suffix `_d`) with
the same notices under `Siv3D/lib/Windows/libwebp/`. Verify the pair against
the shared headers using both exact RGBA and lossy RGB with lossless alpha.
This dependency is independent of libtiff's disabled WebP compression.

With libwebp 1.6.0 and MSVC x64, append `/DWEBP_MSC_SSE2 /DWEBP_MSC_SSE41 /DWEBP_MSC_AVX2`
to both `CMAKE_C_FLAGS_RELEASE` and `CMAKE_C_FLAGS_DEBUG`. CMake defines
`HAVE_CONFIG_H`, which skips MSVC detection in `src/dsp/cpu.h`. Without
these definitions the SIMD probes pass but the initialization functions
are empty. Keep the default x64 `/arch` so libwebp can select AVX2 at runtime.
Use `dumpbin /disasm` on the SSE2, SSE4.1 and AVX2 objects to verify that
the initializers install optimized functions, including SharpYUV's SSE2 path.

## metal-cpp

- Update `Foundation/`, `Metal/` and `QuartzCore/` together under
  [ThirdParty](../../Siv3D/src/ThirdParty). The headers use relative includes
  across these directories. Keep the implementation macros in
  [Metal.cpp](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/Metal.cpp)
  only. These headers are private to the macOS backend.
- Compare the numeric pixel formats in
  [SivTextureFormat.cpp](../../Siv3D/src/Siv3D/TextureFormat/SivTextureFormat.cpp)
  with [MTLPixelFormat.hpp](../../Siv3D/src/ThirdParty/Metal/MTLPixelFormat.hpp).
  The shared table spells Metal's `BC1_RGBA` and `BC3_RGBA` with an extra
  `Unorm`, including their sRGB variants.
- Run `./macOS/run-tests.sh '--test-case=~[benchmark]*Metal*,Renderer2DUpload.*,TextureFormat.*'`
  for focused validation.

## mimalloc

Windows x64 uses [mimalloc](https://github.com/microsoft/mimalloc#usage) for
[Siv3D allocation functions](../../Siv3D/include/Siv3D/detail/Memory.ipp)
and global C++ allocation in the linked executable. Include
[`mimalloc-new-delete.h`](../../Siv3D/src/ThirdParty-prebuilt/mimalloc/mimalloc-new-delete.h)
only in [SivMemory.cpp](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Memory/SivMemory.cpp).
Keep its local include path to [`mimalloc.h`](../../Siv3D/include/ThirdParty/mimalloc/mimalloc.h).
CRT `malloc` and `free` remain paired. For memory returned by another library
or DLL, follow that library's deallocation contract.

- Build `mimalloc-static` from the [official source release](https://github.com/microsoft/mimalloc/releases/tag/v3.7.3)
  using the [Windows x64 defaults](#windows-x64-static-libraries) in separate
  Ninja build directories. Keep C++ exceptions enabled (`MI_USE_CXX=ON`,
  upstream MSVC `/EHs`) so throwing `new` can propagate `std::bad_alloc`.
  Disable `MI_OVERRIDE`, `MI_OVERRIDE_CXX` and `MI_WIN_REDIRECT` to keep a
  single set of C++ operators without a redirect DLL.
- For mimalloc only, override the Debug default with
  `CMAKE_CXX_FLAGS_DEBUG=/O2 /Ob2`. Keep `/MTd` and `MI_DEBUG=ON` (level 1).
  Inlining the allocator's small helpers reduces allocation and deallocation
  costs while retaining its assertions and padding checks. Keep the standard
  Release flags and `MI_DEBUG=OFF`.
- Set `MI_BUILD_SHARED`, `MI_BUILD_OBJECT`, `MI_BUILD_TESTS`, `MI_OPT_ARCH`,
  `MI_PROFILE` and `MI_GUARDED` to `OFF`. Use `MI_STATS=ON` in both builds. Ship
  [`mimalloc.lib` and `mimalloc-debug.lib`](../../Siv3D/lib/Windows/mimalloc/)
  with both matching headers. Check the notices in both the source and LICENSE.
- Run `--test-case=~[benchmark]Memory.*,AlignedAllocator.*` in both configurations.
  [Windows startup](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Siv3DMain.cpp)
  launches the engine through [`std::async`](../../Siv3D/include/Siv3D/detail/AsyncTask.ipp).
  MSVC's task scheduler can call throwing `new` on a fresh worker before
  entering the engine's thread function. Initializing mimalloc there would
  already be too late for [the first-allocation bug fixed in v3.5.3](https://github.com/microsoft/mimalloc/blob/v3.7.3/readme.md#releases).
  The [memory tests](../../Test/Test_Memory.cpp) also check that the linked
  executable picked up the global overrides from the engine archive.

## miniaudio

- **Location & callers**:
  [src/ThirdParty/miniaudio](../../Siv3D/src/ThirdParty/miniaudio), compiled as
  C via `miniaudio.c` (`MINIAUDIO_IMPLEMENTATION`) with the default features
  and backends. [AudioDevice](../../Siv3D/src/Siv3D/Audio/AudioDevice.cpp)
  owns the [device and microphone enumeration lifetime](../audio/README.md#device-lifetime).
- **Local cleanup fixes** in 0.11.26. On update, check whether upstream
  balances partial Win32 DLL loading, COM, the internal log and both device
  locks when context setup fails. Keep the Core Audio stop event alive from
  before listener registration until the audio units are disposed. Release
  the common stop event if backend open fails. After a successful backend
  open, a later failure must close the backend even before the worker exists.
  The ordinary uninit guard still sees an uninitialized device at that point.
- **WASAPI rerouting**. In 0.11.26, `ma_device_reinit__wasapi` drops the old
  audio client without releasing it. The source describes a deadlock on
  release inside the routing notification. Check for a deferred release
  when updating. Use a single [output round trip](../audio/README.md#measuring-real-output)
  for recovery checks and keep the sustained playback run on one endpoint.
- **License**: Siv3D uses the **MIT-0** (MIT No Attribution) option. Check the
  copyright year in `miniaudio.h`'s license footer directly (upstream's separate
  `LICENSE` file can lag) and do not replace MIT-0 with attribution-requiring MIT.
- Run `--test-case=AudioDevice.*,Miniaudio.*` for the
  [custom backend](../../Test/Test_AudioDevice.cpp) and
  [null backend and buffer tests](../../Test/Test_Miniaudio.cpp).

## minizip-ng

- Import the [low-level ZIP API](../../Siv3D/src/ThirdParty/minizip-ng/mz_zip.h),
  streams, crypto backends and [license](../../Siv3D/src/ThirdParty/minizip-ng/LICENSE)
  from the [release](https://github.com/zlib-ng/minizip-ng/tree/4.2.2).
  Keep the private [configuration](../../Siv3D/src/ThirdParty/minizip-ng/mz_config.h)
  aligned with `MZ_ZLIB` (ordinary zlib via `ZLIB_COMPAT`), `MZ_PKCRYPT`
  and `MZ_WZAES`. Only `mz_crypt.c` and `mz_strm_zlib.c` need the bundled
  zlib include path. Omit compatibility and high-level APIs, filesystem
  streams, extra codecs, libcompression and OpenSSL. Siv3D consumes each
  input during addition. libzip would require retaining sources until close.
- Select `mz_crypt_apple.c` on macOS (CommonCrypto, Security, CoreFoundation)
  and `mz_crypt_winvista.c` on Windows (CNG, bcrypt and ncrypt). Preserve the
  Windows mode string length in bytes including the terminator and check key
  blob allocation. The [OS adapter](../../Siv3D/src/ThirdParty/minizip-ng/mz_os_siv3d.c)
  provides separator handling and reports CNG RNG failure instead of falling
  back to a timer. The WinZip AES stream must propagate random, key derivation,
  AES, HMAC and short write failures. On Windows check CNG handle release
  during PBKDF2 and before accepting an entry, while errors can still cancel
  publication. The stream destructor cannot report them. To test this in an
  isolated build, return an error after the real `BCryptDestroyHash`,
  `BCryptDestroyKey` or `BCryptCloseAlgorithmProvider` call and verify both
  new and existing destinations stay unchanged.
- Review local changes to `mz_zip.c`, `mz_zip.h` and `mz_strm_zlib.c` against
  the next release. Keep the declared central directory size available for
  limiting input and reject truncated directories. Skip the unused DOS date
  conversion on read. Calling `mktime` per header dominated listing and repeated
  extraction on macOS. Preserve the raw date for ZipCrypto. Check compressed length
  excluding encryption overhead, close the crypto stream to authenticate even
  empty files and preserve errors at deflate finish and ZIP64 finalization.
  Recheck interoperability with an independent ZIP reader and writer. Flip
  only the last AES authentication byte to isolate authentication from CRC.
  Inject short writes separately at entry and archive close.

## nanobench

Update [nanobench.h](../../Test/ThirdParty/nanobench/nanobench.h)
with the release's unmodified `src/include/nanobench.h`.
Only [Siv3DTest.cpp](../../Test/Siv3DTest.cpp) defines `ANKERL_NANOBENCH_IMPLEMENT`.
Include `"ThirdParty/nanobench/nanobench.h"` directly in test files that use it.
Register benchmarks with Catch2's `[.benchmark]` tag to keep them out of the
default run. Select a case by name, for example
`--test-case=Image.premultiplyAlpha.Benchmark`. To list benchmarks, pass
`'--test-case=[benchmark]' --list-tests` to the macOS runner or directly to
the test executable.

Use `batch()` for CPU work reported per pixel, byte or shape. For alternatives
in the same executable, `compare()` interleaves measurements and reports a
confidence interval for the ratio. The alternatives share cache and branch
predictor state. Use `run()` to measure one workload in isolation. For
operations that consume their input, `setup()` restores it outside the timer
once per epoch and defaults to one timed call per epoch.
Keep [GPU upload measurements](../renderer2d/README.md#measuring-cpu-writes-to-upload-buffers)
on the actual backend.

After an update, run `ImageFilter.benchmark.blur` and the
[TextFileReader benchmark](text-file-reader-benchmark.md) in Release. Check
the per-pixel table and the CSV time per complete read. Compare revisions
with the same nanobench version and explicit settings. Leave
`NANOBENCH_CONFIG` and `NANOBENCH_ENDLESS` unset so inherited settings cannot
change iteration counts or keep a case running indefinitely.

## nanoflann

- **Location & wrapper**: Unmodified single header at
  [nanoflann.hpp](../../Siv3D/include/ThirdParty/nanoflann/nanoflann.hpp),
  wrapped by [KDTree.hpp](../../Siv3D/include/Siv3D/KDTree.hpp) and
  [KDTree.ipp](../../Siv3D/include/Siv3D/detail/KDTree.ipp)
  (`KDTreeSingleIndexAdaptor` + `L2_Simple_Adaptor`, with MSVC warning
  suppression in the wrapper).
- **License**: The runtime notice follows the release's
  [COPYING](https://github.com/jlblancoc/nanoflann/blob/2.1.1/COPYING)
  (`BSD_2_LICENSE`). Keep the header's own notice intact. It spells out
  Jose Luis Blanco's name and uses “THE AUTHOR” in the disclaimer.
- **Adapter contract**: Custom Siv3D result adapters depend on `DistanceType`,
  `IndexType`, `worstDist()`, `sort()`, and upstream's search loop filtering by
  `dist < worstDist()` before calling `addPoint()`. Keep squared-distance
  outputs and the explicit tree argument to `freeIndex()` / `usedMemory()`
  (`usedMemory()` need not report zero after releasing nodes).
- **When updating**: Verify that the default index constructor still builds
  the tree and that sorted radius searches call the result adapter's `sort()`.
  Siv3D relies on both operations happening exactly once inside nanoflann.
- **Focused tests**: `--test-case=KDTree.*`
  ([Test_KDTree.cpp](../../Test/Test_KDTree.cpp)). Use
  `--test-case=KDTree.float3_benchmark` in Release for median build and radius
  search timings on a 32³ grid with 32-bit indices. The benchmark reuses
  destination arrays after warm-up and prints to the test report.

## Oniguruma

- [RegExp](../../Siv3D/src/Siv3D/RegExp/RegExpDetail.cpp) uses UTF-32LE and
  Ruby syntax. Keep the [vendored subset](../../Siv3D/src/ThirdParty/Oniguruma)
  in sync with the engine projects. ASCII is needed internally. The Ruby
  syntax and `onig_initialize` live in `regparse.c` and `regcomp.c` respectively.
  [unicode.c](../../Siv3D/src/ThirdParty/Oniguruma/unicode.c) includes the
  fold, property, word break and grapheme break data files directly.
  Compile the Unicode fold and unfold key files separately. Update these
  tables together from the [same release](https://github.com/kkos/oniguruma/releases/tag/v6.9.10).
- Preserve [config.h](../../Siv3D/src/ThirdParty/Oniguruma/config.h), including
  its platform-dependent `SIZEOF_LONG`, and update both version macros.
  Keep `ONIG_STATIC` on Windows. In `reduce_string_list` in
  [regcomp.c](../../Siv3D/src/ThirdParty/Oniguruma/regcomp.c), keep the local
  initialization of `prev_node` to `NULL` for MSVC C4703 with `/O2 /sdl`.
- Use the release's [COPYING](https://github.com/kkos/oniguruma/blob/v6.9.10/COPYING)
  for the runtime notice. Its disclaimer names the author and contributors.
  Keep the individual source notices, which have different copyright years.

## Parallel Hashmap

- **Location & aliases**: Eight headers under
  [include/ThirdParty/parallel_hashmap](../../Siv3D/include/ThirdParty/parallel_hashmap),
  aliased directly by [HashMap.hpp](../../Siv3D/include/Siv3D/HashMap.hpp),
  [HashSet.hpp](../../Siv3D/include/Siv3D/HashSet.hpp),
  [BTreeMap.hpp](../../Siv3D/include/Siv3D/BTreeMap.hpp), and
  [BTreeSet.hpp](../../Siv3D/include/Siv3D/BTreeSet.hpp) with Siv3D's
  transparent string hash/equality defaults.
- **Local patch & macros**: In `phmap_bits.h`, preserve braced statements in
  `CountLeadingZeros64Slow` and `CountLeadingZeros32Slow` (replacing upstream
  comma-expression statements). Preserve the public wrappers' temporary
  `PHMAP_HAVE_SSE2` / `PHMAP_HAVE_SSSE3` definitions on SSE hosts. Audit
  `phmap::priv` changes on updates, and never rely on hash iteration order
  (`phmap_dump` / `phmap_load` are unused).
- **Licenses**: Check both Apache 2.0 entries in `LicenseList.hpp` (Gregory
  Popovitch and the Abseil authors).
- **Focused tests**: `--test-case=ParallelHashmap.*,AssetHandleManager.*`
  ([Test_ParallelHashmap.cpp](../../Test/Test_ParallelHashmap.cpp); check spare
  capacity before absent-key lookup in rehash regressions so a full-table bug
  cannot hang).

## QR Code generator library

- Update [qrcodegen.c and qrcodegen.h](../../Siv3D/src/ThirdParty/qrcodegen)
  together from [Nayuki's C release](https://github.com/nayuki/QR-Code-generator/tree/v1.8.0/c).
  The C implementation covers Model 2 versions 1–40 with caller-owned buffers.
  It avoids the C++ port's temporary vectors and keeps the error correction,
  module placement and mask scoring rules in one upstream implementation.
- [SivQR.cpp](../../Siv3D/src/Siv3D/QR/SivQR.cpp) relies on
  `qrcodegen_encodeSegmentsAdvanced` allowing segment data to overlap the
  temporary buffer. Check this contract and the capacity limits before upgrading.
  Keep the length-aware path for NUL and UTF-8 text. The C string interface alone
  cannot express either an embedded NUL or an explicit ECI.
- Run `--test-case=QR.*`. The [reference symbols](../../Test/Test_QR.cpp) use
  a fixed mask so that a change to automatic scoring does not invalidate them.
  For migration details see [QR コードの生成](../image/README.md#qr-コードの生成).

## r8brain-free-src and PFFFT

Keep the two versions in [ThirdParty.md](../../ThirdParty.md) independent.
Update the root `.h` and `.inc` files in [r8brain-free-src](../../Siv3D/src/ThirdParty/r8brain-free-src)
from the [r8brain tag](https://github.com/avaneev/r8brain-free-src/tree/7.7).
Preserve its relative includes. Populate [fft/](../../Siv3D/src/ThirdParty/r8brain-free-src/fft)
separately from the [PFFFT release](https://github.com/marton78/pffft/releases/tag/v1.3.2).
Copy `pffft.h` and `pffft_double.h` from `include/pffft/`, and `pffft.c`,
`pffft_double.c`, `pffft_common.c`, `pffft_priv_impl.h` and `simd/` from `src/`.
Check the individual SIMD notices, especially the distinct redistribution
terms in `pf_fma_x86.h`.

Build `pffft_double.c` and `pffft_common.c` with `PFFFT_STATIC_DEFINE` and
`R8B_PFFFT_DOUBLE` set for the engine. The common source includes `pffft.h`.
Keep the single-precision transform source out of the build until a caller
needs it. Xcode suppresses `-Wstrict-prototypes` only on `pffft_double.c`
for the two SIMD queries declared with empty parameter lists in the C header.
When updating in stages, upgrade PFFFT first. r8brain 7.7 uses the unordered
transform and zero-phase convolution functions.

Check that `pffftd_simd_size()` returns 4 on Apple Silicon (NEON) and
Windows x64 (SSE2 or AVX). In r8brain 7.7, `CDSPRealFFT::setBinNyquist()`
writes element 4 of an unordered real spectrum. Scalar PFFFT stores the
Nyquist coefficient at the end, so falling back to scalar can corrupt a
low-frequency bin during downsampling. Run
[`WaveProcessing.Resample.*`](../../Test/Test_WaveResample.cpp) on both hosts.
For performance comparisons, time complete stereo conversions including
filter setup and tail processing, separating the first call from repeated
calls with cached filters.

## simdutf

- **Location & callers**: Official `simdutf.h` and `simdutf.cpp` amalgamations in
  [src/ThirdParty/simdutf](../../Siv3D/src/ThirdParty/simdutf), used by
  [SivUnicode.cpp](../../Siv3D/src/Siv3D/Unicode/SivUnicode.cpp),
  [SivBase64Value.cpp](../../Siv3D/src/Siv3D/Base64Value/SivBase64Value.cpp) and
  [SivQR.cpp](../../Siv3D/src/Siv3D/QR/SivQR.cpp).
- **Build & wrapper rules**: No local macros override runtime CPU dispatch;
  Xcode suppresses `-Wunused-function` on `simdutf.cpp` only. Preserve
  conversion failure handling and code-unit error offsets. In
  [Test_Base64Value.cpp](../../Test/Test_Base64Value.cpp), output write guards
  start at the actual decoded length while allocation satisfies
  `getMaxBinarySize()` (catching extra writes on whitespace inputs).
- **License**: Keep the upstream notices in both files. In
  [LicenseList.hpp](../../Siv3D/src/Siv3D/LicenseManager/LicenseList.hpp), retain
  the MIT notices for simdutf and [ffutf](https://github.com/vtlmks/ffutf/blob/master/LICENSE)
  (AVX-512 UTF-8 validation) and the BSD notice from `internal/isadetection.h`
  in the amalgamated header.
- Run `'--test-case=Unicode.*,UnicodeConverter.*,~[benchmark]Base64Value*,QR.*'`
  to check conversion, validation and decoding without running benchmarks.

## Skia

The [Skia subset](../../Siv3D/src/ThirdParty/skia/) supplies PathOps and its
dependencies for [MSDF outline repair](../renderer2d/msdf-font.md#vendored-msdfgen-and-validation).
The [msdfgen adapter](../../Siv3D/src/ThirdParty/msdfgen/ext/resolve-shape-geometry.cpp)
uses the optional result of `Simplify(path)` to replace overlapping contours
only on success. Keep the [license](../../Siv3D/src/ThirdParty/skia/LICENSE)
and runtime attribution. [COLRv1](../renderer2d/text-layout.md#colrv1-の描画)
uses HarfBuzz.

Pin the [stable milestone](https://skia.org/docs/user/release/) revision in
[ThirdParty.md](../../ThirdParty.md). Trace the adapter's undefined Skia symbols
through the archive in both Debug and Release. Use the link maps to select
object files and compiler dependency files to select headers. Check platform
branches separately. Use `SkLog_win.cpp` and `SkLeanWindows.h` for Windows
and `SkLog_stdio.cpp` for macOS. Keep the bundled `src/partition_alloc/noop`
headers for builds without Chromium's PartitionAlloc.
Keep `SK_RELEASE` consistent between the adapter and Skia. Check the
`Siv3DSkiaPathOps` target and archive link in Xcode, the per-file settings
in Visual Studio, and the projects' header lists. Run `MSDFFont*` and compare
bold Japanese text with overlapping strokes when changing the adapter.

## stb_image_resize2

- **Location & callers**:
  [stb_image_resize2.h](../../Siv3D/src/ThirdParty/stb/stb_image_resize2.h) comes from
  [nothings/stb_image_resize](https://github.com/nothings/stb_image_resize/blob/72be8edf031995a812fb4779a64abd2421190c2c/stb_image_resize2.h).
  Pin the exact commit from this standalone repository when updating the untagged header.
  [SivImageProcessing.cpp](../../Siv3D/src/Siv3D/ImageProcessing/SivImageProcessing.cpp)
  defines `STB_IMAGE_RESIZE_IMPLEMENTATION` once. Both strides are in bytes.
  Keep the defaults of the extended API (clamp, Catmull-Rom for enlargement,
  Mitchell for reduction). Straight inputs use `STBIR_RGBA`. For premultiplied
  inputs `STBIR_RGBA_PM` filters the four bytes independently and the output
  callback limits RGB to alpha after cubic overshoot. `ResizeChannels` skips
  this limit for packed data. [BCnEncoder.cpp](../../Siv3D/src/Siv3D/ImageFormat/BCn/BCnEncoder.cpp)
  uses that independent path for BC1/4/5 mipmaps and for BC3/7 when the
  caller specifies `IsAlphaPremultiplied::No`.
- **Leave `STBIR__REPORT_VERTICAL_FIRST` undefined.** This upstream test hook
  records the filter order in a shared variable, causing a
  [data race during concurrent resizes](https://github.com/nothings/stb_image_resize/issues/3).
- **Update verification**: `LicenseList.hpp` displays the MIT option. Coefficient
  or order changes (as in v2.50) can shift output pixels and BCn mipmap bytes:
  compare old vs. new outputs across odd/1px/PMA/mipmap inputs before updating
  goldens, and verify concurrent resizes under ThreadSanitizer (`-O0`) in an
  external harness.
- **Focused tests**: `--test-case=ImageProcessing.*,ImageTransform.*,SpriteSheetLayout.*,~[benchmark]BCnEncoder.*,BCnDecoder.*`.

## TinySoundFont

The bundled [tsf.h](../../Siv3D/src/ThirdParty/TinySoundFont/tsf.h) derives from
[v0.9 at a3621a19c6504885cd9583e6e26c35bc954fc8ec](https://github.com/schellingb/TinySoundFont/blob/a3621a19c6504885cd9583e6e26c35bc954fc8ec/tsf.h).
Diff against that revision before updating. Preserve the MIT notice and
the SFZero attribution. Only [TinySoundFont.cpp](../../Siv3D/src/ThirdParty/TinySoundFont/TinySoundFont.cpp)
defines `TSF_IMPLEMENTATION` and `TSFB_IMPLEMENTATION`. Keep `TSF_NO_STDIO`
and the 4,096-voice limit there. The private [tsf_bank.h](../../Siv3D/src/ThirdParty/TinySoundFont/tsf_bank.h)
queries internal preset and region fields, so review it with each layout change.

- **Loading.** [SoundFontLoader.cpp](../../Siv3D/src/Siv3D/SoundFont/SoundFontLoader.cpp)
  checks RIFF bounds, table references and resource limits before calling
  `tsf_load_memory`. It reports unsupported SF2 modulators before the synth
  discards their records. Preserve RIFF padding, the original `phdr` index
  as a tie-breaker for duplicate bank/program pairs, and the final sample
  and loop bounds checks after applying address generators.
  Use key 60 for an unpitched sample (255) or a reserved pitch (128–254)
  unless the instrument supplies a root key. Report reserved pitches.
  Convert initial attenuation from centibels to dB after the region merge.
  The default EMU mode scales that value by 0.4 once before sharing the bank.
  SF2 mode keeps the full 0–144 dB range. Resolve zones with the incoming key
  and velocity before applying instrument generators 46 and 47 to synthesis.
- **Voice lifetime.** Keep the source bank unplayed. Each render uses
  [a fresh copy](../../Siv3D/src/Siv3D/SoundFont/SivSoundFont.cpp) with its
  own output settings. Serialize `tsf_copy` and `tsf_close` on the same bank
  because they share a non-atomic reference count. Render outside the lock.
  Preserve allocation and voice-limit failures so the caller can report
  `ResourceLimit` instead of silently dropping a layer.
- **MIDI.** [SoundFontMIDI.cpp](../../Siv3D/src/Siv3D/SoundFont/SoundFontMIDI.cpp)
  resolves bank and program changes before dispatch. Keep the paired
  `tsf_channel_note_on_id` and `tsf_channel_note_off_id` calls together so a
  skipped or expired voice cannot consume a later note's release. Preserve
  velocity-zone selection, CC7/11 gain, controller reset, and the interaction
  of sustain with the keys captured when CC66 goes down. CC1 adds up to
  50 cents to the region's vibrato LFO depth. Map CC10 values 0, 64 and 127
  to hard left, center and hard right. CC10 clears the fine adjustment (CC42).
  Keep amplitude progression sample-accurate and the modulation update position
  local to each voice. An unrelated MIDI event can split a render call at any
  sample and must leave the waveform unchanged.
- **Interpolation.** Four-point cubic Hermite interpolation needs the
  attack-side neighbor before the first wrap and the loop-side neighbor
  afterwards. Check isolated sample endpoints and pitch steps that cross a
  short loop more than once. Leave `TSF_USE_LINEAR` undefined.

Run `--test-case=SoundFont.*,MIDI*` and compare [WAV export](../../Test/Manual/MIDIAuthoring.md)
and [loop playback](../../Test/Manual/MIDIPianoRoll.md) with the same SF2 bank
on both revisions.

## Wuffs

- **Location & version**:
  [wuffs-v0.4.h](../../Siv3D/src/ThirdParty/wuffs/wuffs-v0.4.h), copied
  unmodified from upstream `release/c/wuffs-v0.4.c` (renamed locally to `.h`;
  read `WUFFS_VERSION_STRING` inside the file for the exact alpha version, and
  never substitute `wuffs-unsupported-snapshot.c` or rewrite version macros).
- **Integration invariants**: Confine compilation to static functions inside
  [WuffsCodecs.cpp](../../Siv3D/src/ThirdParty/wuffs/WuffsCodecs.cpp). Preserve
  its module selection (`BASE`, `ADLER32`, `CRC32`, `DEFLATE`, `ZLIB`, `GIF`,
  `PNG`), `RGBA_NONPREMUL` destination allowlist, MSVC x64 `V2` setting (`V3` is
  not enabled), and wrapper-owned APNG probing, interlace rejection, input
  refill, memory limits, disposal/compositing, and error mapping. Static PNG
  decoding uses libpng. The [shared reader](../../Siv3D/src/Siv3D/ImageFormat/SivAnimatedImageDecoder.cpp)
  dispatches GIF, APNG and WebP, passes the bytes used for identification
  to the selected decoder and applies the frame count and decoded byte limits.
- **APNG work buffer**: Prefer `workbuf_len().max_incl` for throughput.
  Since alpha.13, any smaller buffer selects row-by-row decoding, so use
  `min_incl` when the full buffer would exceed `maxWorkingMemoryBytes`.
  A later `RESTORE_PREVIOUS` frame can increase the required storage. Resize
  only between frames, preserving work data across input refills.
- **License**: MIT option; preserve both the generated file's notice and the
  root license copyright year.
- **Focused tests**:
  `--test-case=GIFDecoder,PNGDecoder animated image info,*AnimatedImage*`
  ([Test_AnimatedImage.cpp](../../Test/Test_AnimatedImage.cpp)).

## xxHash

Keep [xxhash.h](../../Siv3D/src/ThirdParty/xxHash/xxhash.h) unmodified.
[SivHash.cpp](../../Siv3D/src/Siv3D/Hash/SivHash.cpp) builds the one-shot
XXH3 implementation with the `SIV3D_` prefix. Update the private copy in
[Zstandard](#zstandard) only with Zstandard itself. Use the bundled header's
BSD notice in `LicenseList.hpp`. In v0.8.4 its copyright year and disclaimer
differ from the [repository license](https://github.com/Cyan4973/xxHash/blob/v0.8.4/LICENSE).

Before shipping a GCC build, run the [hash tests](../../Test/Test_Hash.cpp)
(`--test-case=Hash.xxHash*`) with the target's Release optimization and CPU flags.

- On x86-64, v0.8.4 includes the [strict-aliasing fix](https://github.com/Cyan4973/xxHash/pull/1013)
  for unaligned reads that GCC could miscompile.
- On AArch64, v0.8.4 [prefers NEON over SVE](https://github.com/Cyan4973/xxHash/releases/tag/v0.8.4)
  when both are enabled. The GCC NEON path has a [misaligned vector load](https://github.com/Cyan4973/xxHash/issues/1198)
  for inputs longer than 240 bytes, also present in v0.8.2. Apple Clang
  uses a different load. Check whether the selected release includes
  the fix proposed in [PR #1199](https://github.com/Cyan4973/xxHash/pull/1199). Repeat
  the tests with `-fsanitize=undefined -fno-sanitize-recover=undefined`
  on the engine and test executable and require no alignment diagnostics.

## zlib

Build the [official 1.4 tarball](https://zlib.net/fossils/zlib-1.4.tar.gz)
in a fresh temporary directory. Check the [published SHA-256](https://zlib.net/)
before extracting. The macOS build uses Apple Clang 21, the macOS 27.0 SDK
and CMake 4.2.1 on Apple Silicon. `ZERO_AR_DATE` keeps timestamps and local
owner IDs out of the archive so repeated builds can be compared byte for byte.

```sh
set -e
echo '02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584  zlib-1.4.tar.gz' | shasum -a 256 -c -
tar -xzf zlib-1.4.tar.gz
cmake -S zlib-1.4 -B build -G "Unix Makefiles" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=14.6 -DZLIB_BUILD_STATIC=ON \
  -DZLIB_BUILD_SHARED=OFF -DZLIB_BUILD_TESTING=ON -DZLIB_BUILD_MINIZIP=OFF
ZERO_AR_DATE=1 cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
xcrun otool -hv build/libz.a
xcrun otool -l build/libz.a | grep -E '(^build/|platform |minos )'
```

The bundled archive has SHA-256
`cf7e29ff2a95e10130649cfdb6032388e7060b5526131a78c8f1efdf2172defd`.
A different toolchain can produce different bytes.

- Require `ARM64`, macOS and `minos 14.6` on every member. Keep all contrib
  options off (the defaults) and preserve [minizip-ng](#minizip-ng) and its patches.
  Copy `build/libz.a` and the upstream `LICENSE` to [macOS](../../Siv3D/lib/macOS/zlib/).
- Copy `zlib.h` and `zconf.h` from the **source root** into the
  [shared headers](../../Siv3D/src/ThirdParty-prebuilt/zlib/). CMake's installed
  `zconf.h` carries host probes such as `HAVE_UNISTD_H` on macOS.
- Keep the headers and both platforms' libraries on the same release.
  Build and verify `libzs.lib` (Release) and `libzsd.lib` (Debug) with the
  [Windows x64 defaults](#windows-x64-static-libraries). Name them `zlib.lib`
  and `zlibd.lib` in the [Windows package](../../Siv3D/lib/Windows/zlib/) to match the
  [current link directives](../../Siv3D/include/Siv3D/Windows/Libraries.hpp).
- From 1.3.2 to 1.4 the default `z_off_t` changes from `long long` to `long` (32 bits on MSVC x64,
  64 on macOS arm64). Review any seek, tell, offset and checksum-combine users,
  including prebuilt dependencies. On Windows, libpng uses deflate/inflate
  and OpenCV core uses gzip I/O. Check the actual imports in both configurations.
  Compare the caller's `sizeof(z_off_t)` with the library's
  [`zlibCompileFlags()`](../../Siv3D/src/ThirdParty-prebuilt/zlib/zlib.h)
  bits 6–7 (1 for 32 bits, 2 for 64). On MSVC a caller built with
  `_FILE_OFFSET_BITS=64` uses `gzseek64` and `gztell64` even when the library
  reports a 32-bit default. Check those symbols in the map and exercise
  gzip seeking, libpng RGBA round trips and OpenCV compressed YAML I/O.
- Cleanly rebuild Siv3D (including `SivZlib.cpp`, `mz_crypt.c` and
  `mz_strm_zlib.c`), tests and applications with matching headers and binaries.
  Verify `zlibVersion()` against `ZLIB_VERSION` and check the final link map
  for a single bundled provider of `deflate`, `inflate` and `crc32` shared
  with libpng. In an MSVC map, check `Publics by Value`. FreeType's `ftgzip.obj`
  has private `inflate` and `crc32` entries under `Static symbols`.
  Run the [focused and interoperability checks](../filesystem/README.md#zlib-と-zip)
  and [full suite](README.md#build-and-test) on each host.
- When raw Deflate fills the last output byte, 1.4 can return `Z_STREAM_END`
  immediately. On macOS and Windows, 1.3.2 needed a further call that produced
  no bytes for the same [boundary input](../../Test/Test_ZIPWriter.cpp). The
  compressed bytes matched. Keep the final buffer flush and short-write check
  in both cases.

## Zstandard

- Import `lib/zstd.h`, `lib/zstd_errors.h`, and the C sources and headers in
  `lib/{common,compress,decompress}` into [zstd](../../Siv3D/src/ThirdParty/zstd).
  Omit dictionary training (`dictBuilder`, `zdict.h`). The decoder still depends
  on `zstd_ddict.c`. Keep Zstd's private, prefixed xxHash for frame checksums.
- Keep `ZSTD_MULTITHREAD` for [Compression](../../Siv3D/src/Siv3D/Compression/SivCompression.cpp).
  With the default `DEBUGLEVEL=0`, only Windows needs `common/threading.c`.
  Restore it on POSIX at level 1 or higher and restore `common/debug.c` on
  all platforms at level 2 or higher. For GNU-compatible x86-64 builds,
  import `decompress/huf_decompress_amd64.S` or define `ZSTD_DISABLE_ASM`.
- Copy the upstream [LICENSE](../../Siv3D/src/ThirdParty/zstd/LICENSE) and keep
  its Facebook and Meta clause in the runtime notice.
- Run `--test-case=Compression*` ([Test_Compression.cpp](../../Test/Test_Compression.cpp)).
