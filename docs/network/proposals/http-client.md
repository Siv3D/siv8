# HTTP クライアントの拡張案

**未採用。** v0.8 の [HTTP/1.1 クライアント](../README.md#http-クライアント)に対する候補で、以下の API 名は仮称。
ファイル送信と逐次受信は独立して判断できる。

## ファイル送信と逐次受信

| 候補 | 使いどころ | 主な実装コスト |
|---|---|---|
| ファイル・multipart 送信 | 録音やスクリーンショットを全量メモリに載せず、説明文と一緒に送る | 中。ファイルの寿命と分割読み出し、Windows 同梱版の再ビルド |
| 逐次受信と SSE | 長い返答の途中から文章や進捗を表示する | 大。消費の遅いフレームに合わせた転送制御と、分割位置に依存しないイベント解析 |

### ファイル送信

`HTTPFormData` に `addField()` と `addFile()` で順に追加し、`SimpleHTTP::PostAsync(url, std::move(form))` で送る案。
[Windows 同梱版](../../development/third-party.md#libcurl)は現在 MIME を無効化している。
有効化後は [libcurl の読み出しコールバック](https://curl.se/libcurl/c/curl_mime_data_cb.html)と単一ファイルの PUT で読み出し処理を共有する。
送信完了まで元ファイルを変更しない契約とし、短い読み出しや中止を扱う。大容量送信で `100-continue` を使う場合は
[417 応答時の再送](../README.md#転送と再送)を再検証する。

[境界文字列](https://datatracker.ietf.org/doc/html/rfc7578#section-4)の生成は libcurl に任せる。
同名項目の順序、日本語名、空ファイル、複数添付を独立した受信側で照合し、ファイル名にローカルのディレクトリを含めない。

### 逐次受信

`SimpleHTTP::StreamAsync(request)` で開始し、毎フレーム `stream.readAvailable(buffer, 64 * 1024)` のように上限付きで取り出す案。
通信スレッドからアプリの関数を呼ばず、キューが満杯なら該当転送だけを休止する。未読があるままでも中止でき、
一時的なデータ不足・正常終了・途中切断を区別できるようにする。

[SSE](https://html.spec.whatwg.org/multipage/server-sent-events.html#parsing-an-event-stream) は独立したデコーダで扱い、行・イベント・キューの容量と無通信時間を制限する。
UTF-8 や改行の途中を含め、どこで分割しても同じイベント列になること、接続終了前に最初のイベントを取得できることを確認する。
`[DONE]` の解釈や差分 JSON の結合はサービス側で行う。
