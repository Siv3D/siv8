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

## 単一ファイルの原子的な保存

### AtomicFileWriter の採用基準

ファイル全体を保存する API では、**書き込み開始後に失敗する可能性**と
**未完成のファイルが残ったり元の内容を失ったりした場合の影響**で保存方法を決める。

| 判断の目安 | 保存方法 | 例 |
|---|---|---|
| 通信や読み込みが途切れる、末尾の検査で破損が分かる | `AtomicFileWriter` | HTTP ダウンロード、Zlib のファイル変換、ZIP の単一ファイル展開 |
| 途中で取り消せる、最終処理でエンコードが失敗し得る | `AtomicFileWriter` | ZIP 作成、アニメーション保存、AAC・M4A・MP3 保存 |
| 元の内容を失うと復旧が難しい、または失敗時に既存ファイルを保持すると保証している | 短い処理でも `AtomicFileWriter` | AIFF 保存 |
| 出力がメモリ上で完成し、書き込み以外の失敗が起きにくく、再生成も容易 | 原則として直接保存 | `Blob::save()`、[`QR::SaveSVG()`](../../Siv3D/src/Siv3D/QR/SivQR.cpp) |

直接保存では、可能な検査や変換を保存先を開く前に済ませる。書き込めたバイト数が要求より少ない場合も
`close()` を呼び、書き込みと終了処理の両方が成功したときだけ成功を返す。追記や部分更新は直接行う。
呼び出し側から借りた `IWriter&` は閉じず、出力済みのデータの取り消しも保証しない。

一時ファイルを使うと、保存ごとにパスの確認、排他的な作成、改名が必要になる。
上書きでは確定まで新旧両方のディスク領域を使う。小さなファイルを繰り返し保存する場合は
こうした固定費を考慮する。[静止画の単発保存](../image/README.md#静止画の読み書きと移行)では、この費用を避けるため保存先に直接書き込む。
大きな出力は一時ファイルへ順次書き込めるため、全体をメモリに複製する必要はない。

上書きを許すかどうかは別に決める。既存の保証を変更するときは、リンクの扱いも含めて互換性を確認する。
公開ヘッダでは[保存 API の記述方針](../development/api-documentation.md#file-saves)に従い、各 API 固有の条件と保証を説明する。
[テスト](#検証)では新規保存と上書きを分け、途中で失敗したときの戻り値と、保証した保存先の状態を確認する。

### 一時ファイルの作成と確定

[`detail::AtomicFileWriter`](../../Siv3D/src/Siv3D/FileSystem/AtomicFileWriter.hpp) は
保存先と同じ親で一時ファイルを排他作成し、開いたまま `IWriter&` として渡せる。
`BinaryFileWriter` で一時名を開き直すと排他作成の保証を失う。

- アプリが管理し、処理中に実ディレクトリや作業中のファイルを第三者に差し替えられない場所を使う。
  リソースと保存先ファイル自体のリンクは拒否する。通常保存では既存の親のリンクを `open()` で解決し、
  その後にリンク先が切り替わっても、確定と取り消しには解決済みのパスを使う。
  Windows ではシンボリックリンクやジャンクションを解決した後も残る再解析ポイントは受け付けない。
- HTTP 保存と ZIP のディスク展開は `ParentLinks::Reject` を指定する。
  呼び出し側で `FullPath()` を使うと元のリンクが分からなくなるため、解決前のパスを渡す。
  ZIP 作成と Zlib のファイル入出力は通常保存の扱いとする。
- `open()` は不足する親ディレクトリを順に作成する。絶対パス化後に未作成の階層から
  `..` で戻る指定は、余分なディレクトリを作らないように拒否する。
  確定・取り消しの対象はファイルだけで、作成した親は別の処理も使う可能性があるため失敗・中止時にも削除しない。
- 入力の完全性と出力処理の成功を確認してから `commit()` を呼ぶ。短い書き込みや
  flush・close の失敗があれば改名しない。`cancel()`、再オープン、破棄は未確定の出力を取り消す。
- 一時物の削除失敗は元の失敗理由と分けて `cleanupError()` で取得する。中止時に診断が必要なら
  破棄や再利用の前に明示的に `cancel()` して確認する。同じ名前が再利用され得るため、再度の
  `cancel()` は削除を再試行せず診断を保持する。次の `open()` で成否を問わず診断をリセットする。
- 非同期の処理では、必要に応じて `prepareCommit()` で先に flush と close を終える。
  この時点ではまだ取り消せる。呼び出し側が中止要求や期限の判定と確定開始を同期し、
  確定を選んだら `commit()` の結果を採用する。改名開始後の取り消しや電源断後の永続性は保証しない。
- 既定では改名時にも OS に上書き禁止を指定し、後から作成された同名のファイルを保護する。
  置換を許可した場合はファイル自体が入れ替わり、元のファイルの権限や属性の継承は保証しない。

[Windows での改名](../../Siv3D/src/Siv3D/FileSystem/AtomicFileWriter.cpp)では、NTFS が
クローズ直後に一時的に改名を拒否することがある。`ERROR_ACCESS_DENIED` に限って
同じ置換条件で最大 2 回再試行する。検証時は一時拒否と恒久拒否、削除共有なしで他プロセスが
開いた出力先、再試行中の同名ファイル作成を区別し、旧内容と一時出力の有無を照合する。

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
[AtomicFileWriter](../../Test/Test_AtomicFileWriter.cpp)、
[TextFileReader](../../Test/Test_TextFileReader.cpp)、
[TextFileWriter](../../Test/Test_TextFileWriter.cpp)、
[Compression](../../Test/Test_Compression.cpp) を参照。

### Windows の書き込み障害

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release
./tools/testing/binary-writer-checks/run.ps1
```

[検証スクリプト](../../tools/testing/binary-writer-checks/run.ps1) は Windows 版の
BinaryFileWriter バックエンドと AtomicFileWriter を検証用に再コンパイルし、Release ライブラリとリンクする。
単独の検証プロセス内で `WriteFile` の失敗・短い書き込みと `CloseHandle` の失敗を再現し、
TextFileWriter と JSON 保存まで結果が届くことを確認する。
改名の再試行には `MoveFileExW` の失敗を注入し、スレッドの実行順に依存せず競合を再現する。
通常の [HTTP テスト](../../Test/Test_HTTP.cpp) では NTFS の削除共有を使い、実際に改名や削除を拒否させる。
検証プロセスの終了コード 0 が成功を示す。ログと生成物は
`WindowsDesktop/Intermediate/BinaryWriterChecks/` にあり、確認後に削除できる。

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

対象は `[.writer-errors]` の非表示ケース。[`QR::SaveSVG()`](../../Test/Test_QR.cpp) のような直接保存では
保存先のパスを指定する。通常の注入は呼び出しスレッド内の指定ファイルだけに作用する。
`AtomicFileWriter` では専用のテストディレクトリから一時ファイルを特定して注入する。
[HTTP 保存](../../Test/Test_HTTP.cpp) のようにワーカーが一時ファイルを開く場合は、
[`StagedWriterFaultInjection`](../../Test/WriterFaultInjection.hpp) で既存の専用ディレクトリを指定する。
直下の `.siv3d-*` だけを対象にし、最初の書き込みやクローズでワーカーを一時停止することもできる。
テストは到達を確認してから待機を解除し、タイムアウトが発生していないことを確認する。

入力ファイルはテストランナーの `Test/output/` に置かれ、ランナーが後始末する。
dylib と `results.txt` は表示された一時ディレクトリに保持する。
スクリプトの第 1 引数で成果物の出力ディレクトリを指定できる。
