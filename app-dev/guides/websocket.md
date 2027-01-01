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

[星の窓](../samples/StarWindow/README.md) は、1 台でも試せる 2 人用の対戦ゲームです。
[クライアント](../samples/StarWindow/Main.cpp) はオンライン対戦時に [HTTPS](http.md) で部屋の参加券を取得し、
`WebSocket::ConnectAsync(url, { .headers = { { U"X-Room-Ticket", ticket } } })` で同じホストに接続します。
参加券は URL に含めず、信頼する接続先にだけ渡します。

[Worker](../samples/StarWindow/worker/index.ts) は部屋 ID で [Durable Object](https://developers.cloudflare.com/durable-objects/best-practices/websockets/) に振り分け、部屋が参加券を確認します。
両者の入室後、先手が初手を左上に置くと `{"type":"move","id":1,"base":0,"cell":0}` を送ります。
部屋は手番・盤面の版番号・着手を検証し、更新した盤面と受理した操作 ID を保存して両者に通知します。

送信の受付後、サーバーの応答前に切断されることがあります。再入室は間隔を広げながら新しい接続を作り、
最新の盤面と確定した操作 ID を照合してから未確定の手を扱います。

別のサーバーでサブプロトコルが必要な場合は、接続オプションに例えば `.protocols = { U"board.v1" }` を指定します。
サーバー側でも同じサブプロトコルを選択する必要があります。
