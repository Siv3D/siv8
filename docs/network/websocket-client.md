# WebSocket クライアントの実装と検証

[アプリ向けの例](../../app-dev/guides/websocket.md)と[公開契約](../../Siv3D/include/Siv3D/WebSocket.hpp)を参照。
Windows の同梱 libcurl は [WebSocket を無効化](../../WindowsDesktop/build-curl.cmake)しており、
macOS の [OS 版 libcurl](../development/third-party.md#libcurl)とは利用可能な機能が異なる。
接続先の検査には [HTTP と共通の処理](../../Siv3D/src/Siv3D/HTTP/CurlRequest.cpp)を使い、
フレーミングと TLS は OS に任せる。リダイレクトや保存済みの Cookie・資格情報の転用を避け、URL のクエリや追加ヘッダを記録しない。

## スレッドと寿命

- [共通サービス](../../Siv3D/src/Siv3D/WebSocket/CWebSocket.cpp)は接続間で通信スレッドを共有する。
  OS からの非同期通知は戻り値や受信データを保持してスレッドを起こす。
  [接続の状態](../../Siv3D/src/Siv3D/WebSocket/SivWebSocket.cpp)を更新する処理は通信スレッドから呼ぶ。
  OS が呼び出し中に通知してもよいように、通信 API の呼び出し中はキューや接続状態のロックを保持しない。
- 破棄・中止の直後にも OS 通知が届き得る。接続を再利用せず、通知から公開ハンドルやエンジンへの生ポインタを参照しない。
  最初の終了だけを公開し、先に受け付けた受信メッセージを読み出せる状態に保つ。
- 送信完了までは送信キューに含め、受信側は未読メッセージと組み立て中の 1 通を分けて見積もる。
  空メッセージの滞留には件数上限が必要。接続受付時の予約量は論理的な本文の上限であり、
  OS 内部のバッファ、コンテナの余剰領域、終了したハンドルや取り出したイベントが持つデータは含まない。
- 接続期限と終了期限は単調時計で管理する。開通後はアプリの無通信時間に接続期限を適用しない。
  終了通知の Local はアプリが要求した終了を示す。ゲーム側の処理完了を保証するにはサーバーからの応答が必要。

## Windows

[WinHTTP 実装](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/WebSocket/WebSocketTransport_Windows.cpp)は
プロキシを使わず、HTTP/1.1 の Upgrade 後に専用ハンドルへ移る。
[非同期通知](https://learn.microsoft.com/en-us/windows/win32/api/winhttp/nc-winhttp-winhttp_status_callback)は
要求と WebSocket でコンテキストを分ける。`WinHttpCloseHandle` から戻ってもバッファやコンテキストの寿命は終わらない。
ハンドルごとに `HANDLE_CLOSING` まで参照を保持する。通知マスクには Shutdown と Close の完了を明示的に含める。

[並行制約](https://learn.microsoft.com/en-us/windows/win32/winhttp/concurrency-in-winhttp)に従い、
送信と受信は各 1 件まで。自発時は送信完了後に Shutdown を呼び、相手の Close まで受信を続ける。
相手からの Close が先なら送信と競合しない時点で Close を返す。UTF-8 の検査は分割されたメッセージが完成してから行う。

## macOS

[Foundation 実装](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/WebSocket/WebSocketTransport_macOS.mm)だけを ARC でビルドする。
[NSURLSessionWebSocketTask](https://developer.apple.com/documentation/foundation/urlsessionwebsockettask) の
専用セッションを明示的に無効化し、ブロックと delegate からの通知先は弱参照にする。
受信は 1 通ごとに再発行する。長さを明示して変換し、埋め込み NUL を保持する。

正常な Close でも、最後のメッセージのあとで受信エラーが `didCloseWithCode` に先行することがある。
終了の分類にはタスク完了も使う。自発時は相手からの応答がなくても要求した 1000 が通知され得るため、
それを相手のコードとして公開しない。

## 検証

[共通テスト](../../Test/Test_WebSocket.cpp)は [ループバックサーバー](../../Test/WebSocketServer.hpp)の
空きポートを使い、外部サービスや認証情報を必要としない。
[各ホストの手順](../development/README.md#build-and-test)に従い、絞り込みには
`./macOS/run-tests.sh '--test-case=WebSocket.*'` または
`./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=WebSocket.*'` を使う。

平文のループバックと別に、配布前にはサポート対象 OS 上で管理下の WSS エンドポイントへ接続する。
正しいホストでの往復、不正な証明書の拒否、プロキシ設定の影響を確認する。
