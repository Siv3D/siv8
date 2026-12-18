# Windows 側 Codex への引き継ぎ — HTTP とファイル保存

対象は `v8_develop_2026_13_http`。**Windows x64 の libcurl 静的ライブラリを同梱し、HTTP とファイル保存を実機で検証する。**
このブランチには [AtomicFileWriter](../filesystem/binary-file-io.md#単一ファイルの原子的な保存) と ZIP・Zlib の移行も含む。
HTTP は 1.1 に限定する。HTTP/2、multipart、SSE、AtomicFileWriter の公開 API 化は対象外。

## 1. 作業ツリーと開発環境

リポジトリの [AGENTS.md](../../AGENTS.md) と [siv8-context](../../.agents/skills/siv8-context/SKILL.md) に従う。
手元の変更を保護したうえで、macOS 側で保存機能を追加した最新の HTTP ブランチを使う。
リモートがメモリ受信だけの版なら、保存機能を含む変更を取り込んでから検証する。
Windows 11、Visual Studio 2026 の x64 Developer PowerShell（PowerShell 7）、MSVC 14.52 以降の v145、
Windows SDK、Python、CMake 4.2 以降を使う。以下はすべてリポジトリ直下で実行する。

```powershell
git status --short --branch
git log -3 --oneline
git grep -n 'SaveAsync' -- Siv3D/include/Siv3D/SimpleHTTP.hpp
Test-Path Dependencies/boost_1_88_0/boost/version.hpp
cmake --version
```

`SaveAsync` の宣言、[保存の実装](../../Siv3D/src/Siv3D/HTTP/HTTPFile.cpp) と
[HTTP テスト](../../Test/Test_HTTP.cpp) がそろっていることを確認する。
Boost が未設置なら [README の手順](../../README.md#set-up-boost)に従う。

## 2. 静的ライブラリの生成と組み込み

引き継ぎ時点で `Siv3D/lib/Windows/curl/` にはライセンスのみがあり、**両構成の .lib が未収録**。
[保守者用スクリプト](../../WindowsDesktop/build-curl.cmake)で一度生成する。

```powershell
cmake -P WindowsDesktop/build-curl.cmake
if ($LASTEXITCODE -ne 0) { throw 'libcurl build failed' }
git status --short --untracked-files=all -- Siv3D/lib/Windows/curl Siv3D/src/ThirdParty-prebuilt/Windows/curl
dumpbin /directives Siv3D/lib/Windows/curl/libcurl_d.lib | Select-String 'DEFAULTLIB' | Sort-Object -Unique
dumpbin /directives Siv3D/lib/Windows/curl/libcurl.lib | Select-String 'DEFAULTLIB' | Sort-Object -Unique
```

- 固定版 8.24.0 を一時ディレクトリに取得して SHA-256 を照合する。オフラインでは [ARCHIVE 指定](../development/third-party.md#libcurl)を使える。
  curl のアーカイブを `Dependencies/` に置かず、通常のプロジェクトビルドに取得・生成処理を追加しない。
- Debug は `libcurl_d.lib`（`/MTd`）、Release は `libcurl.lib`（`/MT`）。Schannel と非同期 DNS を維持する。
  生成時に更新される [ヘッダ](../../Siv3D/src/ThirdParty-prebuilt/Windows/curl/)・[LICENSE](../../Siv3D/lib/Windows/curl/LICENSE) も照合する。
  リンク不備は [エンジンの CURL_STATICLIB 設定](../../WindowsDesktop/Siv3D.vcxproj) と
  [Libraries.hpp](../../Siv3D/include/Siv3D/Windows/Libraries.hpp) を確認し、必要な Windows のシステムライブラリを両方のアプリ経路で解決する。

## 3. ビルドと回帰試験

[Windows テスト手順](../development/README.md#windows)に沿って順に実行する。
失敗したら再試行の前にビルドログ、`WindowsDesktop/Intermediate/TestReports/` のテキストと XML、
該当するクラッシュ記録を保全し、[診断手順](../development/README.md#windows-incremental-build-failures)に従う。

```powershell
$focus = '--test-case=HTTP*,AtomicFileWriter*,ZIP*,Zlib*'
./WindowsDesktop/run-tests.ps1 -Configuration Debug -TestArguments $focus
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments $focus
./WindowsDesktop/run-tests.ps1 -Configuration Debug
./WindowsDesktop/run-tests.ps1 -Configuration Release
dumpbin /dependents 'WindowsDesktop/App/Siv3D-Test(debug).exe'
dumpbin /dependents WindowsDesktop/App/Siv3D-Test.exe
python app-dev/run.py docs/network/README.md --build-only
```

テストアプリと[単独作例](README.md#ファイルへの直接保存)のビルドログで、curl の取得や再ビルドがなく、同梱版でリンクできることを確認する。
作例も出力先の `Siv3D-Sample.exe` を
`dumpbin /dependents` で調べ、外部の libcurl や OpenSSL の DLL が必要になっていないことを確認する。
通常の HTTP 試験はループバックで実行でき、外部サービスや API キーは不要。

## 4. Windows 固有の確認と完了条件

- **NTFS** で日本語のパス、親の再解析ポイント、削除共有なしで開いた既存ファイル、
  [改名時の競合と再試行](../filesystem/binary-file-io.md#単一ファイルの原子的な保存)を確認する。
  共有テストで不足する条件には [Test::OutputPath](../development/README.md#test-output-and-configuration) を使って再現手順を追加する。
  失敗や中止で旧内容を失わず、削除に失敗したときは `HTTPError::cleanupError` と元の失敗を区別できること。権限によるスキップを記録する。
- **配布前の追加検証**は [TLS・DNS と両 OS の確認](proposals/http-client.md#tls-と両-os-の確認)に従う。
  Windows 10 1709 と 11 での証明書・ホスト名・失効の検証、名前解決中の中止と終了、Release での接続再利用と低速保存時の応答性を確認する。
  ローカル TLS 試験環境は別途用意する。OS の信頼設定は変えず、検証機能も無効にしない。
- **配布物**には両方の .lib を含める。Git の差分に両方が含まれ、[ThirdParty.md](../../ThirdParty.md) と [実行時のライセンス](../../Siv3D/src/Siv3D/LicenseManager/LicenseList.hpp) が同梱版と一致することを確認する。
  libcurl を直接使う Siv3D 側の各ヘッダ・ソースでは、著作権と MIT 表記の直下に [`// Original author: YASAI03`](proposals/http-client.md#クレジットの継承) を維持する。
- **報告**には生成物のパス、構成ごとの結果、修正と未検証の環境を記す。実施できない項目は [TODO](../../TODO.md#http-クライアント) に残す。
  引き継ぎ完了後は保守に必要な知見を [Network](README.md)・[依存ガイド](../development/third-party.md#libcurl) に反映し、この文書と参照を整理する。
  LF、`python tools/check_docs.py`、`git diff --check` を確認する。
