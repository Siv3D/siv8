# ゲームの英数字と書体見本

**ダメージやコンボには Changa One Italic、スコアやタイマーには Oxanium ExtraBold** から試します。
どちらも [`Typeface`](../../Siv3D/include/Siv3D/Typeface.hpp) で指定できる標準書体です。
作品の意図やユーザーの指定を優先し、[見本を原寸で開いて](game-fonts/bundled.png) 字形を選びます。

[ゲーム画面と描画コード](#書体を主役にした作例) ・ [大文字の配置](#大文字の高さで中央に置く) ・ [スコアと時計](#数字の位置を安定させる) ・ [外部書体の比較と入手先](game-fonts/catalog.md)

![同じサイズと効果で描いた Changa One Italic、Oxanium ExtraBold、M+ 1p Black の英字・数字・タイマー・ダメージ・回復量](game-fonts/bundled.png)

| 見せたいもの | 最初に試す書体 | 作例で見るところ |
|---|---|---|
| 一瞬で目を引くダメージ・回復量 | `Typeface::ChangaOne_Italic` | [Particle studies の D キー](../../Test/Manual/ParticleSystem2D.md#particle-studies) で、跳ね上がる数字と太い `+` を見る。字形に傾きがあるので、そのままで勢いが出る。 |
| タイトル・コンボ・決め台詞 | `Typeface::ChangaOne_Italic` | [Showcase](../../Test/Manual/PatternCollection.md) の `TIME TRIAL` や `PERFECT!`、[JACKPOT](../../Test/Manual/TextStyle.md) の縁取りと影を比べる。 |
| 桁を追うスコア・タイマー・HP | `Typeface::Oxanium_ExtraBold` | 直立した角のある数字。小さな [HP](../../Test/Manual/TransitionAndSmooth.md) や [カウンター](../../Test/Manual/Timing.md)、円内に収めた [100%](../../Test/Manual/TrailEffects.md) を見る。 |

M+ 1p は、日本語の本文や操作説明、和文と英数字をなじませたいラベルに向きます。
和文の題字や台詞にも作品の雰囲気を出すときは、[ゲームの日本語書体を選ぶ](japanese-game-fonts.md) で縦組みや漢字の収録も比べます。
一方、**英数字そのものを演出の主役にするときは、本文の延長で M+ の太字を選ぶのを避けます**。
`Typeface::Bold`・`Heavy`・`Black` も M+ 1p です。「残り時間」と数字を別々に描くと、日本語の読みやすさを保ちながら数字に個性を出せます。

## 大文字の高さで中央に置く

英大文字だけのボタンや数字の高さが大文字に近いタイマーには、行の上下の余白を含めずに
[`capHeight(size)`](../../Siv3D/include/Siv3D/Font.hpp) でベースラインを決めます。
例えば `const double y = center.y + font.capHeight(size) / 2;` を求め、
`font(U"START").drawBaseAt(size, Vec2{ center.x, y });` と描きます。
[船の作例](../../Test/Manual/CoastalRoute.md)では Tab キーで中央線を重ねられます。

高さが 0 の書体や、和文や g・p などの小文字を含むラベルでは、行を基準にした `drawAt()` から試します。
太い縁取りで文字がつぶれるときは、`TextStyle::characterSpacing` を広げ、計測にも同じスタイルを渡します。
タイム表示の `FormatTime(elapsed, U"M:ss.xx")` は通算分、秒、百分秒の順です。

## 数字の位置を安定させる

Changa One Italic と Oxanium ExtraBold はどちらも `0`～`9` の送り幅が等しく、`+ - − ± × ÷ / : . , % !` を収録しています。
1 時間未満の時計は `mm:ss.xx` でゼロ埋めして桁数をそろえます。1 時間以上なら [`H:mm:ss.xx`、通算分なら `MM:ss.xx`](../../Siv3D/include/Siv3D/Stopwatch.hpp) を使い、増える桁の幅も確保します。横書きの
[`region().w`](../../Siv3D/include/Siv3D/DrawableText.hpp) は末尾の文字も送り幅で測ります。
この 2 書体では、秒の末尾が変わっても配置幅が一定なので、中央に置くなら `drawAt()`、
左端とベースラインをそろえるなら `drawBase()` が使えます。

```cpp
# include <Siv3D.hpp>

void Main()
{
	Scene::SetBackground(ColorF{ U"#19243D" });
	const Font clockFont{ 36, Typeface::Oxanium_ExtraBold };
	const Font hitFont{ FontMethod::MSDF, 64, 12, Typeface::ChangaOne_Italic };
	const ColorF ink{ U"#281634" };
	const auto style = TextStyle::RoundOutlineShadow(0, 6.5, ink, { 0, 8.5 }, ink);
	const TextEffect::VerticalGradient gold{ Palette::White, ColorF{ U"#FFBF24" }, 0.45, 0.67 };
	const Stopwatch watch{ StartImmediately::Yes };

	while (System::Update())
	{
		clockFont(watch.format(U"mm:ss.xx")).drawBase(32, 56);
		hitFont(U"476").drawAt(style, 88, Scene::Center(), gold);
	}
}
```

固定サイズの時計には Bitmap、拡縮や輪郭のある演出には MSDF を使っています。
[`RoundOutlineShadow`](../../Siv3D/include/Siv3D/TextStyle.hpp) の外側の太さと影の移動量は描画サイズに対する割合（%）です。
実際の背景に重ね、最小サイズで `6`・`8`・`9` の中がつぶれないか、最大サイズで符号と影まで収まるかを確認します。

## 書体を主役にした作例

| 場面と選び方 | 主な書体 | 原寸見本 | 描画コード |
|---|---|---|---|
| [音楽ゲームの判定とスコア](#neon-tide) | Changa One Italic、Oxanium ExtraBold（標準） | [判定](game-fonts/rhythm.png) | [DrawRhythm](../../tools/preview/game-fonts/Rhythm.hpp) |
| [レースの順位とラップ](#palm-bay-gp) | Racing Sans One、Chivo Black Italic | [結果](game-fonts/rally.png) | [DrawRally](../../tools/preview/game-fonts/Rally.hpp) |
| [ドット絵の計器と獲得点](#海底探検) | Jersey 10 | [海底探検](game-fonts/dive.png) | [DrawDive](../../tools/preview/game-fonts/Dive.hpp) |
| [絵本風のタイトルとメニュー](#briar-keep) | Ruslan Display、M+ 1p Bold（標準） | [表紙](game-fonts/storybook.png) | [DrawStorybook](../../tools/preview/game-fonts/Storybook.hpp) |

音楽ゲームの画面は[標準書体だけで実行](#作例を実行する)できます。ほかの画面は[外部書体の取得とスタイルの指定](game-fonts/catalog.md#ゲームに追加する)を確認します。

### NEON TIDE

![青とピンクの光が走るレーンに PERFECT! と 128 COMBO。右上に8桁のスコア、下に操作キー](game-fonts/rhythm.png)

**Changa One Italic** は一瞬で読ませる判定に使いました。`PERFECT!` は 116 px。書体自体の傾きを生かし、文字サイズの 4% の濃い縁と、下に 6% ずらした紫の影でレーンの線から浮かせています。

**Oxanium ExtraBold** は繰り返し目で追う数字に使いました。コンボ数は 96 px で中央に置き、スコアは 61 px で8桁にそろえて右端を固定。キーの `SPACE` は [大文字の高さ](#大文字の高さで中央に置く) を使ってボタンの上下中央に合わせました。[レーンと判定の描画コード](../../tools/preview/game-fonts/Rhythm.hpp)

### PALM BAY GP

![海岸を走る赤いレースカーと1位の表示。3周分のラップタイムが縦にそろい、最速の3周目が黄色](game-fonts/rally.png)

**[Racing Sans One](game-fonts/catalog.md#印象の異なる代表例)** で順位と車体のゼッケンをそろえました。`1` は 257 px、`ST` は 82 px、`PLACE` は 125 px。数字の右にできる空間を二段に使うと、順位が大きいまま車を見せられます。

**[Chivo Black Italic](game-fonts/catalog.md#斜体とスピード感)** は同じ斜体でも数字の送り幅が一定です。各周の記録を 44 px の `mm:ss.xxx` で左揃えにすると、小数点以下まで縦に読み比べられます。最速の周は色だけを替えました。[車体とタイム表の描画コード](../../tools/preview/game-fonts/Rally.hpp)

### 海底探検

![黄色い潜水艇とクラゲ。得点と深度、酸素計の下で宝石を拾うと CHAIN x3 と +500 が浮かぶ](game-fonts/dive.png)

**[Jersey 10](game-fonts/catalog.md#縦長と等幅)** 一書体で、上端の計器と潜水艇のそばの獲得点を描きました。背景のドットは 4 px 角です。文字も `+500` の段差が約 4 px、`SCORE` が約 3 px、`CHAIN x3` が約 2 px になるようにしています。

この版の字形は、文字サイズ 1,400 に対して基本の一段が 75 の比率です。例えば一段を 4 px にする目安は `4.0 * 1400 / 75`（約 74.7 px）。MSDF では輪郭に中間色も出るので、[原寸](game-fonts/dive.png)で数字の角と背景の粒を見比べます。[ドット絵と得点の描画コード](../../tools/preview/game-fonts/Dive.hpp)

### BRIAR KEEP

![金の花飾りと城を配した絵本の表紙。左に BRIAR KEEP の二段の題字、その下に New Game、Continue、Settings](game-fonts/storybook.png)

**[Ruslan Display](game-fonts/catalog.md#sf-と装飾)** は `R` や `K` の切り込みが目立つ 173 px で、二段の題字に使いました。同じ文字を 6 px 下に銅色で描き、上に淡い金色のグラデーションを重ねると、表紙に厚みが出ます。

何度も読むメニューは標準の **M+ 1p Bold** 24 px。選択中の項目には城の窓と同じ金色の帯を敷き、文字の形はそろえたままにしました。[表紙とメニューの描画コード](../../tools/preview/game-fonts/Storybook.hpp)

### 作例を実行する

各画面は Siv3D で描いた 1,440 × 560 の静止画です。背景や小物も各ヘッダの関数内で描いています。標準書体だけで試せる `NEON TIDE` は、このガイドから直接実行できます。

```cpp
# include <Siv3D.hpp>
# include "../../tools/preview/game-fonts/Rhythm.hpp"

void Main()
{
	const Font hit{ FontMethod::MSDF, 64, 12, Typeface::ChangaOne_Italic };
	const Font hud{ FontMethod::MSDF, 64, 12, Typeface::Oxanium_ExtraBold };
	Scene::Configure(SceneConfig::Fixed({ 1440, 560 }));

	while (System::Update())
	{
		DrawRhythm(hit, hud);
	}
}
```

リポジトリのルートで [単独作例の実行](../README.md#単独作例をビルドして実行) の手順に従います。

```sh
python3 app-dev/run.py app-dev/guides/game-fonts.md --program 2 --capture 0
```

外部書体を使う画面もまとめて試すには、[再生成手順](../../tools/preview/game-fonts/README.md#英数字の作例)を使います。書体の読み込みと各描画関数の呼び出しは [Main.cpp](../../tools/preview/game-fonts/Main.cpp) で確認できます。

## 作品に合わせてほかの書体を探す

コミック風や SF 風など、別の印象が欲しいときは [外部書体の見本と入手先](game-fonts/catalog.md) を使います。
下の画像はすべて標準収録外です。気になる行の英字、連続した数字、小さい時刻、縁取りを見比べます。

[印象の異なる代表例](game-fonts/styles.png) ・ [斜体](game-fonts/italic.png) ・ [直立](game-fonts/upright.png) ・ [丸みと厚み](game-fonts/round.png) ・ [縦長と等幅](game-fonts/narrow.png) ・ [SF と装飾](game-fonts/sci-fi.png)

描画処理や収録書体を変更したときは、[見本 PNG の再生成手順](../../tools/preview/game-fonts/README.md) を参照してください。
