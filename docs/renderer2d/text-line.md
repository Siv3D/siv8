# 行と段落の配置

位置や矩形を指定して描くには [ラベル](#ラベルの配置と再利用)、横書き単一行の字形や基線を調べるには [TextLine](../../Siv3D/include/Siv3D/TextLine.hpp)、選択や文字送りを扱うには [TextLayout](../../Siv3D/include/Siv3D/TextLayout.hpp) を使う。いずれも通常の文字列と書式付きの原文に対応する。[可変幅の会話文](../../Test/Manual/RichTextLayout.md)で、同じ文章の禁則と文節優先を比較できる。

## 単一行の再利用

[RichText](../../Siv3D/include/Siv3D/RichText.hpp) で文字列や画像をつなぎ、[TextLine](../../Siv3D/include/Siv3D/TextLine.hpp) で字形と位置を決める。[会話文と合字の作例](../../Test/Manual/TextLine.md)は、1 行の途中で書体・色・サイズを変え、同じ配置でボタン画像を切り替える。書式が要らない行には直接 `StringView` を渡せる。

作成後は原文と使用書体を行が所有する。本文、書式、代替書体、タブ幅などを変えた時は作り直す。移動、[本文色や透明度の変更](#本文色と区間色)、同じ縦横比の [TextIcon の差し替え](text-icons.md#素材の保持と差し替え)だけなら行を再利用する。配置時の原文走査と字形形成は長文ほど高く付く。[構築時間と再利用の実測](text-rendering-baseline.md#textline-の構築と再利用)を参照。

### 区間のサイズを本文に合わせる

本文のサイズは配置や描画で指定し、省略すると主書体の基本サイズになる。区間に別の書体だけを指定しても本文サイズのまま。例えば本文が 30 → 40 px に変わると、`.size = 1.5_em` の区間は 45 → 60 px、`.size = 46` は 46 px のままになる。実行時に倍率を決めるときは `TextSpanSize::Em(scale)` を使う。

```cpp
const TextSpanStyle emphasis{ .font = bold, .size = 1.5_em, .color = Palette::Gold };
const RichText text = RichText{}.append(U"報酬は ").append(U"50", emphasis).append(U" G です。");
const auto label = font(text);
label.draw(smallArea, { .size = 30 });
label.draw(largeArea, { .size = 40 });
```

区間に画像を置くときは、その区間の実寸が [画像の高さと送り幅](text-icons.md) の 1 em になる。サイズを区間の切り替わりで解決し、指定方法が違っても実寸と他の字形形成条件が一致すれば合字やカーニングを保つ。

## 原文と配置の寿命

`RichText`、`TextLine`、`TextLayout` の原文や配列を参照する場合は変数に保持する。例えば `const TextLayout layout{ font, message };` を作ってから `const auto& rows = layout.lines();` とする。一時オブジェクトからの参照取得はコンパイル時に拒否する。共有された原文を意図せず移動したり全文を複製したりせずに済む。区間の要素は `append()` 後、行・描画区間・字形の要素は `reflow()` 後に取得し直す。

`message.append(...)` は同じオブジェクトを参照で返す。`RichText{}.append(...)` は連結した結果を値で返すので、続けて画像を追加したり、`font(RichText{}.append(U"警告", { .color = Palette::Orange }))` としてラベルに渡したりできる。

[代替書体の登録](../../Siv3D/include/Siv3D/Font.hpp)では、直接の代替先を登録順に保持する。主書体に B、B に C を登録しても、主書体の欠字を C から補うには C も主書体へ登録する。所有関係は C までつながるため、C から主書体への登録は拒否する。重複と循環の検査は[追加時だけ](../../Siv3D/src/Siv3D/Font/FontData.cpp)行う。

## 原文の位置を保持する

添字は原文の UTF-32 要素単位で、範囲は半開区間。次の三つは数も順序も異なり得る。

| 配列 | 順序と意味 | 例 |
|---|---|---|
| `graphemes()` | 原文順。[拡張書記素](text-boundaries.md)と挿入画像の境界 | かと結合濁点で 1 要素。挿入画像は前後の結合記号から独立する |
| `glyphs()` | 描く順。字形番号、原文範囲、ペン位置、送り、位置補正、分割時の再形成の要否 | Noto CJK JP の office では ffi が原文 [1, 4) の 1 字形。基底文字と記号が同じ範囲を共有することもある |
| `runs()` | 描く順。実際の書体、サイズ、色、対応する字形列または画像、配置位置 | 代替先の字形番号はその区間の書体で解釈する。画像とタブには字形がない |

画像を挿入すると原文に U+FFFC が 1 個入る。文字として渡した U+FFFC と区別するには区間の `icon` を見る。選択やコピーを実装する際は原文を基準にし、字形数や描画順を原文位置に流用しない。合字の内部でも[書記素ごとの選択](#位置照会と文字送り)ができる。

## 字形を決める境界と色を決める境界

[配置処理](../../Siv3D/src/Siv3D/Font/SivTextLine.cpp)は書記素の先頭の書式を採る。書体・サイズ・言語・文字体系で字形形成の区間を分ける。共通文字などは同じ書式の直前の文字体系に寄せ、区間冒頭では後続の体系に寄せる。ひらがなとカタカナは OpenType の `kana` を共有する。言語は行の指定を区間で上書きできる。

言語には BCP 47 のタグを指定する。例えば日本語なら `U"ja"`、地域を明示するなら `U"ja-JP"`。同梱の Noto Sans CJK SC と TC では「骨」に `ja`、`ja-JP`、`ja-jp` のどれを渡しても、その書体の既定字形から日本語の字形に切り替わる。空指定では環境の既定言語を使うため、[書体の既定字形との比較](../../Test/Test_TextLine.cpp)には言語置換前の字形を使う。

色・装飾・[文字の描画効果](#区間別の-textstyle)だけが変わる場合は一緒に字形形成する。書式の境界をまたぐ合字には先頭の指定を使う。`EnableLigatures::No` は liga・dlig・clig を無効にする。`Font::getResolvedGlyphs()` などの直接照会でも必須合字 rlig と文脈依存の calt は残すので、文字ごとに別々の字形を得られるとは限らない。

[書体の解決](../../Siv3D/src/Siv3D/Font/FontData.cpp)では、欠字を含むクラスタを代替先で処理する。周辺の原文も HarfBuzz に渡し、RTL でもクラスタの末尾を論理順で復元する。すべての候補に字形がなければ主書体の欠字を残す。主書体に単色の字形がある時に絵文字用の書体を優先する機能はない。確実にカラー絵文字にしたい区間には書体を明示する。

### 本文色と区間色

[区間の色](../../Siv3D/include/Siv3D/RichText.hpp)を省略すると、描画時の本文色を使う。例えば次のラベルでは、数字をオレンジに保ったまま本文を黒にできる。矩形では数字も含めて半透明にする。

```cpp
RichText message;
message.append(U"残り ").append(U"10", { .color = Palette::Orange }).append(U" 秒");
const auto label = font(message);
label.draw(pos, Palette::Black);
label.draw(area, ColorF{ Palette::Black, 0.5 });
```

未指定と明示した白を[描画区間](../../Siv3D/include/Siv3D/TextLine.hpp)まで区別し、[描画時](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)に区間ごとに色を決める。色だけの変更で字形形成や折り返しをやり直す必要はない。自動で付ける「…」は本文色で描く。原文中の「…」には周囲の文字と同様に色を指定できる。

本文色のアルファは全区間に乗算する。カラー絵文字と着色しない画像は元の RGB を保つ。画像も含めて全体に色を乗算する場合は [ScopedColorMul2D](../../Siv3D/include/Siv3D/ScopedColorMul2D.hpp) を使う。[会話枠の作例](../../Test/Manual/RichTextLayout.md)では本文色と透明度を別々に変えられる。

### 背景色・下線・取り消し線

[文具店の作例](../../Test/Manual/RichTextDecoration.md)では、旧価格に取り消し線を引き、新価格を下線と背景で強調する。単位だけ文字サイズを変えても下線と背景がつながる。

```cpp
RichText offer;
offer.append(U"1,200 円", { .strikethrough = Palette::Red })
     .append(U" → ")
     .append(U"800 円", { .color = Palette::Black, .underline = true, .backgroundColor = Palette::Gold });
font(offer).draw(Vec2{ 40, 60 });
```

[TextSpanStyle](../../Siv3D/include/Siv3D/RichText.hpp) の `underline` と `strikethrough` は `true` で区間の文字色に従う。明示した線色と背景色には本文色のアルファだけを掛ける。線の塗りは文字や画像の手前に描く。横書きの下線は基線の下、縦書きでは列の右にそろえる。取り消し線は区間の文字サイズに合わせ、縦書きでは列の中央を通す。

背景は行高または列幅全体を覆い、追加の `lineGap` は空ける。空白、タブ、画像の送りも装飾に含める。改行と自動で付ける「…」には付けない。選択やホバー中だけの強調には [selectionRects()](#本文中の語にリンクを付ける) が使える。

下線と取り消し線は[全体のスタイル](#richtext-全体の-textstyle)と[区間ごとの上書き](#区間別の-textstyle)に従い、輪郭と影を文字と同じ色で描く。線に別の色を指定しても輪郭色と影色は `TextStyle` から取り、線の塗りのアルファを掛ける。文字の効果も含めて一緒にフェードさせるには `ScopedColorMul2D` を使う。発光と文字用のカスタムシェーダーは線に適用しない。

[描画処理](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)では字形の準備後、背景、線の影、線の輪郭、文字と画像、線の塗りの順に描く。取り消し線が文字を横切っても、輪郭で文字の細部を覆わずに済む。文字送りの途中では最後の区間を次のクラスタのペン位置で切る。特に縦書きでは字形の送りに字間を含まないため、この位置が必要になる。装飾で計測領域や当たり判定は変わらない。

**線幅と継ぎ目**　線幅は取り消し線では文字サイズ、下線では行の寸法を基準に 8% とし、最小幅は 1 px とする。40 px の文字で `Outline(8)` の内縁をそのまま使うと 3.2 px の線から塗りが消えるため、元の幅の半分と 1 px の大きい方を残す。連続した下線では先頭の文字サイズと書体を基準に[輪郭幅、影の移動量、ぼかし半径](msdf-font.md#textstyle-units-and-migration)を決める。塗り、輪郭、影はそれぞれ同じ条件の隣接区間をまとめ、色の境界に端の丸みや余分な縁を付けない。

**影**　硬い影は外縁を含む線をずらし、元の線と重なる部分を抜いて描く。丸い外縁では重なりを角丸矩形で近似する。これにより、半透明の線でも影の移動量が 0 をまたぐ瞬間に線全体が明滅しない。

`SoftShadow` は基本サイズで最大 8 テクセルの半径を描画座標に換算し、その 2.5 倍を [Line::drawShadow()](../../Siv3D/src/Siv3D/Line/SivLine.cpp) のぼかし幅に渡す。画面上の半径が 1 px 未満では、MSDF の文字と同様に半径 0 の硬い影から徐々に切り替える。両方の影が重なる部分は合成後のアルファを保つ。[図形のぼかし](README.md#shape-shadows)と MSDF の距離による減衰は異なるので、細い線や半透明の線では影の濃さに差が出る。

換算係数は macOS の Metal で M+ 1p Bold（MSDF 基本サイズ 48）の横棒「―」と同じ寸法の線を並べて比較した。黒地に白い影を文字サイズの 25% 下へずらし、描画サイズ 24・40・64 px と半径 2・5・7.5・12・15% の 15 条件を使った。画素の R 値の絶対差の総和を横棒側の R 値の総和で割った値の平均は、2 倍で 14.45%、2.5 倍で 10.20%、2.75 倍で 10.13%、3 倍で 11.67% だった。半径が大きいと 2.75 倍では影が薄くなるため 2.5 倍を採用した。

### RichText 全体の TextStyle

区間の色やサイズを保ったまま、[TextStyle](../../Siv3D/include/Siv3D/TextStyle.hpp) で MSDF の文字に輪郭・影・発光を、[下線と取り消し線](#背景色下線取り消し線)に輪郭・影を付けられる。[文具店の作例](../../Test/Manual/RichTextDecoration.md)では **S** キーで価格、説明文、縦書きの半券の効果を切り替える。画像、カラー絵文字、背景にはこれらの効果が付かない。

```cpp
const Font font{ FontMethod::MSDF, 36, 6, Typeface::Bold };
RichText offer;
offer.append(U"本日限定　").append(U"800 円", { .color = Palette::Orange, .underline = true });
const auto label = font(offer);
const auto style = TextStyle::Outline(0, 4, Palette::Black);
const RectF area{ 40, 120, 360, 80 };

label.draw(style, Vec2{ 40, 40 });
if (label.fits(style, area).fits)
{
    label.draw(style, area);
}
```

[ラベル](#ラベルの配置と再利用)では `region(style, pos)` や `fits(style, area)` に描画と同じスタイルを渡すと、字間と行高倍率を反映した領域を取得できる。輪郭や影のはみ出しは含まない。効果だけ変える場合は同じ配置を再利用する。

[TextLine](../../Siv3D/include/Siv3D/TextLine.hpp) や [TextLayout](../../Siv3D/include/Siv3D/TextLayout.hpp) では、配置時に決めた字間と行高を保つ。`layout.drawGraphemes(style, count, pos)` のように[文字送り](#位置照会と文字送り)の途中で効果を変えても、改行位置や選択範囲は動かない。

### 区間別の TextStyle

[TextSpanStyle::textStyle](../../Siv3D/include/Siv3D/RichText.hpp) で一部の文字の効果を置き換えられる。次の例では「本日限定」と「円」は描画時の輪郭を継承し、「800」には影だけを付け、「（税込）」は効果を外す。

```cpp
const Font font{ FontMethod::MSDF, 36, 6, Typeface::Bold };
RichText offer;
offer.append(U"本日限定　")
     .append(U"800", { .color = Palette::Orange, .textStyle = TextStyle::Shadow({ 4, 6 }) })
     .append(U" 円")
     .append(U"（税込）", { .textStyle = TextStyle::Default() });
font(offer).draw(TextStyle::Outline(0, 4), Vec2{ 40, 60 });
```

区間の効果は折り返した先にも続く。自動で付いた「…」は全体の効果を使う。区間の `characterSpacing` と `lineHeightScale` は無視する。[文具店の作例](../../Test/Manual/RichTextDecoration.md)では **P** キーで区間指定の有無を、**S** キーで全体の効果を切り替えられる。

[描画区間](../../Siv3D/include/Siv3D/TextLine.hpp)には継承と明示的な `Default()` を区別して保存する。全体の効果は描画ごとに変えられるため、どちらも標準の表示になる場合でも区間を分ける。同じ書体と輪郭シェーダーが続いても色や太さだけ変わることがある。[描画処理](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)は書体の基本サイズと適用するスタイルの参照先を調べ、どちらかが変わると MSDF の定数を更新する。

### 右から左に読む文字の連結

RTL の区間に欠字があれば、[Unicode の連結規則](https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-9/)に沿って、主書体のクラスタをまたいで連結する範囲を求める。連結形が既に崩れた主書体の出力では、HarfBuzz の分割フラグが立たないことがある。[Unicode 17 の連結属性](text-boundaries.md#unicode-データの更新)を原文から引くと、母音記号を越えた接続と、ZWNJ や空白による切れ目を区別できる。

同じ書体・サイズ・言語で形成する範囲内で、次の順に書体を決める。

1. 欠字を含む連結全体を描ける最初の代替書体を使う。
2. 全体を描ける候補がなければ、主書体で欠字を含む複数のクラスタが、代替先で欠字のない 1 クラスタにまとまる範囲を残す。両端は主書体のクラスタ境界に限り、重なる候補は登録順に選ぶ。主書体だけで描ける部分を合字にするために書体を替えることはない。
3. 残る欠字はクラスタ単位で登録順に補う。同じ書体で合字と隣の文字を補う場合は、一緒に形成した結果から両者の位置調整を得る。

例えば試験書体の `U"نلا"` では、主書体にアリフ、代替先にヌーンがない。先頭のヌーンは主書体の語頭形、後続のラームとアリフは代替先の必須合字になる。合字だけを取り出して再形成すると直前での分割に関するフラグが消えるため、連結全体で得た字形と送り、位置補正、分割フラグを一緒に使う。任意合字の有効・無効は HarfBuzz に渡す設定に従う。

代替先が 1 書体で、主書体の各クラスタを分断せずに欠字をすべて補える場合は、両書体の字形列を照合してそのまま出力できる。複数候補の場合は連結ごとに採用範囲を決め、書体ごとの形成バッファを再利用する。連結の手前にも欠字が続く場合は、境界をまたぐ基底文字と結合記号を一緒に再形成できるようにする。明示した書体・サイズの境界や、複数の書体を併用する場合には、線のつながりや書体をまたぐ位置調整を保証できない。[書体による差と費用](text-rendering-baseline.md#連結する文字の代替)を参照。

[アラビア文字の代替処理](../../Siv3D/src/Siv3D/Font/FontData.cpp)では、同じ形成区間内に限り、欠字も含めて HarfBuzz の結果を直近 8 件まで保存する。対象範囲とその前後を両側の U+0020 まで含めて比較し、区切りを除く合計が 8 文字以内で、書体・文字列・対象の相対位置と長さが一致したときだけ使う。語中の 1 文字を補う場合も前後のつながりを区別できる。字形数が 8 を超える結果は保存しない。原文位置は今回の出現箇所に移し、送り、位置補正、分割フラグは維持する。再利用できない入力が続く場合は一定回数の検索を省く。

### 短い区間の一括形成

日本語の会話文では漢字・仮名・欧文の切り替えで短い区間が大量に生じる。漢字の設定ですべてを形成すると仮名固有の置換を失う。左から右の横書きと上から下の縦書きでは、書体・サイズ・言語が同じ短い区間を文字体系別にまとめ、同じ文字列もまとめた範囲内でだけ再利用する。結合記号や異体字セレクタなどを含む区間は原文から直接形成する。

まとめた結果から各区間を取り出すには、入力とクラスタと字形が 1 対 1 で、両端が [HarfBuzz の分割可能な位置](https://harfbuzz.github.io/harfbuzz-hb-buffer.html#hb-glyph-flags-t)であることが必要。例えば離れた「ア」と「ノ」に仮の隣接でカーニングが入った場合は元の区間に戻って形成する。区間内部の位置調整や分割フラグは維持する。欠字を代替する場合も元の区間と前後の文脈を使う。[反復の有無による費用の違い](text-rendering-baseline.md#短い区間の一括形成)を参照。

## 計測と描画の境界

- 左端のベースラインから右・下を正とする。HarfBuzz の 26.6 値の縦方向を反転し、表示サイズに換算する。合成太字や埋め込み画像では単体の送りの差を補い、カーニングとゼロ送りを保つ。位置補正は次のペン位置に足さない。
- 上下の高さは主書体の値を下限に、使用書体と画像を含むよう別々に広げる。`region()` は左上、`regionBase()` はベースラインから同じ配置領域を返す。幅は送りの合計で、斜体や画像のはみ出しを含む画素の外接矩形とは異なる。タブ位置は主書体と行頭を基準にする。
- [描画処理](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)は全区間の字形画像を用意してからアトラスを転送し、最後に確定した寸法から UV を計算する。画像がアトラスに入らなければ行の一部も描かず失敗を返す。等倍 Bitmap の描画位置だけを画素に丸める。MSDF、カラー字形、挿入画像はそれぞれの描画方法と着色規則に従う。
- [回帰試験](../../Test/Test_TextLine.cpp)で保持した行の描画結果、代替書体、合字、結合列、RTL、計測時のテクスチャ、準備失敗後の再試行を確認する。

## ラベルの配置と再利用

文字列にも [RichText](../../Siv3D/include/Siv3D/RichText.hpp) にも `font(text).draw(pos)` と `font(text).draw(area)` を使える。ラベルは原文と書体を保持し、[最初の計測・描画](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)で必要な配置を作る。短いスコアや数値はその場で作成できる。固定のメッセージや長文は `const auto label = font(text)` をループの外で保持すると、毎フレームの原文コピーと字形形成を省ける。[作り直しと再利用の実測](text-rendering-baseline.md#ラベルの作り直しと再利用)を参照。

| ラベル | 位置を指定 | 矩形を指定 |
|---|---|---|
| [DrawableText](../../Siv3D/include/Siv3D/DrawableText.hpp) | 基本サイズの字形と位置補正を保持。サイズや色を変えて再利用できる。 | 位置用の字形とは独立に段落を配置。両方の呼び出しを使ったときだけ両方を保持する。 |
| [DrawableRichText](../../Siv3D/include/Siv3D/DrawableRichText.hpp) | 明示改行のみで段落を配置。原文と書式はラベル作成時の内容、画像は共有する。 | 位置指定とは独立に直近の矩形の配置を保持。両方を使う場合だけ両方の段落を保持する。 |

通常文の矩形版は横書きと[縦書き](#縦書きの段落)に対応する。通常文とリッチテキストが同じ [TextDrawOptions](../../Siv3D/include/Siv3D/TextDrawOptions.hpp) を受け取り、段落の折り返しと省略を共有する。計測の `label.fits(area, options)` と描画の `label.draw(area, options, color)` は、同じ寸法と設定なら同じ配置を使う。位置と本文色は配置に影響しない。幅・高さ・最大行数だけの変更では[配置の上限](#配置の上限を変更する)を更新する。コピー元や独自効果の呼び出し元が前の配置を使っている場合も、字形形成の結果と改行候補を共有し、変更先の行と表示用の字形だけを組み直す。書体設定を変えたり、新しいアイコンに組み替えたりしたらラベルを作り直す。選択や文字送りも使う場合は、最初から `TextLayout` を保持すると配置と原文をそのまま照会に使える。

`DrawableText` のコピーは原文と位置用の字形を共有する。右辺値から `text()` や `resolvedGlyphs()` で内容を取り出すときは、ほかのラベルや進行中の描画が参照していれば必要な分だけ複製する。

`DrawableText` の原文・書体・読み方向・字形は `label.text()`、`label.font()`、`label.readingDirection()`、`label.resolvedGlyphs()` で取得する。原文と配置を別々に書き換えると保持した字形や原文の添字が無効になるため、変更時は `label = font(newText)` とラベル全体を入れ替える。`resolvedGlyphs()` が返すのは位置指定用の字形列。矩形での行末の再形成や省略記号を含む字形列は `TextLayout::glyphs()` で得られる。

[TextDrawResult](../../Siv3D/include/Siv3D/TextDrawResult.hpp) から、描画の成否は `succeeded()`、全文が収まったかは `fits()`、省略は `isTruncated()` で調べる。1 行分の高さや 1 列分の幅がなければ 0 行、既定の省略記号は「…」。[TextStyle や ITextEffect を明示する矩形版](text-layout.md#矩形のスタイルと効果)も同じ戻り値を使う。旧 API からの変更例は[テキスト描画 API の移行](text-layout.md#テキスト描画-api-の移行)を参照。

## 縦書きの段落

[通常文の矩形版](../../Siv3D/include/Siv3D/DrawableText.hpp)は右上から下に書き、枠の高さで折り返して左の列へ進む。幅と `maxLines` が列数を制限する。位置や色だけを変えて描く場合は、ラベルを保持すると前回の配置を再利用できる。

```cpp
constexpr auto vertical = ReadingDirection::TopToBottom;
const RectF area{ 40, 60, 240, 360 };
const auto letter = font(vertical, U"「雨だね」と、君は言った。");
const TextDrawOptions options{ .wrap = TextWrap::JapaneseStrict, .maxLines = 4 };
const auto measured = letter.fits(area, options);
const auto drawn = letter.draw(area, options, Palette::Black);
```

書式や画像を含む `RichText` を縦書きにする場合や、文字送りや選択が必要な場合は `TextLayout` を使う。読み方向は構築時に指定する。縦横とも配置の原点は**実寸の左上**。右端を枠にそろえるには、枠の右上から配置の実幅を引く。枠の高さが変わるだけでも列数が変わるため、[再配置](#配置の上限を変更する)の後に原点を求め直し、描画と位置照会に同じビューを使う。

```cpp
TextLayout layout{ font, text, {
    .width = area.w, .height = area.h, .wrap = TextWrap::JapaneseStrict,
    .maxLines = 4, .direction = ReadingDirection::TopToBottom
} };
const auto placed = layout(area.tr() - Vec2{ layout.width(), 0 });
const auto hit = placed.hitTest(Cursor::PosF());
placed.draw(Palette::Black);
```

- `lines()` は右端の列から読み順に並ぶ。`width` と `height` は画面上の寸法。各列の `baseline` は列上端の基線点。字形と区間の `pen` はそこからの相対位置で、X は右、Y は下が正。列の実幅が決まってから基線だけを左上基準に直せる。
- 主書体の高さを列幅の下限とし、明示した書体・文字サイズと画像幅に合わせて広げる。代替書体だけでは列を広げない。`lineHeightScale` は右端から基線までの距離を保って列幅に掛ける。`lineGap` は列間だけに加える。[位置指定版](text-layout.md#縦書きの計測と描画)と同じ幅に収めるため、等幅で空きのない列は列幅と列数の積で測る。
- タブは主書体の `spaceYAdvance()` と列頭を基準にする。画像は直立させ、基線と縦送りの中央に置く。既定の送りは画像高で、`TextIconOptions::advance` があればその値を使う。
- [禁則と省略](#禁則と省略の境界)は横書きと共通。全文、分割後の断片、生成する「…」はすべて縦方向で形成する。同じ文字数が入る条件で改列位置を比べると、縦書き専用の字形や送りによる差と禁則の差を分けられる。

## 段落の折り返しと再配置

[TextLayout の実装](../../Siv3D/src/Siv3D/Font/SivTextLayout.cpp)は、枠に依存しない情報と表示用の配置を分ける。以下では横書きを例に説明する。単一行の `TextLine` では方向を明示して RTL も選べる。[DrawableText の横書き](text-layout.md#横書きの計測と描画)も同じ字形形成を使う。[方向が混在する段落](proposals/text-rendering.md#段落内の双方向処理)の自動並べ替えは未対応。

1. **準備**。書記素、書体と字形、[改行候補](text-boundaries.md)、書体や画像の上下の寸法を求める。色や太字の境界も含めて本文を一度に改行判定に渡す。BudouX には画像として挿入した位置だけを渡す。タブ幅もここで確定する。
2. **行末の選択**。明示改行または終端まで入ればその位置を採る。あふれるときは、指定された文節優先の候補、通常の候補、長い単語内の候補の順で、各組の一番後ろを使う。タブは行頭から測り直し、末尾空白も送り幅に含める。CRLF はまとめて消費し、末尾の改行に続く空行も数える。
3. **幅の再確認**。合字の送りは一度だけ足す。書記素ごとに等分して足すと丸めで行幅を超え、途中で分けた後の幅も正しく見積もれない。例えば ffi の途中で改行したら、次の行頭の fi を形成してその幅を使う。行の先頭または末尾が合字の内部や HarfBuzz の `UNSAFE_TO_BREAK` の境界なら、その行を再形成する。原文上の位置を復元し、収まらなければ前の候補を試す。
4. **表示範囲の決定**。主書体と各区間の上下の最大値で行高を決め、行間は表示行の間だけに加える。省略時は記号の寸法も含めて[最終行に残せる範囲](#禁則と省略の境界)を調べる。行頭の大きな画像や文字が収まらなくても、その行に「…」が入れば記号だけを表示する。
5. **描画**。表示する全行の区間を一度に渡し、単一行と同じ描画処理を使う。各行の `baseline` に各区間・字形の `pen` を加える。リサイズやアトラスの拡張をまたいでも、テクスチャ座標を配置に保持しない。

書記素と字形が 1 対 1 で、進行方向にしか送りがなければ、改行情報の字形番号と送り量を再配置に使える。横書きでは位置補正がゼロの字形が対象。縦書きは多くの字形で原点補正が必要なので、補正値だけを別に残す。画像と制御文字は字形のない単独の区間として扱う。合字や複数の字形に分かれる結合列などは、その箇所の原文範囲・送り・位置補正・分割フラグをまとめて残す。

この方法で [全文分の字形配列の重複](text-rendering-baseline.md#合字や結合記号を含む長文) を避ける。元の配列は表示用に転用し、初めから行数や列数が制限されていれば解放する。保存対象が全字形の半数を超えるときは複製時の一時メモリと転記を抑えるために元の配列をそのまま保持する。

### 配置の上限を変更する

[TextLayout](../../Siv3D/include/Siv3D/TextLayout.hpp) の `constraints()` は指定した上限を値で返し、`width()` と `height()` は表示する部分の実寸を返す。幅と高さは常に画面上の寸法を指す。`setWidthLimit()` で変わるのは横書きでは折り返す位置、[縦書き](#縦書きの段落)では枠に入る列数。

| やりたいこと | 呼び出し |
|---|---|
| 高さと行数・列数の上限を保って幅を変える | `layout.setWidthLimit(640)` |
| 横書きの自動折り返しを解除する | `layout.setWidthLimit(none)` |
| 縦書きの自動折り返しを解除し、幅と列数の上限を保つ | 下の例で `limits.height = none;` |
| 高さ制限を外し、幅 320 px で最大 2 行にする | `layout.reflow({ .width = 320, .maxLines = 2 })` |
| 幅・高さ・行数の上限をすべて外す | `layout.reflow({})` |

`reflow()` では省略した上限がすべて外れる。高さだけを変える場合は次のように現在の上限を使う。幅も同時に変えるときは `limits.width` も更新して一度だけ再配置する。

```cpp
auto limits = layout.constraints();
limits.height = area.h;
layout.reflow(limits);
```

枠の寸法や行数が 0 で表示できなくても、再配置は成功し得る。全文が収まったかは `fits()`、省略された範囲は `omittedRange()` で調べる。同じ上限を指定すれば行組みを省略する。コピー元の配置は変わらない。書式・書体・文字サイズ・画像の縦横比を変える場合は全体を作り直す。[実測と再現条件](text-rendering-baseline.md#textlayout-の初回配置と幅変更)を参照。

## 禁則と省略の境界

- 標準は `TextWrap::Japanese`。小書き仮名と長音符の行頭も避けるなら `JapaneseStrict`。それぞれの候補で文節を優先する指定が `Phrase` と `PhraseStrict`（日本語の BudouX モデルを使用）。モデルがなければ対応する日本語の規則を使う。`Unicode` でも拡張書記素の内部では区切らない。
- `TextSpanStyle::noBreak` を連続して指定した区間は書体・色・画像をまたいでまとめる。明示改行は優先する。長い単語の[緊急分割](../../Siv3D/src/Siv3D/Unicode/SivTextBoundary.cpp)は英数字など判定できる文字の間に限る。空白、句読点、接合子を一律に分割可能にはしない。
- 文節境界が `noBreak` の内側にある場合、区間直前の通常の改行候補を優先する。[会話枠の作例](../../Test/Manual/RichTextLayout.md)では「[A]を｜長押し」の切れ目を使えないため、「扉を開くには｜[A]を長押し」を選べる。区間の直前が禁則に当たる場合は優先しない。これは段落の書式を反映する処理で、`BudouX::JapaneseLineBreaks()` の推定結果は変わらない。
- `Ellipsis` と `Stop` は、続きの行を表示できないときに限り、単語や文節の途中まで使って本文を残す。例えば「A 1234567890」を 1 行に収めるとき、幅に応じて「A 123…」まで入る。数字に `noBreak` を指定すれば「A …」で止まる。明示改行や禁則は維持する。
- `TextOverflow::Allow` でも収まる改行位置がある場合はそこで折り返す。分割できない部分が幅（縦書きでは高さ）を超えると `fits()` は false になり、全文を表示していれば `isTruncated()` は false のまま。高さ（縦書きでは幅）と行数の制限はどのモードでも適用する。自動クリッピングは行わない。
- 省略時は `omittedRange()` で原文末尾までの非表示部分を得る。生成した「…」の原文範囲は切断位置の空範囲。記号が収まらない場合、代替書体を含めて「…」の字形がない場合、`Stop` では記号が付かない。同じ空範囲になる空文字列でも、1 行が表示できたかは `lines()` と `isTruncated()` で判別できる。

### 文節優先と行数の比較

行数や表示量を重視するラベルには既定の `Japanese` を使う。会話やボタンで語のまとまりを優先する場合は `Phrase` を試す。M+ 1p Regular 24 px、行幅 192 px での例を示す。`｜` は自動改行の位置。

| 用途 | Japanese | Phrase |
|---|---|---|
| 会話 | 雨が上がったら、｜北の橋で待ち合わ｜せよう。 | 雨が上がったら、｜北の橋で｜待ち合わせよう。 |
| ボタン | もう一度チャレン｜ジ | もう一度｜チャレンジ |
| 商品名 | 限定「ジンジャー｜エール」500 mL | 限定｜「ジンジャーエー｜ル」500 mL |

文節優先では商品名の先頭行が 48 px になり、全体が 2 行から 3 行に増える。数字と単位を常に一緒に見せるには `noBreak` を使う。このとき直後の句点にも行頭禁則がかかる。「次の駅まであと 12.5 km。」の「12.5 km」をまとめると、同じ書体では句点を含む約 115.17 px が必要になる。幅 115 px では既定の省略処理で末尾が「…」になり、116 px では全文を表示できる。

## 原文から拡張するための情報

`spans()` と `graphemes()` は非表示部分まで含む原文順、`lines()`、`runs()`、`glyphs()` は表示中の配置。書式区間は描画時に結合されることも複数行に分かれることもある。リンクは原文範囲と対応付け、再配置後の描画区間番号に依存しないようにする。

[段落の回帰試験](../../Test/Test_TextLayout.cpp)では、本文と省略記号の範囲、禁則、文節、合字の再形成、タブ、画像の差し替え、異なる書体を含む段落と個別行の描画結果を照合する。

## 位置照会と文字送り

[選択と文字送りの作例](../../Test/Manual/TextSelection.md)では、ドラッグの始点と終点をそれぞれ `TextPosition` で保持し、選択の向きを残す。`setWidthLimit(w)` で幅を変えたら段落から矩形を取り直す。描画色や位置が変わっても原文と行組みは同じまま使える。

`const auto placed = layout(origin);` で原点を指定すると、`placed.draw()` と同じ座標系でカーソル位置を渡し、キャレットや選択矩形を受け取れる。ビューは元の段落を参照し、原点の値を保持する。段落を再配置しても同じビューを使える。原点を変えたら新しいビューを作り、取得済みの矩形も更新する。段落内の相対座標を使いたい場合は従来どおり `layout.hitTest(point)` などを呼ぶ。

[位置照会の実装](../../Siv3D/src/Siv3D/Font/TextLayoutSelection.cpp)は、段落が保持する行・書記素・区間・字形を二分探索する。選択専用の表を配置時に作らず、照会だけでは字形画像を生成しない。横書きでは行を Y の昇順、縦書きでは列を X の降順で探す。どちらも行内のペンは原文順に進む。縦書きのキャレットは列幅にわたる横棒で、列間では近い列を選び、`inside` は false になる。双方向対応時は視覚順の区間を判別し、同じ行内の選択も複数の矩形に分ける必要がある。

- **点と境界**　`hitTest()` は行外でも近い行にドラッグを延ばせる。画像やリンクの判定には、最寄りの境界 `position` と区別して、点の下にある `source` と `spanIndex` を使う。書記素の末尾側を選ぶと `Upstream`、先頭側を選ぶと `Downstream`。クリック時に 1 行でも、その位置で折り返す幅に変えると `caretRect()` が前行の末尾と次行の先頭を区別する。明示改行の前後は別の添字になる。
- **合字**　書記素の間に限り、[HarfBuzz 経由の GDEF キャレット](../../Siv3D/src/Siv3D/Font/FontFace.cpp)を字形の位置補正と表示サイズに合わせる。縦書きでは縦方向の値を取得し、Y の符号を反転してから字形の原点に加える。クラスタ内で最大の送りを持つ字形を使い、位置の個数が足りない、余分な位置がある、送りの内側で単調に増えない場合は書記素数で等分する。色の境界をまたぐ合字でも、点に対応する書式を原文から引く。
- **範囲**　`selectionRects()` と `selectedText()` は逆向きの選択にも同じ書記素境界を使う。矩形は表示された部分だけに作る。コピーは明示した原文範囲を使うので、非表示部分や元の CRLF も取り出せる。画像だけを代替文に置き換え、自動改行と生成した省略記号は加えない。

### 本文中の語にリンクを付ける

語を追加する前後の `text.text().size()` を `TextRange link{ .begin = start, .end = text.text().size() };` のように記録する。両端は書記素の境界にそろえる。画像と地名、色の異なる複数の区間を 1 つのリンクにできる。書式の添字や行番号はリンクの識別に使わない。

```cpp
const auto placed = layout(origin);
const auto hit = placed.hitTest(Cursor::PosF());
const bool hover = hit && hit->spanIndex
    && (link.begin <= hit->source.begin) && (hit->source.begin < link.end);
```

最後の文字の右半分（縦書きでは下半分）では、キャレットの `position.index` がすでにリンクの末尾を指す。点の下の文字は `source` で判定する。リンクの途中で省略されると「…」の上でも `inside` は true になり、空範囲の先頭はリンクの内側にある。`spanIndex` があることを確かめると、記号や行外を除ける。

下線や背景は `placed.selectionRects(link, boxes)` で得た各矩形をそのまま描く。行をまたぐと矩形が分かれ、省略すると見える部分だけが残る。幅を変更したら矩形を取り直す。

### 文字送りと入力をそろえる

台詞を先頭から順に出す場合は `layout.drawGraphemes(count, origin)` を使う。欧文の ffi を順に出したい場合は配置時に `.ligatures = EnableLigatures::No` で任意合字を無効にする。個数には CRLF や画像も 1 個ずつ含める。

```cpp
const TextLayout layout{ font, text, { .width = 620, .wrap = TextWrap::Phrase,
    .ligatures = EnableLigatures::No } };
Stopwatch watch{ StartImmediately::Yes };
while (System::Update())
{
    const size_t count = static_cast<size_t>(watch.sF() * 10);
    layout.drawGraphemes(count, Vec2{ 48, 42 });
}
```

クリックした位置まで見せる場合は `layout.drawUntil(hit.position, origin)` を使う。例えば `U"か\u3099X"` の「が」までなら書記素数は 1、原文の位置は 2。再生をその位置から再開する場合は `layout.graphemeCountBefore(hit.position)` で個数に戻せる。

文字送り中にリンクや画像を選べるようにする場合は、描画と入力に同じ終端を渡す。

```cpp
const TextPosition until = layout.positionAfterGraphemes(count);
const auto placed = layout(origin);
placed.drawUntil(until);
const auto hit = placed.hitTest(Cursor::PosF(), until);
```

点にある書記素の `spanIndex` は表示後にだけ得られる。合字は最後の書記素に達した時点でまとめて表示し、生成した「…」は最初の省略対象を数えた時点で表示する。記号自体には書式区間がない。折り返しで合字が解けることがあるので、[表示する終端](../../Siv3D/src/Siv3D/Font/TextLayoutSelection.cpp)は再配置後の字形から決める。非表示の字形は[画像の準備](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)も省く。1 引数の `hitTest()`、選択矩形やコピーの対象は文字送りで変化しない。

初回描画の前に `layout.preload()` を呼ぶと、現在の全表示行の字形をまとめて準備できる。代替書体と生成した「…」を含み、省略された本文には画像を作らない。幅を変えた後の新しい字形は次の `preload()` や描画で補う。

[回帰試験](../../Test/Test_TextLayoutSelection.cpp)は折り返し前後、改行、結合列、絵文字、画像、合字、省略、文字送り中の描画と画像生成を照合する。長文末尾での[位置照会の測定](text-rendering-baseline.md#選択と位置照会の測定)は初回配置と分けて行う。
