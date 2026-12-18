# HTTP 通信

ゲームでは [SimpleHTTP](../../Siv3D/include/Siv3D/SimpleHTTP.hpp) の `Async` 版を使い、
[AsyncHTTPTask](../../Siv3D/include/Siv3D/AsyncHTTPTask.hpp) をフレームをまたいで保持します。
同期版の `Get()` や `Save()`、完了前の `task.get()` は呼び出し元を止めます。
現在は HTTP/1.1 に対応し、multipart 送信と SSE の逐次受信は未実装です。

## フレームを止めずに JSON を読む

リポジトリのルートで、次の 2 行を別々のターミナルで順に実行します。Windows では `python3` を `python` に読み替えます。
1 行目で[サンプルデータ](../../Test/data/json/sample.json)を手元だけで配信し、2 行目で[作例を実行](../README.md#単独作例をビルドして実行)します。
「設定 😀」が表示されます。R キーで再取得、C キーで中止を要求します。試し終えたらサーバーを Ctrl+C で止めます。

```sh
python3 -m http.server 18808 --bind 127.0.0.1 --directory Test/data/json
python3 app-dev/run.py app-dev/guides/http.md
```

```cpp
# include <Siv3D.hpp>

void ShowTitle(const HTTPResult& r)
{
    if (not r)
    {
        Print << r.error().code;
    }
    else if (not r->isOK())
    {
        Print << U"HTTP " << r->getStatusCodeInt();
    }
    else if (const auto json = r->getAsJSON())
    {
        const auto title = json->find(U"/title"_jsonPointer);
        Print << (title && title->isString() ? title->getString() : U"タイトルなし");
    }
    else
    {
        Print << U"JSON を読み取れません";
    }
}

void Main()
{
    const auto fetch = []
    {
        return SimpleHTTP::GetAsync(U"http://127.0.0.1:18808/sample.json", { .allowHTTP = true });
    };
    auto task = fetch();

    while (System::Update())
    {
        if (KeyR.down() && (not task.isValid())) { task = fetch(); }
        if (KeyC.down()) { task.cancel(); }
        if (task.isReady()) { ShowTitle(task.get()); }
    }
}
```

- `isValid()` は要求開始から結果を受け取るまで真です。`isReady()` には失敗や中止も含みます。`get()` で一度取り出すとタスクは空になります。
  未完了のタスクを破棄・上書きすると中止を要求します。毎フレーム再送しないようにします。
- `!r` は入力・通信・保存などの失敗です。受信を完了した 404 や 429 は [応答](../../Siv3D/include/Siv3D/HTTPResponse.hpp)があり、
  エラー本文も読めます。`isOK()` は 200、`isSuccessful()` は 2xx です。
- `getAsJSON()` は呼ぶたびに解析します。結果を保持して[必要な項目と型](json.md#配列から必要な値を取り出す)を確認します。
  送信時の JSON 変換も呼び出し側で行うので、大きなデータの変換時間に注意してください。

## 送信と保存

次の各式の戻り値を上の例と同じように `task` に保持します。`payload` は直列化前の `JSON`、`blob` は `Blob` です。

| 目的 | タスクの作り方 |
|---|---|
| JSON を送信 | `SimpleHTTP::PostJSONAsync(url, payload, { .bearerToken = token })` |
| バイト列を送信 | `SimpleHTTP::PostAsync(url, std::move(blob))` |
| PUT で更新 | `SimpleHTTP::SendAsync({ .method = HTTPMethod::Put, .url = url, .body = std::move(blob) })` |
| ファイルをダウンロード | `SimpleHTTP::SaveAsync(url, U"cache/map.zip", { .overwrite = false })` |
| JSON を送り、返ってきた音声を保存 | `SimpleHTTP::PostJSONAsync(url, payload, { .bearerToken = token, .saveTo = U"cache/voice.wav" })` |

**保存成功は `r && r->isSaved()` で判断します。** 進捗を表示するときは `task.getProgress().downloadTotalBytes` が既知かつ正のときだけ割合を計算します。
受信量が予定量に達しても、保存が終わったとは限りません。
保存時に必要な親ディレクトリが作られ、既定では既存ファイルを置き換えます。保存後は `r->savedPath()` を使います。
保存した本文はメモリに残りません。206 や 404、`Content-Range` 付きの 200 は保存されず、上限内で本文を読めます。
形式の検証が必要な素材は別のパスに保存し、確認後に使います。大きな素材は [HTTPOptions](../../Siv3D/include/Siv3D/HTTPRequest.hpp) の
`maxResponseBytes`（既定はメモリ 16 MiB、ファイル 512 MiB）と `timeout` を確認します。

## 接続先と認証

- 既定は HTTPS・直接接続です。上の `.allowHTTP = true` はローカル試験用です。検索語は `U"?q=" + PercentEncode(keyword)` のように値だけを変換します。
  `.bearerToken` には `Bearer ` を除いた値を渡します。配布アプリにサービス共通の長期鍵を埋め込まず、署名付き URL やヘッダもログに残しません。
- リダイレクトは既定で追いません。GET / HEAD で同じオリジンだけを許すには `.redirects = HTTPRedirect::SameOrigin` を指定します。
  投稿後に 302 / 303 で別の配信元から結果を取得する仕様なら、`r->getRedirectURL(U"https://cdn.example.com")` で許可先を確認し、
  値があれば認証を引き継がず新しい GET を送ります。中止やタイムアウトの後も、投稿が処理済みの可能性があります。

## v0.6 からの移行

- `SimpleHTTP::LoadAsync(url)` は `SimpleHTTP::GetAsync(url)` に、ポインタと長さによる POST は上の `PostAsync` / `PostJSONAsync` に移します。
- `task.getResponse()`、`task.getAsJSON()`、`task.getBlobReader()` の代わりに、`auto r = task.get();` で結果を一度取得します。
  成功を確認してから `r->getAsJSON()` や `Image{ r->bodyReader() }` を使います。Reader の使用中は応答を保持し、本文を移動しません。
