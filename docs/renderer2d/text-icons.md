# 文字と並べるアイコンと太字の書体

[TextIcon](../../Siv3D/include/Siv3D/TextIcon.hpp) は、キーの絵やアイテムを文字サイズに合わせて配置するための画像。フォントや文字コードに登録する必要はない。会話文には `RichText::append()` で挿入して [TextLine](text-line.md) で行全体を配置できる。[素材と書体の比較](../../Test/Manual/TextIcon.md)では、画像と文字列を同じベースラインに沿って個別に描く。

## 素材の保持と差し替え

- 1 枚だけなら `TextIcon` を直接持つ。名前を付ける場合はアプリが `HashMap<String, TextIcon>` に登録する。既知の名前は `at()`、台本など外部からの入力は `find()` とアイコンの有効性で調べる。未登録の名前を記録し、代替文を用意するのは、名前と用途が分かる読み込み側の役割になる。
- 文を準備する時にハンドルを値で取り出す。辞書が再配置されたり、破棄されたりしても使える。同じ素材を参照するすべての表示を変える時は `replace()` を呼ぶ。辞書の値に新しい `TextIcon` を代入すると、その後の検索だけが新しい素材を返す。
- キーボードとゲームパッドの切り替えには、同じ縦横比にそろえた [TextureRegion](../../Siv3D/include/Siv3D/TextureRegion.hpp) が向く。テクスチャの解像度が変わっても、描画サイズの縦横比を保てば再配置が要らない。縦横比が変わる場合、送りを固定していても画像の外接矩形は変わる。
- [ImageView](../../Siv3D/include/Siv3D/ImageView.hpp) は非所有なので、登録時に範囲内の画素を所有する。行間隔のある部分画像も渡せる。標準 2D 向けの乗算済みアルファを前提とし、未乗算の入力だけに `PremultiplyAlpha::Yes` を渡す。毎フレーム同じ大きさの画素を書き換える用途には、[DynamicTexture](dynamic-texture.md) の領域を登録してテクスチャを更新できる。

## 文字との配置

画像の左右反転や上下反転は向きだけに反映し、計測と描画には正の幅と高さを使う。ベースライン上の原点から `regionBase()` で画像の上下端を求め、主書体の上下端と合わせる。次の文字の位置は `advance()` で進める。例えば送り幅 1.5 em、高さ 1 em の正方形なら両側に 0.25 em ずつ空く。送り幅を 0 にして文字に重ねる場合も画像の領域は残る。

既存の [DrawableText](../../Siv3D/include/Siv3D/DrawableText.hpp) と組み合わせる単一行の作例では、既定の字間で各区間の `getXAdvances().sum()` を準備時に求めている。区間を分けるとその境界をまたぐ字形形成やカーニングは失われる。色を変えるだけで済む時は [ITextEffect](../../Siv3D/include/Siv3D/ITextEffect.hpp) も使える。

## 太字の選び方

| 素材 | 選択方法 |
|---|---|
| 同梱 M+ 1p | 通常は `Typeface::Regular`、強調には太字用の `Typeface::Bold` を別の `Font` として保持する。 |
| 可変フォント | `Font::GetFaces(path)` で定義済みのスタイル名を確認し、[FontOptions](../../Siv3D/include/Siv3D/FontOptions.hpp) の `styleName` で選択する。存在しない名前では既定のスタイルになるため、必要なら作成後の `styleName()` と軸の値を確認する。 |
| 太字用の書体がない場合 | `FontOptions{ .bold = true }` は選択した字形を太らせる。画数の多い漢字では、専用書体よりも線の間が詰まる場合がある。 |

同じ英字に異なる日本語の代替書体を組み合わせるには、英字の `Font` を 2 つ生成して、それぞれに `addFallback()` する。`Font` をコピーすると代替書体の登録先も共有される。作例では同梱の Oxanium ExtraBold と M+ 1p を使う。

可変フォントの列挙と選択では、FreeType から得た軸情報を各スタイルで共有し、呼び出し元で解放する。インスタンス番号は 1 始まりで、0 は既定座標を表す。[書体選択](../../Siv3D/src/Siv3D/Font/FontFace.cpp)と[一覧の取得](../../Siv3D/src/Siv3D/Font/CFont.cpp)で同じ[プロパティ取得処理](../../Siv3D/src/Siv3D/Font/FontUtility.cpp)を使う。

## 検証と登録コスト

[ホスト別手順](../development/README.md#build-and-test)で [TextIcon.*](../../Test/Test_TextIcon.cpp) と [FontGlyph.explicit_bold_fallback](../../Test/Test_FontGlyph.cpp) を実行する。作例は固定 60 Hz の [コマ撮影](../../app-dev/README.md#指定したコマを撮影して終了する)で 0、121、241 コマ目を比較できる。

[TextRendering.icon_benchmark](../../Test/Test_TextRendering.cpp) は Release で実行する。Apple M2、macOS arm64、Metal での 1 回当たりの CPU 時間（µs）を示す。独立した 3 プロセスで各処理を予熱後に 31 回測り、中央値の範囲を取った。出力の `n` は画素数。ビューは横幅が 2 倍の画像の途中から切り出した。テクスチャ作成にはミップマップ付きの既定設定を使い、破棄も計測に含めた。描画や GPU 完了までの時間は含めていない。

| 操作 | 32 × 32 | 128 × 128 |
|---|---:|---:|
| ビューの複製のみ | 0.147〜0.155 | 1.50〜1.59 |
| 連続した画像からテクスチャ作成 | 205〜212 | 245〜253 |
| `Texture{ view.cloned() }` | 201〜211 | 243〜262 |
| `ImageView` からアイコン作成 | 169〜215 | 240〜256 |
| 既存の `TextureRegion` からアイコン作成 | 0.035〜0.037 | 0.035〜0.037 |
| 同じアトラス内の別領域に差し替え | 0.006〜0.007 | 0.006 |

この範囲では複製費用はテクスチャ作成時間の 1% 未満だった。初期登録では行間隔を扱える既存の複製処理を使い、頻繁に差し替える素材は事前にテクスチャ化する。
