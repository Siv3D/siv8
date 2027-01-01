# ゲーム UI の作例メモ

各コードは単独の `Main.cpp` として使えます。[実行ツール](../README.md#単独作例をビルドして実行)の `--program` には見出しの番号を指定します。

## 1. 必要資材の色分け（`RichText`・`TextIcon`）

```cpp
# include <Siv3D.hpp>

void Main()
{
	const Font font{ 68, Typeface::Oxanium_ExtraBold }, jp{ 48, Typeface::Bold };
	const TextIcon wood{ Texture{ U"🪵"_emoji }, U"木材" };
	const TextIcon coin{ Texture{ U"🪙"_emoji }, U"コイン" };
	const auto cost = font(RichText{}.append(U"必要資材　", { .font = jp, .size = 48 })
		.append(wood).append(U" 30    ", { .color = Palette::Aquamarine })
		.append(coin).append(U" 50", { .color = Palette::Coral }));

	while (System::Update())
	{
		cost.drawAt(Scene::Center());
	}
}
```

## 2. 文節を優先した折り返し（`TextWrap::Phrase`）

```cpp
# include <Siv3D.hpp>

void Main()
{
	const Font font{ 50 }, label{ 28, Typeface::Bold };
	const auto text = font(U"今日はいい天気ですね。");
	const auto normal = label(U"通常"), phrase = label(U"文節優先");
	const Rect left{ 50, 270, 300, 160 }, right = left.movedBy(400, 0);

	while (System::Update())
	{
		normal.drawAt(200, 210, Palette::Skyblue);
		phrase.drawAt(600, 210, Palette::Skyblue);
		text.draw(left);
		text.draw(right, { .wrap = TextWrap::Phrase });
	}
}
```

## 3. 「夜明け前」のドラッグ選択（`TextLayout::hitTest`・`selectedText`）

```cpp
# include <Siv3D.hpp>

void Main()
{
	Scene::SetBackground(ColorF{ U"#F3F6FC" });
	const Font font{ 38 }, small{ 28, Typeface::Bold };
	const TextLayout layout{ font, U"夜明け前に港を出ると、朝焼けの海に小さな島が見えた。"
		U"岸辺の灯台からは一筋の光が海に伸びていた。", { .width = 646, .lineGap = 8 } };
	const auto text = layout({ 77, 135 });
	Optional<size_t> anchor;
	TextRange range;
	Array<RectF> marks;
	auto preview = small(U"");

	while (System::Update())
	{
		const auto hit = text.hitTest(Cursor::PosF());
		if (MouseL.down() && hit && hit->inside) { anchor = hit->position.index; }
		if (anchor && hit && (MouseL.down() || range.end != hit->position.index))
		{
			range = { *anchor, hit->position.index };
			text.selectionRects(range, marks);
			preview = small(layout.selectedText(range));
		}
		if (MouseL.up()) { anchor.reset(); }
		for (const auto& r : marks) { r.draw(ColorF{ U"#A5DBFF" }); }
		text.draw(ColorF{ U"#20324C" });
		preview.draw(Rect{ 77, 380, 646, 160 }, ColorF{ U"#155AC2" });
	}
}
```

## 4. SUMMER ロゴの影（`ShadowLayer2D`）

```cpp
# include <Siv3D.hpp>

void Main()
{
	Scene::SetBackground(ColorF{ U"#8DE3E9" });
	const Texture palm{ U"🌴"_emoji, 310 };
	const auto title = Font{ 140, Typeface::ChangaOne_Italic }(U"SUMMER");
	const auto paint = [&]
	{
		palm.drawAt(255, 265);
		palm.mirrored().drawAt(545, 265);
		title.drawAt(400, 408);
	};
	ShadowLayer2D shadow{ Scene::Size() };
	shadow.render(32, paint);

	while (System::Update())
	{
		shadow.drawShadow({ 10, 18 }, ColorF{ 0.03, 0.19, 0.31, 0.55 });
		paint();
	}
}
```

## 5. 線と円の光彩（`drawGlow`）

```cpp
# include <Siv3D.hpp>

void Main()
{
	while (System::Update())
	{
		const Vec2 c = Scene::CenterF();
		for (int32 i : step(30))
		{
			const Vec2 v = Vec2::Up().rotated(i * 12_deg);
			const ColorF color = HSV{ i * 12 };
			Line{ c + v * 110, c + v * 205 }.drawGlow(8, 48, color, 2).draw(4);
			Circle{ c + v * 240, 9 }.drawGlow(48, color, 2).draw();
		}
	}
}
```
