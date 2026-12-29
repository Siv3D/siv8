# XML の読み取りと再読み込み

`XML::Load(path)` や `XML::Parse(text)` で読み込み、`root()` から要素をたどります。
**同名の要素が複数あるときは `children(U"Enemy")` を使います。** `root[U"Enemy"]` では直下の最初の 1 件だけが見つかります。

| やりたいこと | 書き方 | 判断のポイント |
|---|---|---|
| 必須の子要素から読む | `enemy.at(U"HP").get<int32>()` | 欠落や変換失敗で `Error` |
| 属性を省略できるようにする | `enemy.attribute(U"name").getOr<String>(U"敵")` | `name=""` は空文字列。省略すると「敵」 |
| 欠落と変換失敗を区別する | `if (const auto hp = enemy[U"HP"])` | 存在を確認し、`hp.getOpt<int32>()` で変換を試す |
| すべての属性を調べる | `for (const auto a : enemy.attributes())` | `a.name()` と `a.value()` で名前と値を取得 |
| [読み込みに失敗した場所を調べる](#設定を再読み込みする) | `XML::LoadResult(path)` | ファイル名、行、文字位置と理由を取得 |
| [文章の中のタグを扱う](#文章とタグが混在する場合) | `p.nodes()` | 子要素やテキストを出現順に取得 |

## 同名の要素を順番に読む

敵ごとに座標を読み、出現位置に円を描きます。XML の検索と座標への変換は読み込み時に済ませます。

```cpp
# include <Siv3D.hpp>

void Main()
{
    const XML stage = XML::Parse(UR"xml(
        <Stage>
            <Enemy name="スライム"><Pos>(160, 240)</Pos></Enemy>
            <Enemy><Pos>(320, 160)</Pos></Enemy>
            <Enemy name="ドラゴン"><Pos>(480, 240)</Pos></Enemy>
        </Stage>)xml");
    if (!stage) { throw Error{ U"ステージを読み込めません" }; }

    Array<Point> spawns;
    for (const auto enemy : stage.root().children(U"Enemy"))
    {
        const Point pos = enemy.at(U"Pos").get<Point>();
        spawns << pos;
        Print << enemy.attribute(U"name").getOr<String>(U"敵") << U" " << pos;
    }

    while (System::Update())
    {
        for (const Point pos : spawns)
        {
            Circle{ pos, 12 }.draw();
        }
    }
}
```

- 名前は大文字・小文字を区別します。`<m:Enemy>` を探すときは接頭辞も付けて `children(U"m:Enemy")` と指定します。
- `root[U"Window"][U"Width"].getOr<int32>(800)` は `Window` や `Width` がなくても、整数に変換できなくても 800 を返します。入力ミスを知らせたい場合は次の例のように存在と値を別々に調べます。
- `XML::Load(path).root()` の結果や `children()` の範囲は元の文書を共有します。再読み込みしても前に取り出した要素は古い文書を参照します。必要な値だけを保持すれば、元の文書全体をメモリに残さずに済みます。

## 設定を再読み込みする

作業ディレクトリに次の `settings.xml` を置きます。[run.py](../README.md#単独作例をビルドして実行) を使う場合は、起動時に表示される `Output` フォルダです。

```xml
<Settings filled="false">
    <Radius>60</Radius>
</Settings>
```

ファイルを編集し、R キーで読み直します。`filled` を省くと塗りつぶし、`false` にすると枠だけを描きます。
`Radius` を 0 にしたり閉じタグを書き間違えたりすると、理由を表示して前の設定を使い続けます。

```cpp
# include <Siv3D.hpp>

struct Settings
{
    int32 radius = 24;
    bool filled = true;
};

void Reload(Settings& current)
{
    ClearPrint();
    const XMLReadOptions limits{ .maxInputBytes = 4096, .maxDepth = 4, .maxNodes = 32 };
    const auto result = XML::LoadResult(U"settings.xml", limits);
    if (!result)
    {
        Print << result.error().front();
        return;
    }

    const auto root = result->root();
    if (root.name() != U"Settings")
    {
        Print << U"ルート要素は Settings にしてください";
        return;
    }

    const auto radius = root[U"Radius"].getOpt<int32>();
    if (!radius || (*radius < 1) || (200 < *radius))
    {
        Print << U"Radius に 1～200 の整数を指定してください";
        return;
    }

    Settings next{ .radius = *radius };
    if (const auto attr = root.attribute(U"filled"))
    {
        const auto filled = attr.getOpt<bool>();
        if (!filled)
        {
            Print << U"filled に true または false を指定してください";
            return;
        }
        next.filled = *filled;
    }

    current = next;
}

void Main()
{
    Settings settings;
    Reload(settings);

    while (System::Update())
    {
        if (KeyR.down()) { Reload(settings); }

        const Circle circle{ Scene::Center(), settings.radius };
        if (settings.filled) { circle.draw(); }
        else { circle.drawFrame(3); }
    }
}
```

`LoadResult()` と `ParseResult()` は最初のエラーを配列に入れて返します。
`error().front().code` で種類を判別できます。行や文字位置が分からないときはそれぞれ 0 です。
[読み込み上限](../../Siv3D/include/Siv3D/XMLReadOptions.hpp) は入力に合わせて指定します。属性の数や文字列の長さはノード数だけでは制限できません。

## 文章とタグが混在する場合

`<p>A<b>B</b>C</p>` では、`p.text()` は直下の `AC`、`p.textContent()` は子孫を含む `ABC` を返します。
どちらも空白を残し、CDATA の中身を含めます。`p.getOpt<String>()` は子要素があるため `none` です。
文章の一部を太字で描く場合など、タグの位置も必要なら [nodes()](../../Siv3D/include/Siv3D/XMLElement.hpp) で走査し、
[ノード](../../Siv3D/include/Siv3D/XMLNode.hpp) の `type()` を調べます。要素なら `asElement()`、テキストや CDATA なら `value()` を使います。

## ファイルに保存する

[XML](../../Siv3D/include/Siv3D/XML.hpp) は読み取り専用です。読み込んだ文書を文字列にするには `format()`、UTF-8 のバイト列には `formatUTF8()` を使います。
`xml.save(path)` は BOM なしの UTF-8 で保存し、成功すると `true` を返します。
元の文書を残す場合は[別の名前で保存します](../README.md#ファイルを保存するとき)。
タグの引用符や文字参照の表記は元のファイルと異なる場合があります。
