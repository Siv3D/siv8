# FileSystem

公開契約は [FileSystem.hpp](../../Siv3D/include/Siv3D/FileSystem.hpp)、
自動テストは [Test_FileSystem.cpp](../../Test/Test_FileSystem.cpp) を参照してください。
このディレクトリでは、実装の評価と設計判断の根拠を管理します。

- [基盤見直し案](proposals/foundation-review.md): 通常のファイル操作に影響する課題と対応順。
- [メモリマップトファイル](memory-mapping.md): API の役割、所有関係、実装と検証の境界。
- [Blob とバイナリファイル入出力](binary-file-io.md): 容量の再利用、読み込み結果の置換、保存エラーの検証。
- [AtomicFileWriter の採用基準](binary-file-io.md#atomicfilewriter-の採用基準) と[保存の中止・確定](binary-file-io.md#一時ファイルの作成と確定)。
- [Zlib と ZIP の実装・検証](#zlib-と-zip) と [同梱 zlib の更新手順](../development/third-party.md#zlib)。
- [挙動・タイミング確認プログラム](../../Test/Manual/FileSystemReview.md):
  OS 間の挙動比較と性能調査に使う診断。
- [macOS の Trash 確認](../../Test/Manual/FileSystemRemoveContentsTrash.md)。

未完了の作業は [TODO.md](../../TODO.md) で管理します。

## Zlib と ZIP

公開 API は [Zlib](../../Siv3D/include/Siv3D/Zlib.hpp)、[ZIPReader](../../Siv3D/include/Siv3D/ZIPReader.hpp)、
[ZIPWriter](../../Siv3D/include/Siv3D/ZIPWriter.hpp)、[設定・エラー](../../Siv3D/include/Siv3D/ZIPTypes.hpp)にあります。
単一データの zlib 形式、ZIP 内の生の Deflate、既存の [Compression](../../Siv3D/include/Siv3D/Compression.hpp) の
Zstandard は別形式です。v0.6 の ZIP 検索から移行する場合は、完全一致または項目番号を使い、
空ファイルの成功を外側の `Result` で判断します。

### 素材の読み込みと保存

`ZIPReader` は開いたときに一覧を索引化します。同じ ZIP の素材を何度も読む場合は Reader を保持し、
同名の項目は `entries()` の番号で区別します。`MemoryViewReader` を渡す場合は元データも保持します。
ファイルごとに異なるパスワードは個別の取得時に渡します。

```cpp
ZIPReader zip{ U"stage.zip" };
if (auto file = zip.extract(U"画像/星.png", { .password = password }))
{
    const Image star{ std::move(*file) };
}
```

従来の ZipCrypto は読み込み専用です。WinZip AES は AE-1 と AE-2 の 128・192・256 ビットを読み込めます。
新規作成ではパスワードを省くと通常の ZIP、指定すると各ファイルが AES-256 になります。
次の例では画像のエンコード失敗と空ファイルを区別し、PNG の再圧縮を省きます。

```cpp
bool WriteStage(const Image& preview, const String& password)
{
    const Blob png = preview.encodePNG();
    ZIPWriter zip{ U"stage.zip", { .password = password } };
    return (png && zip && zip.addFile(U"stage.json", U"project/stage.json")
        && zip.add(U"画像/星.png", png, ZIPCompression::Store) && zip.close());
}
```

追加が終わった入力は解放できます。出力の確定には `close()` の成功が必要です。
メモリ出力では空の `MemoryWriter` を渡し、確定後に `extractBlob()` で取得します。

### 互換性と保存先の検証

- [依存構成と更新時に維持する修正](../development/third-party.md#minizip-ng)を参照してください。
  項目名・サイズは暗号化されません。ZIP 内のパスをそのまま出力先に連結せず、複数ファイルの展開には
  `extractAll` または `extractFiles` を使います。名前の比較は完全一致で、ボリューム固有の別名衝突は
  作業ディレクトリ内での排他作成で検出します。
- 項目のある ZIP では、中央ディレクトリ末尾に
  [電子署名レコード](https://pkware.cachefly.net/webdocs/casestudies/APPNOTE.TXT)（§4.3.12–13）を 1 件だけ許容します。
  レコード全体を中央ディレクトリの上限に含め、宣言された領域の末尾と一致することを確認します。
  読み込みの成功は署名の有効性を保証しません。
- ZIP 作成と `extractToFile()`、Zlib のファイル圧縮・展開は
  [単一ファイルの保存](binary-file-io.md#単一ファイルの原子的な保存)を共有し、必要な親ディレクトリを自動作成します。
  上書き指定は ZIP 作成と `extractToFile()` で有効です。
- `extractAll()` と `extractFiles()` も不足する親を作成します。親は他の処理も使えるため、展開に失敗しても残します。
  展開先自体は新規に限ります。一部の項目だけが公開されるのを防ぐため、同じ親の下で
  [作業ディレクトリ](../../Siv3D/src/Siv3D/ZIP/ZIPOutput.cpp)ごと最後に一度だけ改名します。
- ZIP64 はファイルサイズ、ヘッダ位置、項目数を分けて検証します。通常のテストに大容量データは不要です。
  追加実験では 65,536 件を格納した ZIP の先頭と末尾を交互に取得し、4 GiB + 17 バイトの疎ファイルを
  Deflate で往復します。Store でも同じ入力を追加してから小さな項目を追加し、4 GiB 以降の位置で
  取り出せることを Python の `zipfile` 等と照合します。中央ディレクトリの書き出し自体は
  minizip-ng の符号付き 32 ビットのメモリストリームに収まる範囲です。
- [Zlib](../../Test/Test_Zlib.cpp)、[読み込み](../../Test/Test_ZIPReader.cpp)、
  [新規作成](../../Test/Test_ZIPWriter.cpp)、[保存とディスク展開](../../Test/Test_ZIPDisk.cpp)は
  [ホストのテスト手順](../development/README.md#build-and-test)で `--test-case=AtomicFileWriter*,ZIP*,Zlib*,*PNG*` を指定します。
  外部ツールやパスワード入力は不要です。相互運用の再確認では 7-Zip または bsdtar と通常・AES-256 の ZIP を
  双方向で交換し、名前と内容を比較します。macOS のリソース確認は一時的なアプリの
  `Contents/Resources/` に ZIP を入れ、`Resource()` 経由で読み込みます。
  `/tmp` の別名から起動した場合もリソースが上書きされないことを確認します。
- Windows の暗号処理と [NTFS への保存](binary-file-io.md#単一ファイルの原子的な保存)は別々に確認します。
  リンク作成権限がない場合も、ジャンクションを含む親ディレクトリで展開拒否を確認できます。

### ZIP の性能比較

一覧取得と反復取得は、名前が `0` から `65535` の空の Store 項目を持つ ZIP を使い、
オープンから一覧取得までと、同じ Blob に名前 `65535` と項目番号 0～4095 を交互に取り出す時間を分けます。
Apple M2 の macOS Release で各 3 回の中央値を比べたところ、読み込み時の未使用の DOS 日時変換を
省くと、一覧取得は 3.39 秒から 30 ms、8,192 回の取得は 879 ms から 36 ms になりました。
変更後のプロセスのピーク RSS は約 19 MiB です。依存更新時は日時変換の有無と従来暗号の互換性を合わせて確認します。

大容量ファイルは別プロセスで、8 KiB の疑似乱数列と 8 KiB の `ABCDEFGH` の反復を連結した
16 KiB のブロックを 256 MiB まで繰り返し、既定の Deflate でディスク間を往復して内容を比較します。
同じ環境で作成から `close()` まで約 0.44 秒、再オープンから単体展開まで約 0.26 秒、
ピーク RSS 約 10 MiB、ZIP 約 1.1 MiB でした。圧縮しやすい入力での分割処理の参考値です。

## macOS のキャッシュ保存先

[特殊フォルダのパス](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/FileSystem/SivFileSystem_macOS.mm)
は `main()` より前に決まります。通常のテストアプリにはバンドル ID があるため、
ID のない実行ファイルの起動と保存先は[別プロセスのテスト](../../tools/testing/test_macos_cache.py)で確認します。
ID がない場合は同名の実行ファイルを区別するため、実行ファイル名にフルパスのハッシュを付けます。

macOS で [テストのビルド](../development/README.md#macos)後に、リポジトリルートから
`python3 -B tools/testing/test_macos_cache.py` を実行します。テストはビルド済みのライブラリを使い、
一時ディレクトリに作った実行ファイルとバンドルを終了時に削除します。キャッシュへの書き込みは行いません。

## ディレクトリ監視の実装と検証

macOS の `DirectoryWatcher` は監視ごとの serial dispatch queue で FSEvents を
受け取り、作成元スレッドの RunLoop に依存しません。終了時は stream を停止・無効化
してから queue 上のコールバックを待ち、監視状態を解放します。コールバックから
ユーザーの処理を直接呼ばず、変更一覧は mutex を介して受け渡します。

[Test_DirectoryWatcher.cpp](../../Test/Test_DirectoryWatcher.cpp) は、未開始・無効なパス、
macOS での作成・変更・削除通知、拡張子フィルター、通知を伴う監視の反復終了を検査します。
macOS の通知検査は `System::Update()` や RunLoop を回さずに実行します。
ファイル通知は OS によってまとめられるため、通知の件数・到着順序を固定しません。

## スクリーンショットの保存先

スクリーンショットの公開契約は
[ScreenCapture.hpp](../../Siv3D/include/Siv3D/ScreenCapture.hpp)、
保存先と画像の往復テストは
[Test_ScreenCapture.cpp](../../Test/Test_ScreenCapture.cpp) を参照してください。
既定保存先への出力、macOS の権限ダイアログ、Windows の UNC 保存先は
[手動確認プログラム](../../Test/Manual/ScreenCapture.md) で確認できます。

```cpp
ScreenCapture::SaveCurrentFrame(); // ピクチャ/Screenshot/ に自動命名
ScreenCapture::SaveCurrentFrame(U"boss-clear.png"); // 同じフォルダに名前を付けて保存
ScreenCapture::SaveCurrentFrameTo(U"output/boss-clear.png"); // 作業ディレクトリからの相対パス
```

任意の出力先を渡していたコードは `SaveCurrentFrameTo(path)` に移します。
`SetScreenshotDirectory()` で設定したフォルダへの名前付き保存は、引き続き
`SaveCurrentFrame(fileName)` を使います。空の名前をメモリ取得に使っていたコードは
`RequestCurrentFrame()` に移します。

Windows の既定保存先もピクチャフォルダ内になりました。実行ファイル横や作業
ディレクトリへ出力したいアプリは `SetScreenshotDirectory()` で明示します。
相対指定した保存ディレクトリや予約済みの保存先は、後から作業ディレクトリを
変更しても移動しません。
