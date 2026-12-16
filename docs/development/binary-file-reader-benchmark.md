# Windows BinaryFileReader benchmark

[benchmark.cpp](../../tools/benchmarks/binary-file-reader-benchmark/benchmark.cpp),
[build.ps1](../../tools/benchmarks/binary-file-reader-benchmark/build.ps1), and
[run.py](../../tools/benchmarks/binary-file-reader-benchmark/run.py) compare the Win32
`BinaryFileReader` (`16` KiB lazy user buffer) against the historical
`std::ifstream` reader (exported from local Git history via `-BaselineRef`) and
experimental Win32 buffer sizes (`win32-raw`, `4k`, `16k`, `64k`,
`64k-sequential`).

## Build and run (Windows x64, PowerShell 7)

Requires a matching **Release x64** `Siv3D.lib` (`WindowsDesktop/Siv3D.vcxproj`):

```powershell
./tools/benchmarks/binary-file-reader-benchmark/build.ps1
python tools/benchmarks/binary-file-reader-benchmark/run.py
python tools/benchmarks/binary-file-reader-benchmark/run.py --verify-only
python tools/benchmarks/binary-file-reader-benchmark/run.py --rounds 9 --seed 42 --variants ifstream production win32-16k
```

Each reader variant compiles fresh objects (verified via linker maps and
`out/build.json` hashes) without starting the graphics engine; outputs stay
under `tools/benchmarks/binary-file-reader-benchmark/out/` (remove manually when done; do
not run concurrent sessions).

## Production reader design invariants

- **Lazy `16` KiB buffer**: Allocated only on the first read `< 16` KiB, reused
  across `close()`/`open()`, and bypassed on large reads (which copy any
  overlapping cached prefix and read the remainder directly into the caller's
  destination; large-read-only callers allocate zero user buffer).
- **Independent position tracking & lock resilience**: Tracks cached window,
  native OS file pointer, and logical cursor separately. Seeks inside the cached
  window adjust only the logical cursor; seeks outside validate immediately;
  `lookahead` preserves logical position; `readExact` commits position only on
  full success. If a `16` KiB prefetch fails (for example, hitting a byte-range
  lock past the requested range), it retries for only the exact requested byte
  count. Uses ordinary cached Win32 `ReadFile` (deny-none sharing), **not**
  alignment-restricted `FILE_FLAG_NO_BUFFERING`.

## Interpretation caveats

- Workloads span `sequential_1m`, `stream_4k`, `scalar_4b`, `mixed_records`
  (peek/read/skip), `random_4k`, `clustered_4k`, `small_files`, real repo
  shaders/PNGs/Zstd fonts (`128` KiB `ZSTD_CStreamInSize()`), and
  `TextFileReader` UTF-8/UTF-16LE lines.
- Timings measure **warm OS file-cache** throughput after untimed byte/sparse-4GiB
  verification (`median_ms` across shuffled-process rounds; `speedup > 1` =
  faster), not cold storage latency or frame-rate gains. Engine regressions live
  in [Test_BinaryFileReader.cpp](../../Test/Test_BinaryFileReader.cpp)
  (`--test-case=*BinaryFileReader*`).
