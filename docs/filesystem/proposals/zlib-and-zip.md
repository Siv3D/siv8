# Zlib と ZIP アーカイブの読み書き

**検討案・未採用。v0.8 の Windows / macOS が初期対象。** 以下の API 名と既定値は仮案。
ゲームが ZIP 内の素材をメモリに展開して使う用途と、エディタがステージとプレビューをまとめて配布する用途を優先する。
単一のデータには `Zlib`、名前付きの複数ファイルには `ZIPReader` / `ZIPWriter` を使う。
既存の [Compression](../../../Siv3D/include/Siv3D/Compression.hpp) は Zstandard のまま維持する。
初期の ZIP の圧縮方式は、読み書きともに Store（無圧縮）と Deflate に絞る。

## 呼び出し例

以下は実装前の利用イメージ。`password` はアプリが利用者から受け取った文字列とする。
ZIP を開くだけで一覧を取得でき、暗号化された素材を取り出すときにパスワードを渡せる。

```cpp
ZIPReader zip{ U"stage.zip" };
if (auto file = zip.extract(U"画像/星.png", { .password = password }))
{
    const Image star{ std::move(*file) };
}
```

書き出しでは ZIP 内の名前を先に指定する。JSON は既定の Deflate、圧縮済みの PNG は
`Store` で格納する。どちらにも同じ暗号化設定が適用される。通常の ZIP は第 2 引数を省略する。

```cpp
// preview は Image。エンコード失敗と 0 バイトのファイル追加を区別する。
const Blob png = preview.encodePNG();
ZIPWriter zip{ U"stage.zip", { .password = password } };
if (png.isEmpty() || !zip
    || !zip.addFile(U"stage.json", U"project/stage.json")
    || !zip.add(U"画像/星.png", png, ZIPCompression::Store)
    || !zip.close())
{
    return false;
}
return true;
```

## v0.6.16 からの変更

| 用途 | v0.6.16 の公開範囲 | v0.8 案 |
|---|---|---|
| zlib 形式 | [Zlib.hpp](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/Zlib.hpp) のメモリ圧縮・展開。レベル 1～9、既定 6 | 既存の書き方を残し、バイト列の span、出力上限、ファイル間の分割処理を追加 |
| ZIP の入力と一覧 | [ZIPReader.hpp](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/ZIPReader.hpp) のパス入力と `enumPaths()` | Reader も入力にできる。`entries()` で名前・種類・サイズ・圧縮方式・暗号化方式を一覧 |
| 1 件の取得 | [旧実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/ZIPReader/ZIPReaderDetail.cpp)はパターン検索の先頭を取得。空の戻り値が失敗も表す | 完全一致またはインデックスで指定。`Result` で空ファイルと失敗を区別し、展開先 Blob を再利用 |
| ディスク展開 | `extractAll`、パターン指定の `extractFiles`。既存ファイルを上書きし得る | 1 件・全件・選択展開。既存の内容を保護し、失敗した項目を返す |
| 暗号化 | 公開 API にパスワード指定なし | 従来方式と WinZip AES の読み込み、AES-256 での新規作成 |
| ZIP の作成 | [ZIPWriter.hpp](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/ZIPWriter.hpp) は宣言なし。[一括ヘッダ](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D.hpp)でも無効 | ファイルとメモリ上のデータを混在させて追加し、ファイルまたはメモリへ出力 |

## ライブラリ選定

| 候補 | 採用判断と理由 |
|---|---|
| [zlib](https://zlib.net/manual.html) | 単体の zlib 形式と ZIP 内の Deflate で、[同梱版](../../../ThirdParty.md)を共用する。PNG などの既存利用と別の zlib をリンクしない |
| [minizip-ng 4.2.2](https://github.com/zlib-ng/minizip-ng/tree/4.2.2) | ZIP の第一候補。旧実装と同系統で、ZIP64、従来暗号、WinZip AES、ストリーム入出力に対応。`add` の完了時に入力を解放できる |
| [libzip](https://libzip.org/) | 代替候補。既存 ZIP の編集や取り消しに向く。[書き込み時に入力を読む](https://libzip.org/documentation/libzip/)ため、メモリを保持するかコピーする必要があり、生成した画像を順次追加する用途では負担になる |

同梱 zlib 1.3.2 から [1.4 への更新](https://zlib.net/)は独立した変更として先に評価する。
MSVC の生成ライブラリ名と `z_off_t` の変更を確認し、両 OS のヘッダ・静的ライブラリ・依存側を揃えて再ビルドする。
[Windows のリンク指定](../../../Siv3D/include/Siv3D/Windows/Libraries.hpp)と配布ファイル名を合わせ、PNG などの回帰を先に切り分ける。

minizip-ng は [上流のビルド設定](https://github.com/zlib-ng/minizip-ng/blob/4.2.2/CMakeLists.txt)から必要な C ソースと
`mz_config.h` を選び、設定とヘッダの検索パスをその実装に閉じる。
`MZ_ZLIB`（通常の zlib）・`MZ_PKCRYPT`・`MZ_WZAES` を有効にし、自動取得、互換 API、追加コーデック、
Apple libcompression、OpenSSL は無効にする。macOS は CommonCrypto と Security / CoreFoundation、
Windows は CNG（bcrypt / ncrypt）を使う。暗号の自前実装は持たない。
[ライセンスとプロジェクトの更新手順](../../development/third-party.md#common-update-checklist)に従う。

### 採用前の確認

macOS では上記の C ライブラリと同梱 zlib 1.3.2 を単独で組み合わせ、通常 ZIP の出力を Python の
`zipfile` で読み、AES-256 の日本語名のファイルを `bsdtar` と双方向に交換できた。
`bsdtar` 由来の AE-2 と Info-ZIP `zip` 由来の従来方式も読み込めた。これは正常系の試作結果。

両 OS で、暗号化したデータの検証結果と書き込み終了時の失敗が呼び出し元まで届くことを採用条件にする。
AES の認証失敗を含めて判定できるかを最初に確認し、採用版の公開 API で満たせない場合は
[libzip の暗号化ファイル入力](https://libzip.org/documentation/zip_fopen_encrypted/)も同じ条件で評価する。
両ライブラリの同時搭載は避ける。

## Zlib の範囲

- [RFC 1950](https://www.rfc-editor.org/rfc/rfc1950) の 1 ストリームを対象にする。gzip と raw Deflate は後続候補。
  ZIP の Deflate は ZIP ライブラリに任せ、zlib ヘッダ付きデータの二重圧縮を避ける。
- `Zlib::Compress(input, level)` / `Decompress(input, options)` は Blob を返し、内部では
  `Compress(input, dst, level)` / `Decompress(input, dst, options)` の bool 版を使う。
  レベルとオプションは省略できる。例えば `Zlib::Decompress(data, dst, { .maxOutputBytes = 64ull * 1024 * 1024 })` で
  展開量を制限する。空データと失敗の区別には bool 版を使う。失敗時は dst を空にし、入力と出力の重なりは許さない。
- [旧実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Zlib/SivZlib.cpp)の入力全体の 32 bit 変換をなくす。
  連続メモリの圧縮はサイズ上限を計算して dst に直接書く。展開とファイル間処理はチャンクごとに進め、
  終端、入力の消費量、出力上限を確認する。途中終了、辞書が必要な入力、余分な末尾データは失敗とする。
- ファイル間は `CompressFileToFile` / `DecompressFileToFile` を先に用意する。
  [バイナリ入出力の規約](../binary-file-io.md)に従い、短い読み込み・書き込みと close 失敗を扱う。

## ZIPReader と ZIPWriter

### 素材を繰り返し読む

- [AnimatedImageReader](../../../Siv3D/include/Siv3D/AnimatedImageReader.hpp) と同様に、パス、移動した Reader、
  `std::unique_ptr<IReader>` を受け取る。Reader の現在位置を ZIP の先頭とし、末尾へのシークを要求する。
  `MemoryReader` はデータを所有し、`MemoryViewReader` の参照先は利用者が保持する。リソースパスも確認する。
- [ストリーム API](https://github.com/zlib-ng/minizip-ng/blob/4.2.2/mz_strm.h) に I/O を接続する。
  [ZIP の低水準 API](https://github.com/zlib-ng/minizip-ng/blob/4.2.2/mz_zip.h) で中央ディレクトリを一度走査し、
  名前から項目番号、項目番号から位置を引く。毎回の先頭からの検索や全件展開を避ける。
  同名が複数あれば名前指定をエラーにし、番号指定で個別に取得できるようにする。
- `extractToBlob(name, dst, options)` を中心に、値を返す版と `extract(name, options)` を用意する。
  後者は Blob を [MemoryReader](../../../Siv3D/include/Siv3D/MemoryReader.hpp) へ移動する。
  空の Reader は `isOpen() == false` なので、成否は外側の [Result](../../../Siv3D/include/Siv3D/Result.hpp) で判断する。
  画像や JSON は展開と検証が終わってから渡す。失敗した dst は空にする。
- Reader / Writer はムーブ専用とし、同じインスタンスの同時操作は対象外とする。コンストラクタでの失敗は
  `!zip` と `error()` で調べる。各操作は `Result<T, ZIPError>` または `Result<void, ZIPError>` を返す。
  エラーには理由と判明した項目番号を含め、未検出、重複、未対応方式、上限、I/O、破損を区別する。

### パスワードの扱い

| 方式 | 読み込み | 書き出し |
|---|---|---|
| 非暗号化 | 対応 | パスワード省略時の既定 |
| ZipCrypto（Traditional PKWARE） | 既存データとの互換用 | [保護が弱い](https://libzip.org/documentation/zip_file_set_encryption/)ため提供しない |
| [WinZip AES](https://www.winzip.com/en/support/aes-encryption/) | AE-1 / AE-2、128・192・256 bit を対象に検証 | パスワード指定で AES-256。初期は AE-1 |

- 通常の ZIP は各ファイルに暗号化方式がある。単体取得は呼び出しごとにパスワードを指定し、一括展開では
  暗号化された項目に共通で使う。異なるパスワードの混在には単体取得を使う。
  [名前やサイズは見える](https://kb.winzip.com/hc/en-us/articles/55550892076564-About-Encryption)ので、素材名の秘匿や配布元の証明には使えない。
- 省略と明示的な空文字列を区別する。空、埋め込み NUL、不正な文字、AES の
  [上限 128 バイト](https://github.com/zlib-ng/minizip-ng/blob/4.2.2/mz_strm_wzaes.c)を超える UTF-8 は拒否する。
  文字列を切り詰めず、暗号化できない場合は保存を中止する。Writer は必要な期間だけ自分で保持し、ログに含めない。
- 暗号化された項目の取得時に未指定なら `PasswordRequired`。非暗号化の項目にはパスワードを使わない。
  パスワードの誤りとデータの破損を判別できない場合は `InvalidPasswordOrCorruptData`。
  最後まで読み、実サイズ、方式に応じた CRC・AES 認証、終了処理を確認する。0 バイトの項目も検証を省かない。

### 新規作成と保存の確定

- `addFile(name, sourcePath)` と `add(name, bytes)` は呼び出し中に入力を消費する。
  大きな入力ファイルは分割して読み、追加後に元データを保持しない。既定は Deflate レベル 6。
  再圧縮の効果が小さい素材には Store を指定できる。空ファイル・空フォルダ・空 ZIP も対象。
  同名の再登録、ファイル・フォルダの競合、展開に使えない絶対パスや親参照は追加時に拒否する。
  [ZIP64](https://pkware.cachefly.net/webdocs/casestudies/APPNOTE.TXT) はサイズ・位置・件数に応じて自動選択する。
- ファイル出力は同じ親ディレクトリに一時ファイルを排他作成する。`close()` で最終項目、中央ディレクトリ、
  出力先の終了まで確認してから公開する。既存ファイルは既定で保持し、置換は明示指定に限る。
  `add` が一度でも失敗すれば確定不可。`cancel()` と未確定のままの破棄は一時出力を片付ける。
  [FileWriteMode](../../../Siv3D/include/Siv3D/FileWriteMode.hpp) の Trunc / Append だけでは排他作成できないため、内部で OS ごとに対応する。
- メモリ出力は空の [MemoryWriter](../../../Siv3D/include/Siv3D/MemoryWriter.hpp) を借り、成功後に呼び出し側で
  `extractBlob()` を使う。失敗時の内容は破棄する。任意の IWriter への出力と既存 ZIP の編集は後続候補。

### 名前とディスク展開

- 格納名は UTF-8 フラグ付き、区切りは `/`。比較は大文字小文字を区別する。入力は UTF-8 フラグと
  [Unicode Path 拡張](https://pkware.cachefly.net/webdocs/casestudies/APPNOTE.TXT)の CRC を尊重する。
  無印の名前は UTF-8 を既定とし、古い日本語の ZIP 用に CP932 を明示指定する案を検証する。変換失敗は置換せず報告する。
- 単体は `extractToFile(name, path)`。ZIP 作成と同じ一時保存を使い、検証成功後に確定する。
  既存の出力先は既定でエラーにする。一括は `extractAll(directory)`。選択展開は
  `entries()` から選んだ項目番号を `extractFiles` に渡す。旧パターン検索の復元は別途判断する。
- 一括・選択展開では未作成の `directory` を指定する。信頼できる親の下に専用の空ディレクトリを作り、
  対象の全件が成功したら `directory` に改名する。展開中に同名の出力先が作られた場合も上書きしない。
  [展開先外への書き込み防止](https://developer.android.com/privacy-and-security/risks/zip-path-traversal)のため、
  絶対パス、親参照、逆斜線、NUL、[Windows の予約名](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file)、
  リンクや特殊ファイルを拒否する。親のリンクをたどらず、ファイルとディレクトリの競合、大小文字や Unicode 正規化による
  同一出力先への衝突も排他作成で検出する。失敗時は作業用の出力だけを片付ける。
- 上限の初期案は ZIP で 10 万項目と中央ディレクトリ 64 MiB、Zlib・ZIP 共通でメモリ展開 1 件 512 MiB、ディスク展開 1 操作合計 8 GiB。
  [アニメーション画像](../../../Siv3D/include/Siv3D/AnimatedImageDecodeOptions.hpp)と同様に用途に応じて変更できるようにする。
  宣言値は確保前に、実際の出力量は分割処理中にも検査する。ZIP64 でも実装のバッファ長や I/O の表現範囲を超えれば失敗させる。

## 実装順と完了条件

| 段階 | 成果 | 次に進む条件 |
|---|---|---|
| 1. 依存の確認 | zlib 更新の評価、両 OS で ZIP の最小試作 | 既存 PNG などの往復、外部ツールとの AES 相互運用、認証・終了エラーの伝播を確認 |
| 2. Zlib | メモリ版と上限付き分割処理 | v0.6 / Python の zlib データと相互運用。空、末尾、途中切れ、上限ちょうどと超過を検査 |
| 3. ZIPReader | 一覧、インデックス、通常・暗号化ファイルのメモリ取得 | 日本語名、同名、空、混在、パスワード未指定・誤り、破損、先頭位置が非ゼロの入力を検査 |
| 4. ZIPWriter | 通常・AES-256 の新規作成、ファイルとメモリへの出力 | 7-Zip / bsdtar との相互読み込み、Store / Deflate、追加・終了・置換失敗時の旧ファイル保持を確認 |
| 5. ディスク展開 | 単体・選択・全件展開、Zlib のファイル間処理 | 名前の衝突、リンク、容量超過、途中失敗で既存の内容を変えないことを確認 |

各段階で専用テストと[ホストの全テスト](../../development/README.md#build-and-test)を実行する。
外部ツールは相互運用の確認と試料作成に使い、通常テストはインメモリまたは固定試料で再現する。
サイズの境界は小さな上限でも検査し、別途 4 GiB 境界と 65,536 項目で ZIP64 を確認する。
Release では多くの小ファイルの一覧・反復取得と大きなファイルの追加・展開を分け、処理時間、ピークメモリ、出力サイズを比較する。

フォルダの再帰追加は[リンクを含む列挙の扱い](foundation-review.md)を確認してから進める。
分割 ZIP、中央ディレクトリの暗号化、他形式のアーカイブ、仮想ファイルシステム、非同期処理は初期範囲に含めない。
