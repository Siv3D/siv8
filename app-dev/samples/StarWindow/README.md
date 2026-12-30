# 星の窓  |  STAR WINDOW

星と月を 4×4 の盤に交互に置く 2 人用の対戦ゲームです。自分の駒を縦・横・斜めに 4 つ並べるか、隣り合う 2×2 の正方形を作ると勝ちです。盤が埋まってもどちらも揃わなければ引き分けです。

## 配布するファイル

- **クライアント**は [Main.cpp](Main.cpp) 1 本です。Siv3D のプロジェクトにコピーすればビルドできます。画像やフォントの追加は不要です。対戦には両者が接続できるサーバーが必要です。接続先は冒頭の `ServerHost` で指定します。
- **サーバー**は [worker/index.ts](worker/index.ts) と、部屋やレート制限の設定を持つ [wrangler.jsonc](worker/wrangler.jsonc) の 2 ファイルです。Wrangler が使える環境では、両方を同じフォルダに置き、そこで `wrangler dev --local --ip 127.0.0.1 --port 8787` を実行します。
- 以下の npm の手順も使えるようにするには [package.json](worker/package.json) と [package-lock.json](worker/package-lock.json) を加えます。型検査用の [tsconfig.json](worker/tsconfig.json) と [自動テスト](worker/test/) はゲームの実行には不要です。`node_modules/` や `.wrangler/` は配布物に含めないでください。

## 1 台で対戦する

[単独作例の開発環境](../../README.md#単独作例をビルドして実行)と Node.js 22.19.0 以上、npm が必要です。ゲームは Siv3D の同梱フォントと図形描画を使います。サーバーは Wrangler でローカル実行するので、Cloudflare アカウントや支払い情報は不要です。

1. リポジトリのルートからサーバーを起動します。`nvm` を使う場合は、`cd` の直後に `nvm install` を実行すると [.nvmrc](worker/.nvmrc) のバージョンを使えます。

   ```sh
   cd app-dev/samples/StarWindow/worker
   npm ci
   npm run dev
   ```

   `Ready on http://127.0.0.1:8787` と表示されたら、このターミナルを開いておきます。依存関係が変わらなければ次回から `npm ci` は省けます。

2. 別のターミナルでリポジトリのルートから次を実行します。最初の画面が開いたら、もう 1 つのターミナルでも同じコマンドを実行します。Windows では VS x64 開発者シェルで `python3` を `python` に置き換えます。

   ```sh
   python3 app-dev/run.py app-dev/samples/StarWindow/Main.cpp
   ```

3. 片方で「部屋を作る」→「コードをコピー」、もう片方で「招待コードで参加」→「貼り付け」→「参加する」を選びます。8 文字の英数字を直接入力して Enter でも参加できます。ハイフンは不要で、Backspace で 1 文字消せます。
4. 部屋を作った星が先手です。「あなたの番です」と表示されたら空きマスをクリックします。勝った 4 マスが線で結ばれ、両者が再戦を希望すると先手が交代します。「退出する」または Esc で退出確認が開きます。終了後はサーバーのターミナルで Ctrl+C を押します。

たとえば左上を 1、右下を 16 として横に番号を振り、**星 1 → 月 13 → 星 2 → 月 15 → 星 5 → 月 11 → 星 6** と置くと、星が左上の正方形で勝ちます。

## 通信の流れ

- クライアントの `Game::frame()` は毎フレーム `Connection::update()` で非同期通信の結果を確認します。通信待ちの間も描画を続けます。
- Worker は `POST /rooms` で部屋を作り、`POST /join` で招待コードを受け取ります。席ごとに参加券を 1 回だけ発行します。`/rooms/{code}/ws` への接続時は `X-Room-Ticket` ヘッダで渡します。招待コードを知る人が先着で 2 席目を取れるので、対戦相手にだけ知らせてください。
- 部屋ごとの Durable Object `Room` は SQLite に盤面、席、期限を保存します。`play()` で手番、マス、勝敗を判定し、操作番号と盤面の版で二重反映を防ぎます。着手・再戦・接続状態の変化に応じて盤面全体を通知します。定期的なポーリングやゲーム用の常時タイマーは使いません。
- 一時的な切断中は対戦を止めます。ゲームを開いたままなら、同じ参加券で間隔を延ばしながら 1 部屋につき最大 5 回再接続します。確認が届かなかった操作は再送せず、復帰時の盤面を採用します。退出やアプリ終了で参加券を破棄した場合は、新しい部屋を作ってください。

## 利用量を抑える仕組み

| 対象 | サンプルでの制限 |
|---|---|
| 部屋 | 2 席のみ。作成後 10 分以内に相手が入室しなければ終了。終局後は再戦成立まで 5 分、再戦を含めて作成から最長 60 分 |
| HTTP | 同じ IP から 1 分あたり作成 5 回、参加 20 回、WebSocket 接続 30 回。入室用の本文は 4 KiB まで |
| WebSocket | 1 通 4 KiB まで。1 接続で 1 秒間に 6 通目、または不正な操作が 3 回連続すると切断 |
| 待機時 | WebSocket Hibernation を使い、部屋の期限をアラームに登録。期限切れの操作は拒否し、アラームで接続を閉じて保存データを削除 |

期限はサーバーで判定します。ローカル実行では、すでに再入室できなくなっていても、開いている画面に切断通知が届くまでさらに 10 秒ほどかかる場合があります。

[Wrangler 設定](worker/wrangler.jsonc)は `workers.dev` とプレビュー URL を無効にしており、`npm run dev` は `127.0.0.1` のみで待ち受けます。ローカルの `.wrangler/` には参加券を含む状態が残り、アクセスログには招待コードが出ます。どちらも共有しないでください。

公開を検討する場合は、ほかのサービスから分けたアカウントで **Workers Free** と SQLite 版 Durable Objects を使うことを推奨します。無料枠を使い切ると同一アカウント内の処理が失敗し得ます。レート制限は拠点ごとの概算で、有料プランでの料金の上限は保証しません。管理用の API トークンはゲームに含めず、接続には HTTPS と WSS を使います。

- [Workers の制限](https://developers.cloudflare.com/workers/platform/limits/)・[Durable Objects の料金と上限](https://developers.cloudflare.com/durable-objects/platform/pricing/)
- [Rate Limiting の適用範囲](https://developers.cloudflare.com/workers/runtime-apis/bindings/rate-limit/)・[WebSocket Hibernation](https://developers.cloudflare.com/durable-objects/best-practices/websockets/)

## 自動テスト

`npm run dev` を起動したまま、別のターミナルでリポジトリのルートから実行します。サーバーへの接続が必要なのは最後のテストだけです。

```sh
cd app-dev/samples/StarWindow/worker
npm run check
npm test
npm run test:room
```

[ルールのテスト](worker/test/game.test.ts)では全 19 通りの勝ち方、引き分け、無効な手、再戦などを確認します。[対戦テスト](worker/test/room.test.ts)はローカルの Worker に 2 人分の WebSocket をつなぎ、参加券・定員・通信量の制限、切断からの復帰、重複操作、終局、先手交代まで確認します。短時間に繰り返して HTTP 429 が返った場合は、1 分待ってから再実行してください。
