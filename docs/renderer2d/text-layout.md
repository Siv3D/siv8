# テキストレンダリングの集中検証

[DrawableText](../../Siv3D/include/Siv3D/DrawableText.hpp) の検証では、指定した基準点、返ってきた配置領域、実際に色が付いたピクセルを分けて調べる。輪郭や影、グリフごとの変形で、描画が配置領域の外に出ることがある。

## 再現した配置の差

描画ループ内で次の入力を使い、`method` を `FontMethod::Bitmap` と `FontMethod::MSDF` に切り替える。サイズとスタイルは省略する。

```cpp
const Font font{ method, 40, Typeface::Regular };
const Vec2 p{ 400, 300 };
const auto v = font(ReadingDirection::TopToBottom, U"文字");
const RectF box{ 10, 10, 550, 360 }, narrow{ 40, 40, 125, 60 }, low{ 10, 10, 450, 1 };
const auto lf = font(U"Ag\n");
const auto text = font(U"Too long to fit");
```

以下は macOS での再現値。回帰テストでは、フォントに依存する絶対値よりも、同じ入力に対する計測と描画の一致や指定幅との関係を調べる。

| 比較する値 | Bitmap | MSDF |
|---|---|---|
| 縦書きの `v.region(Anchor::Center, p).x` と `v.draw(Anchor::Center, p).x` | 372 と 344 | 372 と 344 |
| 対照となる `v.regionAt(p).x` と `v.drawAt(p).x` | いずれも 372 | いずれも 372 |
| 末尾改行を含む `lf.region().h`、`lf.fits(box).region.h`、`lf.draw(box).region.h` | 112、112、112 | 112、56、56 |
| 幅 125 の `text.fits(narrow).region.w` と `text.draw(narrow).region.w` | いずれも 126.22 | いずれも 128.22 |
| 省略記号だけの幅 `font(U"...").region().w` | 30.62 | 32.62 |

- **縦書き**では [アンカー指定の処理](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)で、列の原点と配置領域の左上を区別する。単列と複数列で行間を変え、左上・中央・右下を比較する。
- **末尾改行**の例はどちらも `fits == true`。空文字列、改行のみ、複数の末尾改行も調べる。折り返しを生じない十分大きな領域と、ちょうど最後の空行だけが入らない高さで比較する。
- **省略**の例はどちらも `fits == false`。幅の判定に使った位置と、実際に最初のピリオドを描いた位置を照合する。省略記号だけでも収まらない幅は別に扱う。

矩形版では [Bitmap](../../Siv3D/src/Siv3D/Font/GlyphCache/BitmapGlyphCache.cpp) と [MSDF](../../Siv3D/src/Siv3D/Font/GlyphCache/MSDFGlyphCache.cpp) の `processHorizontalRect()` を比較する。高さの下限にも注意する。両方式で `font(U"Ag").fits(low)` は高さ 1 に対して `fits == true`、`region.h == 56` だった。最低 1 行を確保する挙動を変える場合は、全文の省略判定と矩形への完全な包含のどちらを必要とするか、呼び出し側への影響を先に確認する。

## 追加の検証観点

以下は実装から選んだ検証候補。再現済みの不具合とは区別する。

| 対象 | 入力と比較方法 |
|---|---|
| 読み方向 | [矩形版の経路](../../Siv3D/src/Siv3D/Font/CFont.cpp)は横書き用。縦書きや右から左の文字列で、グリフの並び、改行方向、折り返しの対応範囲を切り分ける。 |
| 送りと改行 | `U"AV\tB\nC"`、連続タブ、合字の有無で、[送り幅](../../Siv3D/src/Siv3D/Font/GlyphCache/GlyphCacheManager.cpp)と実際のグリフの起点を比較する。送り幅の合計と配置幅は別々に記録する。 |
| 図形化 | 空白、タブ、主フォントにない文字を含め、`renderOutlines()` と `renderPolygons()` の要素数、字形、起点を通常描画と比較する。フォールバック先のフォントとグリフ番号の組も確認する。 |
| 装飾と変形 | [TextStyle の作例](../../Test/Manual/TextStyle.md)を基に基本サイズと描画サイズを変える。カラーグリフ混在時の色、行間・字間、`ITextEffect` に渡る位置やインデックス、省略記号への適用を調べる。 |

視覚的な差は指定点と返却矩形を重ね、[同じフレームを取得](../../app-dev/README.md#指定したコマを撮影して終了する)して比較する。輪郭の太さや影の切れは [MSDF の距離範囲と余白](msdf-font.md)も確認する。
