# WebSocket クライアント

[WebSocket](../../Siv3D/include/Siv3D/WebSocket.hpp) は 1 回の接続を表します。接続開始時に作り、フレームをまたいで保持します。
通常は `wss://` を使います。平文の `ws://` はローカルで試すときに `.allowWS = true` で許可できます。

## フレームごとにメッセージを受け取る

手元の `ws://127.0.0.1:8787/room` に、受け取ったテキストをそのまま返すサーバーを用意した場合の例です。
Space キーで準備完了を送り、C キーで終了します。自分のサーバーの URL に合わせてください。
サーバーが起動していない場合も、終了通知で接続失敗の原因を表示します。

```cpp
# include <Siv3D.hpp>

void Main()
{
    auto ws = WebSocket::ConnectAsync(U"ws://127.0.0.1:8787/room", { .allowWS = true });

    while (System::Update())
    {
        for (int32 i = 0; i < 32; ++i)
        {
            const auto event = ws.pollEvent();
            if (not event) { break; }

            if (event->opened())
            {
                Print << U"接続しました";
            }
            else if (const auto text = event->textUTF8())
            {
                const JSON message = JSON::Parse(*text);
                if (message.isObject()) { Print << message.formatMinified(); }
            }
            else if (const auto* data = event->binary())
            {
                Print << data->size() << U" バイト";
            }
            else if (const auto* end = event->closed())
            {
                if (end->error) { Print << *end->error; }
                Print << U"接続が終了しました";
            }
        }

        if (ws.isOpen() && KeySpace.down())
        {
            JSON message = JSON::EmptyObject();
            message[U"type"] = U"ready";
            if (const auto result = ws.sendJSON(message); not result)
            {
                Print << result.error();
            }
        }
        if (KeyC.down()) { ws.close(); }
    }
}
```

- `isOpen()` は送信可否の目安です。切断時点で未読のメッセージが残るので、受信には毎フレーム `pollEvent()` を使います。
  この例は受信が集中したときに 1 フレーム最大 32 件に区切ります。処理が追いつかずキューがあふれると接続が終了します。
- テキストを表示するには `event->text()` で `String` に変換できます。`textUTF8()` のビューと `binary()` のポインタを使う間はイベントを保持します。
- `sendText(U"ready")`、`sendBinary(blob)`、`sendJSON(message)` は送信を予約します。`SendQueueFull` のときは新しい送信を受け付けていません。
  位置情報ならアプリ側で最新の値だけを残し、次の送信時刻に再試行できます。
- `close()` で先行する送信の完了を待つには、終了通知を受け取るまでハンドルを保持します。
  すぐ中止する場合は `cancel()` を使います。破棄や別の接続の代入でも元の接続は中止されます。

## Cloudflare で対戦部屋に入る

[HTTPS](http.md) で部屋への短命な参加券を取得し、信頼する接続先にだけ渡します。
例えば `WebSocket::ConnectAsync(url, { .headers = { { U"X-Room-Ticket", ticket } }, .protocols = { U"board.v1" } })`
で接続すると、サーバーにも `board.v1` の選択が必要です。プロトコルの合意が不要なら `protocols` を省きます。

Worker が参加券を確認し、部屋 ID で [Durable Object](https://developers.cloudflare.com/durable-objects/best-practices/websockets/) に振り分けます。
初期盤面を受け取ったら、手番のプレイヤーが例えば `{"type":"move","id":17,"base":42,"cell":19}` を送ります。
部屋が手番・版番号・着手を検証し、盤面と受理した操作 ID を一緒に保存して参加者へ返します。

送信の受付後、サーバーの応答前に切断されることがあります。再入室は間隔を広げながら新しい接続を作り、
最新の盤面と確定した操作 ID を照合してから未確定の手を扱います。
