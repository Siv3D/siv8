# テキストレンダリングの集中検証

[DrawableText](../../Siv3D/include/Siv3D/DrawableText.hpp) の検証では、指定した基準点、返ってきた配置領域、実際に色が付いたピクセルを分けて調べる。輪郭や影、グリフごとの変形で、描画が配置領域の外に出ることがある。

縦書きでは、先頭列の上端と全列の配置領域の左上が異なる。[アンカー指定の処理](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)では、原点で計測した配置領域の左上を使って描画起点を求める。これにより、列数や行間によって変わる先頭列の位置を反映できる。[配置と描画の回帰テスト](../../Test/Test_DrawableText.cpp)を参照。

## 再現した配置の差

[配置の比較プログラム](../../Test/Manual/TextLayout.md)では Bitmap と MSDF を同じフレームに並べる。オレンジが入力、青緑が配置領域、灰色が余白を含む字形テクスチャ。文字の位置と幅に関する比較条件は [HarfBuzz と長文の測定](text-rendering-baseline.md)も参照。

M+ 1p Regular、基本サイズ 40、macOS での観測値。回帰テストでは同じ入力に対する計測と描画の一致や、指定幅との関係を調べる。

| 入力と比較する値 | Bitmap | MSDF |
|---|---|---|
| `U"Ag\n"` の高さ。制約なし、160 × 120 の `fits()`、同じ枠への `draw()` | 112、112、112 | 112、56、56 |
| `U"Too long to fit"`、幅 125 の省略後の幅。計測と描画は一致 | 126.219 | 128.219 |
| 同じ文を幅 22 で省略。ピリオド 3 個だけを配置 | 30.625 | 32.625 |
| `U"Ag"`、高さ 1 の枠 | 56、全文あり | 56、全文あり |

- 末尾空行を含む例では双方とも `fits == true`。省略した 2 例はいずれも `false`。配置領域の幅が上限を超えるため、輪郭のはみ出しだけでは説明できない。省略開始点を決めた時の幅とピリオドの配置後に返す幅を比べる。
- 最低 1 行を確保する挙動は [TextLayoutResult の契約](../../Siv3D/include/Siv3D/TextLayoutResult.hpp)に沿う。全文を省略しなかったことと、指定矩形に完全に収まったことを区別する。
- [Bitmap](../../Siv3D/src/Siv3D/Font/GlyphCache/BitmapGlyphCache.cpp) と [MSDF](../../Siv3D/src/Siv3D/Font/GlyphCache/MSDFGlyphCache.cpp) の `processHorizontalRect()` で、改行のみ、複数の末尾改行、最終空行がちょうど入らない高さも比較する。

## タブと制御文字

`U"AV\tB"`、タブ幅 5 で、B より前の [送り](../../Siv3D/src/Siv3D/Font/GlyphCache/GlyphCacheManager.cpp)の合計と B の描画位置を比較する。P0 の MSDF は、余白を 2 から 12 にすると描画位置が 60 から 120 に跳ねた。P1 では直前の字形の論理的な送りを反映してから次のタブ位置を決める。送りの合計は両方式とも 57.97、描画位置は Bitmap が画素に丸めて 58、MSDF がどちらの余白でも 57.97。

[`setTabSize(0)`](../../Siv3D/include/Siv3D/Font.hpp) は前の文字の送りを維持し、タブ自身の送りを 0 にする。横書き、縦書き、矩形内の配置、[図形化](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)で [GetTabAdvance](../../Siv3D/src/Siv3D/Font/GlyphCache/GlyphCacheCommon.cpp) を共有する。

[制御文字の比較](../../Test/Test_FontGlyph.cpp)では `U"AV\tB\r\nC"` と LF 版は高さ 112、単独 CR 版は 56。連続タブと末尾空白を含む例でも制約なしと十分広い矩形の計測値は一致した。漢字 300 種の追加でアトラス高が 256 から Bitmap で 512、MSDF で 768 になった前後と、先に漢字を追加した場合で、`U"AV\tB\nC"` の計測領域に差はなかった。

## 追加の検証観点

以下は実装から選んだ検証候補。再現済みの不具合とは区別する。

| 対象 | 入力と比較方法 |
|---|---|
| 読み方向 | [矩形版の経路](../../Siv3D/src/Siv3D/Font/CFont.cpp)は横書き用。縦書きや右から左の文字列で、グリフの並び、改行方向、折り返しの対応範囲を切り分ける。 |
| 図形化 | 空白、タブ、合字を含む行の輪郭と多角形を通常描画に重ねる。インクのない文字の前後でも起点と原文位置の対応を保てるか調べる。 |
| 装飾と変形 | [TextStyle の作例](../../Test/Manual/TextStyle.md)を基に基本サイズと描画サイズを変える。カラーグリフ混在時の色、行間・字間、`ITextEffect` に渡る位置やインデックス、省略記号への適用を調べる。 |

視覚的な差は指定点と返却矩形を重ね、[同じフレームを取得](../../app-dev/README.md#指定したコマを撮影して終了する)して比較する。輪郭の太さや影の切れは [MSDF の距離範囲と余白](msdf-font.md)も確認する。
