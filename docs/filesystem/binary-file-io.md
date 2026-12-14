# Blob とバイナリファイル入出力

公開契約は [IReader.hpp](../../Siv3D/include/Siv3D/IReader.hpp)、
[IWriter.hpp](../../Siv3D/include/Siv3D/IWriter.hpp)、[Blob.hpp](../../Siv3D/include/Siv3D/Blob.hpp)、
[BinaryFileReader.hpp](../../Siv3D/include/Siv3D/BinaryFileReader.hpp)、
[BinaryFileWriter.hpp](../../Siv3D/include/Siv3D/BinaryFileWriter.hpp) を参照する。

## バイナリ入出力を使う側の注意点

- 型付きの読み書きには [`s3d::Concept::BinaryIOValue`](../../Siv3D/include/Siv3D/BinaryIOValue.hpp)
  を満たす型を使う。バッファの内容は `readBytes` / `writeBytes` にバイト列の span を渡すか、
  先頭ポインタとバイト数を指定する。構造体のメンバや配列の要素は個別に検査されないため、
  アドレスを含む構造体や配列をそのまま保存しない。
  [メモリマップトファイル](memory-mapping.md) では `mapped.asSpan()` で内容を渡す。
- 分割して返す Reader もある。形式のヘッダなど必要量が決まった入力は
  `readFully()`、位置を保った情報取得には `lookaheadFully()` を使う。
  `readFully()` は失敗時にも読み込めた分だけ進むため、失敗後に同じ位置から
  別の形式を試す処理では先読みか明示的な位置の復元が必要になる。
- `IReader&` を受け取るローダーは呼び出し時の位置を入力の起点とする。
  埋め込みデータ内のオフセットはファイル先頭からの絶対位置に変換して使う。
  読み込み範囲の末尾も制限したいときは該当部分だけを `MemoryViewReader` で渡す。
- `BinaryFileReader` の短い読み込みには I/O エラーも含まれる。チャンクを
  最後まで処理する場合、短い読み込みの後に `isEOF()` が false なら失敗とする。
  必要量が決まっている場合は `readExact()` で位置の巻き戻しを省ける。
- ファイルを所有する保存関数では、書き込みの受理量と明示的な `close()` の
  両方を確認する。空ファイルでも終了処理は失敗し得る。
  借用した `IWriter&` には後続の出力があり得るため、閉じる責任は所有者に残す。
  [Blob::save()](../../Siv3D/src/Siv3D/Blob/SivBlob.cpp) を参照。

## 読み込み先の再利用

Reader を繰り返し消費する場合は、Blob を保持して
`createFromReader(reader)` に渡す。Reader の所有権を保持したまま、
Blob の容量を次の読み込みにも使える。

```cpp
Blob scratch{ Arg::reserve = size_t{ 65536 } };
BinaryFileReader reader{ U"input.bin" };
if (scratch.createFromReader(reader))
{
    // Process scratch. The reader has advanced to the initial end.
}
```

Reader 入力は現在位置から開始する。Reader を受け取るコンストラクタも同じ
読み込み範囲になる。`createFromFile()` が false を返す場合も内容を消去するため、
以前の open 失敗時の内容保持に依存したコードは見直す必要がある。

以前のデータを失敗時にも保持したい場合は、別の Blob で結果を受けてから交換する。
繰り返す処理では、両方の Blob を保持すれば作業用の領域も再利用できる。

```cpp
Blob current;
Blob pending;
// Repeat this block when a new file is available.
if (pending.createFromFile(U"input.bin"))
{
    current.swap(pending);
}
```

## 書き込み位置とファイル長

ヘッダを書き戻してから追記する場合、未出力のデータは既存領域と重なる。
論理長は、出力済みの長さとバッファ末尾の位置の大きい方になる。
レコードごとの位置照会で OS 呼び出しや強制 flush が発生しないようにする。
Append は開いた直後の位置を指定する。以降の `setPos()` を尊重するため、
POSIX の `O_APPEND` は使わない。

## テキスト入出力との境界

文字コードと改行処理の公開契約は
[TextFileReader](../../Siv3D/include/Siv3D/TextFileReader.hpp) と
[TextFileWriter](../../Siv3D/include/Siv3D/TextFileWriter.hpp) を参照。
バイナリとテキストの境界では、次の点に注意する。

- 部分読み込みで UTF-8 の 1 文字や UTF-16 の 1 コード単位が分割され得る。
  オープン時の残量を読み切る前に入力が途絶えた場合は、正常な終端での不正文字の置換と区別する。
  UTF-8 のバイト列を直接取得する経路でも CR は取り除かれる。元のバイト列が必要ならバイナリ入力を使う。
- Windows の書き込みハンドルは排他的に開くため、追記時の BOM 判定を先に済ませる。
  判定時とオープン時のサイズの照合だけでは同サイズの差し替えは検出できない。
  同じファイルの並行編集には呼び出し側での調停が必要になる。
- [JSON の保存](../../Siv3D/src/Siv3D/JSON/SivJSON.cpp) では
  書式化が成功してから出力先を開く。書き込みと明示的な終了の成否を確認するが、
  途中で失敗した場合に既存ファイルの内容を復元する保証はない。

## 検証

通常の回帰テストは [Blob](../../Test/Test_Blob.cpp)、
[Reader](../../Test/Test_BinaryFileReader.cpp)、
[Writer](../../Test/Test_BinaryFileWriter.cpp)、
[TextFileReader](../../Test/Test_TextFileReader.cpp)、
[TextFileWriter](../../Test/Test_TextFileWriter.cpp)、
[Compression](../../Test/Test_Compression.cpp) を参照。

### Windows の書き込み障害

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release
./tools/testing/binary-writer-checks/run.ps1
```

[検証スクリプト](../../tools/testing/binary-writer-checks/run.ps1) は Windows 版の
BinaryFileWriter バックエンドだけを検証用に再コンパイルし、Release ライブラリとリンクする。
単独の検証プロセス内で `WriteFile` の失敗・短い書き込みと `CloseHandle` の失敗を再現し、
TextFileWriter と JSON 保存まで結果が届くことを確認する。
出力先は `WindowsDesktop/Intermediate/BinaryWriterChecks/`。通常のビルドには影響しない。

### macOS の書き込み障害

macOS の故障注入は、現在のテストアプリをビルドしてから実行する。

```sh
./macOS/run-tests.sh
./tools/testing/run-binary-writer-checks.sh
```

[実行スクリプト](../../tools/testing/run-binary-writer-checks.sh) は
[テスト専用 dylib](../../tools/testing/binary-writer-checks/Interpose.cpp) を生成し、
`DYLD_INSERT_LIBRARIES` をテストプロセスだけに指定する。
テストスレッドが指定したファイルの `fwrite()`、`fflush()`、`fclose()` に対して、
失敗または短い書き込みを一度だけ返す。close の注入時も実際のファイルは閉じる。
通常のエンジンには注入コードを組み込まない。

対象は `[.writer-errors]` の非表示ケース。

入力ファイルはテストランナーの `Test/output/` に置かれ、ランナーが後始末する。
dylib と `results.txt` は表示された一時ディレクトリに保持する。
スクリプトの第 1 引数で成果物の出力ディレクトリを指定できる。
