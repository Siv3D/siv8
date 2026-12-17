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

## JSON Pointer で位置を指定する

ステージの再読み込み後にも同じ場所を参照したいときは、
[JSONPointer](../../Siv3D/include/Siv3D/JSONPointer.hpp) にパスを保持しておきます。
たとえばエディタで選択した敵の HP は次のように読み書きできます。

```cpp
# include <Siv3D.hpp>

void Main()
{
    JSON stage = UR"({"enemies":[{"hp":10},{"hp":25}]})"_json;
    const size_t selected = 1;
    const auto hp = U"/enemies"_jsonPointer / selected / U"hp";

    if (auto value = stage.find(hp))
    {
        *value = 30;
        Print << hp << U" = " << stage.at(hp); // /enemies/1/hp = 30
    }

    while (System::Update()) {}
}
```

- `find(path)` は値が見つかれば参照を保持する `Optional<JSON>`、見つからなければ `none` を返します。値が `null` でも要素は存在します。必須なら `at(path)`、存在確認だけなら `contains(path)` を使います。どれも途中のキーや配列要素を自動で作りません。
- `stage[U"/a/b"]` は 1 個のキー、`stage.at(U"/a/b"_jsonPointer)` は 2 階層の指定です。キーそのものに `/` や `~` を含む場合は `JSONPointer{} / U"a/b" / U"~hp"` と組み立てると、`/a~1b/~0hp` に変換されます。
- 外部入力には `const auto path = JSONPointer::Parse(text);` を使います。書式が不正なら `path.error().position` で位置を確認できます。成功しても値が存在するとは限らないため、`stage.find(*path)` で調べます。
- 検索結果の寿命は親に依存します。`if (auto value = ...)` のようにその場で使うと、前回の検索結果への代入で親の値を書き換えるのを防げます。読み取りには `const JSON` を使います。配列を並べ替えると、同じパスが別の敵を指すことがあります。

v0.6 の `access()` からの移行には、既存の値なら `at()` を使います。
新しいキーの追加には親を取得して `stage.at(hp.parent())[U"speed"] = 3;` のように書きます。

## JSON Schema でステージを検証する

ステージやアイテムの定義を複数人で編集したり、AI で生成したりするときは、
同じスキーマをエディタの補完とゲームの読み込みに使えます。
[JSONSchema](../../Siv3D/include/Siv3D/JSONSchema.hpp) を一度準備し、
読み込みや再読み込みのときに検証します。

次の例は、敵ごとに名前と 1 以上の整数の HP を求めます。
2 番目の敵の HP が 0 なので、`/1/hp [minimum]` と理由が表示されます。

```cpp
# include <Siv3D.hpp>

void Main()
{
    const auto schema = JSONSchema::Compile(UR"({
        "type": "array",
        "items": {
            "type": "object",
            "required": ["name", "hp"],
            "properties": {
                "name": { "type": "string" },
                "hp": { "type": "integer", "minimum": 1 }
            }
        }
    })"_json);
    if (!schema) { throw Error{ schema.error().message() }; }

    const JSON enemies = UR"([{"name":"スライム","hp":5},{"name":"ゴーレム","hp":0}])"_json;
    if (const auto result = schema->validate(enemies); !result)
    {
        Print << result.error();
    }
    else
    {
        for (const auto& enemy : enemies.arrayView())
        {
            Print << enemy[U"name"].getString();
        }
    }

    while (System::Update()) {}
}
```

- ファイルを使う場合は `JSONSchema::Load(U"enemies.schema.json")` と `JSON::Load(U"enemies.json", AllowExceptions::Yes)` で読み込みます。スキーマの準備に失敗したら `schema.error().code` と `schema.error().message()` で原因を確認します。
- スキーマの `$schema` は `http://json-schema.org/draft-07/schema#`（省略時の版）または `https://json-schema.org/draft/2020-12/schema` を指定します。同一文書内の `$ref` を利用できます。外部のファイルや URL は自動取得しません。
- スキーマの `integer` には `1.0` も含まれます。C++ の整数型で扱う場合は表現範囲も確認してください。`format` は注釈で、`default` による補完も行いません。重複キーやコメントは JSON の読み込み時に処理されます。

### エディタで複数の違反を表示する

上の検証部分を次のように置き換えます。合否は `report.isValid()` で分かるので、
先に `validate()` を呼ぶ必要はありません。

```cpp
const auto report = schema->validateAll(enemies, { .maxErrors = 16 });
for (const auto& error : report.errors)
{
    Print << error;
    if (const auto value = error.findInstance(enemies))
    {
        Print << U"現在の値 " << *value;
    }
}
if (report.truncated) { Print << U"ほかにも違反があります"; }
```

ツールからは `instanceLocation`（入力の位置）、`keyword`（制約）、
`schemaLocation`（スキーマ内の位置）を直接使えます。`anyOf` などの内訳は `details` に残ります。
`findInstance()` は現在の入力を参照します。診断後にデータを編集した場合、以前の値とは限りません。
診断位置を使い回す場合は `const JSONPointer path{ error.instanceLocation };` として保持します。
先ほどの `/1/hp` なら `enemies.at(path.parent())` で敵のオブジェクトが得られます。
ルートでは `parent()` や `back()` を呼べないため、任意の診断を扱うときは `isRoot()` で判定します。
連続して検査する場合は `JSONValidationReport report;` をループの外で宣言し、
`schema->validateAll(enemies, report, { .maxErrors = 16 });` と書くと配列の容量を再利用できます。

v0.6 の `JSONValidator::Set` から移行するには `JSONSchema::Compile` を使います。
文字列からなら `JSONSchema::Compile(JSON::Parse(text, AllowExceptions::Yes))` と書けます。
スキーマの準備とデータの検証はどちらも成功時に `true` と判定できます。
