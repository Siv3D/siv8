# JSON の読み取りと編集

**読み取るときは親を `const JSON` にします。** `const auto child = data[U"key"];` でも、
`data` が変更可能なら、存在しないキーに `null` が追加されます。
ゲーム中に繰り返し使う値は読み込み時に C++ の型に変換しておきます。

| やりたいこと | 書き方 | 判断のポイント |
|---|---|---|
| ファイルや文字列を読む | `JSON::Load(path)`、`JSON::Parse(text)` | 失敗は `isInvalid()`。正しい `null` は `isNull()` |
| [設定を再読み込みする](#再読み込みに失敗しても前の設定を使う) | 別の変数に読み込んでから更新 | 読み込みや型変換に失敗しても前の設定を保てる |
| 必須の値を読む | `data[U"title"].getString()` | 親が const なら欠落や型違いで `Error` |
| 省略可能な値を読む | [`data.find(U"/title"_jsonPointer)`](#配列から必要な値を取り出す) | 欠落は `none`。見つかった値の[型変換](#型変換と入力の検査)には `getOpt<T>()` や `getOr<T>()` |
| 配列を使う | `arrayView()` で走査、[`get<Array<Vec2>>()` で取り込み](#座標の配列を保存して読み込む) | 値を一度ずつ処理するか、ゲーム内に保持するか |
| 編集前の値を残す | [`child.clone()`](#子要素の参照と複製) | 子要素はコピーしても親を参照する |
| 再読み込み後も同じ位置を探す | [JSON Pointer](#json-pointer-で位置を指定する) | パスを保存し、現在の入力から取得する |
| 必須キーや値の範囲を検査する | [JSON Schema](#json-schema-でステージを検証する) | スキーマを一度準備し、入力が変わったときに検証する |

ファイル名や JSON 形式の文字列を `JSON(text)` に渡すと、文字列そのものが値になります。
例えば `JSON(U"42")` は文字列、`U"42"_json` は数値です。各操作の契約は [JSON.hpp](../../Siv3D/include/Siv3D/JSON.hpp) にあります。

## GeoJSON の地図を描く

`example/geojson/japan.geojson` は 47 都道府県、`countries.geojson` は世界の 242 の国・地域を収録した概略図です。
それぞれの地物に `name_ja` と `name_en` が入っています。日本地図では `code` が都道府県コードの文字列です。
[地図の作例](../../Test/Manual/GeoJSON.md)では、Space で地図を切り替え、拡大して島をクリックすると、その島が属する地域全体を選択できます。

日本地図を描く最小例です。変換時に経度 135 度、緯度 35 度を原点に移し、緯度の大きい点を上に配置します。

```cpp
# include <Siv3D.hpp>

void Main()
{
    const auto map = GeoJSON::LoadResult(U"example/geojson/japan.geojson");
    if (!map) { throw Error{ map.error().message() }; }

    const GeoJSON2DOptions view{ .origin = { 135, 35 }, .scale = { 20, -22 } };
    Array<MultiPolygon> regions;
    for (const auto& feature : map->features())
    {
        auto shape = feature.toMultiPolygon(view);
        if (!shape) { throw Error{ shape.error().message() }; }
        regions.push_back(std::move(*shape));
    }

    while (System::Update())
    {
        const Transformer2D center{ Mat3x2::Translate(Scene::Center()), TransformCursor::Yes };
        for (const auto& region : regions)
        {
            region.draw(region.mouseOver() ? Palette::Orange : Palette::White);
            region.drawFrame(1, Palette::Black);
        }
    }
}
```

- v0.6 から移行する場合は [GeoJSON](../../Siv3D/include/Siv3D/GeoJSON.hpp) の `features()` を走査し、属性は `feature.properties()`、面は `feature.toMultiPolygon()` で取得します。旧 `getPolygons()` の呼び出しを描画ループに置いていた場合は、三角形分割を繰り返さないよう変換をループの前に移します。
- 単体の Geometry を読み込んだ場合は `map->geometry()` を使います。点は `toPoints()`、線は `toLineStrings()` で取得できます。該当する種類がない場合や `geometry` が null の場合、変換結果は空です。
- 1 面の頂点数は外周と穴の合計で 65,535 までです。超過すると変換は `GeoJSONErrorCode::TooManyVertices` を返します。元の座標が保持されるので、`view` の設定に `.simplifyTolerance = 0.5` を加えるなど、変換後の座標で許容する距離を指定して再試行できます。個々の面を独立に簡略化すると県境などがずれる場合があります。同梱の地図では既定の 0（無効）を使います。

## 配列から必要な値を取り出す

`players` は必須の配列です。各プレイヤーの `name` が省略されているか文字列でなければ「ゲスト」と表示します。
同じキーを何度も探すときはループの外でパスを用意し、`find()` で存在確認と取得を一度に済ませます。

```cpp
# include <Siv3D.hpp>

void Main()
{
    const JSON data = JSON::Parse(UR"({"players":[{"name":"アキ"},{}]})", AllowExceptions::Yes);
    const auto players = data[U"players"];
    const auto namePath = U"/name"_jsonPointer;

    for (const auto& player : players.arrayView())
    {
        if (!player.isObject()) { throw Error{ U"プレイヤーの形式が不正です" }; }

        const auto name = player.find(namePath);
        Print << (name && name->isString() ? name->getString() : U"ゲスト");
    }

    while (System::Update()) {}
}
```

- `AllowExceptions::Yes` を指定すると解析失敗時に `Error` が発生します。これとは別に、必須キーがない場合は const の `[]`、値が配列でない場合は `arrayView()` が `Error` を送出します。
- `name` は `Optional<JSON>` です。`if (name)` はキーの存在を調べ、値が `null` でも成立します。
- オブジェクトのキーや配列の添字も文字列で必要なときは `for (const auto& [key, value] : data)` を使います。`arrayView()` は添字の文字列化を省きます。

### 型変換と入力の検査

- 型変換に失敗すると `get<T>()` は `Error` を送出し、`getOpt<T>()` は `none`、`getOr<T>(fallback)` は既定値を返します。`player[U"name"].getOr<String>(U"ゲスト")` と書くと、キーがない場合は `getOr()` の前に const の `[]` が失敗します。
- `if (data[U"enabled"])` は値が JSON の `false` でも成立します。真偽値を読むには `data[U"enabled"].get<bool>()`、変換できないときにオフにするには取得済みの値に `getOr<bool>(false)` を使います。
- 整数への変換では小数部分が切り捨てられ、整数同士の変換では桁あふれを検出しません。`JSON(256).getOpt<uint8>()` でも結果は値ありの `0` です。個数や HP は変換前に型と範囲を確かめます。[スキーマの例](#json-schema-でステージを検証する)では両方を指定します。

## 座標の配列を保存して読み込む

この例は一時フォルダに新しいファイルを 1 つ作ります。保存した座標を読み戻し、画面に 3 個の円を描きます。
既存のファイルを読むときは `JSON::Load()` から始めます。[run.py](../README.md#単独作例をビルドして実行) で試す場合、相対パスの基準は起動時に表示される `Output` フォルダです。

```cpp
# include <Siv3D.hpp>

void Main()
{
    const FilePath path = FileSystem::UniqueFilePath();
    JSON stage = JSON::EmptyObject();
    stage[U"spawns"] = Array<Vec2>{ { 160, 240 }, { 320, 160 }, { 480, 240 } };
    if (!stage.save(path)) { throw Error{ U"保存できません " + path }; }

    const JSON data = JSON::Load(path, AllowExceptions::Yes);
    const auto spawns = data[U"spawns"].get<Array<Vec2>>();

    while (System::Update())
    {
        for (const auto& pos : spawns)
        {
            Circle{ pos, 12 }.draw();
        }
    }
}
```

- `Vec2` は `{"x":160.0,"y":240.0}` のようなオブジェクトです。外部データを用意するときは `Print << ToJSON(Vec2{ 160, 240 }).format();` で形を確認できます。[変換に対応する型](../../Siv3D/include/Siv3D/JSONSerialization.hpp)には `Point` や `ColorF` もあります。
- 空の配列を作るには `JSON::EmptyArray()`、末尾への追加には `push_back()` を使います。`JSON(42)` は数値、`JSON{ 42 }` は配列 `[42]` です。配列の範囲外に `[]` で書き込むと `Error` が発生します。
- 保存用の文字列には `format()`、送信用の UTF-8 文字列には `formatUTF8Minified()` を使えます。[ファイルを保存するとき](../README.md#ファイルを保存するとき)は `save()` や `saveMinified()` の戻り値を確認します。

### 再読み込みに失敗しても前の設定を使う

`JSON::Load()` で別に読み、全項目の変換に成功した時点で設定を入れ替えます。
上のファイルに任意の `showHints` を追加する例です。省略時はオン、`false` ならオフ、
`null` や型違いならファイル名と理由を表示して前の設定を維持します。

```cpp
struct Settings
{
    Array<Vec2> spawns;
    bool showHints = true;
};

void Reload(Settings& current, FilePathView path)
{
    try
    {
        const JSON data = JSON::Load(path, AllowExceptions::Yes);
        const auto hints = data.find(U"/showHints"_jsonPointer);
        current = Settings{ data[U"spawns"].get<Array<Vec2>>(), hints ? hints->get<bool>() : true };
    }
    catch (const Error& e)
    {
        Print << path << U" " << e.message();
    }
}
```

`Main()` で `Settings current;` を保持し、起動時と再読み込み時に `Reload(current, U"settings.json");` を呼びます。
現在の JSON に直接 `load(path)` を呼ぶと、失敗時にその値が Invalid になります。
既定の `JSON::Load()` はファイルの未作成と破損の両方で Invalid を返すため、失敗しただけで初期値を上書き保存するのは避けます。

## 子要素の参照と複製

次の各行は、変更可能な `JSON data` に配列 `players` がある場合の例です。

| 目的 | 書き方 | 結果 |
|---|---|---|
| 読み取り専用で参照する | `const JSON& view = data;` のあと `const auto players = view[U"players"];` | 配列を複製せずに読めます。 |
| 親の配列を編集する | `auto players = data[U"players"];` | `players.push_back(...)` は親にも反映されます。 |
| 関数から返す、別に保存する | `JSON copy = data[U"players"].clone();` | 親が破棄されても使えます。 |
| 既存の変数に内容を代入する | `dest = data[U"players"];` | `dest` が変更可能な子要素を参照中なら、その子要素の内容を書き換えます。 |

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
        Print << hp << U" = " << *value; // /enemies/1/hp = 30
    }

    while (System::Update()) {}
}
```

- 省略可能な値には `find(path)`、見つからないときに `Error` を出すなら `at(path)`、存在確認だけなら `contains(path)` を使います。どれも途中のキーや配列要素を自動で作りません。
- `stage[U"/a/b"]` は 1 個のキー、`stage.at(U"/a/b"_jsonPointer)` は 2 階層の指定です。キーそのものに `/` や `~` を含む場合は `JSONPointer{} / U"a/b" / U"~hp"` と組み立てると、`/a~1b/~0hp` に変換されます。
- 外部入力には `const auto path = JSONPointer::Parse(text);` を使います。失敗時は `path.error().position` で位置を確認できます。成功したら `stage.find(*path)` で値を探します。例えば `/01` はオブジェクトのキーとして有効ですが、配列の添字には使えません。
- `find()` と `at()` は一時的な JSON に対して呼べません。`stage[U"enemies"].find(...)` はコンパイルできないため、ルートからのパスを組み立てて `stage.find(hp)` と書きます。
- 検索結果は `if (auto value = ...)` のように毎回新しい変数で受け取ります。前回の結果を持つ `Optional<JSON>` に別の検索結果を代入すると、前回の参照先を書き換えることがあります。配列を並べ替えると、同じパスが別の敵を指すことにも注意してください。

v0.6 の `access()` からの移行には、既存の値なら `at()` を使います。
新しいキーの追加には親を取得して `stage.at(hp.parent())[U"speed"] = 3;` のように書きます。

## JSON Schema でステージを検証する

ステージやアイテムの定義を複数人で編集したり、AI で生成したりするときは、
同じスキーマをエディタの補完とゲームの読み込みに使えます。
[JSONSchema](../../Siv3D/include/Siv3D/JSONSchema.hpp) を一度準備し、
読み込みや再読み込みのときに検証します。

次の例は、敵ごとに名前と 1〜999 の整数の HP を求めます。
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
                "hp": { "type": "integer", "minimum": 1, "maximum": 999 }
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
            Print << enemy[U"name"].getString() << U" HP " << enemy[U"hp"].get<int32>();
        }
    }

    while (System::Update()) {}
}
```

- ファイルを使う場合は `JSONSchema::Load(U"enemies.schema.json")` と `JSON::Load(U"enemies.json", AllowExceptions::Yes)` で読み込みます。スキーマの準備に失敗したら `schema.error().code` と `schema.error().message()` で原因を確認します。
- スキーマの `$schema` は `http://json-schema.org/draft-07/schema#`（省略時の版）または `https://json-schema.org/draft/2020-12/schema` を指定します。同一文書内の `$ref` を利用できます。外部のファイルや URL は自動取得しません。
- `properties` で型を指定してもキーは省略できます。必須のキーは `required` にも列挙します。`integer` には `1.0` も含まれます。この例は範囲も検証するので、成功後は HP を `int32` で取得できます。
- `format` は注釈で、`default` による補完も行いません。JSON の読み込み時にコメントは読み飛ばされ、重複キーは最後の値だけが残ります。スキーマで元のテキストの重複は検出できません。

### エディタで複数の違反を表示する

上の `if (const auto result = ...)` と `else` を次に置き換えます。
`report.isValid()` で合否も分かります。先に `validate()` を呼ぶと入力全体の変換と検証が二度発生します。

```cpp
JSONValidationReport report;
schema->validateAll(enemies, report, { .maxErrors = 16 });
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

編集時と再読み込み時に同じ `report` へ結果を上書きし、描画時は直近の結果を使います。
`maxErrors` は保存する最上位の診断数です。既定の `0` は無制限で、上限を指定しても
`anyOf` などの内訳 `details` の件数や検証時間は制限されません。

### 診断から編集する場所を探す

分岐には `error.code` と `error.keyword`、入力の位置には `const JSONPointer path{ error.instanceLocation };` を使います。
`error.schemaLocation` は制約の URI で、取得できないときは `none` です。

| 違反 | `instanceLocation` の例 | 指している値 |
|---|---|---|
| 2 番目の敵の HP が 0（`minimum`） | `/1/hp` | HP 自体。親の敵は `path.parent()` で指定 |
| 2 番目の敵に HP がない（`required`） | `/1` | キーを追加する敵のオブジェクト |
| ルートが配列でない（`type`） | 空文字列 | ルート自身。`path.isRoot()` が true なら `parent()` と `back()` は使えない |

`error.findInstance(enemies)` は現在の値を読み取り専用で参照します。
修正する場合は `enemies` を変更可能な `JSON` にし、`if (auto value = enemies.find(path))` で取得し直します。
上の `minimum` の例なら `*value = 1;`、HP が欠落した `required` の例なら `(*value)[U"hp"] = 1;` と書き、修正後に再検証します。

### v0.6 からの移行

v0.6 の `JSONValidator::Set` から移行するには `JSONSchema::Compile` を使います。
文字列からなら `JSONSchema::Compile(JSON::Parse(text, AllowExceptions::Yes))` と書けます。
スキーマの準備とデータの検証はどちらも成功時に `true` と判定できます。
