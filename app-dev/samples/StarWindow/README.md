# 星の窓  |  STAR WINDOW

星と月を 4×4 の盤に交互に置く 2 人用の対戦ゲームです。自分の駒を縦・横・斜めに 4 つ並べるか、隣り合う 2×2 の正方形を作ると勝ちです。盤が埋まってもどちらも揃わなければ引き分けです。

| 試したいこと | 用意するもの |
|---|---|
| [1 台で対戦する](#1-台で対戦する) | 手元のサーバー 1 つとゲーム画面 2 つ。Cloudflare アカウントは不要です。 |
| [インターネットで対戦する](#インターネットで対戦する) | 開発者が用意する Cloudflare Worker 1 つと、同じ接続先を設定したアプリ 2 つ。遊ぶ人のログインは不要です。 |

クライアントは [Main.cpp](Main.cpp) 1 本です。Siv3D v0.8 のプロジェクトにコピーしてビルドできます。画像やフォントの追加は不要です。既定の接続先は `127.0.0.1:8787` で、共用の公開サーバーはありません。

## 1 台で対戦する

[単独作例の開発環境](../../README.md#単独作例をビルドして実行)と Node.js 22.19.0 以上、npm を用意します。Windows では Visual Studio の x64 開発者シェルで `python3` を `python` に置き換えます。

1. リポジトリのルートからサーバーを起動します。`nvm` を使う場合は、`cd` の直後に `nvm install` を実行すると [.nvmrc](worker/.nvmrc) のバージョンを使えます。

   ```sh
   cd app-dev/samples/StarWindow/worker
   npm ci
   npm run dev
   ```

   `Ready on http://127.0.0.1:8787` と表示されたら、このターミナルを開いておきます。依存関係が変わらなければ次回から `npm ci` は省けます。

2. 別のターミナルでリポジトリのルートから次を実行します。最初の画面が開いたら、もう 1 つのターミナルでも同じコマンドを実行します。

   ```sh
   python3 app-dev/run.py app-dev/samples/StarWindow/Main.cpp
   ```

3. 両画面の左下に **LOCAL** と表示されたら、[対戦を始めます](#遊び方)。遊び終えたら、サーバーのターミナルで Ctrl+C を押します。

## 遊び方

1. 片方で「部屋を作る」→「コードをコピー」を選び、招待コードを相手だけに伝えます。もう片方で 10 分以内に「招待コードで参加」→「貼り付け」→「参加する」を選びます。8 文字の英数字を直接入力して Enter でも参加できます。ハイフンは不要で、Backspace で 1 文字消せます。
2. 部屋を作った星が先手です。「あなたの番です」と表示されたら空きマスをクリックします。勝った 4 マスが線で結ばれます。「もう一度遊ぶ」で再戦を申し込み、相手が「再戦に応じる」を選ぶと先手が交代します。
3. 「退出する」または Esc で退出確認を開きます。対戦中にウィンドウを閉じたときも確認が出ます。

たとえば左上を 1、右下を 16 として横に番号を振り、**星 1 → 月 13 → 星 2 → 月 15 → 星 5 → 月 11 → 星 6** と置くと、星が左上の正方形で勝ちます。

## インターネットで対戦する

開発者 1 人が [Cloudflare](https://dash.cloudflare.com/) で **Workers Free** のアカウントを用意します。ほかのサービスと無料枠を分けるには専用のアカウントを使います。公開中は招待コードを持たない人も部屋を作れるので、[利用量の制限](#利用量を抑える仕組み)を確認してください。

### 1. 自分の Worker を用意する

サーバー用コマンドは [worker/](worker/) で実行します。初回は [ローカル対戦](#1-台で対戦する)と同じ環境で `npm ci` を実行します。ローカル対戦で済ませてあれば省けます。

1. [`npx wrangler login --device`](https://developers.cloudflare.com/workers/wrangler/commands/general/#login) を実行し、表示された URL でコードを入力して Wrangler を許可します。`npx wrangler whoami` で対象アカウントを確認します。初めて使う場合は、Cloudflare の **Workers & Pages** で [workers.dev のサブドメイン](https://developers.cloudflare.com/workers/configuration/routing/workers-dev/) を設定します。
2. [wrangler.jsonc](worker/wrangler.jsonc) を同じフォルダに `wrangler.online.jsonc` という名前でコピーします。コピーの `name` に、同じアカウントで使っていない Worker 名を英小文字・数字・ハイフンで指定し、`workers_dev` を `true` にします。`preview_urls` は `false` のままです。SQLite 版 Durable Objects とレート制限の設定は引き継ぎます。
3. 1 行目で公開前のビルドを確認し、2 行目で [デプロイ](https://developers.cloudflare.com/workers/wrangler/commands/workers/#deploy) します。同じ名前で再実行すると、その Worker が更新されます。

   ```sh
   npx wrangler deploy --config wrangler.online.jsonc --strict --dry-run
   npx wrangler deploy --config wrangler.online.jsonc --strict
   ```

### 2. 両者の接続先をそろえる

[Main.cpp](Main.cpp) を作業用にコピーし、冒頭の `ServerHost` をデプロイ結果の **ホスト名だけ** に変更します。`https://` やパス、末尾の `/` は含めません。たとえば出力が `https://my-star-window.my-subdomain.workers.dev` なら次のようにします。

```cpp
constexpr StringView ServerHost = U"my-star-window.my-subdomain.workers.dev";
```

このファイルから両者のアプリをビルドします。`app-dev/run.py` を使う場合は、引数をコピー先の `Main.cpp` のパスに替えます。オンラインでは HTTPS と WSS が選ばれます。Cloudflare の管理用 API トークンはアプリに含めないでください。

両画面の左下に **ONLINE** と表示されたら、[遊び方](#遊び方)に沿って入室し、最初の一手が両方に表示されることを確認します。**ONLINE** は接続先の種類を示します。ブラウザでトップページを開くと `404` が返るのは、この Worker がゲーム用の API だけを提供しているためです。

### 3. テスト後に公開を止める

両者が退出したら、`wrangler.online.jsonc` の `workers_dev` を `false` に戻し、`preview_urls` も `false` のまま、同じ名前で再デプロイします。

```sh
npx wrangler deploy --config wrangler.online.jsonc --strict
```

Cloudflare の **Workers & Pages → 対象の Worker → Settings → Domains & Routes** で [workers.dev の無効化](https://developers.cloudflare.com/workers/configuration/routing/workers-dev/#disabling-workersdev) を確認します。クライアントからホスト名を消すだけでは公開は続きます。再開には同じ設定で `workers_dev` を `true` にして再デプロイします。

## 退出・切断・時間切れ

| 状況 | 画面と操作 |
|---|---|
| 参加できない | コードの間違い、満室、期限切れ、アクセス集中などの案内が出ます。「コードを入力し直す」を選ぶと入力欄が空になります。 |
| 相手が来る前に取り消す | 「部屋を閉じる」で招待を取り消します。続けて遊ぶには新しい部屋を作ります。 |
| 対戦中に退出する | 自分はタイトルに戻ります。相手には「相手が退出しました」と表示され、勝敗はつきません。 |
| 勝敗が決まった後に退出する | 相手の画面には最後の盤面と勝敗が残ります。再戦を申し込んでいても、退出の案内と「タイトルへ戻る」に切り替わります。引き分けも同じです。 |
| 通信が途切れる | 自分の画面には再接続の試行回数、相手の画面には復帰を待つ残り時間が表示されます。ゲームを開いたまま待つと自動で復帰を試みます。 |
| 待ち時間や部屋の期限が過ぎる | 終了理由を確認して「タイトルへ戻る」を選びます。決着済みの試合結果はそのままです。 |

## 通信の流れ

- クライアントは毎フレーム非同期通信の結果を確認します。通信待ちの間も入力と描画を続けます。
- Worker は `POST /rooms` で部屋を作り、`POST /join` で招待コードを受け取ります。席ごとに参加券を 1 回だけ発行します。`/rooms/{code}/ws` への接続時は `X-Room-Ticket` ヘッダで渡します。招待コードを知る人が先着で 2 席目を取れるので、対戦相手にだけ知らせてください。
- 部屋ごとの Durable Object `Room` は SQLite に盤面、席、期限を保存します。`play()` で手番、マス、勝敗を判定し、操作番号と盤面の版で二重反映を防ぎます。着手・再戦・接続状態の変化に応じて盤面全体を通知します。定期的なポーリングやゲーム用の常時タイマーは使いません。
- 退出や通常のウィンドウ終了では `leave` を送り、最長 2 秒だけ応答を待ちます。サーバーは最後の盤面に終了理由 `end` を添えて通知し、部屋を閉じます。強制終了や通信障害などで通知が届かなければ、サーバーは切断を検知した時点から復帰を待ちます。
- 一時的な切断中は対戦を止めます。同じ参加券で間隔を延ばしながら 1 部屋につき最大 5 回再接続します。確認が届かなかった操作は再送せず、復帰時の盤面と操作番号で反映を確認します。アプリを終了すると参加券は失われます。

## 利用量を抑える仕組み

| 対象 | サンプルでの制限 |
|---|---|
| 部屋 | 2 席のみ。作成後 10 分以内に相手が入室しなければ終了。終局後は再戦成立まで 5 分、再戦を含めて作成から最長 60 分 |
| 接続待ち | 2 席目の参加券発行後、両者の接続が揃うまで最長 60 秒。一時切断後の復帰も最長 60 秒。再戦や部屋の期限が先ならその時点で終了 |
| HTTP | 同じ IP から 1 分あたり作成 5 回、参加 20 回、WebSocket 接続 30 回。入室用の本文は 4 KiB まで |
| WebSocket | 1 通 4 KiB まで。1 接続で 1 秒間に 6 通目、または不正な操作が 3 回連続すると切断 |
| 待機時 | WebSocket Hibernation を使い、部屋の期限をアラームに登録。期限切れの操作は拒否し、アラームで接続を閉じて保存データを削除 |

期限はサーバーで判定します。各通知の `limit` と `remainingMs` から、クライアントが残り時間の目安を表示します。表示がゼロになったら操作を止め、サーバーの応答を確認します。

[Wrangler 設定](worker/wrangler.jsonc)は `workers.dev` とプレビュー URL を無効にしており、`npm run dev` は `127.0.0.1` のみで待ち受けます。ローカルの `.wrangler/` には参加券を含む状態が残り、アクセスログには招待コードが出ます。どちらも共有しないでください。

無料枠を使い切ると、同じアカウントの [Workers](https://developers.cloudflare.com/workers/platform/limits/) や [Durable Objects](https://developers.cloudflare.com/durable-objects/platform/pricing/) の処理が失敗する場合があります。[レート制限](https://developers.cloudflare.com/workers/runtime-apis/bindings/rate-limit/) は拠点ごとの概算で、有料プランでの料金の上限は保証しません。同じアカウント内で別の Worker と `namespace_id` が重複するとカウンターを共有します。

## 配布するファイル

- **対戦に参加する人へ**　接続先を設定してビルドしたアプリを渡します。Siv3D v0.8 のビルド環境がある人には、設定済みの [Main.cpp](Main.cpp) だけを渡せます。
- **サーバーも動かす人へ**　[worker/index.ts](worker/index.ts) と [wrangler.jsonc](worker/wrangler.jsonc) を同じフォルダに置きます。Wrangler が使える環境では、そこで `wrangler dev --local --ip 127.0.0.1 --port 8787` で起動できます。
- **npm の手順も使う場合**　[package.json](worker/package.json) と [package-lock.json](worker/package-lock.json) を加えます。型検査と自動テストには [tsconfig.json](worker/tsconfig.json) と [test/](worker/test/) も必要です。

サンプルを一般に配るときは `ServerHost` を既定のローカル接続先にして、個人用の `wrangler.online.jsonc`、`.wrangler/`、`node_modules/`、ログや認証情報を含めないようにします。

## 自動テスト

`npm run dev` を起動したまま、別のターミナルでリポジトリのルートから実行します。サーバーへの接続が必要なのは最後のテストだけです。

```sh
cd app-dev/samples/StarWindow/worker
npm run check
npm test
npm run test:room
```

[ルールと期限のテスト](worker/test/game.test.ts)では全 19 通りの勝ち方、引き分け、無効な手、再戦、切断中の各期限と最終盤面を確認します。[対戦テスト](worker/test/room.test.ts)ではローカルの Worker に 2 人分の WebSocket をつなぎ、参加券・定員・通信量の制限、切断からの復帰、重複操作、終局、先手交代を確認します。招待の取り消し、対戦中の退出、2 試合目の再戦申込後の退出も検証します。短時間に繰り返して HTTP 429 が返った場合は、1 分待ってから再実行してください。
