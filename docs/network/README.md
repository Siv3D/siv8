# Network

[Network](../../Siv3D/include/Siv3D/Network.hpp) の到達性は OS の判断を示す。
LAN やローカルサーバーに接続できる場合もあるので、到達性を要求開始の条件にしない。
[URL と URLView](../../Siv3D/include/Siv3D/URL.hpp) は文字列の別名で、
[HTTPStatusCode](../../Siv3D/include/Siv3D/HTTPStatusCode.hpp) と `SimpleHTTP` の分類関数は通信せずに使える。

## HTTP クライアント

v0.8 の [SimpleHTTP](../../Siv3D/include/Siv3D/SimpleHTTP.hpp) は HTTP/1.1 でバイト列や JSON を送受信し、
応答を[直接ファイルに保存](#ファイルへの直接保存)できる。
[フレーム中の送信例と v0.6 からの移行](proposals/http-client.md#呼び出し例と移行)も参照。
[multipart 送信と SSE](proposals/http-client.md#ファイル送信と逐次受信)は未採用。

- ゲームでは `auto task = SimpleHTTP::GetAsync(url);` の戻り値を次のフレームまで保持する。
  [AsyncHTTPTask](../../Siv3D/include/Siv3D/AsyncHTTPTask.hpp) の `isReady()` が真になったら `auto r = task.get();` で一度だけ取り出す。
  JSON を送るときの直列化と、受信後の解析には呼び出し側の時間を使う。
- `!r` なら [HTTPError](../../Siv3D/include/Siv3D/HTTPResponse.hpp) を調べる。
  `r` があれば 404 や 429 でもヘッダと本文を読める。2xx 全体は `r->isSuccessful()`、200 限定は `r->isOK()`。
  JSON として読めるかどうかは `r->getAsJSON()` の結果で判断する。
- [HTTPOptions](../../Siv3D/include/Siv3D/HTTPRequest.hpp) の既定は HTTPS・直接接続・リダイレクトなし。
  平文 HTTP を試す場合は要求ごとに `.allowHTTP = true` を指定する。認証や Cookie は平文では拒否する。
  独自ヘッダ・本文・クエリに秘密を含める場合も HTTPS を使う。

### ファイルへの直接保存

次の例は S キーでダウンロードを開始する。URL は実際の配信先に置き換える。
既存の地図を保護するため、ここでは上書きを禁止している。

```cpp
# include <Siv3D.hpp>

void Main()
{
    AsyncHTTPTask task;

    while (System::Update())
    {
        if (KeyS.down() && (not task.isValid()))
        {
            task = SimpleHTTP::SaveAsync(U"https://example.com/map.zip", U"map.zip", { .overwrite = false });
        }

        if (task.isReady())
        {
            auto r = task.get();
            if (not r)
            {
                Print << r.error().code;
            }
            else if (r->isSaved())
            {
                Print << U"保存先 " << r->savedPath();
            }
            else
            {
                Print << U"未保存 HTTP " << r->getStatusCodeInt();
            }
        }
    }
}
```

同期版は `auto r = SimpleHTTP::Save(url, path);`。POST などの応答も `.saveTo = path` で同じ保存処理を使える。
保存対象の応答を受けてファイルを開く際に、必要な親ディレクトリを自動作成する。既定では既存のファイルを成功時に置き換える。

- **保存の判定は `r && r->isSaved()`**。200 応答を受け、`Content-Length` または chunked で終端を確認し、ファイルを確定できた場合だけ真になる。
  `savedPath()` は確定したファイルの絶対パスを返す。保存した本文はメモリに残さず、`getAsJSON()` は `HTTPBodyError::NotInMemory` を返す。
- 206 や 404、`Content-Range` 付きの 200 ではファイルも親ディレクトリも作らない。上限内の本文はメモリで読めるため、たとえば音声の生成に失敗したときはエラー JSON を調べられる。
- 失敗・中止時は既存のファイルも作成した親ディレクトリも残る。**受信バイト数が予定量に達しても、保存が終わったとは限らない**。
  [中止と確定の境界](proposals/http-client.md#受信と保存の確定)を越えたら `cancel()` を呼んでも確定処理の結果が返る。

## 実装と保守

[エンジン](../../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp) が [HTTP サービス](../../Siv3D/src/Siv3D/HTTP/CHTTP.cpp) を所有し、
初回要求で通信スレッドを開始する。同期版も同じキューを使う。
別スレッドで要求を作成しているアプリは `Main()` を抜ける前に新規受付の呼び出しを終える。
終了時には保存の確定開始前の要求を中止し、確定中の書き込みと後始末を待つ。タスクがサービスより長く生きても結果を取得できる。

- Windows の同梱版では名前解決中の要求も `cancel()` で中止できるが、サービス終了時の `curl_multi_cleanup()` は
  実行中の名前解決を待つ。終了時間を測るときは中止要求からタスク完了までと、サービス破棄にかかる時間を分ける。
- [転送処理](../../Siv3D/src/Siv3D/HTTP/CurlRequest.cpp) は GET と HEAD で接続を再利用する。
  投稿は新規接続とし、自動の `Expect: 100-continue` を抑える。[再送を観測した条件](proposals/http-client.md#事前実験で確認した挙動)があるため、変更系の再利用を有効にする前にサーバーで受信回数を測る。
- [保存処理](../../Siv3D/src/Siv3D/HTTP/HTTPFile.cpp)はディスク I/O を別スレッドで行う。
  転送終了後も確定や後始末が済むまで要求の実行枠を保持し、遅いディスクに対して保存キューや一時ファイルが増え続けるのを防ぐ。
- [libcurl のビルドと更新](../development/third-party.md#libcurl)、[原作者の表記と出典](proposals/http-client.md#クレジットの継承)、
  [期限・容量・並列数の方針](proposals/http-client.md#安全な既定値)を参照。公開ヘッダには libcurl の型を出さない。

## 検証

[ローカルの HTTP 試験](../../Test/Test_HTTP.cpp) は [テスト用サーバー](../../Test/HTTPServer.hpp) をループバックの空きポートで起動する。
外部サービスや API キーは不要。[ホスト別の実行方法](../development/README.md#build-and-test)に従い、
保存処理を変更したら [AtomicFileWriter](../filesystem/binary-file-io.md#単一ファイルの原子的な保存) を共有する ZIP・Zlib も確認する。

- macOS では `./macOS/run-tests.sh '--test-case=HTTP*,AtomicFileWriter*,ZIP*,Zlib*'` と
  [書き込み障害の検証](../filesystem/binary-file-io.md#macos-の書き込み障害)で低速なディスクや確定直前の中止を再現する。
- Windows では NTFS 上で `./WindowsDesktop/run-tests.ps1 -Configuration Debug -TestArguments '--test-case=HTTP*,AtomicFileWriter*,ZIP*,Zlib*'`
  と Release 版を実行し、[改名の再試行](../filesystem/binary-file-io.md#windows-の書き込み障害)も検証する。
  シンボリックリンク作成権限がなくても、ジャンクションで親の再解析ポイントを、名前付きストリームで一時ファイルの削除拒否を再現できる。
  [同梱ライブラリの更新時](../development/third-party.md#libcurl)には `python app-dev/run.py docs/network/README.md --build-only` で上の作例もリンクする。

最低対応 OS の TLS、DNS、配布前の検証は[両 OS の確認手順](proposals/http-client.md#tls-と両-os-の確認)と [TODO](../../TODO.md#http-クライアント)を参照。
