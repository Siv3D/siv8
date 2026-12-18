# HTTP クライアントの設計・実装計画

**v0.8 向けに一部実装済み。** Windows x64 と macOS arm64 を対象とする。
[現在の実装](../README.md#http-クライアント)では、GET、POST、JSON、汎用メソッド、非同期タスクと中止、
[ファイルへの直接保存](../README.md#ファイルへの直接保存)を扱う。Windows では [libcurl の静的ライブラリ](../../development/third-party.md#libcurl)を同梱する。
[multipart と SSE](#ファイル送信と逐次受信) は未採用。OpenAI のサービス固有処理は別件とする。

[呼び出し例](#呼び出し例と移行) / [旧版の検証](#旧版で確認したこと) / [クレジット](#クレジットの継承) / [ライブラリ比較](#ライブラリの選定) /
[安全な既定値](#安全な既定値) / [事前実験](#事前実験で確認した挙動) / [実装順と判定条件](#実装順と判定条件) / [ローカル検証](#ローカル検証) / [未決事項](#公開前に決めること)

## 呼び出し例と移行

### フレーム中にスコアを送る

送信先は例示用。実際に投稿するときは自分のサーバーの URL に置き換える。

```cpp
# include <Siv3D.hpp>

void Main()
{
    JSON score;
    score[U"points"] = 1200;
    AsyncHTTPTask task;

    while (System::Update())
    {
        if (SimpleGUI::Button(U"スコアを送信", { 20, 20 }, (not task.isValid())))
        {
            task = SimpleHTTP::PostJSONAsync(U"https://example.com/scores", score);
        }

        if (KeyC.down())
        {
            task.cancel();
        }

        if (task.isReady())
        {
            auto r = task.get();
            if (not r)                         // 通信中断、期限切れなど
            {
                Print << r.error().code;
            }
            else if (r->isSuccessful())        // 201 や 204 も含む
            {
                Print << U"送信成功";
            }
            else                               // 429 や 503 の本文も読める
            {
                Print << U"HTTP " << r->getStatusCodeInt();
            }
        }
    }
}
```

`AsyncHTTPTask task;` は空。送信すると `isValid()` が真になり、結果未回収の間はボタンを無効にする。
`isReady()` は完了から `get()` で 1 回取り出すまで真。取得後は空に戻り、次のフレームで再び送信できる。
[旧チャットの UI](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/openai.md#L200-L230)のように待機中の表示を出す条件は `task.status() == AsyncTaskStatus::Running`。
タイムアウトや中止でも、すでにサーバーで加点された可能性がある。

### JSON を送って JSON を読む

小さい応答を扱うツールやワーカースレッドでの同期例。`endpoint`、`payload`、`token` は呼び出し側が用意する。
`PostJSON` は送信形式を指定する。返事は音声や空本文でもよい。

```cpp
auto r = SimpleHTTP::PostJSON(endpoint, payload, { .bearerToken = token });
if (r && r->isOK())
{
    if (auto json = r->getAsJSON())
    {
        UseReply(*json); // アプリ側で項目と型を確認
    }
}
```

`r` は通信と指定した出力処理の結果、`isOK()` は 200、`getAsJSON()` は本文の解析結果。
`401` ならログインの案内、`429` なら `r->headers().first("Retry-After")` の確認など、応答に合わせて分岐できる。
配布アプリにサービス共通の長期鍵を埋め込まない。必要なら自前のサーバーで保持し、アプリには短命な権限だけを渡す。

### よく使う操作の対応

| v0.6.16 | v0.8 | 移行時の注意 |
|---|---|---|
| `SimpleHTTP::LoadAsync(url)` | `SimpleHTTP::GetAsync(url)` | 保存先の省略でメモリに受ける。初回は `GetAsync` に統一 |
| `SimpleHTTP::Save(url, path)` | `auto r = SimpleHTTP::Save(url, path);` | 親ディレクトリを用意し、`r && r->isSaved()` で判定。上書き禁止なら第 3 引数に `{ .overwrite = false }` |
| `SimpleHTTP::SaveAsync(url, path)` | `auto t = SimpleHTTP::SaveAsync(url, path);` | [完了後に結果を取得](../README.md#ファイルへの直接保存)。進捗だけでファイルを開かない |
| `SimpleHTTP::Load(url, writer)` | `auto r = SimpleHTTP::Get(url);` | `r->body()` が所有するバイト列を使う。旧 writer への追記は明示する |
| `SimpleHTTP::GetAsync(url, headers)` | `SimpleHTTP::GetAsync(url, { .headers = headers })` | ヘッダを名前と値の順序付き列にする。旧 `HashTable` は要素を移す |
| `PostAsync(url, headers, json.data(), json.size())` | `SimpleHTTP::PostJSONAsync(url, payload, { .bearerToken = token })` | `payload` は直列化前の `JSON`。既製のバイト列には `PostAsync(url, std::move(bytes), options)` |
| `PostAsync(..., path)` を待って音声を保存 | `auto t = SimpleHTTP::PostJSONAsync(url, speech, { .bearerToken = token, .saveTo = path });` | 200 以外の返事を音声のパスへ書かない。200 でも音声データとしての妥当性は別途確認 |
| `task.getAsJSON()` | `task.get()` で結果を受け取ってから `r->getAsJSON()` | 解析結果は `Result`。ファイル保存時は必要に応じて保存先から `JSON::Load` する |
| `task.getResponse()` と `task.getBlobReader()` | `auto r = task.get();` の後に `Image{ r->bodyReader() }` | `r && r->isOK()` を確認してから復号。結果を保持している間だけ Reader が有効 |
| `HTTPStatusCode::Invalid` / `OK` | `!r` / `HTTPStatusCode::Ok` | `!r` の理由は `r.error()` にある。旧 `isSucceeded()` だけで HTTP 成功を判定しない |

### 公式ランキング作例の移行

[Leaderboard の要求作成](https://github.com/Siv3D/Siv3D-Samples/blob/main/Samples/Leaderboard/Main.cpp#L92-L122)は
名前と得点をクエリに入れて空の POST を送る。[登録成功後の一覧更新](https://github.com/Siv3D/Siv3D-Samples/blob/main/Samples/Leaderboard/Main.cpp#L218-L260)は別の GET。
[サーバーの処理](https://github.com/Siv3D/Siv3D-Samples/blob/main/Samples/Leaderboard/Leaderboard.gs#L129-L190)はスコアを記録してから Content Service で返答する。
[Google の仕様](https://developers.google.com/apps-script/guides/content#redirects)では、返答は `script.googleusercontent.com` の一度限りの URL に転送される。
転送先のオリジン（スキーム・ホスト・実効ポートの組）が異なるため、同一オリジン限定の自動追従では取得できない。

次は投稿タスクの完了時に、アプリが許可した転送先へ一度だけ結果を取りに行く部分。`postTask` と `replyTask` は別々に保持する。

```cpp
if (postTask.isReady())
{
    auto r = postTask.get();
    if (r && ((r->getStatusCode() == HTTPStatusCode::Found)
           || (r->getStatusCode() == HTTPStatusCode::SeeOther)))
    {
        if (auto url = r->getRedirectURL(U"https://script.googleusercontent.com"))
        {
            replyTask = SimpleHTTP::GetAsync(*url);
        }
    }
}
```

- `getRedirectURL(allowedOrigin)` は元の要求 URL を基準に単一の Location を解決する。転送コードで、指定した HTTPS オリジンと完全一致した場合だけ `Optional<URL>` に所有して返す。文字列の前方一致や末尾一致は使わず、重複・不正な Location は拒否。自動追従と同じ URL 検査を使う。この関数自体は通信しない。
- [302・303](https://www.rfc-editor.org/rfc/rfc9110.html#section-15.4.3) を受けた場合の移行例であり、Google が常に特定のコードを返すとは仮定しない。307・308 を GET に変換しない。新規 GET に投稿時の認証や本文を引き継がない。連続操作の全体期限はアプリが管理する。
- 直接 200 が返った場合も結果取得用 GET が成功した場合も、本文の `OK` を確認してから一覧を更新する。一覧の取得も必要なら同じ許可先を確認する。投稿後に返答を取得できなかったときは「登録結果を確認できません」と案内し、再投稿より先に一覧を再取得する。

## 旧版で確認したこと

旧 macOS SDK の `../siv3d_v0.6.16_macOS/include/Siv3D/` と [v0.6.16 タグ](https://github.com/Siv3D/OpenSiv3D/tree/v0.6.16/Siv3D)のヘッダ・実装を照合した。以下はデスクトップ版のソースから読める動作で、現行の外部サービスの仕様や実際に起きた事故を推定するものではない。

### HTTP の入口と実装

- [SimpleHTTP.hpp](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/SimpleHTTP.hpp#L24-L149) の `Save` / `Load`、ヘッダ付き GET / POST と `Async` 版は出力先まで短く書ける。
  [AsyncHTTPTask.hpp](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/AsyncHTTPTask.hpp#L67-L143) にはすでにキャンセル、進捗、Blob、JSON がある。
  [非同期 POST は本文も所有済み](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/AsyncHTTPTask/AsyncHTTPTaskDetail.cpp#L61-L97)で、ローカル変数を渡すと直ちに寿命が切れるという問題はない。
- [HTTPResponse.hpp](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/HTTPResponse.hpp) と[判定の実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/HTTPResponse/SivHTTPResponse.cpp#L119-L205)も有効な応答（100～599）、2xx、200 を区別する。
  一方、[非同期の Succeeded](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/AsyncHTTPTask/AsyncHTTPTaskDetail.cpp#L317-L368) は libcurl の転送成功を表し、404 でも成立しうる。通信失敗は空応答とログになり、呼び出し側から原因を分けにくい。
- [旧タスクの中止と破棄](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/AsyncHTTPTask/AsyncHTTPTaskDetail.cpp#L99-L137)では `cancel()` と `Downloading` 中の最終破棄が `wait()` する。
  `isReady()` の説明は「1 度だけ」だが、[future の照会](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/detail/AsyncTask.ipp#L55-L67)は消費しない。`getResponse()` が結果を消費するまで真が続く。
- [同期 GET / POST](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/SimpleHTTP/SivSimpleHTTP.cpp#L110-L253)と非同期で easy ハンドルの生成・破棄、ヘッダ構築、リダイレクト追従が重複する。[初期化を共有](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Network/CNetwork.cpp#L29-L62)してもハンドルをまたぐ接続プールは用意していない。
  POST サイズは `long` に変換するため Windows x64 でも 32 bit の範囲を超える値が問題になる。
- [同期](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/SimpleHTTP/SivSimpleHTTP.cpp#L33-L40)・[非同期](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/AsyncHTTPTask/AsyncHTTPTaskDetail.cpp#L28-L35)とも writer の書き込み実数を捨て、入力長を返す。
  [同期保存](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/SimpleHTTP/SivSimpleHTTP.cpp#L75-L95)も [非同期保存](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/AsyncHTTPTask/AsyncHTTPTaskDetail.cpp#L61-L89)も最初に[既定で切り詰める writer](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/BinaryWriter.hpp#L30-L40)で本番パスを開く。通信失敗時に消しても以前の内容は戻らない。
- [最終ヘッダを取り出す修正](https://github.com/Siv3D/OpenSiv3D/issues/958#issuecomment-1471391992)は反映済み。[空行で末尾を探す実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/HTTPResponse/SivHTTPResponse.cpp#L28-L55)では本文後の trailer との区別を要検証。ヘッダは一続きの文字列で、重複を保った名前検索は利用側の仕事だった。
- 公開口からタイムアウト、追従条件、上限、PUT / PATCH / DELETE を指定できず、multipart や SSE の組み立て・解釈も提供されない。
  任意バイトの POST や同期 `IWriter` での逐次処理には余地がある。TLS 検証無効や実際の鍵流出を示す根拠は確認していない。

[公式の HTTP 教材](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/http.md#L100-L527)と上のランキング作例で使うのは主にファイル保存と GET / POST。
旧 Image 内部の `LoadAsync` は `GetAsync` へ素直に置き換えられる。これらの例では独自 writer の直接出力も必要ないため、初回の互換 API からは両方を外す。
[進捗の表示例](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/http.md#L293-L358)を移すときは総量が既知かつ正のときだけ割り算し、0 バイトと未知は完了状態で表示を切り替える。

### OpenAI の利用側から分かる境界

[共通ヘッダ](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/OpenAICommon.cpp#L18-L23)は JSON と Bearer 認証を設定し、[待機間隔](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/OpenAICommon.hpp#L27-L28)は 5 ms。

| 利用箇所 | 旧コードで実際に行うこと | HTTP 側の改善と利用側に残す判断 |
|---|---|---|
| [Chat](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/SivOpenAIChat.cpp#L77-L137)・[Embedding](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/SivOpenAIEmbedding.cpp#L124-L192) | 同期では UTF-8 JSON → ポインタと長さ → `MemoryWriter` → `Blob` → `MemoryViewReader` → `JSON::Load`。200、401、その他、通信失敗をそれぞれ分岐。非同期は `PostAsync` の返却で済む | 書式化と応答解析の手順を短くし、エラー本文も取得可能にする。`choices` やベクトルの抽出、401 をどう案内するかはサービス側 |
| [Vision の画像](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/SivOpenAIVision.cpp#L44-L76)と[送受信](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/SivOpenAIVision.cpp#L172-L212) | URL または Base64 の data URI を JSON に含め、Chat と同じ手順で送る | JSON の余分な複製を省く。画像形式の選択と data URI はサービスの表現であり、multipart 不足を補うためと断定しない |
| [Image の複数枚](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/SivOpenAIImage.cpp#L78-L122)・[単一画像と非同期版](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/SivOpenAIImage.cpp#L155-L224) | 認証付き POST を待ち、結果の URL ごとに認証ヘッダなしの `LoadAsync` を並行開始。投入順に Sleep で待ち、成功分を復号。非同期版は全体を `Async` で包む | HTTP は並行数を制限。アプリは POST 完了後に取得先を確認し、新しい要求を開始。各フレームで完了したものを元の添字に格納し、順序、部分失敗、復号を管理する |
| [Speech](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/OpenAI/SivOpenAISpeech.cpp#L55-L87) | `PostAsync(..., path)` を Sleep で待ち、200 判定を `bool` で返す。エラー JSON が音声のパスに残りうる | 同期 POST 保存も旧版に存在し、Sleep は必須ではない。通知による待機と保存確定を共通化し、音声形式と再生可否は利用側で扱う |

## クレジットの継承

Siv3D の HTTP クライアントの原作者として **YASAI03** 氏を記す。
[GeoJSON.hpp](../../../Siv3D/include/Siv3D/GeoJSON.hpp)、[PPMDecoder.hpp](../../../Siv3D/include/Siv3D/ImageFormat/PPMDecoder.hpp)、[PPMEncoder.cpp](../../../Siv3D/src/Siv3D/ImageFormat/PPM/PPMEncoder.cpp) と同じく、各ファイル先頭の共通の著作権・MIT 表記を保ち、その末尾を次の形にする。

```cpp
//	Licensed under the MIT License.
//
//-----------------------------------------------
// Original author: YASAI03
//-----------------------------------------------
```

- **対象**は `Siv3D/src/Siv3D/HTTP/` などで libcurl を直接使う Siv3D 側のヘッダとソースすべて。[CurlRequest.hpp](../../../Siv3D/src/Siv3D/HTTP/CurlRequest.hpp)、[CurlRequest.cpp](../../../Siv3D/src/Siv3D/HTTP/CurlRequest.cpp)、[CHTTP.cpp](../../../Siv3D/src/Siv3D/HTTP/CHTTP.cpp) に記載した。
- **対象外**は libcurl に依存しない公開 API と、外部ライブラリ自身。移植済みの [URL.hpp](../../../Siv3D/include/Siv3D/URL.hpp) と [HTTPStatusCode.hpp](../../../Siv3D/include/Siv3D/HTTPStatusCode.hpp) は共通表記のみで、変更しない。
- **完了条件**は libcurl の型・定数・関数を使うファイルを両 OS で洗い出し、各ファイルの表記と位置を確認すること。後続の機能追加やファイル分割時も同様とする。

[試作版の Authors](https://github.com/Siv3D/OpenSiv3D_HTTPClient/blob/master/README.md#authors) の原文は `野菜ジュース`。
[試作ヘッダ](https://github.com/Siv3D/OpenSiv3D_HTTPClient/blob/master/HTTPClient.hpp)と[開発履歴](https://github.com/Siv3D/OpenSiv3D_HTTPClient/commits/master/)、
[移植方針](https://github.com/Siv3D/OpenSiv3D/issues/482#issuecomment-850557080)、
[PR #604](https://github.com/Siv3D/OpenSiv3D/pull/604/files)・[#605](https://github.com/Siv3D/OpenSiv3D/pull/605/files)、
[v0.6.16 AUTHORS](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/AUTHORS#L29)（`YASAI03`）で由来と表記を確認した。
[v0.6.5](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.5/Siv3D/include/Siv3D/SimpleHTTP.hpp)から [v0.6.16](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/SimpleHTTP/SivSimpleHTTP.cpp#L1-L10) までの公開タグで、移植対象 13 ファイルに HTTP 固有の著者コメントは確認できなかった。

## ライブラリの選定

[配布対象](../../../README.md#system-requirements)は Windows 10 1709 以降と macOS 14.6 以降。
両 OS で同じ通信の振る舞いを試験できること、証明書の信頼元を更新できること、依存物の保守範囲で選ぶ。

| 候補 | 使える仕組み | 採否を左右する点 |
|---|---|---|
| **両 OS で libcurl** | [multi の接続プール](https://everything.curl.dev/transfers/conn/reuse.html)、[待機解除](https://curl.se/libcurl/c/curl_multi_wakeup.html)、[MIME](https://curl.se/libcurl/c/curl_mime_init.html)、送受信コールバック。同期と並列のテストを共有できる | **メモリ送受信とファイル保存に採用**。TLS と名前解決の構成差を検証する必要がある。公開型に curl のヘッダ、ハンドル、エラー番号を出さない |
| Windows [WinHTTP](https://learn.microsoft.com/en-us/windows/win32/api/winhttp/nf-winhttp-winhttpopen) と macOS [URLSession](https://developer.apple.com/documentation/foundation/urlsession) | OS による保守、Windows の自動プロキシ、Apple のデータ・ファイル転送タスク。配布ライブラリを減らせる | OS の信頼設定や企業プロキシとの統合を最優先する場合の候補。[ハンドルを閉じた後](https://learn.microsoft.com/en-us/windows/win32/api/winhttp/nf-winhttp-winhttpclosehandle)と [cancel 後](https://developer.apple.com/documentation/foundation/urlsessiontask/cancel%28%29)も通知が届きうる。寿命、転送停止、ヘッダの表現、multipart を 2 実装で検証する負担がある |
| [Boost.Beast 1.88](https://www.boost.org/doc/libs/1_88_0/libs/beast/doc/html/beast/introduction.html) と Asio | 既存の Boost ヘッダを利用でき、HTTP/1 の細かな入出力を制御できる | 標準的な SSL stream には OpenSSL が必要。接続管理、再利用、証明書検証設定、multipart の構築を担う範囲が広い。初回のクライアント用途では見送る |

### 配布構成

[libcurl の依存ガイド](../../development/third-party.md#libcurl)にビルド設定と更新手順をまとめた。
Windows は [Schannel の OS 証明書ストア](https://curl.se/docs/sslcerts.html)を利用するビルド済みの静的ライブラリをリンクし、
macOS は OS 提供版を利用する。macOS の信頼元については以下も確認する。

- [Apple の macOS 14.6 配布タグ](https://github.com/apple-oss-distributions/distribution-macOS/tree/macos-146)が参照する `curl-158` は [8.7.1](https://github.com/apple-oss-distributions/curl/blob/curl-158/curl/include/curl/curlver.h#L35)。[ビルド設定](https://github.com/apple-oss-distributions/curl/blob/curl-158/xcconfigs/common.xcconfig#L15-L18)には非同期 DNS・MultiSSL・threadsafe、ヘッダには [poll / wakeup](https://github.com/apple-oss-distributions/curl/blob/curl-158/curl/include/curl/multi.h#L183-L203) と [プロトコル制限](https://github.com/apple-oss-distributions/curl/blob/curl-158/curl/include/curl/curl.h#L2185-L2190) がある。
- [CA ファイルの設定](https://github.com/apple-oss-distributions/curl/blob/curl-158/config_mac/curl_config.h#L8)は `/etc/ssl/cert.pem`。[Apple の選択処理](https://github.com/apple-oss-distributions/curl/blob/curl-158/curl/lib/vtls/vtls.c#L1451-L1477)は、指定がない場合に OpenSSL 互換実装を利用できればそちらを選び、なければ Secure Transport を選ぶ。Keychain の利用を前提にしない。
- 上記は公開ソースでの確認。最低 OS では実際のリンク、[curl_version_info](https://curl.se/libcurl/c/curl_version_info.html) が示す有効な TLS 実装（括弧内は非選択）、CA の取得元、証明書の受理・拒否も確認する。エンジンからプロセス全体の TLS バックエンドを切り替えない。

#### 共通の採否条件と保守

- **採否の分岐**は両 OS で TLS のホスト名・信頼検証、非同期 DNS、[初期化のスレッド安全性](https://curl.se/libcurl/c/threadsafe.html)、multi poll / wakeup、URL API、[プロトコル制限](https://curl.se/libcurl/c/CURLOPT_PROTOCOLS_STR.html)（7.85.0 で追加）がそろうこと。機能の下限と保守する版は別に判断する。
  macOS で条件を満たせなければ、まず macOS だけ URLSession に切り替えて共通テストで比較する。
  バージョン統一を重視する代案は両 OS に固定版を同梱し、macOS は OpenSSL と [Apple SecTrust](https://curl.se/docs/install.html) を明示する構成。上流は [8.15.0 で Secure Transport を削除](https://curl.se/ch/8.15.0.html)、SecTrust は 8.17.0 で追加。TLS ライブラリの更新・容量・ライセンスも増える。
- [依存更新手順](../../development/third-party.md#common-update-checklist)に従い、同梱する版、取得元、ハッシュ、再ビルド設定、[curl の原文ライセンス](https://curl.se/docs/copyright.html)と推移依存を ThirdParty.md、配布物、[LicenseList.hpp](../../../Siv3D/src/Siv3D/LicenseManager/LicenseList.hpp)へ反映する。上流の[セキュリティ告知](https://curl.se/docs/security.html)ごとに該当構成を判断し、静的版は修正後のアプリ再リンクまでを更新手順に含める。
  全要求の [CURLOPT_HTTP_VERSION](https://curl.se/libcurl/c/CURLOPT_HTTP_VERSION.html) に `static_cast<long>(CURL_HTTP_VERSION_1_1)` を渡す。HTTP/2 とそのための追加依存は今回の対象外。

## API とデータの所有権

### 要求を 1 つにまとめる

`SimpleHTTP::Send(HTTPRequest)` と `SendAsync(HTTPRequest)` を共通の入口にする。
`HTTPRequest` は `method`、`url`、`body`、`options` を所有する値。
`Get(url, options)`、`Post(url, Blob, options)`、`PostJSON(url, const JSON&, options)` と各 `Async` 版はそこへ集約し、`options` は省略可能にする。
`Save(url, path, options)` は `Get` の保存先指定版。`path` と `options.saveTo` の二重指定、空パス、埋め込み NUL、リソースへの保存は送信前に `InvalidRequest` とする。

```cpp
auto task = SimpleHTTP::SendAsync({
    .method = HTTPMethod::Put,
    .url = U"https://example.com/saves/1",
    .body = std::move(saveData), // Blob
    .options = { .headers = { { U"If-Match", etag } }, .timeout = 30s }
});
```

- メソッドは GET / HEAD / POST / PUT / PATCH / DELETE。GET / HEAD の本文と HEAD の保存先は拒否。空の POST と本文なしを区別する。[CUSTOMREQUEST](https://curl.se/libcurl/c/CURLOPT_CUSTOMREQUEST.html) はメソッド名しか変更しないため、送受信の設定を合わせる。Blob の既定は `application/octet-stream` とし、[POSTFIELDS のフォーム用既定値](https://curl.se/libcurl/c/CURLOPT_POSTFIELDS.html)を上書きする。
- [HTTPOptions](../../../Siv3D/include/Siv3D/HTTPRequest.hpp) は文字列・パスを所有し、ヘッダは `String` の名前と値の列。`saveTo` は `Optional<FilePath>` として、未指定と空パスを分ける。
- [URLView](../../../Siv3D/include/Siv3D/URL.hpp) と FilePathView は呼び出し中だけ借りる。`Blob` として受けた送信データはムーブ可能にし、コピーを望む場合は `Blob{ span }` で明示する。パスは受付時の作業ディレクトリを基準に固定し、ファイルはワーカーで開く。
- [JSON](../../../Siv3D/include/Siv3D/JSON.hpp) は子が親を借りる。[JSON の保存処理](../../../Siv3D/src/Siv3D/JSON/SivJSON.cpp)と `ContainsInvalid` の検査を共有する。入れ子の Invalid も拒否した上で、受付時に `formatUTF8Minified()` を 1 回だけ行い、内部の送信データが `std::string` を直接所有する。`application/json` を補い、矛盾する指定は拒否。変換失敗は `InvalidBody`。非同期でも直列化時間は呼び出し側にかかる。大きな Base64 入力は作成から送信開始までワーカーで行う。
- [IReader](../../../Siv3D/include/Siv3D/IReader.hpp) は位置や読み取り元の寿命を持ち、[IWriter](../../../Siv3D/include/Siv3D/IWriter.hpp) は部分書き込みを返しうる。初回は借用した任意の Reader / Writer を通信スレッドから呼ばない。
  小さいデータは [Blob](../../../Siv3D/include/Siv3D/Blob.hpp) に取り込み、必要なら受信後に `writer.writeBytes(r->body().subspan(0))` の実数を長さと比較する。
  既存の [MemoryWriter](../../../Siv3D/include/Siv3D/MemoryWriter.hpp) から送るときは `extractBlob()` で所有権を移せる。大容量はファイル経路を優先する。

### 結果と応答

`HTTPResult = Result<HTTPResponse, HTTPError>`。[Result](../../../Siv3D/include/Siv3D/Result.hpp) は `std::expected`。
同期は `HTTPResult`、非同期は `AsyncHTTPTask` を返す。非同期の入力・受付エラーもタスクの結果にする。URL とヘッダはワーカーで検査するため、すぐに Ready になるとは限らない。
`HTTPError::code` は `HTTPErrorCode` とし、`Formatter(FormatData&, HTTPErrorCode)` は原因名だけを出力する。

| 結果 | 利用側が受け取るもの |
|---|---|
| 最終応答を完全に受信 | 3xx、4xx、5xx も値側。`HTTPResponse` には暗黙の成功判定を設けない。`getStatusCode()` と `getStatusCodeInt()` で列挙名のない 299 等も数値を保持し、`isSuccessful()` 等は[現行の分類](../../../Siv3D/include/Siv3D/detail/HTTPStatusCode.ipp)を再利用 |
| 応答まで至らない、途中で失敗、または出力失敗 | `HTTPError` に原因、段階、取得済みなら最終ステータスとヘッダを保持。入力、受付上限、初期化、DNS、接続、TLS、期限、取り消し、プロトコル、転送中断、サイズ、ファイル入出力を分ける。200 を受け取った後でも、宣言長不足や chunked の終端欠落は失敗。部分本文を完全なデータとして渡さない |
| 本文を利用するときの失敗 | HTTP 結果は保持。`getAsJSON()` は `Result<JSON, HTTPBodyError>` でメモリ本文なし・空・解析失敗を区別する。成功には JSON の `null` も含む。保存済みのファイルを暗黙に再読込しない |

`body() const&` で所有 Blob を参照し、`body() &&` で取り出す。`bodyReader() const&` は [MemoryViewReader](../../../Siv3D/include/Siv3D/MemoryViewReader.hpp) を返す。借用を返す関数では `const&& = delete` で一時オブジェクトからの取得を禁止する。
保存成功時の `savedPath()` は絶対パス、未保存なら空。保存された本文はメモリ側で空となり、`getAsJSON()` は `NotInMemory` を返す。
JSON はオンデマンドで長さ付き `std::string_view` を `JSON::Parse` に渡し、`isInvalid()` で判定する。繰り返し使うときは解析結果を保持する。[コメント許容・重複キー](../../json/README.md#reading-application-data)も現行仕様に従う。通信サイズ上限だけで DOM の深さやメモリ量を保証しない。

## 通信と保存の設計

### 中止でフレームを止めない

1. [Siv3DEngine のコンポーネント](../../../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp)に小さな HTTP サービスを System より後、利用する側より前に置く。URL、要求の組み立て、ステータス判定は起動不要とする。初回受付でワーカーを開始し、ワーカー内で一度だけ `curl_global_init`。未使用時は常駐スレッドもフレームごとの処理も不要。
2. 短いロックで要求をキューへ入れる。通信ワーカーだけが multi と要求別 easy を操作し、`perform`、完了通知の回収、[poll](https://curl.se/libcurl/c/curl_multi_poll.html)を繰り返す。別スレッドからは要求追加・取消・保存処理の通知・終了時の wakeup だけを許し、破棄済み multi に触れない。通知は合流するのでキュー全体を確認する。完了した easy を外しても multi は残す。同期版は同じ要求の完了通知を待つ。描画更新や `Sleep` に依存しない。
3. [AsyncTask](../../../Siv3D/include/Siv3D/AsyncTask.hpp) は [std::async を使用](../../../Siv3D/include/Siv3D/detail/AsyncTask.ipp)し、破棄・ムーブ代入時に待つ場合がある。旧版でコピーして共有できた `AsyncHTTPTask` はムーブ専用にし、`AsyncTaskStatus` の `Invalid → Running → Ready → Invalid` に合わせる。`get()` は有効なタスクで 1 回、未完なら待つ。更新中は `isReady()` を先に見る。`getProgress()` は現在の要求の送受信済みバイト数と予定総量（未知なら `none`）を同じ時点の値で返す。リダイレクト先では進捗をリセットする。[旧 HTTPProgress](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/HTTPProgress.hpp)と同様に割合は強制しない。同じ公開ハンドルの操作は呼び出し側で直列化する。
4. `cancel()`・未完了ハンドルの破棄・ムーブ代入による旧タスクの解放は中止要求だけを出す。重複や無効状態では何もしない。内部状態はワーカーが回収まで所有し、公開ハンドルの `this` は保持しない。キュー待ち、DNS 中、受信休止中も処理し、コールバック外で [multi から除去](https://curl.se/libcurl/c/curl_multi_remove_handle.html)する。所有者が残っていれば `Canceled` を含む結果を 1 度だけ通知する。
5. [逆順の終了処理](../../../Siv3D/src/Siv3D/Engine/Siv3DEngine.cpp)では新規受付を止め、待機・実行中の要求を中止する。ファイルの後始末、完了通知とハンドル解放を終えてから [global cleanup](https://curl.se/libcurl/c/curl_global_cleanup.html) を行う。サービス外に残るタスクは終了済み状態だけを参照する。[multi の破棄で待つ場合](../README.md#実装と保守)がある一方、`curl_global_cleanup()` 自体はリゾルバの内部スレッドまで待たないので、実行中にライブラリをアンロードしない。

### 受信と保存の確定

- `CURLOPT_FAILONERROR` は[無効のまま](https://curl.se/libcurl/c/CURLOPT_FAILONERROR.html)。[ヘッダコールバック](https://curl.se/libcurl/c/CURLOPT_HEADERFUNCTION.html)は複数応答と trailer を受け取る。100 / 103、プロキシの CONNECT、追従前の応答、本文後の trailer を分離し、最終ブロックだけを公開する。101 のプロトコル切替は対象外。最終コードは [CURLINFO_RESPONSE_CODE](https://curl.se/libcurl/c/CURLINFO_RESPONSE_CODE.html) で照合。応答ヘッダは生バイトの順序付き列で持ち、ASCII 大小文字を無視して `first` / `all` で検索する。`first(std::string_view)` は `Optional<std::string_view>` を返し、ヘッダを所有する応答より長く保持しない。[Set-Cookie](https://www.rfc-editor.org/rfc/rfc9110.html#section-5.3) などの重複を勝手に連結しない。
- **保存対象は `Content-Range` のない 200 応答に限る**。それ以外は上限内で本文をメモリに残す。
  `Content-Length` と受信量の一致か、chunked の正常な終端を確認してから確定する。長さ 0 と明示された 200 は空ファイルになる。長さの重複や chunked との併記は保存時に拒否する。
  HTTP/1.1 で[接続終了だけで区切る本文](https://www.rfc-editor.org/rfc/rfc9112.html#section-6.3)は中断と区別できない。メモリ受信では受理するが、保存対象なら `OutputFailed`（`HTTPErrorStage::Output`）とする。
  形式やハッシュの検証が必要なアセットは、別パスに取得して検証後にアプリが公開する。
- ZIP・Zlib と共通の [AtomicFileWriter](../../filesystem/binary-file-io.md#単一ファイルの原子的な保存) で、保存先と同じ親に一時ファイルを排他作成する。
  親はアプリが管理する既存のディレクトリとし、リンクをたどって別の保存先に変更しない。HTTP の `overwrite` は旧来に合わせ既定で許可し、禁止時は改名時にも競合を拒否する。
  [書き込み実数](https://curl.se/libcurl/c/CURLOPT_WRITEFUNCTION.html)が不足した場合や flush・close・改名の失敗も `OutputFailed`。一時ファイルの削除に失敗したら元の原因を保ち、`HTTPError::cleanupError`（`std::error_code`）に OS のエラーを残す。
- **中止と確定の境界**を 1 か所にする。転送・`prepareCommit()` 成功後に未中止かつ期限内なら排他的に確定処理へ進む。それより前に中止が成立したら一時ファイルを破棄する。
  確定開始後は `commit()` の成否を返す。改名後に `Canceled` を返すと、アプリが以前のファイルを読み直せると誤認する。
- ディスク I/O は他の通信を巻き込むため、保存用ワーカーに上限付きキューで渡す。満杯なら [pause](https://curl.se/libcurl/c/curl_easy_pause.html) して当該チャンク全体の再配信を待ち、二重計上しない。再開は通信ワーカーでロック外から行う。再開中の即時コールバック、終了時のキュー破棄、遅いディスクでも別の GET と中止が進むことを試験する。
- 送信バッファ、MIME、ヘッダリストは easy が使い終えるまで所有する。[POSTFIELDS](https://curl.se/libcurl/c/CURLOPT_POSTFIELDS.html) の空本文と null を区別し、長さは範囲を確認して [curl_off_t](https://curl.se/libcurl/c/CURLOPT_POSTFIELDSIZE_LARGE.html) で渡す。各設定・確保の失敗を検査し、C 境界から例外を出さず、書き込み・上限・中止の原因を汎用的な転送エラーで上書きしない。

### 安全な既定値

長時間の生成や大型素材は、用途に応じて期限と容量を明示する。

| 項目 | 既定値と意図 |
|---|---|
| 接続と全体の期限 | [DNS・TLS を含む接続](https://curl.se/libcurl/c/CURLOPT_CONNECTTIMEOUT_MS.html) 10 秒、受付から[全体](https://curl.se/libcurl/c/CURLOPT_TIMEOUT_MS.html) 120 秒。`Duration` で指定し、0 以下や表現不能な値を拒否する。キュー待ちと各遷移をまたぐ単調時計の期限を持ち、残り時間をミリ秒へ切り上げる。実行中の OS 呼び出しを強制終了できるとは保証しない |
| 同時実行 | 実行中 8 件、同一オリジン 4 件、待機 64 件。空いた枠は他のオリジンにも回す。キュー超過は受付エラー。multi の接続数・アイドルキャッシュにも上限を設ける |
| サイズ | 要求ヘッダは 64 KiB、応答ヘッダも中間応答・trailer 込み 64 KiB。メモリ送信は 32 MiB、待機中も含むサービス内のメモリ本文予算は計 128 MiB |
| 受信本文 | `maxResponseBytes` が `none` ならメモリ 16 MiB、ファイル 512 MiB。0 指定は空本文だけを許可。保存先を指定した要求で保存対象外の本文を読む場合には、受信上限と 256 KiB の小さい方を適用 |
| 境界判定 | 長さ宣言だけで確保せず、新たに届く長さを残量と比較する。超過は `TooLarge` と既知のステータスを返す。保存キューは 1 件あたり 256 KiB。利用者に移ったデータ、DOM、TLS・libcurl の内部メモリは別に計測する |
| 圧縮 | 初回は `Accept-Encoding: identity` とし、自動伸長を使わず、非対応の符号化は明示的に失敗させる。将来は伸長後の上限と pause 時の内部メモリも試す |

- **接続先**は明示した絶対 HTTPS URL を標準とし、開発用の平文 HTTP は `allowHTTP = true` で許可する。
  [URL API](https://curl.se/libcurl/c/curl_url_set.html)で検証したものをそのまま送信し、スキーム推測、userinfo、制御文字、埋め込み NUL を拒否する。許可プロトコルも要求ごとに制限する。
  初回のホストは ASCII または変換済みの IDN。`U"?q=" + PercentEncode(keyword)` のように[クエリの値](../../../Siv3D/include/Siv3D/PercentEncode.hpp)だけを変換する。外部応答の URL は無条件で取得せず、サービス側で許可した配信元に絞る。一般の HTTP クライアントが内部ネットワークへの接続を遮断するとは想定しない。
- **TLS** は [TLS 1.2 以上](https://curl.se/libcurl/c/CURLOPT_SSLVERSION.html)、[証明書の信頼検証](https://curl.se/libcurl/c/CURLOPT_SSL_VERIFYPEER.html)と[ホスト名照合](https://curl.se/libcurl/c/CURLOPT_SSL_VERIFYHOST.html)を両方有効にし、検証を切る公開設定や失敗時の HTTP 再接続を設けない。Schannel の失効確認も維持する。[Windows 10 の Schannel](https://github.com/curl/curl/blob/curl-8_24_0/lib/vtls/schannel.c#L206-L235) では TLS 1.3 を上限に固定すると接続に失敗しうる。最小を 1.2 とし、上限は既定に任せる。
  DNS ワーカーの数は転送数と別に管理する。Windows では [CURLMOPT_RESOLVE_THREADS_MAX](https://curl.se/libcurl/c/CURLMOPT_RESOLVE_THREADS_MAX.html)（8.20.0 以降）の上限 4 から試す。旧版を含む macOS ではこれを必須にせず、連続中止時の実スレッド数も計測する。
  [NOSIGNAL](https://curl.se/libcurl/c/CURLOPT_NOSIGNAL.html) と非同期 DNS を組み合わせ、macOS は相手の切断時に SIGPIPE で終了しないことを確認する。
- **資格情報**は [Bearer](https://www.rfc-editor.org/rfc/rfc6750.html#section-2.1) を要求ごとに HTTPS のみに送る。平文では認証・Cookie を拒否し、未知の独自ヘッダや本文にも秘密を入れないよう案内する。
  [ヘッダは libcurl にそのまま渡る](https://curl.se/libcurl/c/CURLOPT_HTTPHEADER.html)ため、名前の token 構文、値の改行・NUL・制御文字、認証の二重指定を検査する。Host、Content-Length、Transfer-Encoding、Connection、Proxy-Authorization 等は利用者が上書きできないようにする。
  既定では Cookie 共有・netrc・[環境プロキシ](https://curl.se/libcurl/c/CURLOPT_PROXY.html)を使わず、明示的に直接接続する。企業プロキシ必須の環境では制約となる。例外、進捗、ログや既定 Formatter にヘッダ、本文、[署名付き URL](https://www.rfc-editor.org/rfc/rfc9110.html#section-17.9)、生の curl 診断を出さない。
- **リダイレクト**は既定で追わず 3xx を返す。`redirects = HTTPRedirect::SameOrigin` のときだけ GET / HEAD の 301・302・303・307・308 を最大 5 回追う。
  [自動追従](https://curl.se/libcurl/c/CURLOPT_FOLLOWLOCATION.html)を切り、相対 Location を解決して毎回 URL を再検査する。スキーム、正規化したホスト、実効ポートが一致しない場合、循環、不正な Location、上限ではその 3xx で止める。304 は追わない。別ドメインの CDN には別途ヘッダなしで要求する。
- **再試行**は既定で無効とし、初回は自動再送の設定を設けない。課金や投稿を伴う POST は応答なしでも処理済みかもしれない。さらに libcurl 自体が再利用した接続で応答を受け取れなかった場合に再送する経路がある（[8.7.1 の実装](https://github.com/curl/curl/blob/curl-8_7_1/lib/transfer.c#L1032-L1061)、[8.24.0 の実装](https://github.com/curl/curl/blob/curl-8_24_0/lib/transfer.c#L591-L624)）。
  そこで初回は GET / HEAD で接続を再利用し、変更系では [FRESH_CONNECT](https://curl.se/libcurl/c/CURLOPT_FRESH_CONNECT.html) で新しい接続を使う。TLS 接続のコストは増える。サーバーでの一回限りの処理は保証できず、必要なサービスでは同じ操作 ID で重複を防ぐ。
  大きな POST などでは新規接続でも [417 応答後に要求がやり直される](https://github.com/apple-oss-distributions/curl/blob/curl-158/curl/lib/http.c#L3549-L3591)。
  初回のメモリ送信では `Expect` を予約し、[空の `Expect:` 指定](https://curl.se/libcurl/c/CURLOPT_HTTPHEADER.html)で自動付与を抑える。拒否される要求でも本文を送り始めるため、大容量ファイル送信を追加する段階で [100-continue](https://www.rfc-editor.org/rfc/rfc9110.html#section-10.1.1) の利点を再評価する。
  将来の自動再試行は GET / HEAD に絞り、[冪等性](https://www.rfc-editor.org/rfc/rfc9110.html#section-9.2.2)、[429](https://www.rfc-editor.org/rfc/rfc6585.html#section-4)・503 と [Retry-After](https://www.rfc-editor.org/rfc/rfc9110.html#section-10.2.3)（秒数または日時）、残り期限、回数と待機のばらつきを合わせて判断する。途中出力の破棄と取消可能な待機が前提。

## ファイル送信と逐次受信

初回にバイトの読み出し元、受け取り先、中止処理を分離しておく。次の 2 件は互いに依存しない。

1. **ファイル・multipart 送信**。録音やスクリーンショットに説明文を添える。`HTTPFormData form;` に
   `form.addField(U"title", title);` と `form.addFile(U"image", path, U"image/png");` を追加し、
   `SimpleHTTP::PostAsync(url, std::move(form))` で送る。[RFC 7578](https://datatracker.ietf.org/doc/html/rfc7578#section-4) の boundary は libcurl に任せ、同名項目と順序を保持する。
   ファイル名にローカルのディレクトリを含めず、改行や不正な名前を拒否する。[MIME の読み出し](https://curl.se/libcurl/c/curl_mime_data_cb.html)は所有したファイルを分割して供給し、単一ファイルの PUT と共用する。パスを渡してから完了まで元ファイルを変更しない契約とし、オープン失敗・短い読み出し・途中中止を区別する。全量の Blob 化を避け、任意 Reader は巻き戻しと寿命の契約を決めてから扱う。
2. **逐次受信と SSE**。`auto stream = SimpleHTTP::StreamAsync(request);` で開始し、毎フレーム `stream.readAvailable(buffer, 64 * 1024)` で再利用する Blob に最大 64 KiB ずつ移す。通信スレッドからアプリの関数を呼ばない。
   消費が追いつかない場合はキュー上限で当該転送を止め、再開か期限切れを待つ。未読を捨てる中止経路を用意し、満杯のまま完了待ちできる同期 API は置かない。一時的に読めるデータがない状態と終了を分ける。一部を正常に読めた後でも、転送の最終結果で切断エラーを確認できるようにする。
   [SSE](https://html.spec.whatwg.org/multipage/server-sent-events.html#parsing-an-event-stream) は `text/event-stream` 用の別デコーダとし、UTF-8 の途中、先頭 BOM、CR / LF / CRLF、複数の `data:`、コメント、`event`、`id`、`retry`、空行での確定と EOF の未完イベント破棄を扱う。行・イベント・キューの各上限と無通信期限を設け、フレームごとのイベント処理数も抑える。`[DONE]`、差分 JSON の結合、再接続時の重複排除はサービス側に残す。

再開ダウンロード、永続 Cookie、キャッシュ、プロキシ設定、汎用認証フロー、WebSocket、HTTP/3 は具体的な利用例が出てから別に判断する。

## 事前実験で確認した挙動

エンジン組み込み前に、macOS 提供の libcurl 8.7.1 を直接リンクし、ループバックだけで以下を確認した。
同じ multi で要求ごとに新しい easy を作り、HTTP/1.1 に固定、プロキシと自動追従は無効にした。
送信回数はクライアントの終了コードから推測できない。サーバーで接続ごとに要求ヘッダと受信済み本文を別々に記録する。

| 再現条件 | 観測した結果と判断 |
|---|---|
| GET を連続で 2 回実行し、同じ接続で 7 バイトの POST を送信。サーバーは本文を読み切るたびに応答せず切断 | GET は同じ接続。POST は別接続での再送を含めて **本文が 2 回**到着。POST だけ `FRESH_CONNECT` を指定すると **1 回**。どちらも最終結果は `CURLE_GOT_NOTHING` で、失敗から未処理とは判断できない |
| 新規接続で 1 MiB + 1 バイトを POST。`Expect: 100-continue` に対して本文受信前に 417、応答長 0 を返す | 接続を維持すると 417 の後に要求が再度届き 200。**ヘッダ 2 回、本文 1 回**で、上の重複送信とは異なる。`Connection: close` なら 417 で終了。Expect の自動付与を抑えると最初の要求で本文まで 1 回届く |
| 200 の本文を 3 バイトで切断。宣言長 9 と、長さも chunked もない応答を比較 | 前者は `CURLE_PARTIAL_FILE`、後者は `CURLE_OK`。どちらもステータスは 200。既存ファイルの置換には終端の確認が必要 |
| 103 → 200 → chunked 本文と trailer。別途 429 と 302 も返す | 最初の応答から trailer まで同じヘッダコールバックに届く。429 は本文を受け取れ、302 の転送先へは自動で移らなかった |
| 200 ヘッダを送ったままサーバーで本文を保留し、別スレッドから wakeup | 本文を受け取る前に通信側で easy を取り外せた。DNS 実行中の遅延やフレーム時間は別途確認する |

[HTTPS の試験](#tls-と両-os-の確認)では、`localhost` だけを SAN に持つ証明書を使い、接続先を `127.0.0.1` に固定した。
独立した multi で、既定の未信頼 CA で拒否 → テスト CA 指定で 200 → 同じ CA でも IP 直指定はホスト名不一致で拒否 → 既定に戻して再び拒否、の順に確認した。
HTTP の GET が届いたのは成功時だけ。通常の信頼経路や最低 OS での確認は残る。

## 実装順と判定条件

| 段階 | 変更単位 | 次へ進む条件 |
|---|---|---|
| 0. 採否 | 両 OS で最小リンクと TLS・DNS・中止の試験。例を仮宣言で比較する | 最低対応 OS を含め信頼元・配布依存・機能差を説明できる。満たせなければライブラリの代案を同じ試験に通す |
| 1. 値型 | `Siv3D/include/Siv3D/` に要求、応答、ヘッダ、エラー、進捗を定義 | 通信せず URL、重複ヘッダ、未知コード、所有・借用、JSON の境界を確認 |
| 2. 通信 | `Siv3D/src/Siv3D/HTTP/` にサービスと libcurl 実装を置き、SimpleHTTP と AsyncHTTPTask から共有。GET、POST、JSON、汎用メソッド、期限・上限と中止を一緒に実装 | [対象ファイルに原作者を明記](#クレジットの継承)。同期・非同期が同じ結果を返す。再利用、並列上限、転送中の破棄、終了、認証と追従の試験に合格。呼び出し例を実際のヘッダでビルド |
| 3. 保存と初回公開 | 一時ファイルと確定処理、保存キュー、`Save` と `saveTo` を追加。各入口の Doxygen と移行例を整える | 故障注入でも既存ファイルが保護される。両 OS の全テスト、単独作例、Release 計測、[帰属確認](#クレジットの継承)とライセンスの照合を完了 |
| 4. 個別に採否 | ファイル送信・multipart、逐次受信・SSE を別々に追加 | 送信内容を独立した受信側で照合。逐次受信は任意分割でもイベント列が等しく、低速消費時も有界で中止できる。未達の機能は公開しない |

段階 1〜3 のメモリ送受信とファイル保存を実装した。公開判定に残る最低対応 OS での動作・配布条件は [TODO](../../../TODO.md#http-クライアント) を参照。段階 4 は未採用。
各段階で共有ソース・テストを Xcode、Visual Studio と `.filters` に、公開対象を [Siv3D.hpp](../../../Siv3D/include/Siv3D.hpp) に反映する。実装確定時には契約を[公開ヘッダ](../../development/api-documentation.md)、保守手順を Network と依存ガイドに移し、本提案と [TODO](../../../TODO.md) の完了項目を整理する。

## ローカル検証

[旧同期テスト](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Test/Siv3DTest_SimpleHTTP.cpp#L14-L40)と[旧非同期テスト](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Test/Siv3DTest_AsyncHTTPTask.cpp#L14-L37)をローカル化する。ステータス行の固定文字列には依存せず、数値とヘッダを検証する。完了後の読み取りと取得後に `isReady()` が偽になる観点を残す。
[実装済みの通常試験](../../../Test/Test_HTTP.cpp)を基に、次の検証を両 OS で進める。通常テストは外部ホスト、サービス鍵、課金 API、固定ポートを必要としない。

- `Test/Test_HTTP.cpp` と[テスト用サーバー](../../../Test/HTTPServer.hpp)を使う。OS 標準のソケットでループバックのポート 0 に bind し、実ポートを直接テストに渡す。別オリジン用にもう 1 ポートを用意する。平文はテスト要求ごとに明示許可し、認証を拒否する試験に使う。認証送信の試験は下記の HTTPS で識別用のダミー値を使う。リクエスト数、接続 ID、受信ヘッダとバイト列を記録する。
- 受信開始や確定直前を通知で止め、テスト側が解放する。固定 Sleep による順序の推測を避け、各待機には上限を設ける。DNS 停滞、時計、短い書き込み、close と改名の失敗は内部の試験用差し替えで再現する。終了時は待機を解いてソケットを閉じ、各スレッドを回収する。ファイルは [Test::OutputPath](../../development/README.md#test-output-and-configuration) 配下だけを使う。

| 再現する状況 | 判定する結果 |
|---|---|
| Chat 型の JSON POST、Vision 型の長い文字列、Embedding 型の配列。201、204、401、429、503、200 で不正 JSON と `null` | 空・NUL を含む Blob の POST も加え、送信バイト、Content-Type と認証の回数を照合。HTTP、通信失敗、解析失敗が混ざらず、POST を自動再送しない |
| 100 / 103 → 200、重複ヘッダ、未知の 299、chunked と trailer、HEAD、長さ不明、各上限の直前・一致・超過 | 最終応答と順序を保持し、未知の進捗は `none`。[長さ不足と未完 chunk](https://www.rfc-editor.org/rfc/rfc9112.html#section-8) を失敗にする。正常な接続終了で区切る本文には長さ不足を判定できない場合がある |
| ランキング型の空 POST → 別ポートへの 302 / 303 → GET 成功・切断。許可外の転送先と Location の重複も試す | 登録は 1 回。指定オリジンの場合だけアプリが結果を取得し、失敗しても投稿を繰り返さない。307 / 308 で GET に変えない |
| Image 型の 2 段取得、相対 302、循環、別ポート、HTTPS から HTTP、307 / 308 の POST、304 | 追従先と要求数が方針どおり。別オリジンへの自動送信なし。明示した 2 次取得に認証・独自の鍵ヘッダを引き継がず、ログにも URL やダミー値を出さない |
| Speech 型の 200 とエラー JSON、206、途中切断、既存ファイル、上書き禁止、ディスク故障、保存確定前後の中止 | 初期内容、保存結果、残った一時ファイルを照合。200 以外で置換せず、公開成功と取消が同時に成立しない |
| 低速・停止、待ち行列、DNS、受信中、pause、破棄・移動・終了の各競合 | 最終結果は 1 回。サーバーが応答を保留したまま中止呼び出しと描画更新が戻る。待ち続けるスレッドや終了後の通知が残らない |
| multipart と SSE の後続試験 | 日本語名・空・複数ファイルを送信し、独立パーサで照合。SSE は同じ入力を 1 バイト刻み、全分割位置、複数イベント同時に渡し、最初のイベントが接続終了前に届くことも確認 |

### TLS と両 OS の確認

HTTPS は通常試験と分け、テスト用 CA と localhost 用の短期証明書を一時生成するローカルサーバーを `tools/testing/` に置く案。起動、ポートの受け渡し、終了を 1 回のコマンドにまとめ、[ツール索引](../../../tools/README.md)に両 OS の前提と操作を記載する。
既定で未信頼 CA を拒否する試験と、テスト専用の別 multi にだけ [CA の PEM](https://curl.se/libcurl/c/CURLOPT_CAINFO_BLOB.html) を渡す成功・ホスト名不一致・期限切れの試験を分ける。OS の信頼ストアや利用者のプロキシ設定は書き換えない。

- **Windows** は Debug / Release の CRT と x64 リンク、Schannel の失効確認に必要なローカル配布点、Unicode パス、開いたままの宛先と NTFS の一時的な改名拒否を調べる。[Schannel の対応表](https://learn.microsoft.com/en-us/windows/win32/secauthn/protocols-in-tls-ssl--schannel-ssp-)に従い、TLS 1.2 限定サーバーは 10 1709 と 11 で成功、1.3 限定は 10 で接続失敗、11 の対応構成で成功を確認する。
- **macOS** は arm64 と deployment target、SDK と実行 OS の libcurl の差、CA の取得元、相手切断、APFS の改名、Xcode と `app-dev/run.py` の両経路を調べる。
  CA を明示した試験だけでは OS 既定の信頼経路を確認できない。両 OS の配布判定では、別途管理下の正規証明書を持つサーバーへの既定設定での接続を確認する。

[ホストごとの検証手順](../../development/README.md#build-and-test)に従い、macOS は `./macOS/validate-projects.sh`、`./macOS/run-tests.sh '--test-case=HTTP*'`、`./macOS/run-tests.sh`、
Windows は `./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=HTTP*'`、`./WindowsDesktop/run-tests.ps1` を使う。エンジン終了試験は[専用プロセス](../../development/README.md#test-authoring)で実施する。

Release では同じ小さな GET を 100 回ずつ送り、接続を毎回閉じる場合と keep-alive の場合の接続数を比較する。変更系の新規 TLS 接続の追加時間も測る。さらに 2 オリジンに計 8 並列で要求し、遅い保存を重ね、スレッド数、ピークメモリ、転送量、各フレームの照会・中止・タスク破棄時間と中止完了までの時間を別々に記録する。中央値と上位 1% の遅延を比較し、ハードウェア依存の時間を合否条件にしない。

## 公開前に決めること

1. 最低対応 macOS で OS 提供の libcurl が信頼元・更新・機能の条件を満たすか。企業の自動プロキシを初回から必要とするか。
2. 大きい画像や長い生成の実測から期限・容量・同時数を調整する。単一接続の再利用と新規 TLS 接続のコストも比較する。
3. 初回の利用例に、音声ファイルの送信と回答の逐次表示のどちらを先に加えるか。必要な側だけを独立して前倒しできる。
