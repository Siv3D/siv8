# テキストレンダリングの集中検証

[DrawableText](../../Siv3D/include/Siv3D/DrawableText.hpp) の検証では、指定した基準点、返ってきた配置領域、実際に色が付いたピクセルを分けて調べる。輪郭や影、グリフごとの変形で、描画が配置領域の外に出ることがある。

## 横書きの計測と描画

[DrawableText の横書き](../../Siv3D/src/Siv3D/Font/DrawableTextLayout.cpp)は [TextLine と共通の文字体系判定](../../Siv3D/src/Siv3D/Font/SivTextLine.cpp)と字形形成を使う。`Font::getResolvedGlyphs()` は低水準の従来の設定を保つため、字形番号や個数が違うことがある。エフェクトの添字には実際に描くラベルの `resolvedGlyphs()` を使う。解決結果と対応する送り・位置補正は主書体の基本サイズで保持する。制御文字の分も含めて 1 要素あたり 32 バイト追加で使う。

位置指定では同じラベルを異なるサイズや字間で使う場合、位置や色を変える場合も字形形成を繰り返さない。行の高さと基線は主書体が基準。代替書体、カーニング、結合記号の位置補正を[効果付き描画](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)と[輪郭・多角形](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)で共有する。画像の余白は幅に含めない。描画時に表示する字形を担当書体ごとに準備するので、計測後も `font.getTexture()` は空のことがある。

通常文の `draw(area)` と `draw(size, area)` は [通常文とリッチテキストの段落配置](text-line.md#ラベルの配置と再利用)を使う。`TextStyle` や `ITextEffect` を渡す矩形版は、位置指定で使う字形のクラスタ単位で折り返す。こちらの事前計測は `fits(style, area)` とし、効果だけを渡すときは `TextStyle::Default()` を指定する。同一クラスタ内には字間を入れない。どの矩形版も左から右の横書き専用で、明示した RTL や縦書きは描画せず失敗を返す。

## 縦書きの計測と描画

`font(ReadingDirection::TopToBottom, text)` は横書きと同じ手順で文字体系を判定し、区間ごとに HarfBuzz の縦書きの字形、送り、位置補正を保持する。[列の配置](../../Siv3D/src/Siv3D/Font/DrawableTextLayout.cpp)は計測と描画で共通。上から下に進み、改行で左隣の列へ移る。列の高さは末尾空白を含む送りの合計で、全体の高さは最長列に合わせる。空文字列や末尾改行の後の空列も幅に含める。列のピッチは主書体の高さに `lineSpacing` を掛けた値で、字間はクラスタの間にだけ入る。エフェクトの `top` と `bottom` は同じクラスタで共有する。

- [アンカーの指定](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)を省くと、指定位置が先頭列の上端になる。`drawBaseAt()` と `drawBase(Arg::center = pos)` は全列を含む上辺の中央、`drawAt()` は領域の中央を指定位置に合わせる。矩形版は縦書き指定を受け付けない。図形化は横書きに戻す。`getXAdvances()` は縦書き用に選んだ各字形の横送りを返す。列の高さは `region().h` で得られる。
- [字形画像](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)は横書きの原点を使う。HarfBuzz の縦書きの位置補正が既にこの原点までの移動を含むため、縦書きのベアリングを重ねない。同梱の Noto COLRv1 のように縦原点の Y が 0 になるカラー字形では、Skia が描いた画像を送りの中央に置く。
- [事前生成](../../Siv3D/src/Siv3D/Font/SivTextLine.cpp)は同じ方向・合字設定で描画する字形を主書体に準備する。代替書体は別途準備する。単体の `getGlyph()` で縦のメトリクスを要求した場合も、同じ字形の画像領域と生成時の余白を共有できる。
- [計測とアンカーの試験](../../Test/Test_DrawableText.cpp)、[縦書きの参照出力と性能](text-rendering-baseline.md#縦書きの移行後)を参照。

## 再現した配置の差

スタイル・効果付きの矩形版を対象に、[配置の比較プログラム](../../Test/Manual/TextLayout.md)では Bitmap と MSDF を同じフレームに並べる。オレンジが入力、青緑が配置領域、灰色が余白を含む字形テクスチャ。次の表は M+ 1p Regular、基本サイズ 40、macOS での配置の比較。単位は px。移行後の `fits()` と `draw()` は両方式で一致した。

| 入力と比較する値 | 移行前 Bitmap | 移行前 MSDF | 移行後の両方式 |
|---|---:|---:|---:|
| `U"Ag\n"` を 160 × 120 に配置した高さ | 112 | 56 | 112 |
| `U"Too long to fit"` を幅 125 で省略した幅 | 126.219 | 128.219 | 114.063 |
| 同じ文を幅 22 で省略した幅 | 30.625 | 32.625 | 0 |
| `U"Ag"` を高さ 1 に配置した高さ | 56 | 56 | 56 |

幅 22 では先頭の T もピリオド 3 個も入らない。記号を置けない場合でも、先頭に入る文字があればその分は表示する。最低 1 行を確保し、全文を表示できたら高さ 1 でも `fits` は真になる。[効果付きの配置規則](../../Siv3D/include/Siv3D/DrawableText.hpp)と[計測条件](text-rendering-baseline.md)を参照。

## タブと制御文字

`U"AV\tB"`、タブ幅 5 で、B より前の [送り](../../Siv3D/src/Siv3D/Font/DrawableTextLayout.hpp)の合計と B の描画位置を比較する。P0 の MSDF は、余白を 2 から 12 にすると描画位置が 60 から 120 に跳ねた。P1 では直前の字形の論理的な送りを反映してから次のタブ位置を決める。送りの合計は両方式とも 57.97、描画位置は Bitmap が画素に丸めて 58、MSDF がどちらの余白でも 57.97。

[`setTabSize(0)`](../../Siv3D/include/Siv3D/Font.hpp) は前の文字の送りを維持し、タブ自身の送りを 0 にする。タブの前後は字形形成の区切りなので、タブを削除した場合とカーニングが異なることがある。横書き、縦書き、矩形内の配置、[図形化](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)で [GetTabAdvance](../../Siv3D/src/Siv3D/Font/GlyphCache/GlyphCacheCommon.cpp) を共有する。

[制御文字の比較](../../Test/Test_FontGlyph.cpp)では `U"AV\tB\r\nC"` と LF 版は高さ 112、単独 CR 版は 56。連続タブと末尾空白を含む例でも制約なしと十分広い矩形の計測値は一致した。漢字 300 種の追加でアトラス高が 256 から Bitmap で 512、MSDF で 768 になった前後と、先に漢字を追加した場合で、`U"AV\tB\nC"` の計測領域に差はなかった。

## Print と SimpleGUI

[Print](../../Siv3D/src/Siv3D/Print/CPrint.cpp) は追記されたメッセージの段落を描画時に作り、シーン幅が変わったときは再配置する。画面を超える長いメッセージは末尾の行を見せる。先頭の非表示行を除いた行情報を渡し、段落全体の区間・字形の添字を使う。通常の文字には Print のシェーダ、カラー絵文字には Bitmap のシェーダを使う。[描画の比較](../../Test/Test_Print.cpp)を参照。

[SimpleTooltip](../../Siv3D/include/Siv3D/SimpleGUI/SimpleTooltip.hpp) の指定幅は左右の余白を含む。本文の折り返しは内幅で決める。`Print` と吹き出しは日本語禁則を守り、分割できない部分は枠外への描画を許す。[幅とテーマの変更](../../Test/Test_SimpleTooltip.cpp)を参照。派生クラスで旧 `m_drawableTexts` を直接参照していた場合は、原文の取得には `getText()`、配置情報には `regionOverlay()` で更新した `m_cache.layout` を使う。ボタンとチェックボックスは従来どおりラベルの `DrawableText` を保持する。

## 読み方向と効果

- 明示した RTL では行ごとに字形を並べ、明示改行の前後で行順を入れ替えない。方向が混在する段落の並べ替えは未対応。
- [TextStyle の作例](../../Test/Manual/TextStyle.md)と [MSDF の試験](../../Test/Test_MSDFFont.cpp)では、書体ごとの基本サイズや入れ子の効果によるシェーダと定数の切り替えを調べる。横書きと縦書きで、通常文字と絵文字の間を移動するときの独自シェーダの選択、描画後の復元も確認する。[MSDF の距離範囲と余白](msdf-font.md)は字形の画質に影響する。
