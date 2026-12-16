# JSON の読み取りと編集

読み取るだけのルートは `const JSON` にします。存在しないキーへのアクセスで
設定が書き換わるのを防げます。各操作の契約は [JSON.hpp](../../Siv3D/include/Siv3D/JSON.hpp) にあります。

## 配列から必要な値を取り出す

次の例はプレイヤー名を順番に表示します。名前が省略されているか文字列でなければ「ゲスト」と表示します。
ファイルから読むときは `JSON::Parse(...)` を `JSON::Load(U"players.json")` に置き換えます。

```cpp
# include <Siv3D.hpp>

void Main()
{
    const JSON data = JSON::Parse(UR"({"players":[{"name":"アキ"},{}]})");
    if (data.isInvalid() || !data.contains(U"players") || !data[U"players"].isArray())
    {
        throw Error{ U"プレイヤー一覧を読み込めません" };
    }

    for (const auto& player : data[U"players"].arrayView())
    {
        const String name = player.contains(U"name")
            ? player[U"name"].getOr<String>(U"ゲスト")
            : U"ゲスト";
        Print << name;
    }

    while (System::Update()) {}
}
```

- 読み込みの失敗は `isInvalid()` で調べます。正しい JSON の `null` も `bool` にすると `false` です。
- `getOr<T>()` は型変換に失敗したときの既定値を返します。存在しないキーを `const JSON` の `[]` で読むと、変換の前に `Error` が発生します。
- `arrayView()` は配列以外で `Error` が発生します。添字やオブジェクトのキーも必要なら `for (const auto& [key, value] : data)`、数値配列をまとめて取り込むなら `scores.get<Array<int32>>()` を使います。

## 親を編集するか、独立した値を作るか

次の各行は、変更可能な `JSON data` に配列 `players` がある場合の例です。

| 目的 | 書き方 | 結果 |
|---|---|---|
| 読み取り専用で参照する | `const auto players = data[U"players"];` | 配列を複製せずに読めます。 |
| 親の配列を編集する | `auto players = data[U"players"];` | `players.push_back(...)` は親にも反映されます。 |
| 関数から返す、別に保存する | `JSON copy = data[U"players"].clone();` | 親が破棄されても使えます。 |
| 既存の変数に内容を代入する | `dest = data[U"players"];` | `dest` が別の子要素を参照中なら、その子要素の内容を書き換えます。 |

`arrayView()` は各要素を参照する一時的な `JSON` を返すので、`auto&` では受け取れません。
編集には `for (auto player : data[U"players"].arrayView())` と書き、
ループ内で `player[U"ready"] = true;` のように更新します。走査中は配列に要素を追加・削除しません。
`const JSON` から取得した子要素を非 const 変数に入れると、非 const の要素アクセスや
`arrayView()` でその部分が複製されます。読み取りには上の例の `const auto&` を使います。

子要素や子配列のビューを使う間はルートを変数に保持します。
`JSON::Load(...)[U"players"]` から直接作ったビューを変数に保存すると、文末で親が消えます。
親へのキーの追加・削除でも参照が無効になる場合があります。同じオブジェクトに新しいキーを作って
値をコピーするときは `data[U"backup"] = data[U"players"].clone();` と書きます。
