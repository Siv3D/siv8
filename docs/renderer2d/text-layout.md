# テキストレンダリングの集中検証

[DrawableText](../../Siv3D/include/Siv3D/DrawableText.hpp) の検証では、指定した基準点、返ってきた配置領域、実際に色が付いたピクセルを分けて調べる。輪郭や影、グリフごとの変形で、描画が配置領域の外に出ることがある。

## テキスト描画 API の移行

通常文とリッチテキストはどちらも `font(text).draw(pos)` と `font(text).draw(area)` で描ける。位置指定は `RectF`、矩形指定は [TextDrawResult](../../Siv3D/include/Siv3D/TextDrawResult.hpp) を返す。描画前に計測する `label.fits(area)` は引き続き [TextLayoutResult](../../Siv3D/include/Siv3D/TextLayoutResult.hpp) を返し、`if (label.fits(area))` も使える。

### コンパイル時に直す変更

| 以前の呼び出し | 移行先 |
|---|---|
| `TextWrap::BudouX`、`TextWrap::BudouXStrict` | 文節を優先する `TextWrap::Phrase`、`TextWrap::PhraseStrict`。禁則と文節推定の動作は同じ。 |
| `TextLayoutOptions{ .maxLines = 3, .wrap = ... }` | `TextDrawOptions` と同じ順で `{ .wrap = TextWrap::Phrase, .maxLines = 3 }` と指定する。 |
| `layout.hiddenRange()`、`result.hiddenRange` | `layout.omittedRange()`、`result.omittedRange`。省略した原文の範囲で、生成した「…」を含まない。 |
| `if (label.draw(area))`、`label.draw(area, effect).fits` | 全文の収まりは `label.draw(area).fits()`、`label.draw(area, effect).fits()`。描画の成否だけなら `succeeded()` を使う。 |
| `label.text`、`label.resolvedGlyphs` などの直接参照 | [通常文のラベル](text-line.md#ラベルの配置と再利用)は `label.text()`、`label.resolvedGlyphs()` などで読む。原文を変えるときは `label = font(newText)`。 |
| `TextLayoutLine` の 9 要素の構造化束縛 | 末尾に物理高の `height` が加わった。使うフィールドを名前で参照するか、束縛に 10 番目の要素を加える。 |
| `TextLayout{ font, text }.lines()` | `const TextLayout layout{ font, text };` としてから `layout.lines()` を参照する。[原文や区間の所有者](text-line.md#原文と配置の寿命)を保持する。 |
| `style.lineSpacing`、`options.lineSpacing` | `TextStyle` は `lineHeightScale`（倍率）、`TextLayoutOptions` と [TextDrawOptions](../../Siv3D/include/Siv3D/TextDrawOptions.hpp) は `lineGap`（ピクセル）。 |
| `layout.reflow(w)`、`layout.reflow(w, h)` | 幅だけを変えるなら `layout.setWidthLimit(w)`。旧 `reflow(w)` と同様に高さ制限を外すには `layout.reflow({ .width = w, .maxLines = layout.constraints().maxLines })`。高さも指定する場合は[上限の一括指定](text-line.md#配置の上限を変更する)で `.width` の次に `.height = h` を加える。 |
| `style.size.value_or(bodySize)` | `TextSpanStyle::size` は `Optional<TextSpanSize>`。実寸は `style.size ? style.size->resolve(bodySize) : bodySize`。指定時は従来の数値（px）に加えて [倍率](text-line.md#区間のサイズを本文に合わせる)も使える。 |
| `style.color.a`、`run.color.a` | `TextSpanStyle::color` と `TextLineRun::color` は `Optional<ColorF>`。区間固有のアルファは `style.color ? style.color->a : 1.0`。本文色に戻すには `style.color = none`。 |
| `layout.drawPrefix(n, pos)` | 書記素数は `layout.drawGraphemes(n, pos)`、[クリックで得た原文位置](text-line.md#文字送りと入力をそろえる)は `layout.drawUntil(hit.position, pos)`。 |
| `font.getResolvedGlyphs(text, rtl)` | `font.getResolvedGlyphs(text, { .direction = rtl })`。一括取得と事前生成の方向・任意合字は [GlyphOptions](#字形の番号と担当書体) で指定する。 |

### 同じコードで動作が変わる変更

- **リッチテキスト**　`label.draw(pos, Palette::Black)` は[本文色](text-line.md#本文色と区間色)だけを黒にする。明示した区間色は白も含めて残る。描画時のアルファは従来どおり全区間に掛かる。画像も含めた全体の着色には `ScopedColorMul2D` を使う。
- **矩形描画**　既定で日本語の禁則を適用し、省略記号をピリオド 3 個から「…」に変更した。[最終行の省略位置](text-line.md#禁則と省略の境界)は単語や文節の途中になることがある。1 行分の高さがなければ 0 行、縦書きでは 1 列分の幅がなければ 0 列になる。枠外の画素は従来どおり切り抜かない。[新旧の表示寸法](#再現した配置の差)で幅・高さの境界を確認できる。明示的な RTL には位置指定を使う。
- **字形と効果**　[一括取得](#字形の番号と担当書体)はラベルと同じ行順を保つ。[矩形の効果](#矩形のスタイルと効果)の添字は表示分だけで振り直す。原文と関連付けるには `GlyphContext::source` を使う。
- **選択**　[クリック位置](text-line.md#位置照会と文字送り)は折り返し前から書記素のどちら側を選んだかを区別する。幅を変えた後も同じ側にキャレットを戻すには `TextPosition` を保持する。
- **素材の変更**　`font.addFallback()` は [代替書体](text-line.md#原文と配置の寿命)の重複や循環、`icon.replace()` は [縦横比が変わる交換](text-icons.md#素材の保持と差し替え)で、元の設定を保ち `false` を返す。

## 横書きの計測と描画

[DrawableText の横書き](../../Siv3D/src/Siv3D/Font/DrawableTextLayout.cpp)は [TextLine と共通の文字体系判定](../../Siv3D/src/Siv3D/Font/SivTextLine.cpp)と字形形成を使う。位置指定のエフェクトの添字にはラベルの `resolvedGlyphs()` を使う。解決結果と対応する送り・位置補正は主書体の基本サイズで保持する。制御文字の分も含めて 1 要素あたり 32 バイト追加で使う。

### 字形の番号と担当書体

`Font::getResolvedGlyphs()` と位置指定のラベルは、文字体系の区切り、読み方向、任意合字、制御文字の扱いを共有する。以前は RTL の `U"אב\nגד"` で一括取得した原文添字は `4, 3, 2, 1, 0` だった。現在はラベルと同じ `1, 0, 2, 4, 3` で、行の順序を保つ。明示した方向で各行を描く場合の規則であり、段落内の方向の自動解決は[別の開発項目](proposals/text-rendering.md#段落内の双方向処理)。

| 用途 | 参照する情報 |
|---|---|
| 位置指定のラベル | `label.resolvedGlyphs()` の各要素 `g` から `g.source()` と `label.font().getGlyphFont(g)` を得る。字形番号 `g.glyphIndex` はその書体で使う。 |
| 行や段落 | `runs()` の各区間の `font` と `glyphs()` 内の範囲を使う。行末で再形成された字形や生成した記号も配置結果に含まれる。 |
| 独自効果 | `GlyphContext::source` で原文範囲を調べる。原文の「…」と自動生成の「…」は `isEllipsis` で区別できる。 |

字形だけを取り出すときは `font.getResolvedGlyphs(text, { .direction = rtl, .ligatures = EnableLigatures::No })` のように指定する。`getGlyphs()`、`generatePolygonGlyphs()`、`preload()` も同じ `GlyphOptions` を第 2 引数に取り、`generateOutlineGlyphs()` では `CloseRing` の後に置く。主書体の字形だけを調べるときは `font.getResolvedGlyphs(text, {}, EnableFontFallback::No)` が使える。制御文字は UTF-32 の要素ごとに 1 件あり、画像・輪郭・多角形は空になる。画像生成を伴う取得は描画に必要なときだけ行う。

通常文の位置指定では同じラベルを異なるサイズや字間で使う場合、位置や色を変える場合も字形形成を繰り返さない。行の高さと基線は主書体が基準。代替書体、カーニング、結合記号の位置補正を[効果付き描画](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)と[輪郭・多角形](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)で共有する。画像の余白は幅に含めない。描画時に表示する字形を担当書体ごとに準備するので、計測後も `font.getTexture()` は空のことがある。

[RichText のラベル](text-line.md#richtext-全体の-textstyle)では位置指定にも段落配置を使う。明示改行だけで組んだ直近の配置を保持し、字間か行高倍率が変わると新しく組み直す。輪郭や影を切り替えるときは[通常文と共通のシェーダー管理](../../Siv3D/src/Siv3D/Font/DrawableTextDrawing.hpp)を使い、区間ごとの書体の基本サイズに合わせて MSDF の定数を更新する。

矩形版はすべて [TextLayout の段落配置](text-line.md#ラベルの配置と再利用)を使う。明示的な RTL は描画せず失敗を返す。通常文の `draw(style, area, options, effect)` でも禁則・文節境界・行数上限・省略を指定できる。同じ `style` と `options` を `fits(style, area, options)` に渡すと描画前に計測できる。通常文の位置指定では LF が改行、段落では単独 CR も改行になる。

### グリフの生成と再利用

[Font](../../Siv3D/include/Siv3D/Font.hpp) の単体指定では、左から右へ読む `char32` を FreeType で直接引く。ほかの読み方向と `StringView` では HarfBuzz で字形を形成する。複数のコードポイントが 1 字形になる絵文字や合字は文字列で指定する。単体指定は代替書体を探さない。

[FontFace](../../Siv3D/src/Siv3D/Font/FontFace.cpp) はサイズ、可変軸、読み込み設定ごとに FreeType のフェイスと hb-ft フォントを保ち、字形形成バッファを繰り返し使う。代替書体の形成中も主書体の結果を参照するので、書体間ではバッファを共有しない。合成太字や埋め込み画像で横送りの補正が必要になったフェイスだけ、字形番号ごとに補正量を最大 128 件保持する。カーニングやゼロ送りはその都度の形成結果に従う。

[Icon](../../Siv3D/src/Siv3D/Icon/CIcon.cpp) の Material Design Icons は単一のコードポイントを FreeType で直接引ける。Bitmap と MSDF でフェイスを共有し、サイズが変わったときだけ再設定する。書体更新時には私用領域の対応と単体の字形置換の有無を確認する。[生成時間の比較](text-rendering-baseline.md#絵文字とアイコンの生成)も参照。

| 入力 | 単体取得・生成で確認する結果 |
|---|---|
| 字形のある空白 | 画像と輪郭は空で幅と高さは 0。番号と送りを保持する |
| 欠字、空文字列、複数の字形になる文字列 | 字形番号 0 の `.notdef` を使う。明示的な番号 0 でも取得できる |
| 空の書体、範囲外の字形番号、生成失敗 | 空のグリフを返す。番号だけでは正常な欠字と区別できない |
| 埋め込み画像しかない字形 | Bitmap で画像を取得する。FreeType が画像を返しても輪郭として分解しない |

単体の `getGlyph()` は一括取得と同様に原文の先頭コードポイントを返すようになった。番号指定では 0。空文字列の `getXAdvance()` は縦送りと同じ 0 に、複数字形の `getYAdvance()` は先頭字形の送りから欠字の送りに変わった。文字列全体の配置にはラベルや行の解決結果を使う。

[輪郭](../../Siv3D/src/Siv3D/Font/GlyphRenderer/OutlineGlyphRenderer.cpp) は従来の AGG の分割精度を保ち、同じ字形の中で曲線分割用の記憶域を使い回す。外周が複数あるとき、穴を含む候補が 2 個以上の場合だけ辺までの距離を比較する。閉路、向き、穴の数や面積は [FontGlyph](../../Test/Test_FontGlyph.cpp) と [Polygon](../../Test/Test_Polygon.cpp) で検査する。

立体化は `font.generateMeshGlyph(U'海', 20.0)` で行う。厚みを変えるときは多角形を保持して `polygon.toMeshGlyph(depth)` を使う。複数の部品も穴の内壁も 1 つの [MeshGlyph](../../Siv3D/include/Siv3D/MeshGlyph.hpp) に入る。横書きでは頂点にベースラインからの移動量を適用済みで、画面へ正面投影する際は Y の符号を反転してペン位置を足す。[5 形式の比較作例](../../Test/Manual/Glyph.md) と [表裏・側面・体積の検証](../../Test/Test_MeshGlyph.cpp) を参照。

`generateMeshGlyphs(text, depth, options)` は輪郭・多角形の一括生成と同じ順序で、各書体の基本サイズの形状を返す。部品を文字列として配置する処理は含まない。[一括生成](../../Siv3D/src/Siv3D/Font/CFont.cpp) では呼び出し中だけ直前の出力位置を 64 個まで覚え、書体と字形番号が一致したらそこから複製する。衝突時は通常どおり生成する。各要素を独立に編集でき、呼び出し後にエンジンが CPU 側の形状を保持することもない。

同じテキストを繰り返し扱う場合はラベルの `resolvedGlyphs()` を保持し、制御文字を除いて `font.getGlyphFont(g)` の `generatePolygonGlyphByGlyphIndex()` など で必要な字形だけを作る。画像の一括所有は同じ字形の画素を何度も複製する。描画のための画像は [GlyphCacheManager](../../Siv3D/src/Siv3D/Font/GlyphCache/GlyphCacheManager.cpp) で共有する。単独の送りは画像を生成せずに取得できるが、実際の画像の境界はラスタライズや距離場の境界計算に依存する。

- アトラスは欠字を含め初めて要求された字形だけを登録する。同じ書体・番号では横・縦に同じ画素と生成時の余白を使い、縦書きの位置と送りは縦用フラグで取得する。縦書きで別の字形に置換されたときは別に登録する。
- 一括取得は使う全書体の登録と転送を済ませてから UV を求める。同じ寸法のアトラスには追加した領域を囲む矩形だけを転送する。拡張時は新しいテクスチャを作り、取得済みのグリフは以前のテクスチャを参照し続ける。転送に失敗した場合は未転送領域を保持する。
- MSDF の画像は余白を両側に足した寸法を 64 ビットで検査してから距離場を生成する。画像上限を超えたときは登録せず、設定変更後に再試行できる。余白 0 の細線が 0 ピクセルに丸められた場合も、同じ行のほかの文字を描くために送りを保持する。Bitmap では FreeType が幅・高さとも正のビットマップを返したのに画像が作成できなければ生成失敗とする。

### 矩形のスタイルと効果

- [TextStyle](../../Siv3D/include/Siv3D/TextStyle.hpp) と [TextLayoutOptions](../../Siv3D/include/Siv3D/TextLayout.hpp) は `characterSpacing`（字間のピクセル数）と `lineHeightScale`（行高倍率）を共通に使う。基線の位置を保ったまま行高または列幅に倍率を掛け、行間または列間だけに `lineGap` を加える。輪郭・影・色や効果だけの変更では同じ配置を再利用する。
- 例えば行高 40 px の 3 行に倍率 1.25 と行間 4 px を指定すると、全高は 50 × 3 + 4 × 2 = 158 px。
- 字間は同じ行に次のクラスタがあるときにだけ加える。書体・色や画像の境界をまたぐ。合字の内部やタブ位置への移動の前後には加えない。行末の再形成と省略で字形が変わるため、最終的な送りは配置が決まった行のクラスタから求める。選択範囲とキャレットもその送りを使う。
- [GlyphContext](../../Siv3D/include/Siv3D/GlyphContext.hpp) の `index` と `totalGlyphCount` は段落の表示グリフ列が基準。タブ・改行・非表示部分は数えず、表示する空白と生成した「…」は数える。折り返しで合字が変わることもあるため、位置指定用の字形列をこの番号で参照しない。
- [矩形内の描画](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)では、輪郭や影のある単色の文字も `TextLayout::draw()` で描き、グリフごとのコールバックを省く。[独自効果との比較](../../Test/Test_DrawableText.cpp)では縦書きの起点や省略記号の位置もそろえる。
- [ITextEffect を使う描画](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)は全区間の画像を準備してから効果を呼ぶ。効果内から同じラベルを別の枠で使っても、外側の配置は描画終了まで保持する。別の段落による作業配列の更新や MSDF のパラメーターの変更も考慮する。[入れ子の描画試験](../../Test/Test_MSDFFont.cpp)を参照。

## COLRv1 の描画

[Emoji](../../Siv3D/src/Siv3D/Emoji/CEmoji.cpp) と [Font](../../Siv3D/src/Siv3D/Font/FontFace.cpp) は [同じ描画処理](../../Siv3D/src/Siv3D/Font/GlyphRenderer/BitmapGlyphRenderer.cpp)を使う。描画用の OpenType フォントは設計単位のまま使い、画像ごとの倍率と上下反転を [harfbuzz-raster](../development/third-party.md#harfbuzz) に指定する。

- `Emoji` の字形形成で使うのは字形番号だけなので、同梱フォントを読み取り専用でマップし、描画用フォントで形成する。直近の 16 コードポイント以内の成功結果を入力列とともに保持する。長い列も全体を形成する。単体でも ZWJ やタグ文字の字形番号は文字マップの値と異なる場合がある。
- [`Emoji::CreateImages()` と `CreateSilhouetteImages()`](../../Siv3D/include/Siv3D/Emoji.hpp) は単体用のバッファで各列を順に形成し、得られた字形番号を `Array::parallel_map()` で画像に変換する。読み取り専用のフェイスを共有し、描画状態は画像ごとに分ける。[単体生成との時間比較](text-rendering-baseline.md#絵文字とアイコンの生成)を参照。
- `Font` は送りと縦原点も必要になる。形成用の hb-ft と描画用の OpenType フォントでフェイスと可変軸を共有し、倍率は独立に設定する。
- 単体の絵文字は正方形の中で送りを中央に置き、ディセンダーからベースラインを決め、原点を整数画素に丸める。乗算済み BGRA を RGBA に変換し、白いシルエットでは全成分に同じアルファ値を入れる。
- フォントの字形は左右非対称でも欠けないよう、字形の範囲を外側の整数画素に広げて左端と上端を求める。送りは FreeType の値を使う。空白には画像がなくても送りがある。
- HarfBuzz 15.2.0 は内部マスクの一辺が 4,096 px を超えると塗りが欠ける。出力を最大 1,024 px 四方に分け、同じ変換のまま出力原点を変える。1 枚に収まる場合は、最大 4 MiB の BGRA 画像を次に別の描画が必要になるまで保持する。カラーとシルエットは同じ画素から独立した画像を作れる。[絵文字の色と合成](../../Test/Test_Emoji.cpp)、[縦横の送りと大きな字形](../../Test/Test_FontGlyph.cpp)で確認する。

## 縦書きの計測と描画

`font(ReadingDirection::TopToBottom, text)` は横書きと同じ手順で文字体系を判定し、区間ごとに HarfBuzz の縦書きの字形、送り、位置補正を保持する。[列の配置](../../Siv3D/src/Siv3D/Font/DrawableTextLayout.cpp)は計測と描画で共通。上から下に進み、改行で左隣の列へ移る。列の高さは末尾空白を含む送りの合計で、全体の高さは最長列に合わせる。空文字列や末尾改行の後の空列も幅に含める。列のピッチは主書体の高さに `lineHeightScale` を掛けた値で、字間はクラスタの間にだけ入る。エフェクトの `top` と `bottom` は同じクラスタで共有する。

- [アンカーの指定](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)を省くと、指定位置が先頭列の上端になる。`drawBaseAt()` と `drawBase(Arg::center = pos)` は全列を含む上辺の中央、`drawAt()` は領域の中央を指定位置に合わせる。[矩形版](text-line.md#縦書きの段落)は枠の右上を起点にする。図形化は横書きに戻す。`getXAdvances()` は縦書き用に選んだ各字形の横送りを返す。列の高さは `region().h` で得られる。
- [字形画像](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)は横書きの原点を使う。HarfBuzz の縦書きの位置補正が既にこの原点までの移動を含むため、縦書きのベアリングを重ねない。同梱の Noto COLRv1 のように縦原点の Y が 0 になるカラー字形では、[カラー字形の画像](#colrv1-の描画)を送りの中央に置く。
- [hb-ft の読み込み設定](../../Siv3D/src/Siv3D/Font/FontFace.cpp)は書体の作成時に決める。単色の輪郭で描く場合は `FT_LOAD_NO_BITMAP` を指定し、埋め込み画像の縦原点が混ざるのを防ぐ。Bitmap で画像を優先する設定、画像専用の書体、カラー書体では画像を許可する。[原点と送りの実測](text-rendering-baseline.md#縦書きの移行後)を参照。
- [事前生成](../../Siv3D/src/Siv3D/Font/SivTextLine.cpp)は同じ方向・合字設定で描画する字形を主書体に準備する。代替書体は別途準備する。縦横どちらの段落も [TextLayout::preload()](text-line.md#文字送りと入力をそろえる) で担当書体ごとに準備できる。単体の `getGlyph()` で縦のメトリクスを要求した場合も、同じ字形の画像領域と生成時の余白を共有できる。
- [矩形内の縦書き](../../Siv3D/src/Siv3D/Font/TextLineDrawing.cpp)では、列内の字間を次の `pen.y` と `TextLineRun::advance.y` に反映し、`TextLineGlyph::advance.y` には元の送りを残す。カラー絵文字の中央補正と `GlyphContext` の上下端にはクラスタ自身の送りを使う。次のクラスタの位置に依存すると、字間や部分表示で描画位置が変わる。
- [配置の比較作例](../../Test/Manual/TextLayout.md)では、明示改行を使い、右上アンカーと矩形を指定したときの列幅、縦用の字形、結合濁点の位置を照合する。[Metal と D3D11 の比較](text-rendering-baseline.md#縦書き段落の画面比較)では、改列位置と省略範囲を確認してから、枠や目印を除いた文字領域の画素を比べる。
- [計測とアンカーの試験](../../Test/Test_DrawableText.cpp)、[縦書きの参照出力と性能](text-rendering-baseline.md#縦書きの移行後)を参照。

## 再現した配置の差

スタイル・効果付きの矩形版を対象に、[配置の比較プログラム](../../Test/Manual/TextLayout.md)では Bitmap と MSDF を同じフレームに並べる。オレンジが入力、青緑が配置領域、灰色が余白を含む字形テクスチャ。次の表は M+ 1p Regular、基本サイズ 40、macOS での配置の比較。単位は px。移行後の `fits()` と `draw()` は両方式で一致し、[Windows の D3D11 実機](text-rendering-baseline.md#字形と画面の照合)でも同じ結果になった。

| 入力と比較する値 | 移行前 Bitmap | 移行前 MSDF | 移行後の両方式 |
|---|---:|---:|---:|
| `U"Ag\n"` を 160 × 120 に配置した高さ | 112 | 56 | 112 |
| `U"Too long to fit"` を幅 125 で省略した幅 | 126.219 | 128.219 | 120.125 |
| 同じ文を幅 22 で省略した幅 | 30.625 | 32.625 | 0 |
| `U"Ag"` を高さ 1 に配置した高さ | 56 | 56 | 0 |

幅 125 では「Too …」を表示する。幅 22 では先頭の T も省略記号も収まらない。高さ 1 では 0 行になる。どちらも描画は成功し、`isTruncated()` は真になる。[矩形の描画結果](../../Siv3D/include/Siv3D/TextDrawResult.hpp)と[計測条件](text-rendering-baseline.md)を参照。

## タブと制御文字

`U"AV\tB"`、タブ幅 5 で、B より前の [送り](../../Siv3D/src/Siv3D/Font/DrawableTextLayout.hpp)の合計と B の描画位置を比較する。P0 の MSDF は、余白を 2 から 12 にすると描画位置が 60 から 120 に跳ねた。P1 では直前の字形の論理的な送りを反映してから次のタブ位置を決める。送りの合計は両方式とも 57.97、描画位置は Bitmap が画素に丸めて 58、MSDF がどちらの余白でも 57.97。

[`setTabSize(0)`](../../Siv3D/include/Siv3D/Font.hpp) は前の文字の送りを維持し、タブ自身の送りを 0 にする。タブの前後は字形形成の区切りなので、タブを削除した場合とカーニングが異なることがある。横書き、縦書き、矩形内の配置、[図形化](../../Siv3D/src/Siv3D/DrawableText/SivDrawableText.cpp)で [GetTabAdvance](../../Siv3D/src/Siv3D/Font/GlyphCache/GlyphCacheCommon.cpp) を共有する。

タブ位置にいるときは次の位置まで 1 区間進む。拡縮で間隔が小数になると、直前のタブ位置を間隔で割った値や、同じ幅の空白を足した結果が整数の区間数をわずかに下回ることがある。間隔の `1e-10` 以内の差を丸め誤差として扱い、タブが同じ位置に止まるのを防ぐ。

[制御文字の比較](../../Test/Test_FontGlyph.cpp)では `U"AV\tB\r\nC"` と LF 版は高さ 112。単独 CR 版は位置指定で 56、矩形内では 112。連続タブと末尾空白を含む例でも制約なしと十分広い矩形の計測値は一致した。漢字 300 種の追加でアトラス高が 256 から Bitmap で 512、MSDF で 768 になった前後と、先に漢字を追加した場合で、`U"AV\tB\nC"` の計測領域に差はなかった。

## Print と SimpleGUI

[Print](../../Siv3D/src/Siv3D/Print/CPrint.cpp) はフレーム末に入力を受け取る。書き込みと消去の順序は入力側で決め、書体の操作や配置の破棄は描画側で行う。これにより、別スレッドからの出力が字形の生成や描画を待たずに済む。`writeln` の暗黙の改行は次の出力から効く。明示した末尾の LF はその時点で空行を作るため、区別が必要になる。

毎フレーム `ClearPrint()` で更新する表示でも、前回と同じ位置に同じ本文があれば配置を使い回せる。短いメッセージは [TextLine](../../Siv3D/include/Siv3D/TextLine.hpp) の実測幅で収まりを確認する。長文で単一行を試すと、折り返し時に同じ本文を二度形成するため、直接 [TextLayout](../../Siv3D/include/Siv3D/TextLayout.hpp) に渡す。幅変更で単一行が収まらなくなったら段落に切り替え、以後の幅変更では再配置する。

画面を超える長いメッセージは末尾の行を見せる。段落の高さ制限では先頭が残るため、先頭の非表示行を除いた行情報を渡し、段落全体の区間・字形の添字を使う。改行せずに追記を続ける場合は、実際の行頭を使って非表示部分をまとめて捨てる。直前の 1 行を残して前後のつながりを保ちやすくするが、破棄後に幅を広げても元の全文の折り返しは復元できない。通常の文字には Print のシェーダ、カラー絵文字には Bitmap のシェーダを使う。[描画の比較](../../Test/Test_Print.cpp)と[更新の計測](text-rendering-baseline.md#print-の更新)を参照。

[SimpleTooltip](../../Siv3D/include/Siv3D/SimpleGUI/SimpleTooltip.hpp) の指定幅は左右の余白を含む。本文の折り返しは内幅で決める。`Print` と吹き出しは日本語禁則を守り、分割できない部分は枠外への描画を許す。[幅とテーマの変更](../../Test/Test_SimpleTooltip.cpp)を参照。派生クラスで旧 `m_drawableTexts` を直接参照していた場合は、原文の取得には `getText()`、配置情報には `regionOverlay()` で更新した `m_cache.layout` を使う。ボタンとチェックボックスは従来どおりラベルの `DrawableText` を保持する。

## 読み方向と効果

[位置指定の描画](../../Siv3D/src/Siv3D/Font/DrawableTextLayout.cpp)では、効果を呼ぶ前に原文・字形・位置補正と主書体の所有権を確保する。主書体は代替書体も保持する。効果がラベルを再代入しても、横書き・縦書きとも最後の字形まで描画開始時のデータを使う。矩形版では[段落の配置](#矩形のスタイルと効果)が同じ役割を持つ。効果の呼び出しごとに全文や字形配列を複製する必要はない。

- 明示した RTL では行ごとに字形を並べ、明示改行の前後で行順を入れ替えない。方向が混在する段落の並べ替えは未対応。
- [TextStyle の作例](../../Test/Manual/TextStyle.md)と [MSDF の試験](../../Test/Test_MSDFFont.cpp)では、書体ごとの基本サイズや入れ子の効果によるシェーダと定数の切り替えを調べる。横書きと縦書きで、通常文字と絵文字の間を移動するときの独自シェーダの選択、描画後の復元も確認する。[MSDF の距離範囲と余白](msdf-font.md)は字形の画質に影響する。
