# Windows 側 Codex への依頼　ビルド済み zlib 1.4 の統合と回帰試験

Siv3D v0.8 の Windows x64 版に、手元でビルド済みの zlib 1.4 の静的ライブラリを組み込んでください。
1.3.2 での ZIP 検証と CNG・NTFS の修正は完了しています。macOS 版と共通ヘッダは 1.4 に更新済みです。
macOS では統合後の Release 全テスト、外部ツールとの ZIP 交換、ZIP64、PNG の画素照合に合格しました。
**Windows の旧 .lib を両構成とも置き換えてから Siv3D をビルドしてください。**

## 1. 成果物を照合して配置する

1. [AGENTS.md](../../AGENTS.md) に従い、`git status --short --branch` で未保存の作業を確認します。
   ビルド済みの原本とローカル変更を保持し、統合対象に [ZIPWriter.DeflateFinishBoundary](../../Test/Test_ZIPWriter.cpp) と
   [CNG の終了処理](../development/third-party.md#minizip-ng)の修正があることを確認してください。
2. ビルド記録、`dumpbin /headers`、`dumpbin /directives` で x64、静的版、CRT を確認します。
   以下の既存名に合わせ、[リンク指定](../../Siv3D/include/Siv3D/Windows/Libraries.hpp)は維持します。
   各ファイルのコピー前後の SHA-256 を `Get-FileHash` で記録してください。配置済みで一致する場合はそのまま使います。

   | 構成 | MSVC の既定生成名 | 配置先 |
   |---|---|---|
   | Release、`/MT` | `libzs.lib` | `Siv3D/lib/Windows/zlib/zlib.lib` |
   | Debug、`/MTd` | `libzsd.lib` | `Siv3D/lib/Windows/zlib/zlibd.lib` |

3. [共通ヘッダ](../../Siv3D/src/ThirdParty-prebuilt/zlib/)は公式ソース直下の版を維持します。
   CMake のホスト別生成ヘッダをコピーしないでください。照合用の SHA-256 は次のとおりです。

   | 対象 | SHA-256 |
   |---|---|
   | [公式アーカイブ](https://zlib.net/fossils/zlib-1.4.tar.gz) | `02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584` |
   | `zlib.h` | `2c404dcaa08709c2a129aea18f3dad4fb5acc5cb52ef12b6223bf8e78c195801` |
   | `zconf.h` | `1e91041e94e3f13a12b770be849c4c674e37caddf94e37acddf853bb54a09adf` |

4. [Windows の LICENSE](../../Siv3D/lib/Windows/zlib/LICENSE) と公式原文の一致を確認し、
   [ThirdParty.md](../../ThirdParty.md) の zlib を両 OS 共通の 1.4 表記にします。
   minizip-ng 4.2.2 とローカル修正を維持し、zlib 付属の minizip は追加しません。

## 2. 版、オフセット幅、リンク先を確認する

- 先に各構成で小さな利用側プログラムを共通ヘッダと配置済み .lib でリンクし、
  `ZLIB_VERSION` と `zlibVersion()` がともに `1.4` になることを確認します。
  `sizeof(z_off_t)` と `zlibCompileFlags()` を記録します。MSVC の既定は前版の 8 バイトから
  4 バイトに戻り、ライブラリの幅を表す `(zlibCompileFlags() >> 6) & 3` は 4 バイトなら 1、8 バイトなら 2 です。
- [依存関係の確認手順](../development/third-party.md#zlib)に沿い、libpng16 と opencv_core4100 の
  両構成を含め、`gzseek`、`gztell`、`gzoffset`、チェックサム結合など幅に依存する参照と
  ビルド時ヘッダを確認します。影響する利用側は対応する API と設定で再ビルドします。
  ZIP の 64 ビット位置指定は独立しています。プロジェクト全体に一律のマクロ変更は不要です。
- 再ビルド後、コンパイル記録で `SivZlib.cpp`、`mz_crypt.c`、`mz_strm_zlib.c` の参照ヘッダを、
  リンクマップまたは `/VERBOSE:LIB` で `deflate`、`inflate`、`crc32` の提供元を確認します。
  各構成で zlib は同梱版 1 系統とし、通常の利用側でもリンクを確認してください。

## 3. ビルドとテスト

PowerShell 7、VS x64 開発環境、Python を使い、リポジトリルートで順に実行します。
再ビルドに成功した直後の同じ構成に限って `-SkipBuild` を使います。

```powershell
$ErrorActionPreference = 'Stop'
python tools/check_test_projects.py --windows-only
if ($LASTEXITCODE) { throw 'Project check failed' }
$logs = New-Item -ItemType Directory -Force -Path WindowsDesktop/Intermediate/Zlib14
foreach ($config in 'Release', 'Debug') {
    $log = Join-Path $logs.FullName "$config.log"
    msbuild WindowsDesktop/OpenSiv3D.slnx /t:Rebuild /m:4 /p:CL_MPCount=4 /p:Platform=x64 "/p:Configuration=$config" /fl "/flp:logfile=$log;verbosity=normal"
    if ($LASTEXITCODE) { throw "Rebuild failed ($config)" }
    ./WindowsDesktop/run-tests.ps1 -Configuration $config -SkipBuild -TestArguments '--test-case=ZIP*,Zlib*,*PNG*'
}
./WindowsDesktop/run-tests.ps1 -Configuration Release
python tools/check_docs.py
if ($LASTEXITCODE) { throw 'Documentation check failed' }
git diff --check
if ($LASTEXITCODE) { throw 'Whitespace check failed' }
```

失敗時は再試行前にログと `WindowsDesktop/Intermediate/TestReports/` を保存し、
[診断手順](../development/README.md#windows-incremental-build-failures)に従ってください。
修正後は影響する構成の対象テストと全テストを再実行します。

## 4. 合格条件と返信

- 終了コード 0、完結した Catch2 XML、失敗 0、スキップ以外の実行あり。
  [Deflate 終端の境界](../../Test/Test_ZIPWriter.cpp)で通常・AES-256 の両方を確認します。
  `ZIPDisk.RejectLinkedParent` が権限不足でスキップされた場合は NTFS ジャンクションでも確認します。
- [相互運用と ZIP64](README.md#互換性と保存先の検証)を 7-Zip で確認します。
  通常・AES-256 を双方向で交換し、従来暗号の読み込み、日本語名、Store、Deflate、空ファイル、
  認証失敗時の旧内容保持を確認します。ZIP64 は 65,536 件と 4 GiB 超のサイズ・位置を分けます。
  PNG はデコード・再エンコード後の画素を比較し、APNG も対象テストで確認します。
- 前回の検証プログラムを再利用する場合は 1.4 に再リンクし、最終ブロック、認証、保存確定時の
  障害で部分出力が残らないことを確認します。大容量試料やログはコミット対象に含めません。
- 変更ファイルと理由、MSVC・SDK・7-Zip の版、両 .lib のハッシュ・CRT、実行時の版・幅・リンク先、
  実行コマンド、成功・失敗・スキップ数、ログと XML の場所、追加試験の結果と未確認事項を日本語で返してください。
  両 OS の移行確認後に、この依頼書と [TODO](../../TODO.md) および索引の該当箇所を整理します。
