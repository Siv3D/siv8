# 図形とレイヤーで影や光彩を描く

- 円・長方形・角丸長方形・線分には、各図形の [drawShadow() と drawGlow()](../../Siv3D/include/Siv3D/RectF.hpp) を直接使える。
- MSDF 文字だけなら [TextStyle](../../Siv3D/include/Siv3D/TextStyle.hpp) の `SoftShadow()` や `OuterGlow()` も使える。半径は描画する文字サイズに対する百分率で指定する。
- 枠線だけを光らせるときや、文字と画像をまとめて扱うときは、元の図柄を描く関数 `paint` を用意し、レイヤーをループの外で作る。枠線の場合は `paint` 内で `drawFrame()` を呼ぶ。

| 描きたいもの | 記録と描画の順序 |
|---|---|
| 不透明度に応じた影と通常の本体 | `shadow.render(24, paint).drawShadow({ 4, 8 });` のあとに `paint();` |
| 図柄全体を単色で光らせる | `shadow.render(24, paint).drawGlow(Palette::Cyan);` のあとに `paint();` |
| 本体と光彩をまとめて加算 | `glow.render(paint).draw(16, 0.8);` |
| 元の色を残した光彩と通常の本体 | `glow.render(paint).drawGlow(16, 0.8);` のあとに `paint();` |

- **[ShadowLayer2D](../../Siv3D/include/Siv3D/ShadowLayer2D.hpp)** の `blur` は影と光彩に共通のぼかし幅（0～192）。幅を変えるときは再度 `render()` する。同じマスクから `drawShadow(offset, color)` と `drawGlow(color, intensity)` を何度でも呼べる。
- **[GlowLayer2D](../../Siv3D/include/Siv3D/GlowLayer2D.hpp)** の `radius` は光彩の半径（0～256）。半径は描画時に変更でき、強度だけを変えるとぼかしも再利用できる。光彩を消すには `glow.draw(16, 0);` とする。`glow.draw(0);` はぼかしていない光源を本体に加算する。

## 図形の光彩

- `ball.drawGlow(32, Palette::Cyan, 1.4).draw(Palette::White);` で光を先に加算し、白い本体を重ねる。
  `drawGlow(blur, color, intensity = 1.0, spread = 0.0)` は内側も光る。明るい背景で白く飽和するときは強度を下げる。
- 線は先頭に太さを付ける。両端を丸くするなら `beam.drawGlow(LineCap::Round, 4, 32, color).drawRounded(4);`。
  省略時は Square。移動中の細線で光が弱くなったり揺れたりするときは、`spread` を 0.5 ほど増やすと本体の太さを保ったまま光源を広げられる。
  光量も増えるので、明るすぎる場合は `intensity` を下げる。
- `blur` は輪郭の内外を合わせた幅で、0 ではぼかさずに加算する。多色の `GlowLayer2D` は別の方法でぼかすため、`radius` との固定の換算比はない。
  光だけを消すには強度を 0 にする。負の強度は図形では描画を省略し、レイヤーでは例外になる。

## 線分の影

[Line::drawShadow()](../../Siv3D/include/Siv3D/Line.hpp) は実線の影だけを描く。線の向きにかかわらず、`{ 0, 4 }` なら描画座標で下に 4 ピクセルずれる。

| 線端 | 影と本体を同じ太さで描く例 |
|---|---|
| Square | `line.drawShadow(12, { 0, 4 }, 16).draw(12, color);` |
| Flat | `line.drawShadow(LineCap::Flat, 12, { 0, 4 }, 16).drawUncapped(12, color);` |
| Round | `line.drawShadow(LineCap::Round, 12, { 0, 4 }, 16).drawRounded(12, color);` |

破線や両端の形が異なる線に影を付けるには、本体と同じ描画を `ShadowLayer2D` に記録する。

## 重なりと描画順

| 交差する線をどう見せたいか | 描き方 |
|---|---|
| 手前の線の光を奥の線にも重ねる | 奥から 1 本ずつ光彩、本体の順で描く |
| 光同士は加算し、すべての本体を手前に出す | 光彩を先にまとめて描き、次に本体をまとめて描く。同じ描画設定なら線の向きが異なっても一括描画できる |
| 不透明な線が重なっても影や光を二重にしない | すべての線を 1 枚の `ShadowLayer2D` に記録し、まとめて影や単色の光彩を描いたあとに本体を描く |

影も本体より先にまとめると描画回数を減らせる。図柄が固定なら、ぼかしの余白を含めた小さな領域に一度だけ記録して使い回せる。

## 品質の選び方

どちらのレイヤーもサイズだけで作ると **Balanced**。品質設定はレイヤーごとに独立し、Scene の MSAA やレイヤー外の描画には影響しない。
品質は作成時に `ShadowLayer2D shadow{ size, ShadowQuality::High };` や `GlowLayer2D glow{ size, GlowQuality::Fast };` のように指定する。

| 品質 | 影のマスク（[ShadowQuality](../../Siv3D/include/Siv3D/ShadowQuality.hpp)） | 光源と光彩（[GlowQuality](../../Siv3D/include/Siv3D/GlowQuality.hpp)） |
|---|---|---|
| Fast | MSAA なし。細線の消失や、移動・幅の変化による揺れを許容できるとき | 光源も光彩も縦横半分、MSAA なし。`draw()` では本体も粗くなる |
| Balanced | 4× MSAA。広くぼかすときは縦横半分で記録 | 光源は等倍・4× MSAA。光彩だけ縦横半分で保持 |
| High | 常に等倍・4× MSAA で記録。広い影でも細部を残したいとき | 光源は Balanced と同じ。光彩も等倍で保持し、小さな半径での拡大や移動に向く |

Fast で光彩だけを軽くし、本体の輪郭を保つには `glow.drawGlow(16, 0.8);` のあとに本体を直接描く。
影のぼかし幅を連続的に変えるときは Balanced か High を選ぶ。

`GlowLayer2D{ size, 1.0 }` は光源も光彩も等倍で MSAA なし。
`GlowQuality{ scale, samples }` では光彩は光源の縦横半分になる。光源と同じ解像度にするには第 3 引数の `halfResolutionGlow` に `false` を指定する。

## 同じアイコンに影と光彩を付ける

左は同じマスクから影と単色の光を描き、右は元の色を残して発光させる。
図柄が固定なので、余白を含めた矩形だけをループの外で一度ずつ記録する。
元の座標で描けるように、記録時は矩形の左上を引き、合成時に同じ量を足す。

```cpp
# include <Siv3D.hpp>

void Main()
{
	Window::Resize(640, 320);
	Scene::Configure(SceneConfig::Fixed({ 640, 320 }));
	Scene::SetBackground(ColorF{ U"#10162A" });

	const Rect area = Rect{ 78, 78, 164, 164 }.stretched(30);
	ShadowLayer2D shadow{ area.size };
	GlowLayer2D glow{ area.size };
	const auto star = Shape2D::Star(62, { 160, 160 });
	const auto paint = [&]
	{
		Circle{ 160, 160, 82 }.drawFrame(5, Palette::Orange);
		star.draw(Palette::Skyblue);
	};
	const auto record = [&]
	{
		const Transformer2D local{ Mat3x2::Translate(-area.pos) };
		paint();
	};
	shadow.render(24, record);
	glow.render(record);

	while (System::Update())
	{
		const double pulse = (0.3 + Periodic::Sine0_1(2s));
		{
			const Transformer2D place{ Mat3x2::Translate(area.pos) };
			shadow.drawShadow({ 4, 8 }).drawGlow(Palette::Cyan, pulse);
		}
		paint();

		const Transformer2D right{ Mat3x2::Translate(320, 0) };
		{
			const Transformer2D place{ Mat3x2::Translate(area.pos) };
			glow.drawGlow(6, pulse);
		}
		paint();
	}
}
```

- `render()` はその場で `paint` を 1 回呼ぶ。更新や乱数生成は `paint` の外で行い、図柄が変わったときや `resize()` でサイズを変更したときに再度記録する。
- `ShadowLayer2D` はアルファを記録する。光彩の加算描画は描画先のアルファを変えないため、記録時は初期ブレンドのまま本体を描く。
- どちらの `render()` も外側の座標変換、色、クリッピング、カスタムシェーダを一時解除する。記録用の変換はコールバック内で行い、図柄全体の移動は合成時に行う。
- 配置には `shadow.size()` や `glow.size()` が返す論理サイズを使う。記録中の `Graphics2D::GetDrawingSize()` は内部画像のサイズを返す。
- 本体を [Layer2D](../../Siv3D/include/Siv3D/Layer2D.hpp) に記録した場合は、合成先に `shadow.drawShadow(offset);` で影を描き、その上に `layer.draw();` で本体を重ねる。`ShadowLayer2D::drawShadow()` は描画先のアルファを保つため、透明なレイヤーに黒い影だけを描いても影が残らない。
