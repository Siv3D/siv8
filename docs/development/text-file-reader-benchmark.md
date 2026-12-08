# TextFileReader benchmark

The opt-in `TextFileReader.benchmark.UTF8` case in
[Test_TextFileReader.cpp](../../Test/Test_TextFileReader.cpp) (`[.benchmark]`)
measures public UTF-8/UTF-32 whole-file, line-by-line, character, reader-reopen,
and `JSON::Load` paths across both `MemoryViewReader` and `BinaryFileReader`.

## Run (Release, idle machine)

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=TextFileReader.benchmark.UTF8'
```

```sh
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=TextFileReader.benchmark.UTF8'
```

- **Workloads**: Seven deterministic synthetic inputs (`config-json`,
  `shader-ascii-lf`, `dialogue-utf8-bom-crlf`, `long-lines-1mib`,
  `blank-lines-crlf` vs. `blank-lines-lf` isolating CR stripping, and
  `mixed-empty-lines` crossing `4097`-char buffer boundaries), generated under
  `Test::OutputPath()` outside timed regions (**warm OS cache**).
- **Method nuances**: Every method constructs a fresh `TextFileReader` except
  `readAll/utf32-reader-reuse` (times `open` + BOM detection + buffer/output
  reuse); `open-close` measures open/BOM/close overhead; bulk `readLines` reuses
  the outer `Array` while resetting inner `String` elements;
  `readLine+readAll/utf8-reuse` tests buffered-to-bulk transition.
- **Comparison**: `nanobench` runs 11 epochs (`>= 2` ms/epoch); workload order
  is fixed, so alternate baseline/candidate process order across `>= 3` runs
  when evaluating small differences.
