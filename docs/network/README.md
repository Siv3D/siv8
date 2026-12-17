# Network

[Network](../../Siv3D/include/Siv3D/Network.hpp) の到達性は OS の判断を示す。
LAN やローカルサーバーに接続できる場合もあるので、到達性を要求開始の条件にしない。
[URL と URLView](../../Siv3D/include/Siv3D/URL.hpp) は文字列の別名で、
[HTTPStatusCode](../../Siv3D/include/Siv3D/HTTPStatusCode.hpp) と `SimpleHTTP` の分類関数は通信せずに使える。

## HTTP クライアント

v0.8 の [SimpleHTTP](../../Siv3D/include/Siv3D/SimpleHTTP.hpp) で、メモリ上のバイト列と JSON を送受信できる。
[フレーム中の送信例と v0.6 からの移行](proposals/http-client.md#呼び出し例と移行)も参照。
ファイルへの直接保存、multipart、SSE は[後続の設計案](proposals/http-client.md#実装順と判定条件)。

- ゲームでは `auto task = SimpleHTTP::GetAsync(url);` の戻り値を次のフレームまで保持する。
  [AsyncHTTPTask](../../Siv3D/include/Siv3D/AsyncHTTPTask.hpp) の `isReady()` が真になったら `auto r = task.get();` で一度だけ取り出す。
  JSON を送るときの直列化と、受信後の解析には呼び出し側の時間を使う。
- `!r` なら [HTTPError](../../Siv3D/include/Siv3D/HTTPResponse.hpp) を調べる。
  `r` があれば 404 や 429 でもヘッダと本文を読める。2xx 全体は `r->isSuccessful()`、200 限定は `r->isOK()`。
  JSON として読めるかどうかは `r->getAsJSON()` の結果で判断する。
- [HTTPOptions](../../Siv3D/include/Siv3D/HTTPRequest.hpp) の既定は HTTPS・直接接続・リダイレクトなし。
  平文 HTTP を試す場合は要求ごとに `.allowHTTP = true` を指定する。認証や Cookie は平文では拒否する。
  独自ヘッダ・本文・クエリに秘密を含める場合も HTTPS を使う。

## 実装と保守

[エンジン](../../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp) が [HTTP サービス](../../Siv3D/src/Siv3D/HTTP/CHTTP.cpp) を所有し、
初回要求で通信スレッドを開始する。同期版も同じキューを使う。
別スレッドで要求を作成しているアプリは `Main()` を抜ける前に新規受付の呼び出しを終える。
受け付け済みの要求は終了時に中止し、タスクがサービスより長く生きても結果を取得できる。

- [転送処理](../../Siv3D/src/Siv3D/HTTP/CurlRequest.cpp) は GET と HEAD で接続を再利用する。
  投稿は新規接続とし、自動の `Expect: 100-continue` を抑える。[再送を観測した条件](proposals/http-client.md#事前実験で確認した挙動)があるため、変更系の再利用を有効にする前にサーバーで受信回数を測る。
- [libcurl のビルドと更新](../development/third-party.md#libcurl)、[原作者の表記と出典](proposals/http-client.md#クレジットの継承)、
  [期限・容量・並列数の方針](proposals/http-client.md#安全な既定値)を参照。公開ヘッダには libcurl の型を出さない。

## 検証

[ローカルの HTTP 試験](../../Test/Test_HTTP.cpp) は [テスト用サーバー](../../Test/HTTPServer.hpp) をループバックの空きポートで起動する。
外部サービスや API キーは不要。[ホスト別の実行方法](../development/README.md#build-and-test)に従い、
macOS では `./macOS/run-tests.sh '--test-case=HTTP*'`、Windows では `./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=HTTP*'` を使う。
最低対応 OS の TLS、DNS、配布前の検証は[両 OS の確認手順](proposals/http-client.md#tls-と両-os-の確認)と [TODO](../../TODO.md#http-クライアント)を参照。
