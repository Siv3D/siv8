# Network

[Network](../../Siv3D/include/Siv3D/Network.hpp) の到達性は OS の判断を示す。オフライン判定でも LAN やループバックに接続できる場合があるため、
要求開始の条件には使わない。[URL と URLView](../../Siv3D/include/Siv3D/URL.hpp) は文字列の別名で、
[HTTPStatusCode](../../Siv3D/include/Siv3D/HTTPStatusCode.hpp) の分類は通信せずに使える。

## WebSocket クライアント

[ゲームループでの送受信と対戦部屋への接続](../../app-dev/guides/websocket.md)、
[公開 API](../../Siv3D/include/Siv3D/WebSocket.hpp)、
[通信スレッド、OS ごとの制約と検証](websocket-client.md)を参照。

## HTTP クライアント

- アプリから使う場合は [JSON の送受信・ファイル保存・v0.6 からの移行](../../app-dev/guides/http.md)を参照。
  公開契約は [SimpleHTTP](../../Siv3D/include/Siv3D/SimpleHTTP.hpp)、[HTTPOptions](../../Siv3D/include/Siv3D/HTTPRequest.hpp)、
  [HTTPResponse と HTTPError](../../Siv3D/include/Siv3D/HTTPResponse.hpp) にある。
- 両 OS とも HTTP/1.1 に固定し、libcurl の multi API で接続管理・中止・応答処理を共有する。
  Windows は Schannel を使う静的ライブラリを同梱し、macOS は OS 提供版をリンクする。
  [ビルドと更新](../development/third-party.md#libcurl)を参照。公開型には libcurl を出さない。
- [ファイル送信と逐次受信](proposals/http-client.md)は未採用。サービス固有のデータ形式や処理の順序は利用側で管理する。
  例えば [v0.6 の OpenAI 画像生成](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/SivOpenAIImage.cpp#L78-L122) のような複数画像の取得では、
  投稿結果から配信先を確認し、別の要求で取得する。元の認証を転送せず、復号や部分失敗の扱いはアプリが決める。

## 実装と保守

### 要求の寿命と負荷

[入口](../../Siv3D/src/Siv3D/HTTP/SivSimpleHTTP.cpp)で送信データを所有し、保存先は受付時の絶対パスに固定する。
非同期でも JSON はこの時点で UTF-8 に変換する。借用した Reader や Writer を通信スレッドに渡さない。

- [HTTP サービス](../../Siv3D/src/Siv3D/HTTP/CHTTP.cpp)は初回受付で通信スレッドを起動する。同期版も同じキューを使う。
  multi と転送中の easy を操作するのは通信側だけ。別スレッドからの wakeup は multi の切り離しと直列化し、
  通知が合流しても待機中の要求・中止・保存の再開を取りこぼさないようにする。
- 実行枠は全体 8 件、同一オリジン 4 件、待機は 64 件。キュー待ちとリダイレクトを含め、単調時計で同じ期限を引き継ぐ。
  [本文の共有上限](../../Siv3D/src/Siv3D/HTTP/CurlRequest.hpp)は待機中を含む送信本文とメモリ受信の合計 128 MiB。
  アプリが保持中の完了結果、解析後の JSON、TLS やファイル用バッファは別に見積もる。
- [タスク](../../Siv3D/src/Siv3D/HTTP/SivAsyncHTTPTask.cpp)の中止・破棄は完了を待たない。ワーカーは公開ハンドルと独立に要求を保持する。
  別スレッドで新しい要求を開始する処理は `Main()` 終了までに止める。
  エンジン終了時は実行中の保存確定と後始末を待つ。タスクがエンジンより長く生きても結果を取得できる。

### 転送と再送

[転送処理](../../Siv3D/src/Siv3D/HTTP/CurlRequest.cpp)では URL の検査と送信に同じ URL ハンドルを使う。
libcurl の自動追従を切り、相対 Location の解決後もスキーム・ホスト・実効ポートを照合する。
ヘッダの重複と順序は保持し、100・103、中間のリダイレクト、トレーラを最終ヘッダに混ぜない。
4xx・5xx の本文も取得するため `CURLOPT_FAILONERROR` は使わない。本文は `Accept-Encoding: identity` を指定し、
自動伸長は無効にしている。圧縮対応時は伸長後の受信上限と休止中のメモリ消費を検証する。

GET / HEAD は接続を再利用する。変更を伴う要求では新規接続を使い、空の `Expect:` で自動付与を抑える。
この方針を変えるときは、サーバー側でヘッダと本文の到着回数を別々に測る。macOS の libcurl 8.7.1 で次の差があった。

- GET の接続を再利用した POST で、サーバーが本文受信後に応答せず切断すると [libcurl の再送](https://github.com/curl/curl/blob/curl-8_7_1/lib/transfer.c#L1032-L1061)で本文が 2 回届いた。
  `CURLOPT_FRESH_CONNECT` では 1 回。どちらもクライアントでは `CURLE_GOT_NOTHING` だった。
- 新規接続で 1 MiB + 1 バイトの POST に対し、本文の前に 417 を返して接続を維持すると、
  [100-continue を外して再送](https://github.com/apple-oss-distributions/curl/blob/curl-158/curl/lib/http.c#L3549-L3591)され、ヘッダが 2 回、本文が 1 回届いた。

### ファイルへの直接保存

- 保存対象は `Content-Range` のない 200 に限定し、`Content-Length` または chunked で終端を確認する。接続切断だけで終端を示す本文は途中切断と区別できず、
  libcurl が成功しても保存では `OutputFailed` とする。長さが明示された空の本文は保存できる。
- [保存ワーカー](../../Siv3D/src/Siv3D/HTTP/HTTPFile.cpp)には要求ごとに 256 KiB のキューを設ける。
  満杯で pause したチャンクは丸ごと再配信されるので、受理時だけ加算する。
  [再開時にコールバックが再入し得る](https://curl.se/libcurl/c/curl_easy_pause.html)ため、通信側でロックを放してから再開する。
  転送終了後も後始末まで実行枠を保持し、遅いディスクでも一時ファイルやキューが増え続けないようにする。
- [AtomicFileWriter](../filesystem/binary-file-io.md#単一ファイルの原子的な保存) の `prepareCommit()` 後に、
  中止・期限切れと確定開始を同じロックで判定する。改名はロック外で行い、確定開始後は保存の成否を返す。
  改名後に `Canceled` を返すと、呼び出し側が元のファイルを読めると誤認する。

## 検証

[HTTP テスト](../../Test/Test_HTTP.cpp)は[ループバックサーバー](../../Test/HTTPServer.hpp)の空きポートを使う。
外部サービスや鍵は不要。応答を保留・再開して競合を再現し、固定時間の待機で順序を推定しない。
[ホスト別の手順](../development/README.md#build-and-test)に従い、保存処理を変えたときは ZIP・Zlib も確認する。

- macOS は `./macOS/run-tests.sh '--test-case=HTTP*,AtomicFileWriter*,ZIP*,Zlib*'` と
  [書き込み障害の検証](../filesystem/binary-file-io.md#macos-の書き込み障害)で低速なディスクや確定直前の中止を再現する。
- Windows は NTFS 上で `./WindowsDesktop/run-tests.ps1 -Configuration Debug -TestArguments '--test-case=HTTP*,AtomicFileWriter*,ZIP*,Zlib*'`
  と Release 版を実行し、[改名の再試行](../filesystem/binary-file-io.md#windows-の書き込み障害)も検証する。
  ジャンクションで親の再解析ポイントを、名前付きストリームで一時ファイルの削除拒否を再現できる。
- libcurl 更新時は `python app-dev/run.py app-dev/guides/http.md --build-only` で単独作例もリンクする。macOS は `python3` を使う。

### 配布前の確認

[最低対応 OS](../../README.md#system-requirements)も含め、次を通常のループバック試験と分けて確認する。[残作業](../../TODO.md#http-クライアント)を参照。

- 実際にリンクした libcurl の [機能と TLS 実装](https://curl.se/libcurl/c/curl_version_info.html)を調べ、非同期 DNS とスレッドセーフな初期化を確認する。
  macOS は [CA ファイルの設定](https://github.com/apple-oss-distributions/curl/blob/curl-158/config_mac/curl_config.h#L8)も調べ、Keychain の使用を前提にしない。
  Windows は Schannel の失効確認を維持し、[Windows 10 との互換性](https://github.com/curl/curl/blob/curl-8_24_0/lib/vtls/schannel.c#L206-L235)のため TLS 1.2 を下限に、上限は既定にする。
  TLS 1.2 限定と 1.3 限定の接続先で [OS ごとの対応](https://learn.microsoft.com/en-us/windows/win32/secauthn/protocols-in-tls-ssl--schannel-ssp-)と結果を照合する。
- OS の信頼設定を変えずに、管理下の正規証明書で成功し、未信頼・期限切れ・ホスト名不一致で失敗することを確認する。
  テスト用 CA を別の multi にだけ渡した試験では、既定の信頼経路を検証できない。
- DNS 遅延時は中止要求からタスク完了までと、サービス終了までを分けて測る。Windows 同梱版の `curl_multi_cleanup()` は実行中の名前解決を待つ。
- Release で GET の接続再利用と変更系の新規 TLS 接続のコストを比較する。複数オリジンの並列要求に低速保存を重ね、
  ピークメモリとフレーム中の照会・中止・破棄時間の中央値と上位 1% を確認する。

## 原作者の表記

[試作版の Authors](https://github.com/Siv3D/OpenSiv3D_HTTPClient/blob/master/README.md#authors) の「野菜ジュース」氏が HTTP クライアントの原作者。
[移植時の記録](https://github.com/Siv3D/OpenSiv3D/issues/482#issuecomment-850557080)と
[v0.6.16 の AUTHORS](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/AUTHORS#L29) に基づき、
[CHTTP.cpp](../../Siv3D/src/Siv3D/HTTP/CHTTP.cpp)、[CurlRequest.hpp](../../Siv3D/src/Siv3D/HTTP/CurlRequest.hpp)、
[CurlRequest.cpp](../../Siv3D/src/Siv3D/HTTP/CurlRequest.cpp) の著作権・ライセンス表記の直後に `Original author: YASAI03` と記載している。
