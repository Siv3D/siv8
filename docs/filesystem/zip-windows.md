# Windows 側 Codex への依頼　Zlib／ZIP の実機検証と必要な修正

siv8 の Windows x64 で、以下の実装をビルド・実行して検証し、Windows 固有の不具合があれば修正してください。
**最優先はパスワード付き ZIP の読み込み、通常 ZIP と AES-256 ZIP の新規作成、認証失敗と保存失敗の伝播です。**
検証結果と差分をユーザーに返してください。macOS 側への受け渡しはユーザーが行います。

## 前提

- [AGENTS.md](../../AGENTS.md) と [Windows の手順](../development/README.md#windows) に従い、既存の変更を保持してください。
  [設計案](proposals/zlib-and-zip.md)と実装が同じ作業ツリーにあることを確認します。
  未追跡ファイルも含め、[Zlib](../../Siv3D/include/Siv3D/Zlib.hpp)、
  [ZIPTypes](../../Siv3D/include/Siv3D/ZIPTypes.hpp)、[ZIPReader](../../Siv3D/include/Siv3D/ZIPReader.hpp)、
  [ZIPWriter](../../Siv3D/include/Siv3D/ZIPWriter.hpp)、両機能の実装、依存ソース、テスト 4 本、
  VS プロジェクトと filters が必要です。既存の `Zip.hpp` は範囲操作用です。
- macOS arm64 で 7-Zip 26.06、bsdtar、Info-ZIP、Python と相互運用を確認済みです。
  さらに入出力失敗、ZIP64 の件数・サイズ・位置を確認しました。Windows でのコンパイルと実行は未検証です。
- [依存ライブラリの構成と変更点](../development/third-party.md#minizip-ng)を維持してください。
  既存の **zlib 1.3.2**（`Siv3D/src/ThirdParty-prebuilt/zlib` と `Siv3D/lib/Windows/zlib` の
  `zlib.lib`／`zlibd.lib`）を PNG と共用します。別の zlib をリンクしないでください。
  **minizip-ng 4.2.2** は [同梱 C ソース](../../Siv3D/src/ThirdParty/minizip-ng/)を直接コンパイルします。
  `MZ_ZLIB`（通常の zlib）、`MZ_PKCRYPT`、`MZ_WZAES` 相当のみ有効です。自動取得、互換 API、
  他のコーデック、OpenSSL、libcompression は使いません。追加の ZIP ライブラリは不要です。
- [zlib 1.4](https://zlib.net/) は別作業です。macOS では一時ビルドで PNG と圧縮を確認しました。
  MSVC の既定静的ライブラリ名が `libzs.lib`／`libzsd.lib` に変わり、既定の `z_off_t` が
  `long` に戻るため、今回は差し替えず、移行に必要な設定・再ビルド対象を報告してください。

## Windows 固有の確認

1. [Siv3D.vcxproj](../../WindowsDesktop/Siv3D.vcxproj) には C17 の共通 C ソースと
   `mz_crypt_winvista.c` を登録済みです。このファイルだけの `_WIN32_WINNT=0x0A00` と、`mz_crypt.c`、
   `mz_strm_zlib.c` だけに追加した zlib の検索パスが有効か確認します。
   `mz_crypt_apple.c` は対象外です。[リンク指定](../../Siv3D/include/Siv3D/Windows/Libraries.hpp)の
   `bcrypt`、`ncrypt` を通常の利用側でも確認します。
2. CNG の乱数生成、鍵生成、AES、HMAC と終了時のエラーが保存・展開の失敗として返ることを確認します。
   `mz_os_siv3d.c` は CNG で乱数を得られない場合に失敗を返します。暗号化を省略して続行しないでください。
   [名前変換](../../Siv3D/src/Siv3D/ZIP/SivZIPReader.cpp)の CP932 指定では
   `MultiByteToWideChar(932, MB_ERR_INVALID_CHARS, ...)` の成功・変換不能を確認してください。
3. [ZIPOutput.cpp](../../Siv3D/src/Siv3D/ZIP/ZIPOutput.cpp) のワイド文字パス、親の再解析ポイント拒否、
   `_wsopen_s` と `_O_EXCL`、`_fseeki64`、`fflush`、`fclose`、`MoveFileExW` を NTFS 上で確認します。
   一括展開は新規ディレクトリのみ。単体展開と作成は `.overwrite = true` のときだけ既存ファイルを置換します。
   出力先を別プロセスで削除共有なしで開いた置換失敗と、open 後に同名の出力先ができた場合も確認してください。
   信頼できる親ディレクトリの下で作業します。
4. `Resource()` で埋め込み ZIP を開き、日本語名のファイルを展開してください。検証用リソースがない場合は、
   一時プロジェクトに追加し、製品のリソースに試料を残さないでください。

## ビルドとテスト

PowerShell 7、VS x64 C++ 開発環境、Python を用意し、リポジトリルートで順に実行します。

```powershell
git status --short
python tools/check_test_projects.py --windows-only
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=ZIP*,Zlib*,*PNG*'
./WindowsDesktop/run-tests.ps1 -Configuration Debug -TestArguments '--test-case=ZIP*,Zlib*,*PNG*'
./WindowsDesktop/run-tests.ps1 -Configuration Release
python tools/check_docs.py
git diff --check
```

不具合を修正したら該当フィルタと全テストを再実行します。失敗時は再試行前にビルドログと
`WindowsDesktop/Intermediate/TestReports/` を保存し、[切り分け手順](../development/README.md#windows-incremental-build-failures)を参照します。
`ZIPDisk.RejectLinkedParent` が権限不足でスキップされた場合は、利用可能ならジャンクションでも検証し、
未確認の条件を明記してください。

## 追加実験と合格条件

- [ZIPReader](../../Test/Test_ZIPReader.cpp)、[ZIPWriter](../../Test/Test_ZIPWriter.cpp)、
  [ZIPDisk](../../Test/Test_ZIPDisk.cpp)、[Zlib](../../Test/Test_Zlib.cpp) と既存 PNG の回帰を確認します。
  各ランナーは終了コード 0、完結した XML、失敗 0、スキップ以外の実行ありを合格条件とします。
- 7-Zip の版を記録し、テスト専用パスワードで通常・AES-256 ZIP を双方で作成して相手側で展開します。
  日本語名、空ファイル、空フォルダ、Store、Deflate を含めて名前・内容を照合します。
  7-Zip の作成では `7z a -tzip -mem=AES256 -psiv8-sample sample.zip ...`、従来方式は `-mem=ZipCrypto`、
  検査には `7z t -psiv8-sample archive.zip` を使えます。Siv3D では従来方式は読み込みのみです。
  暗号化ファイルはパスワード未指定・誤り・認証コードだけの変更で失敗し、空ファイルでも検証されることが必要です。
- [書き込み障害の実験](binary-file-io.md#windows-の書き込み障害)の分離方法を参考に、テスト用ビルドで
  ZIP の最終ブロック、中央ディレクトリ、フラッシュ、クローズでの失敗・短い書き込みを再現してください。
  ZIPOutput は CRT を使うため、既存の BinaryFileWriter 専用スクリプトだけでは検証できません。
  作成・展開とも失敗が返り、旧ファイルの内容が保持され、新規の部分出力や作業用ファイルが残らないことを確認します。
- 空き容量を確認して、65,536 件の空ファイル、4 GiB + 17 バイトのゼロ列の Deflate、
  同サイズの Store の直後に別項目を置いた ZIP64 を相互に確認します。大容量データは分割で処理してください。
  Release で一覧・反復取得と、大きなファイルの追加・展開を分け、処理時間・ピークメモリ・出力サイズを記録します。
  測定後は自分の一時出力だけを削除します。

## 返してほしい情報

- OS、CPU、ファイルシステム、MSVC・Windows SDK・7-Zip の版、構成、実行コマンド。
- 各テストの実行数、成功・失敗・スキップ、XML とログの場所。相互運用、障害注入、ZIP64 の結果と計測条件。
- 修正したファイルと理由、差分、再実行結果、未確認条件と残る判断。共有コードを変えた場合は macOS 側で再確認すべき点。
- この依頼書と [TODO](../../TODO.md) の整理は両 OS の結果を確認後に行います。
