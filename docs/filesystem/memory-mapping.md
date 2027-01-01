# メモリマップトファイル

## API の役割と設計判断

| 用途 | ファイルとマップの所有者 | `map()`・`mapAll()` が返す非所有ビュー |
| --- | --- | --- |
| 読み取り専用 | [ReadOnlyMemoryMappedFile](../../Siv3D/include/Siv3D/ReadOnlyMemoryMappedFile.hpp) | [MappedMemoryView](../../Siv3D/include/Siv3D/MappedMemoryView.hpp) |
| 読み書き・作成・拡張・同期 | [MemoryMappedFile](../../Siv3D/include/Siv3D/MemoryMappedFile.hpp) | [MutableMappedMemoryView](../../Siv3D/include/Siv3D/MutableMappedMemoryView.hpp) |

所有者はコピー禁止・ムーブ可能とする。ムーブ時にマップのアドレスは変わらない。
所有者の内部状態は最初のオープン時に確保する。ビューのコピーではアドレスとバイト数だけを複製し、
参照カウントや動的確保を加えない。コピーしてもマップの寿命は延びない。
一時オブジェクトからの `map()`・`mapAll()`・`path()` は、式の終了時に参照先を失うので禁止する。

## バイト列と Reader の寿命

同じファイルの小さなレコードを繰り返し参照するときは、まとまった範囲をマップして使い回す。
特に Windows の通常ファイルでは小さな範囲でもマップごとにマッピングオブジェクトとビューを作成する。
`unmap()` で両方を解放するので、ファイルを開いたままでもマッピング用のハンドルは残らない。

`asSpan()` はアドレスと長さをまとめて渡すための非所有のバイト列を返す。
`MappedMemoryView` と `MutableMappedMemoryView` 自体を型付き入出力に渡すとアドレスが転送されるため、
[`Concept::BinaryIOValue`](../../Siv3D/include/Siv3D/BinaryIOValue.hpp) の対象から外す。
転送時は [`readBytes()` / `writeBytes()`](binary-file-io.md) の戻り値でバイト数を確認する。
アラインメント・オブジェクト寿命・エンディアンを暗黙に仮定する型付きマップは提供しない。

読み込み位置が必要なら、同じ範囲に [MemoryViewReader](../../Siv3D/include/Siv3D/MemoryViewReader.hpp)
を作る。Reader は参照先を所有しないため、使用中はマップを保持する。

```cpp
ReadOnlyMemoryMappedFile file{ U"data.bin" };
if (const auto mapped = file.mapAll())
{
    MemoryViewReader reader{ mapped.asSpan() };
    std::array<uint8, 4> prefix{};
    if (reader.read(prefix))
    {
        // prefix を処理する
    }
}
```

範囲や Reader をこの所有者より長く保持する場合は、所有者を一緒に移すか、
`Blob` / `MemoryReader` へデータをコピーする。
範囲の `bool` はアドレスの有無、所有者の `isMapped()` は現在のマップの有無を表す。
どちらも再マップ前に取得した範囲の有効性を判定する用途には使えない。

[FontData](../../Siv3D/src/Siv3D/Font/FontData.hpp) は FreeType と HarfBuzz がフォントを後から
参照するため、パスから作る場合はマップの所有者、Reader から作る場合は読み込んだ `Blob` を保持する。
メンバは `FontFace` の破棄後までデータが生存する順に宣言する。

## 実装と検証の境界

パスは共通層で所有するフルパスにしてからバックエンドへ渡す。
これにより `open(file.path())` でも、旧ファイルを閉じた際に入力が失われない。
パスの所有権はそのまま内部状態へ移し、同じパスを再度コピーしない。
macOS では解決済みのパスに対してリソース判定を行い、再度の正規化を避ける。
[境界調整に使う粒度](../../Siv3D/src/Siv3D/MemoryMappedFile/MemoryMapping.hpp) は
翻訳単位間の初期化順に依存しないよう初回利用時に取得する。

書き込み可能なマップは、範囲の加算前にファイルサイズで表現可能かを検査する。
読み取り専用マップはファイルの残りサイズを上限とする。
Windows では、マップ用ハンドルの作成とアドレスへのマップは別々に失敗し得る。
途中で取得したハンドルは失敗時に解放し、成功してから現在のマップとして保持する。
明示的な解除に失敗した場合は、同じ範囲を再度解除できるよう状態を残す。
OS のエラー番号は、後始末やログ用の文字列変換より先に保存する。

拡張とマップの作成はトランザクションではない。Windows の
[CreateFileMappingW](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-createfilemappingw)
はビューの作成より先にファイルを拡張し得る。拡張部分の初期値もファイルシステムに
依存するため、移植可能なコードでは使用するバイトを明示的に書き込む。

`flush()` は明示的な同期操作として扱う。POSIX ではマップが存在する場合に
`msync(MS_SYNC)` を行い、続いて `fsync()` を行う。Windows ではマップが存在する
場合に `FlushViewOfFile()` を行い、続いて `FlushFileBuffers()` を行う。
ファイルのクローズだけでは同期完了を検査できない
（[Windows のバッファ同期](https://learn.microsoft.com/en-us/windows/win32/fileio/flushing-system-buffered-i-o-data-to-disk)）。

テストは [非所有ビュー](../../Test/Test_MutableMappedMemoryView.cpp)、
[ファイルの状態・ムーブ・書き込み](../../Test/Test_MemoryMappedFile.cpp)、
[読み取り専用ファイル・リソース](../../Test/Test_ReadOnlyMemoryMappedFile.cpp) に置く。
OS の I/O 障害や電源断時の永続性は、通常の書き込み・再読込テストでは検証できない。

### Windows の検証

リポジトリルートから PowerShell 7 で実行する。通常テストの引数とレポートの扱いは
[開発ガイド](../development/README.md#build-and-test) を参照する。

```powershell
./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=*MappedMemoryView*,*MemoryMappedFile*,MemoryViewReader.byte_span,Font.glyph_after_reader_source_closed'
./WindowsDesktop/run-tests.ps1 -SkipBuild
pwsh -NoProfile -File tools/testing/memory-mapping-checks/run.ps1
```

最初のコマンドで Release をビルドする。ビルド後にソースや設定を変更した場合は再ビルドする。

[故障注入チェック](../../tools/testing/memory-mapping-checks/run.ps1) は公開 API と Windows バックエンドを
独立した実行ファイルへコンパイルする。[注入ヘッダ](../../tools/testing/memory-mapping-checks/Inject.hpp)
はバックエンドの翻訳単位にだけ適用し、リンクマップで検証用オブジェクトの採用を確認する。
[チェック本体](../../tools/testing/memory-mapping-checks/check.cpp) はファイルとマッピングオブジェクトに
実際のハンドルを使い、ビューの作成・解除と同期の各段階を個別に失敗させて回復処理を検証する。
OS のメモリ不足やストレージ障害そのものは発生させない。

出力先は `WindowsDesktop/Intermediate/MemoryMappingChecks/`。
実行ファイル、オブジェクト、リンクマップ、`results.txt` を保持し、`fixtures/` の入力ファイルは
成功時に削除する。失敗時に残った入力は診断に使える。このディレクトリはチェック専用で、
不要になったら削除できる。
