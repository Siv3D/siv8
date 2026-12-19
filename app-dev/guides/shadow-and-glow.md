# ShadowLayer2D と GlowLayer2D の使い分け

図形・文字・テクスチャをまとめて描く関数 `paint` を用意し、レイヤーをループの外で作る。
単独の円・長方形・角丸長方形・線分の影には、各図形の [drawShadow()](../../Siv3D/include/Siv3D/RectF.hpp) が手軽。

| 描きたいもの | 記録と描画の順序 |
|---|---|
| 不透明度に応じた影と通常の本体 | `shadow.render(24, paint).drawShadow({ 4, 8 });` のあとに `paint();` |
| 本体と光彩をまとめて加算 | `glow.render(paint).draw(16, 0.8);` |
| 光彩を加算し、本体の色は通常どおり | `glow.render(paint).drawGlow(16, 0.8);` のあとに `paint();` |

- **[ShadowLayer2D](../../Siv3D/include/Siv3D/ShadowLayer2D.hpp)** の `blur` は影のぼかし幅（0～192）。幅を変えるときは再度 `render()` する。位置と色は `drawShadow()` で変えられる。
- **[GlowLayer2D](../../Siv3D/include/Siv3D/GlowLayer2D.hpp)** の `radius` は光彩の半径（0～256）。半径は描画時に変更でき、強度だけを変えるとぼかしも再利用できる。光彩を消すには `glow.draw(16, 0);` とする。`glow.draw(0);` はぼかしていない光源を本体に加算する。

## 線分の影

[Line::drawShadow()](../../Siv3D/include/Siv3D/Line.hpp) は実線の影だけを描く。線の向きにかかわらず、`{ 0, 4 }` なら描画座標で下に 4 ピクセルずれる。

| 線端 | 影と本体を同じ太さで描く例 |
|---|---|
| Square | `line.drawShadow(12, { 0, 4 }, 16).draw(12, color);` |
| Flat | `line.drawShadow(LineCap::Flat, 12, { 0, 4 }, 16).drawUncapped(12, color);` |
| Round | `line.drawShadow(LineCap::Round, 12, { 0, 4 }, 16).drawRounded(12, color);` |

多数の線で影と本体を交互に描くと、描画の切り替えが増える。すべての本体を手前に出すなら、影だけを先にまとめて描き、次に本体をまとめて描く。線の向きが異なっても、同じ描画設定の影は一括描画できる。

交差部分の影を濃くしたくないときや、破線や始点と終点の形状が異なる線を使うときは、線を `ShadowLayer2D` に記録する。図柄が固定なら記録した影を再利用できる。

## 品質の選び方

品質を省略するとどちらも **Balanced**。影のぼかし幅をアニメーションさせるときにも適している。
品質は作成時に `ShadowLayer2D shadow{ size, ShadowQuality::High };` や `GlowLayer2D glow{ size, GlowQuality::Fast };` のように指定する。

| 品質 | 影のマスク（[ShadowQuality](../../Siv3D/include/Siv3D/ShadowQuality.hpp)） | 光源と光彩（[GlowQuality](../../Siv3D/include/Siv3D/GlowQuality.hpp)） |
|---|---|---|
| Fast | MSAA なし。細線の消失や、移動・幅の変化による揺れを許容できるとき | 光源も光彩も縦横半分、MSAA なし。`draw()` では本体も粗くなる |
| Balanced | 4× MSAA。広くぼかすときは縦横半分で記録 | 光源は等倍・4× MSAA。光彩だけ縦横半分で保持 |
| High | 常に等倍・4× MSAA で記録。広い影でも細部を残したいとき | 光源は Balanced と同じ。光彩も等倍で保持し、小さな半径での拡大や移動に向く |

`GlowLayer2D{ size, 1.0 }` は光源も光彩も等倍で MSAA なし。
`GlowQuality{ scale, samples }` では光彩は光源の縦横半分になる。光源と同じ解像度にするには第 3 引数の `halfResolutionGlow` に `false` を指定する。

## 同じアイコンに影と光彩を付ける

左は影を描いてから本体を重ね、右は発光の強度を変える。図柄が固定なので、両方ともループの外で一度だけ記録する。

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(640, 320);
	Scene::Configure(SceneConfig::Fixed({ 640, 320 }));
	Scene::SetBackground(ColorF{ U"#10162A" });

	const Size size{ 320, 320 };
	ShadowLayer2D shadow{ size };
	GlowLayer2D glow{ size };
	const auto star = Shape2D::Star(62, { 160, 160 });
	const auto paint = [&]
	{
		Circle{ 160, 160, 82 }.drawFrame(5, Palette::Orange);
		star.draw(Palette::Orange);
	};
	shadow.render(24, paint);
	glow.render(paint);

	while (System::Update())
	{
		Rect{ size }.draw(ColorF{ 0.95 });
		shadow.drawShadow({ 4, 8 });
		paint();

		const Transformer2D right{ Mat3x2::Translate(320, 0) };
		glow.draw(16, 0.3 + Periodic::Sine0_1(2s));
	}
}
```

- `render()` はその場で `paint` を 1 回呼ぶ。更新や乱数生成は `paint` の外で行い、図柄が変わったときや `resize()` でサイズを変更したときに再度記録する。
- 影の記録にはアルファが必要なので、初期ブレンドのまま元の図柄を描く。`glow.draw()` は描画先のアルファを変えないため、影の元には使えない。
- ぼかしの余白を含めて必要な範囲だけをレイヤーにする。`paint` 内では `shadow.size()` や `glow.size()` が返す論理サイズで配置する。`Graphics2D::GetDrawingSize()` は内部画像のサイズを返す。全体の移動は合成時の `Transformer2D` で行う。
