# ゲームの英数字と書体見本

**ダメージやコンボには Changa One Italic、スコアやタイマーには Oxanium ExtraBold** から試します。
どちらも [`Typeface`](../../Siv3D/include/Siv3D/Typeface.hpp) で指定できる標準書体です。
作品の意図やユーザーの指定を優先し、[見本を原寸で開いて](game-fonts/bundled.png) 字形を選びます。

![同じサイズと効果で描いた Changa One Italic、Oxanium ExtraBold、M+ 1p Black の英字・数字・タイマー・ダメージ・回復量](game-fonts/bundled.png)

| 見せたいもの | 最初に試す書体 | 作例で見るところ |
|---|---|---|
| 一瞬で目を引くダメージ・回復量 | `Typeface::ChangaOne_Italic` | [Particle studies の D キー](../../Test/Manual/ParticleSystem2D.md#particle-studies) で、跳ね上がる数字と太い `+` を見る。字形に傾きがあるので、そのままで勢いが出る。 |
| タイトル・コンボ・決め台詞 | `Typeface::ChangaOne_Italic` | [Showcase](../../Test/Manual/PatternCollection.md) の `TIME TRIAL` や `PERFECT!`、[JACKPOT](../../Test/Manual/TextStyle.md) の縁取りと影を比べる。 |
| 桁を追うスコア・タイマー・HP | `Typeface::Oxanium_ExtraBold` | 直立した角のある数字。小さな [HP](../../Test/Manual/TransitionAndSmooth.md) や [カウンター](../../Test/Manual/Timing.md)、円内に収めた [100%](../../Test/Manual/TrailEffects.md) を見る。 |

M+ 1p は、日本語の本文や操作説明、和文と英数字をなじませたいラベルに向きます。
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

両書体とも `0`～`9` の送り幅が等しく、`+ - − ± × ÷ / : . , % !` を収録しています。
時計は `mm:ss.xx` のようにゼロ埋めして桁数をそろえます。横書きの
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

## 作品に合わせてほかの書体を探す

コミック風や SF 風など、別の印象が欲しいときは [外部書体の見本と入手先](game-fonts/catalog.md) を使います。
下の画像はすべて標準収録外です。気になる行の英字、連続した数字、小さい時刻、縁取りを見比べます。

[印象の異なる代表例](game-fonts/styles.png) ・ [斜体](game-fonts/italic.png) ・ [直立](game-fonts/upright.png) ・ [丸みと厚み](game-fonts/round.png) ・ [縦長と等幅](game-fonts/narrow.png) ・ [SF と装飾](game-fonts/sci-fi.png)

描画処理や収録書体を変更したときは、[見本 PNG の再生成手順](../../tools/preview/game-fonts/README.md) を参照してください。
