# Image

`Image` は CPU 上の RGBA8 画像を所有する。公開 API の契約は
[Image.hpp](../../Siv3D/include/Siv3D/Image.hpp) と
[ImageView.hpp](../../Siv3D/include/Siv3D/ImageView.hpp)、
[MutableImageView.hpp](../../Siv3D/include/Siv3D/MutableImageView.hpp) に置く。

- [画像の生成と加工](#画像の生成と加工)、[アルファと色空間](#アルファと色空間)、[v0.6 からの移行](#v06-からの移行)。
- [スプライトシートの縮小と余白](#スプライトシートの縮小と余白)、[連番素材の作例](../../Test/Manual/ImageProcessing.md) と [検証と測定](#検証と測定)。
- [QR コードの生成](#qr-コードの生成) と v0.6 からの移行。
- [PPM・PGM・PBM](#ppm-画像の読み込みと保存) の入出力、v0.6 からの移行と性能測定。
- [TIFF](#tiff-画像の読み込みと保存) の可逆圧縮、アルファ、16 ビットの画素値。
- [減色と共通パレット](#減色と共通パレット)、[減色とアニメーション画像の検証](#減色とアニメーション画像の検証)。
- [静止 GIF](#gif-静止画の読み込みと保存) の透明色と色数指定、
  [アニメーション GIF](#アニメーション-gif-の出力) と [APNG](#apng-の出力) の一括保存と逐次出力。
- [WebP 静止画](#webp-静止画の読み込みと保存) の読み書きと、アニメーション WebP の [読み込み](#アニメーション-webp-の読み込み) と [可逆・非可逆保存](#アニメーション-webp-の出力)。
- [DDS の保存と読み込み](#dds-の保存と読み込み)、[BC7 圧縮](#bc7-圧縮) の速度と画質。
- [所有と借用](../array/array-like.md): 要素・行・列のアクセスと寿命。
- [2D 図形の Image 書き込み](../geometry2d/image-writing.md): 図形の rasterize と合成。
- [stb_image_resize2 の保守](../development/third-party.md#stb_image_resize2):
  `ImageProcessing::Resize` と `ResizeChannels`、mipmap 生成に使う実装。

現行実装の確認先は [Image.ipp](../../Siv3D/include/Siv3D/detail/Image.ipp)、
[SivImage.cpp](../../Siv3D/src/Siv3D/Image/SivImage.cpp)、
[SIMD 実装](../../Siv3D/src/Siv3D/Image/SivImage_SIMD.cpp)、
[Image のテスト](../../Test/Test_Image.cpp)、
[ImageProcessing のテスト](../../Test/Test_ImageProcessing.cpp)。
未完了の実装・設計判断は [TODO](../../TODO.md) で管理する。

## 画素の確保とアライメント

[AlignedAllocator](../../Siv3D/include/Siv3D/AlignedAllocator.hpp) は先頭アドレスを揃える。
確保するバイト数を `DataAlignment` の倍数にする責務は `Image` にある。
配列のコピーや容量の縮小では元の余剰容量が引き継がれるとは限らないため、再確保する経路ごとに確認する。
余白は画像全体の末尾にあり、行の間隔やイテレータの範囲に含めない。SIMD 処理も実際の画素数で区切る。

## 矩形領域の参照とコピー

`image(rect)` は画像内との交差を参照する。画素を複製せず、局所座標で操作できる。
左上を `x, y` または `Point`、大きさを `w, h` または `Size` で指定できる。
正方形は大きさを 1 つの整数で指定する。いずれも `Rect` 版と同じ領域を返す。
mutable な Image からは `MutableImageView`、const な Image からは `ImageView` を返す。
読み取り専用の引数にはどちらも渡せる。書き込み可能な view 自身の const は、画素の const を意味しない。

```cpp
Image atlas{ 512, 512, Color{ 0, 0 } };
const auto cell = atlas(32, 16, 64, 48);
cell.fill(Color{ 255, 128, 64, 160 }.premultiplied());
Circle{ 32, 24, 16 }.paint(cell, Color{ 255, 128 });
const bool saved = PNGEncoder{}.save(cell, U"tile.png");

Image tile = atlas(Point{ 32, 16 }, Size{ 64, 48 }).cloned();
Image icon = atlas(Point{ 128, 16 }, 64).cloned();
Image reusable;
atlas(Rect{ 32, 16, 64, 48 }).copyTo(reusable);

// 同じ画像内でも、重なる領域を元の画素からコピーできる。
atlas(Rect{ 32, 16, 64, 48 }).overwrite(atlas, Point{ 40, 20 });
```

`subview` は view の局所座標でさらに領域を選ぶ。行には `row(y)` の span でアクセスする。
行間に親画像の別の画素があるため、`data()` から `pixelCount()` 個を連続走査してはいけない。
ビューを取得した後に親の storage を変える場合は、変更後にビューを取得し直す。
所有する一時画像から `operator()` でビューを取得することはできない。
静止画エンコーダにも同じ寿命規則を適用する。`PNGEncoder{}.encode(MakeImage())` のような
呼び出しは `MakeImage().encodePNG()` にするか、画像を変数に受けてから渡す。

`overwrite` はコピー先の寸法を変えずに書き込む。`copyTo` は所有画像の寸法を合わせ、
可能な場合は既存の確保を再利用する。自分の部分領域を `copyTo` する場合は、
source が無効になる前に一時画像へコピーする。
既存の `image.overwrite(image, pos)` の自己コピー no-op は維持している。
同じ画像内の移動には上のように view を使う。

## 画像の生成と加工

[ImageProcessing.hpp](../../Siv3D/include/Siv3D/ImageProcessing.hpp) が CPU 処理の入口。
左辺値の `Image` はそのまま入力・出力に使える。矩形を渡す場合も同じ関数を使い、
画像全体・読み取り view・書き込み view で処理内容を共有する。
借用の寿命を守るため一時的な所有画像は view にならない。中間結果に名前を付けるか、
同じ領域を入出力に指定する。

```cpp
# include <Siv3D.hpp>

void Main()
{
	namespace IP = ImageProcessing;
	Image star = IP::ShapeMask(Shape2D::Star(42), { 112, 112 });
	Image sticker = IP::DilateAlpha(star, 3);
	IP::Tint(star, star, Color{ 255, 117, 81 });
	IP::SourceOver(star, sticker);
	IP::GaussianBlur(sticker, sticker, 1);
	const Texture texture{ sticker };

	while (System::Update())
	{
		texture.rotated(Scene::Time()).drawAt(Scene::Center());
	}
}
```

テクスチャを作る直前までエンジンの起動は不要。
[共通作例](../../Test/Manual/ImageProcessing.md) では手描き風の星、同じ濃度から作る煙と発光、
途切れる衝撃波、ループする炎を初期化時に用意し、描画時にはシートの矩形と変換だけを更新する。

| 操作 | 選び方 |
|---|---|
| [図形をマスクにする](../../Siv3D/include/Siv3D/ShapeMask.hpp) | 原点中心の塗り、または `{ .thickness = 3 }` で枠。位置を保つには `{ .origin = Vec2{ 0, 0 } }`。複数輪郭は穴付き Polygon、自由曲線は閉じた Spline2D の `toLineStringAdaptive()` を使う。 |
| [マスク・色付け・合成](../../Siv3D/include/Siv3D/ImageMask.hpp) | 既存の色を保って濃度を掛けるなら MultiplyAlpha、切り抜き直すなら ReplaceAlpha。白い縁を下に敷くには DilateAlpha に本体を合成する。OutlineAlpha は外縁だけを別素材として取り出す用途向き。 |
| [フィルタ](../../Siv3D/include/Siv3D/ImageFilter.hpp) | 細い光や影の滑らかな減衰には GaussianBlur、広く均等に混ぜるには BoxBlur。正方形の膨張・収縮で角が気になる場合は SignedDistanceField の等距離線で丸みを作る。距離場は二値化を伴い、元の AA は残らない。 |
| [輪郭の抽出](../../Siv3D/include/Siv3D/ImageContours.hpp) | 色の境目の強さが必要なら Sobel、画素の辺に沿った外周と穴の点列なら FindContours。輪郭が接する場合や自己接触がある場合は、そのまま Polygon に変換できるとは限らない。 |
| [色調・二値化・塗りつぶし](../../Siv3D/include/Siv3D/ImageColor.hpp) | ガンマ・階調・明るさ・コントラスト・彩度・任意 LUT、局所平均や大津の閾値、モザイク、色置換と連結塗りつぶし。閾値を使い回すなら OtsuThreshold と Threshold を分ける。 |
| [減色と共通パレット](#減色と共通パレット) | RGB 各成分を 4 階調にするなら `Posterize(image, 4)`、画像全体で最大 4 色の代表色を選ぶなら `QuantizeColors(image, 4)`。 |
| [切り出し・拡縮・変形](../../Siv3D/include/Siv3D/ImageTransform.hpp) | 寸法を保つ切り出しは Clipped、等幅の余白は Padded。FitSize で出力を準備すれば Resize で繰り返し使える。直角回転は Rotate90、固定キャンバスの回転は Rotate。任意の出力範囲には WarpAffine / WarpPerspective を使う。 |
| [アルファによる画素の抽選](../../Siv3D/include/Siv3D/AlphaSampler2D.hpp) | 密度に沿って点を選ぶときは分布を一度作る。一般の重み列には DiscreteDistribution が使える。AlphaSampler2D は透明な区間を省き、整数の重みと局所座標を保持する。全透明なら抽選結果は none。 |

### 素材画像と連番の生成

[ProceduralImage](../../Siv3D/include/Siv3D/ProceduralImage.hpp) の[使い分けと連番の作成](../../app-dev/guides/procedural-image.md)。

`ProceduralImage` では、同じ入力に対する絵柄を選べるよう、生成関数とその設定型、生成器、着色、連番生成を同じ名前空間で版管理する。
`v1` はインライン名前空間で、版を省略しても同じ関数と型を使う。Siv3D v0.8 のリリースまでは絵柄や既定値を `v1` 内で調整する。
版の比較ではシードと設定をそろえ、形や配色の変更と、処理系や計算順による丸めの差を区別する。

すべての生成座標と乱数列をビュー内で完結させる。配置の変更や他の素材の追加で絵柄が変わると、
同じ粒子の動きで配色や仕上げを比較できない。位置と姿勢の抽選には別の乱数列を使う。

[複数の連番を作る](../../app-dev/guides/procedural-image.md#複数の連番をまとめて作る)場合、`GenerateSheet` の出力先指定版では各コマの外側を消去しない。
別の素材や描きかけのセルを保てる一方、縮小用の余白は全体を用意するときに透明な黒で初期化する必要がある。
位相や進行度は開始位置に依存させず、切り出してからの [コマ選択](../renderer2d/particle-system-2d.md#同じシートから粒子ごとに選ぶ) と揃える。

白いマスクは図形や文字からも取り込める。着色には元のアルファを残す。
距離場に置き換えるとアンチエイリアスや細い切れ込みが消えるため、二値化は縁の下地だけに使う。
光沢はエッジの向きに合わせ、輪郭の内側や穴にも反映する。煙と炎は画素ごとの濃度で配色を選ぶ。
このとき配色のアルファは素材の被覆率に掛ける。配色側だけでアルファを決める Colorize とは役割が異なる。

[素材ギャラリー](../../Test/Manual/ProceduralImage.md) では、原寸と縮小時の明暗両背景を比較する。
粒子の見た目を比較するときは同じシミュレーションを繰り返し描き、発生順・時刻・姿勢を固定する。
負荷を比較するときは初期化時の素材生成、ミップ生成と転送、[毎フレームの描画](../renderer2d/particle-system-2d.md#同じシートから粒子ごとに選ぶ)を分ける。

[Gems の比較](../../Test/Manual/ParticleSystem2D.md#particle-studies)では、原石の大きな面、薄片の側面、単粒と小片の輪郭を同じシードで確認する。
[Gem](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageGem.cpp) は内部反射の光路を面ごとに束ねる。
Fast は輪郭と縁取りを横切りうる画素では High と同じ位置をサンプリングする。
細長いセルでも被覆率を保つため、判定には正規化した画素の長い方の辺を使う。
[Shard](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageLight.cpp) は多数の回転コマを作るため、
固定した光源と回転する面の法線から色を求める。半透明の面を別々に合成すると継ぎ目が出るので、画素内の面積と色を集計してからアルファを掛ける。
両者の[配色](../../Siv3D/src/Siv3D/ProceduralImage/GemPalette.cpp)は、6 色の基準パレットから OKLab で基調色に対する明度・彩度・色相の変化を補間する。
無彩色の近くでは色相の重みを弱め、色域外では明度と色相を保ってクロマを下げる。
[公開の OKLab](../../Siv3D/include/Siv3D/OKLab.hpp) とは[線形 sRGB との変換式](../../Siv3D/src/Siv3D/OKLab/OKLabConversion.hpp)を共有する。
宝石の 7 色を準備する際は、無彩色の明度も従来どおり行列で求める。公開の変換では無彩色を明度軸上にそろえ、
sRGB 出力時は成分ごとに範囲を制限するため、宝石用の色域処理と置き換えると生成画像が変わりうる。

#### 星の輪郭と仕上げ

[Star](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageShapes.cpp) の先端と谷は、辺と接線を共有する円弧で丸める。
手描き風の揺らぎは先端と谷に割り当て、極角で補間する。分割点ごとに乱数を引くと、辺が直線になるときに輪郭まで変わってしまう。
先端と谷の角度差を 1 とすると、角度の変位は最大 1/8、補間の傾きは最大 3/2 なので、変形後の角度の微分は
`1 − (2/8) × (3/2) = 5/8` 以上になり、角度の順序を保てる。

[Paint](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImage.cpp) では `gloss` の省略と明示的な 0 を区別する。
同じ設定の `surface` だけを切り替えても光沢が材質に追従し、0 を指定したときはどの材質でも反射を消せる。
行ごとに着色できるかの判定と陰影計算には、画像ごとに一度決めた同じ光沢の強さを使う。

反射に使う面の傾きは、マスクのアルファをぼかしたときの勾配から求める。
差分の間隔を整数に丸めると、解像度を 1 px 変えただけで反射の幅が跳ねる。画素の区間で積分したガウス関数を
短辺に比例する量だけ左右にずらし、その差を重みに使えば、1 px 未満の移動も反映できる。
仕上げの負荷を比較するときは同じ白マスクを毎回用意し、マスクの生成や複製を計測から外す。

#### シャボン玉の干渉色と反射

[Bubble](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageBubble.cpp) は球の手前と奥の膜をそれぞれ空気に挟まれた水の薄膜として扱う。
球面の法線と視線から[屈折角と偏光ごとの反射率](https://www.pbr-book.org/4ed/Reflection_Models/Specular_Reflection_and_Transmission)を求め、
[薄膜干渉](https://doi.org/10.1145/3072959.3073620)による反射を 380～780 nm の 41 波長で計算する。
等エネルギーの白色光を仮定し、[Wyman らの式 4・表 1](https://jcgt.org/published/0002/02/01/paper.pdf)で近似した CIE 1931 等色関数から線形 RGB に変換する。

下ほど厚くなる膜に局所的な渦を加え、光の向きを変えても色の帯は同じ位置に保つ。
背景が未知の[アルファ乗算済み画像](#アルファと色空間)では、背景の屈折や波長ごとの透過率を表現できない。
そこで中心は透けるようにし、小さく描いても球に見えるように輪郭と白い反射を強める。

屈折率を固定すると、膜内を 1 往復する間の位相変化は波長ごとに膜厚と屈折角の余弦の積に比例する。
この積と入射角の余弦を 2 軸にした反射色の表を全画像で共有し、反射率が急変する最外周では波長ごとに直接計算する。
輪郭や白い反射の境界は 1 画素あたり 4×4 点を保ち、
滑らかな部分では 2×2 点、十分に大きな画像の中心付近では 1 点に減らす。
2×2 点は各軸で画素中心から ±√5/8 px に置き、4×4 点と同じ二次モーメントを保つ。

Windows x64 の Core i9-14900HX で AVX2 を使用した測定例（MSVC 19.52、Release、`/O2 /fp:precise`、LTCG 無効）。
既定設定で確保済みの Image に 1 スレッドで繰り返し生成し、予熱後の 9 回の計測で 1 枚あたりの中央値を取った。
16 / 32 / 64 / 128 px 四方でそれぞれ約 0.14 / 0.43 / 1.38 / 3.36 ms。ミップ生成と GPU 転送は含まない。
初回は共有する表（約 365 KiB）の準備を含め、128 px で約 3.68 ms だった。

#### 炎と煙の周期と再利用

[画風と渦の調整例](../../app-dev/guides/procedural-image.md#炎の画風と煙の渦を調整する)。
静止画・シート・生成器で同じ位相の絵をそろえるため、[時刻の計算](../../Siv3D/src/Siv3D/ProceduralImage/ProceduralField.hpp)は
出力のコマ数にかかわらず 1 周を 96 等分する。位相を 1 周内に戻してからステップ内の位置を 24 ビットに丸める。
例えば 60 コマ用に移流の刻み幅を変えると、同じ位相でも移動距離や冷却の積み重ねが変わる。
中間時刻では前後の基準コマを循環参照する。取得順に依存する状態や共有のキャッシュは持たない。

[炎](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageFlame.cpp)では燃料と熱を上へ運び、燃料の消費量に応じて発熱させる。
256 行の格子で 1 ステップに (0.5～2.75) × 256 / 96 行進むので、双線形補間の参照先は必ず下の行に収まる。
この条件から下の行から順に周期全体を解ける。高さ方向の履歴は 16 行で足りる。
単発で必要なのは指定時刻を挟む 4 面で、画面上端に近いほど計算を省ける時刻が増える。
中間コマは、炎の先端が二重に見えないよう流れに沿って熱を補間してから着色する。
幅と傾きは出力時に適用し、細い炎も画素を覆う面積で縮小する。

[煙](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageSmoke.cpp)は[丸い粒と渦の分布](../../Siv3D/src/Siv3D/ProceduralImage/SmokeField.hpp)を
着色前の 16 ビットの被覆率で別々に保持する。丸い粒だけなら要求された時刻を直接計算できる。
渦は上昇方向に限定されないため、単発でも先頭の 3 周前から同じ順に計算する。末尾の次は保存済みの先頭に戻る。
両者を混ぜるときは時間補間後の被覆率を光学的厚みに戻し、大きな形と局所的な濃淡を分けて混ぜる。
中心の渦を輪郭より先に強めると、丸い形を保ったまま内部に動きを出せる。最後に濃さと配色を適用する。

性能を比べるときは、準備を含む単発、1 周の一括生成、生成器で準備した後の 1 枚を分ける。
基準コマとその中間、丸い煙だけの場合と渦を混ぜる場合も分ける。
既定の形のほかに、幅 1/32 の炎を偶数・奇数サイズで、煙を複数重ねた様子を明暗両背景で確認する。

#### 稲妻の分岐と発光

[Lightning](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageLightning.cpp) は位相 0 の主線で枝の根元と方向を選び、
揺らした主線の同じ節から枝を伸ばす。毎コマ折れ方を評価し直すと、隣の節に枝が飛び移る。
再生順によらず静止画と連番を一致させるため、主線と各枝に独立した乱数列を使う。

白い芯は各標本で最も明るい線分を採用する。周囲の光は線に沿って 2 種類のガウス分布を足す。
標本が代表する線の長さで重み付けし、直線上での積分値が分布の幅によらず一定になるように正規化する。
光の格子間隔を分布の幅に比例させると、解像度や太さを変えても同じ 1 次元の重み表を縦横に使える。
広い分布ほど線上の標本を離し、芯の 2×2 標本ごとに光を 1 回読み取る。
細い芯を保つため、小さなセルほど画素内の標本数を増やす。短辺 44 px 未満では低い被覆率を少し持ち上げるため、
縮小画像との差を調べるときはアルファ総量の違いと枝先のちらつきを分けて確認する。

#### きらめきと光の輪

[Sparkle](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageLight.cpp) は主光条と副光条をそれぞれ最も近い軸からの距離で評価する。
光条を増やしても中心が白く広がらないよう、芯の周囲では光条の強さの二乗に応じて白を混ぜる。
主光条は中心からの距離 `r` に対して `1 − r⁴` で減衰させ、先端まで色を残す。

光条の半幅を `w` から `W` に広げたとき、軸からの距離 `d` に対する強さを `wW / (W² + d²)` とすると、
半幅を一定とみなした横断面の積分値は `πw` のままになる。細い光条を回すときは、明るさの総和の変動と先端の途切れを別々に確認する。
滑らかな部分では、画素を各軸 `q` 等分した標本と同じ二次モーメントを持つように、各軸の中心から
`±√((1 − 1/q²) / 12)` px に置いた 2×2 点でアルファ乗算済みの色を平均する。
芯や細い光条の近くでは各軸最大 64 点まで増やすため、細い光条が密集するほど生成時間が延びる。

SoftRing はぼかした外円から内円を引いて輪を作る。輪の太さは直径を上限とし、ぼかし幅にも同じ太さを使う。
内円の半径がぼかし幅より小さくなったらその比率で引く量を減らすと、内円が消えるときに中央に穴が残らない。

#### 小さな粒の被覆率

[Feather・Leaf・Petal](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageShapes.cpp) は、幅が狭いと輪郭全体が
隣り合う標本列の間に収まる。縦に 16 分割した各走査線で横方向の区間長を積分すると、最小幅を設けずに
細い葉や羽軸を残せる。輪郭の揺らぎで生じる交差は偶奇規則で塗り、飛沫の重なりも不透明に保つ Ink とは区別する。

Feather の切れ込みは羽弁の外縁から羽軸へ向かうほど根元側に曲げる。同じ深さで外縁の順序を保つことで
隣り合う羽枝の交差を防ぐ。縮小して細い裂け目が見えなくなっても羽根と読めるように、
深い裂け目には広い間隔を割り当て、羽軸に沿う隙間を白マスクに残す。

細い光跡や砂粒は画素の中心だけを検査すると、幅が 1 px を下回ったときに消えたり明るさが跳ねたりする。
[Streak](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageLight.cpp) は横方向、
[Dust](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageShapes.cpp) は縦横の画素幅にわたって濃度を積分する。
[Wisp](../../Siv3D/src/Siv3D/ProceduralImage/SivProceduralImageFields.cpp) は傾きと画素幅に応じて筋を広げた分だけ濃度を下げる。

同じ M2 で基本素材を確保済みの 64 px / 160 px のビューに生成したときの参考値（µs）。
Release で各素材を 1 回予熱し、24 回の平均を 7 組測った中央値。Wisp は位相を 1 周、ほかは既定の設定を使用した。

| 素材 | 64 px | 160 px |
|---|---:|---:|
| SoftDot | 6.9 | 35 |
| Streak | 13 | 46 |
| Blob | 57 | 173 |
| Dust | 8.1 | 24 |
| Wisp | 125 | 387 |

### アルファと色空間

- 通常の画像ファイルは既定でアルファ乗算して読み込む。[DDS](#dds-の保存と読み込み) では乗算しない。
  各種の白いマスクはアルファ乗算済み（PMA）。`Image` は状態を記録しない。
  生成関数・色指定・`fill`・`overwrite`・`Texture{ image }` は値をそのまま使う。
  PMA の RGB は A 以下で、透明は黒。半透明の背景は `Image{ size, color.premultiplied() }` で作る。
  `ShapeMask` は透明黒に白を上書きして全成分に被覆率を入れる。もう一度乗算すると縁が暗くなる。
- [図形の paint 系](../geometry2d/image-writing.md) と [ImageDraw](../../Siv3D/include/Siv3D/ImageDraw.hpp) は
  既定で未乗算の描画色を PMA の画像に合成する。
  透明な黒から描いた画像は `WarpAffine`、`ImageProcessing::SourceOver`、`Texture` にそのまま渡せる。
  旧仕様に合わせて描画後に入れていた `premultiplyAlpha()` は外す。
- [ImagePixel の Source Over](../geometry2d/image-writing.md#pixel-compositing) に渡す `src` は常に未乗算の描画色。
  `SourceOverPremultipliedDst` は描画先と結果が PMA。画像同士を合成する
  `ImageProcessing::SourceOver` では前景と背景の両方を既定で PMA として扱う。
- 未乗算のまま描くには、[ImagePaintTarget](../../Siv3D/include/Siv3D/ImagePaintTarget.hpp)
  を使い、`shape.paint({ image, IsAlphaPremultiplied::No }, ink)` とする。
  `ImageDraw` を直接呼ぶ場合は `ImageDraw::Fill(image, circle, ink, ImagePixel::BlendMode::SourceOverStraightDst)` のように合成方式を明示する。
  `ImageProcessing` の変形や合成には `IsAlphaPremultiplied::No` を指定し、前景と背景を未乗算に揃える。
  標準の 2D 描画用のテクスチャにする場合は最後に一度だけ `premultiplyAlpha()` を呼ぶ。
- 参照チャンネルは格納値。例えば半透明の乗算済み赤から Red を読むと、すでに被覆率が掛かっている。
  `WhiteMask` の既定は Alpha、`Colorize` は Grayscale。Colorize のアルファは配色で指定する。
  `Tint` に渡す色と [ColorGradient](../../Siv3D/include/Siv3D/ColorGradient.hpp) の補間値は straight。
  透明に向かう過程で色相を保つには透明側の stop にも同じ RGB を入れる。
- PMA と sRGB 符号化は別の操作。格納値の空間で混ぜるので、線形光で処理したい場合は
  straight の RGB を線形化してから乗算・加工する。sRGB テクスチャ向けには最後に
  線形 PMA の RGB を符号化し、A はそのまま渡す。符号化後の値を PMA の処理へ戻さない。
  [Texture の図形コンストラクタ](../../Siv3D/src/Siv3D/Texture/SivTexture.cpp) も同じ順序を使う。
- 配色の共有には任意の位置に色を指定する ColorGradient を使う。名前付きの標準配色は Colormap、
  粒子の寿命に沿う少数キーは ParticleCurve、秒単位の時間と区間ごとのイージングは KeyframeTrack に任せる。

[OKLab](../../Siv3D/include/Siv3D/OKLab.hpp) の補間は未乗算の色とアルファを独立に扱う。
両端が sRGB の色でも途中で色域を外れることがある。例えば純緑から純青への中点は線形 R が約 −0.082 になる。
変換を繰り返すと色域外の成分が失われるため、[色のアニメーション](../../app-dev/guides/time.md#同じ時刻で複数の動きを合わせる)では
表示する時点まで OKLab のまま保持する。
[図形のグラデーション](../renderer2d/patterns.md#multi-stop-gradients)で `ColorInterpolation::OKLab` を指定すると、
透明な色がにじまないようにアルファで重み付けしてから補間し、表示時に sRGB の各成分を制限する。
明度や色相を優先する[配色の編集案](proposals/oklab.md)は未採用。

### 静止画の読み書きと移行

`Image{ path }` で読み込んだ画像や透明黒から `paint()` で描いた画像は、そのまま
`image.save(path)`、`image.encodePNG()`、`Clipboard::SetImage(image)` に渡せる。
PNG・WebP・TIFF・TGA・GIF のエンコーダは既定で PMA を未乗算に戻す。
従来の保存前の `unpremultiplyAlpha()` は外す。すでに未乗算なら、保存時も明示する。

| 用途 | 入力 | 出力 |
|---|---|---|
| 描画用の画像を再編集 | `Image image{ path };` | `image.save(U"out.png")` |
| 透明画素の RGB も含めて変換 | `Image image{ path, PremultiplyAlpha::No };` | `image.save(U"out.png", IsAlphaPremultiplied::No)` |
| アトラスの一部だけを保存 | `const auto cell = atlas(rect);` | `PNGEncoder{}.save(cell, path)` |

8 ビットの PMA に変換すると、元の未乗算 RGB は復元できないことがある。特にアルファ 0 の RGB は失われる。
BMP・JPEG・PPM は入力の RGB を使ってアルファを破棄するため、黒以外の背景を付けるなら先に合成する。
TGA は先頭に固有の識別子がないので、拡張子がない Reader には `ImageFormat::TGA` を指定する。

独自の [IImageEncoder](../../Siv3D/include/Siv3D/IImageEncoder.hpp)
では入力を `ImageView` に変更し、末尾に `IsAlphaPremultiplied` を受け取る。行間隔は幅から算出せず
`row(y)` または `bytesPerRow()` を使う。
標準エンコーダは静止画を[保存先に直接書き込む](../../app-dev/README.md#ファイルを保存するとき)。
書き込みに失敗すると、ファイルにも借用した `IWriter&` にも出力の一部が残り得る。

画像 API の移行では、エンジンと呼び出し側を同じヘッダで再ビルドする。
特に `ImagePaintTarget` は値渡しで使う型のレイアウトが変わるため、古いオブジェクトファイルが残っていると
リンクに成功しても正しく描画できないことがある。

- [ImagePaintTarget](../../Siv3D/include/Siv3D/ImagePaintTarget.hpp) から描き込み先を取り出すには `image()` を `view()` に変更する。画像全体を指定しても `MutableImageView` を保持するため、元画像のサイズ変更などでビューが無効になったら描き込み先を作り直す。
- [TextIcon](../renderer2d/text-icons.md) の作成・差し替えに渡していた `PremultiplyAlpha::Yes` は `IsAlphaPremultiplied::No` に、`PremultiplyAlpha::No` は既定値の `IsAlphaPremultiplied::Yes` に置き換える。
- [PDFRenderOptions](../../Siv3D/include/Siv3D/PDFRenderOptions.hpp) で透明な背景に描いた結果も既定は PMA。未乗算で受け取る場合は `premultiplyAlpha = PremultiplyAlpha::No` にする。
- [SVG::render()](../../Siv3D/include/Siv3D/SVG.hpp) に幅と高さを指定すると、縦横比を保って枠に収める。指定した寸法に引き伸ばす場合は、描画後に `ImageProcessing::Resize()` で大きさを合わせる。

### 座標・境界と再利用

`ImageProcessing::Generate0_1` が正規化するのは入力座標で、ビュー内の画素中心
`((x + 0.5) / w, (y + 0.5) / h)` を渡す。画像にも既存の `Grid<float>` にも直接書ける。
グリッドに格納する濃度には範囲制限がなく、8 ビットへ丸める前に配色を試せる。

等間隔の高さマップには [PerlinNoise](../../Siv3D/include/Siv3D/PerlinNoise.hpp) のバッチ版を使う。
`batchOctaveMean0_1` は振幅を重みとして平均し、変換関数に [0, 1] の値を渡す。
次の例は各軸 8 単位の範囲を画素中心で評価する。高さから傾斜や陰影を求めるときは
浮動小数点のまま使うと、8 ビット化による段差を避けられる。

```cpp
const PerlinNoiseF noise{ 42 };
Grid<float> heights{ Size{ 512, 512 } };
constexpr float step = (8.0f / 512);
noise.batchOctaveMean0_1(heights.begin(), heights.size(),
	step / 2, step / 2, step, step, { 4 }, [](float n) { return n; });
```

[地形と水面の作例](../../Test/Manual/PerlinNoise.md) では `batchOctaveMean0_1WithGradient` などで
高さと勾配を一緒に求め、画像の端まで同じ式で陰影を付ける。画像の右と下を X, Y、手前を Z とし、
高さ 1 を H 画素とすると、法線は `(-H * xStep * gradient.x, -H * yStep * gradient.y, 1)` を正規化したベクトルになる。
3 次元の断面を `z = speed * time` で動かすと、固定した画素での毎秒の変化率は `speed * gradient.z`。
既にある高さの格子に合わせた傾斜で十分なら、隣接する高さの差分を使うと再評価を省ける。

[煙の作例](../../Test/Manual/ImageProcessing.md) のようにノイズで画素ごとに入力座標をずらすときは、
`Generate0_1` の中で変形後の座標を単点の関数に渡す。
時間方向の周期は作例のように円上を移動するオフセットで作り、最終コマには先頭を重ねない。
`ImageBorder::Repeat` は生成済み画素を繰り返す指定であり、元のノイズの継ぎ目を消す処理は行わない。

`GetPixel` は整数の添字、`SamplePixel` と逆写像の入力は左上画素の中心が (0.5, 0.5)。
画素のない場所は既定で透明な黒。ぼかしで画面端を暗くしたくない場合は
[ImageBorder](../../Siv3D/include/Siv3D/ImageBorder.hpp) の Clamp や Mirror を選ぶ。
ROI の周辺を参照したいときは必要な余白を含めて切り出してから処理する。

[共通処理](../../Siv3D/src/Siv3D/ImageProcessing/ImageProcessingCommon.hpp) は列の違いも含めて
重複を調べる。同じシートの別セルを誤って退避しない。単一入力の点処理と合成は走査方向で重複に対応する。
二入力のマスクでは両方の入力が逆向きの走査を必要とするときだけマスクを退避する。
近傍処理や変形では、書き込みで未使用の入力が壊れるときに退避する。
ガウスぼかしは横・縦の分離処理で中間の丸めを避け、最後に RGBA8 に戻す。
`BlurWorkspace` は係数と中間画像を保持するので、同寸の連番では出力先とともに使い回す。
大きな素材の全体に使うと中間画像だけで 16 バイト/画素を要する。

### スプライトシートの縮小と余白

[SpriteSheetLayout](../../Siv3D/include/Siv3D/SpriteSheetLayout.hpp) の `region(i)` に書き込み、
[SpriteSheet](../../Siv3D/include/Siv3D/SpriteSheet.hpp) で[静止画や連番を描く](../../app-dev/guides/time.md#スプライトシートの連番再生)。
セル内の透明域は描画サイズに含む。炎や足踏みのように輪郭が動く連番も固定のキャンバスを使い、基準点を全コマでそろえる。
個別に切り詰める場合は `AlphaBounds` の位置を保存し、局所原点を `旧原点 - bounds.pos` とする。
異寸の詰め合わせには RectanglePack が使える。

外側の `padding` は描画サイズに含めず、各コマの四辺に取る。線形補間は矩形の外側にも届き、Clamp はシート外周にだけ効く。
透明素材の余白には透明な黒を入れる。端まで不透明なタイルでは透明な余白が継ぎ目になるため、拡大時は端の画素を延長するなど別の扱いが必要。
`SpriteSheet{ atlas, layout }` に [PMA](#アルファと色空間) の Image を渡すと、
`Texture{ atlas, ImageProcessing::GenerateMipmaps(atlas, layout) }` と同じく、各コマと余白の寸法を整数で半減できる段まで独立に生成する。
生成できない場合は元画像だけを使う。既存の Texture を渡すとそのミップ列を使うため、全体の自動ミップで混ざった隣の色は残る。

- 160 px の原画を等倍から 10 px 付近まで描くなら余白 16 px で 80、40、20、10 px の段ができる。
  余白 4 px なら 40 px まで。最後の段からさらに縮めると、白縁や細い線が移動や回転で明滅しやすい。
- [共通作例](../../Test/Manual/ImageProcessing.md) の 8～64 px 用には
  `SpriteSheetLayout small{ { 64, 64 }, 4, 4, 8 };` として、
  `SpriteSheet sprites{ ImageProcessing::ResizeSpriteSheet(atlas, layout, small), small };` を初期化時に一度作る。
  各セルを原画から直接縮め、32、16、8 px の段を作れる。縦横比は元とそろえる。
  常に小さく描くなら原寸版の GPU 転送は不要。大きくも描くときは 2 枚分のメモリとテクスチャ切り替えが増える。
- ドット絵の整数倍表示は `TextureDesc::NoMipmap` と `SamplerState::ClampNearest` を使い、画素の境界を合わせる。
  Nearest はミップの選択も最近傍になる。非整数位置での移動や回転、縮小には既定の ClampLinear を使う。

#### 小サイズの実描画を比較する

[素材の作例](../../Test/Manual/ImageProcessing.md) の星・煙・発光・衝撃波・炎の先頭を、
単一サンプルの RGBA8 描画先に黒背景で個別に描く。角度を 0 または 0.37 rad に固定し、
縦横を 1/8 px 刻みで 8×8 通りずらす。読み戻した各画像の RGB 総和について
`(最大 − 最小) / 平均` を求め、素材と角度の組み合わせの最大値を比較した。
Apple M2 / Metal での例。細部の消失はこの値だけでは判別できないため、明暗背景の等倍表示も確認する。

| コマ幅 / 余白 (px) | 8 px | 12 px | 16 px | 24 px | 32 px | 64 px | 4×4 枚の RGBA8 容量 | 配置 + ミップ生成 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 160 / 4 | 61.9% | 26.9% | 14.0% | 5.1% | 2.3% | 1.0% | 2,370,816 B | 0.09 + 0.95 ms |
| 160 / 16 | 13.5% | 5.4% | 2.8% | 2.5% | 1.4% | 1.0% | 3,142,656 B | 0.12 + 1.12 ms |
| 128 / 16 | 5.0% | 3.8% | 1.2% | 2.4% | 0.4% | 0.3% | 2,182,400 B | 1.10 + 0.70 ms |
| 64 / 8 | 5.1% | 3.9% | 1.2% | 2.5% | 0.4% | 0.3% | 544,000 B | 0.68 + 0.21 ms |
| 32 / 4 | 5.2% | 3.9% | 1.2% | 2.6% | 0.4% | 0.2% | 134,400 B | 0.51 + 0.06 ms |

容量は全段の画素分。時間は Release で 160 px の各コマをコピーまたは Resize する処理と、
独立ミップを生成する処理の各 11 回の中央値。素材生成と GPU 転送を除く。
32 / 4 は 64 px 表示で煙や炎の細部がぼけた。逆に無回転の炎を 8 px に縮めると、
160 / 4、160 / 16、64 / 8 の順に 12.6%、13.5%、2.2% で、余白を広げるだけでは改善しなかった。

160 / 4 を Nearest にすると 8 px での最大の振れは 84.8%。
160 / 4 の透明なコマをマゼンタで囲むと、シート全体の自動ミップでは 8、12、16 px で赤が最大 67、38、17 / 255 混入し、
独立ミップではいずれも 0 だった。[GPU 回帰テスト](../../Test/Test_SpriteSheetRendering.cpp)では描画先を読み戻して確認する。

### v0.6 からの移行

比較対象は v0.6.16 の [Image](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/Image.hpp)、
[ImageROI](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/ImageROI/SivImageROI.cpp)、
[ImageProcessing](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/ImageProcessing/SivImageProcessing.cpp)。
旧メンバと ROI ごとの別実装を、入力と出力を選べる同じ関数にまとめた。

| 旧版での用途 | 現行の選択と差異 |
|---|---|
| 寸法、行、作成 | stride → bytesPerRow、num_pixels → pixelCount、inBounds → indexInBounds、resizeRows → resizeHeight、RGBAtoBGRA → bgraToRGBA。生成はコンストラクタまたは既存領域への Generate。resize は格納寸法の変更。 |
| ROI、コピー、重ね合わせ | ROI は `image(rect)`。コピーは overwrite / copyTo。旧 paint の背景アルファ保持や stamp の最大値合成は継承せず SourceOver でアルファも更新する。At 版に相当する配置は左上座標を計算して渡す。 |
| ぼかしと閾値 | 親の画素が混ざり得た旧 OpenCV の部分行列から、独立したビューへ変更。Gaussian の指定は半径。膨張・収縮はアルファのマスクを返す。Threshold は閾値を超えると白、輪郭と距離場の前景判定は閾値以上。FloodFill は格納 RGBA の許容差で選んだ領域を置換する。 |
| 変形、切り出し | 旧 samplePixel の整数中心から半画素ずらす。warp は出力寸法を明示し、平行移動を保つ。正方形の切り出しは Clipped に正方形の Rect を渡す。PMA の Resize は補間後に RGB を A 以下に収める。独立した 4 成分のデータは ResizeChannels を使う。 |
| マスクと輪郭 | applyAlphaFromRChannel → ReplaceAlpha と Red。旧 grayscaleToPolygons の R 判定には Red、本来の濃淡には Grayscale を選ぶ。FindContours は全輪郭を維持する。必要な場合にだけ有効なリングを Geometry2D::ComposePolygons で多角形化する。 |
| 生成と出力 | GenerateMips → GenerateMipmaps。標準的な保存は Image::save、エンコードは ImageEncoder や個別コーデックを使う。旧 forEach は range-for、asArray は行や span に置き換える。 |
| 画素をランダムに散らす | 旧 `spread` の効果は、`Generate` の中で座標を乱数でずらし、別画像を `GetPixel` と `ImageBorder::Mirror` で参照して作れる。小数座標を補間する場合は `SamplePixel` を使う。 |

[未移植の画像処理と検討事項](../../TODO.md#v06-から未移植の画像処理)は旧 API 名で参照できる。
[Spread と Displace の設計案](proposals/spread.md)は未採用。これらの処理のために OpenCV は追加していない。

## 共通基盤と性能

[ImageRegion.hpp](../../Siv3D/src/Siv3D/Image/ImageRegion.hpp) が clipping、fill、
矩形コピーを共有し、[SivImageView.cpp](../../Siv3D/src/Siv3D/Image/SivImageView.cpp)
が view と所有結果を接続する。処理は RGBA の格納値をそのまま扱い、alpha 表現を変換しない。

- 全体の fill は `std::fill_n` の一回の連続処理。strided view は行ごとに同じ処理を使う。
- 別画像への既存 overwrite は overlap 検査を経ずに `memcpy` を使う。
  入出力がどちらも連続する矩形なら、一回の `memcpy` にまとめる。
- view のコピーは overlap を呼び出しごとに判定し、重なるときだけ方向付きの
  `memmove` を使う。view を Image 由来に限定しているため、同じ storage では stride が一致する。
- fill / overwrite は一時画像を確保しない。`cloned()` は `copyTo()` に委譲する。
  `MutableImageView` の `premultiplyAlpha()`、`unpremultiplyAlpha()`、`bgraToRGBA()` は
  整列を要求しない処理を共有する。元画像を残す場合は `cloned()` した画像を変換する。
- [直角回転](../../Siv3D/src/Siv3D/ImageProcessing/SivImageTransform.cpp)は、正方形の同一領域なら
  元画像の退避が不要。先頭が一致しても幅と高さが異なるビューは部分重複として扱う。
  SSE と NEON の 4×4 画素の転置は行頭の整列を仮定せず、端数をビュー内で処理する。
  その場回転では 4 領域が同時にキャッシュを使う。走査幅を変えるときは行間隔が 2 の累乗の場合も測る。
- [アルファの膨張・収縮と外縁](../../Siv3D/src/Siv3D/ImageProcessing/SivImageAlphaFilter.cpp)は
  半径 1～4 なら数行分のアルファだけを保持する。外縁の差を取るまで中央の行も元の値を保つ。
  大きな半径では窓が共有する区間の極値を再利用し、半径によらず画素数に比例する時間で処理する。
  中間領域は 1 バイト/画素と 1 行分で、縦方向も行単位で連続アクセスする。
- `AdaptiveThreshold` は出力先に未乗算の濃度と局所平均への寄与を保持する。完全透明の画素は
  平均に含めないが、非乗算色では中心画素の判定に透明部分の RGB も使う。入出力が重なっても
  画像全体の退避は不要で、追加の作業領域は幅に比例する。
- [ResizeSpriteSheet](../../Siv3D/src/Siv3D/ImageProcessing/SivImageProcessing.cpp) はセル間で
  補間係数と作業領域を共有する。乗算済み RGB の補正用コールバックは出力ビューを参照するため、
  参照先の寿命をシート全体の処理が終わるまで保ち、各セルで書き込み先を更新する。
- `unpremultiplyAlpha()` と [色処理](../../Siv3D/src/Siv3D/ImageProcessing/SivImageColor.cpp)は
  [逆数表](../../Siv3D/src/Siv3D/Image/ImageAlpha.hpp)を共有する。アルファが 0 の項は 0、
  それ以外は `255 / A` を小数部 16 ビットに切り上げ、ちょうど 0.5 の端数も四捨五入する。
  [ReplaceAlpha](../../Siv3D/src/Siv3D/ImageProcessing/SivImageMask.cpp) は元の色成分に
  新旧アルファの比を掛けて一度だけ丸める。途中で 8 ビットの非乗算色を経由すると値が変わる。

## 検証と測定

[Test_ImageView.cpp](../../Test/Test_ImageView.cpp) が借用・constness、clipping、異なる stride、
領域外の画素不変、重複コピー、出力再利用を確認する。
[Image の isolated checks](../development/README.md#isolated-image-checks-on-macos) は
view も ASan / UBSan の対象にし、確保回数とコピー先の確保失敗時の保持を検証する。

macOS ではリポジトリルートから、Xcode の build を sandbox 外で実行する。

```sh
./macOS/run-tests.sh '--test-case=~[benchmark]Image.*,~[benchmark]ImageView.*'
./macOS/run-tests.sh '--test-case=~[benchmark]Image*,ShapeMask.*,TextureShape2D.*,AlphaSampler2D.*,~[benchmark]SpriteSheet*'
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=ImageView.benchmark.copy_fill,ImageColor.benchmark.views,ImageFilter.benchmark.blur'
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=ImageTransform.benchmark.rotate90,ImageFilter.benchmark.alpha_extrema,ImageColor.benchmark.alpha,SpriteSheetLayout.benchmark.resize'
./macOS/run-tests.sh
```

Windows で直角回転、アルファ処理とシートの拡縮を測る場合は次のコマンドを使う。

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=ImageTransform.benchmark.rotate90,ImageFilter.benchmark.alpha_extrema,ImageColor.benchmark.alpha,SpriteSheetLayout.benchmark.resize'
```

[直角回転](../../Test/Test_ImageTransform.cpp) は両方向で出力の新規確保と再利用、同一領域への書き戻しを分ける。
非整列 ROI は各辺を 3 画素短くし、端数も含める。アルファの極値は固定半径と広い窓、
色処理は不透明とアルファが変化する画像を同じ条件で比較する。出力先指定版は出力画像の確保を除き、
関数内部の作業領域の確保を含める。[シートの拡縮](../../Test/Test_SpriteSheetLayout.cpp) は
総画素数をそろえ、セル数による準備コストの差をシート 1 枚あたりの時間で見る。

macOS の Release は色処理・マスク・アルファフィルターにだけ画像処理用の `-O3` を指定する。
Apple M2 ではこの設定で短い窓の極値計算が行方向にベクトル化された一方、
同じ設定を[ぼかし](../../Siv3D/src/Siv3D/ImageProcessing/SivImageFilter.cpp)に適用すると
Gaussian と Box がともに遅くなった。設定を見直すときは両方のベンチマークを実行する。

[画像処理のベンチマーク](../../Test/Test_ImageFilter.cpp) は Gaussian の都度確保と再利用、Box の再利用を比較する。
[色処理](../../Test/Test_ImageColor.cpp) も同じ方法で測れる。
view の opt-in benchmark は以前の全体 fill / 行コピーを比較用に残し、小画像・中画像・大画像と
非整列 ROI で呼び出し全体を測る。画像の確保は計測外。出力はテストの標準出力で、
保存する場合は `/tmp/siv8-image-view-benchmark.log` などを明示してリダイレクトする。
ハードウェア依存の時間を correctness の合否条件にしない。
Windows の実行・最適化設定は [開発ガイド](../development/README.md#build-and-test) に従う。

### 減色とアニメーション画像の検証

共通処理を変更したら、[ホストのテストランナー](../development/README.md#build-and-test) に
`'--test-case=WebP.*,AnimatedWebP*,*PNG*,*GIF*,ImageQuantization.*,*AnimatedImage*'` を渡す。
`AnimatedWebP.*` は出力だけを選ぶ。`AnimatedWebP*` なら [読み込み](../../Test/Test_AnimatedWebPDecoder.cpp) も含む。

- **減色の比較**では、同じ入力画素、実際に使える色数、ディザの有無、透明画素の扱いを揃える。
  写真、グラデーション、色数の少ない素材で比較し、RGB の誤差にはチャンネルの重みを明記する。
  パレット生成と色の割り当てにかかる時間は圧縮・ファイル入出力と分けて測る。
- **時間方向の安定性**は、隣り合うコマで元の色が変わらない位置に絞り、減色後に色が変わった画素を数える。
  共通パレットでディザ方式を比べてから、コマ別のパレットでも試すと原因を切り分けられる。
- **差分圧縮**は固定背景の局所変化、全面スクロール、透明なスプライトで容量と処理時間を比べる。
  ループ先頭を含む合成結果、各コマの表示時間と総再生回数を独立したデコーダーでも確認する。
  読み込み側には、出力側が生成しない合成・破棄の組み合わせを含む外部の画像も使う。
- **逐次読み込み**は、同じ寸法で枚数を増やし、出力先を再利用したときの使用中メモリと
  先頭フレームを返すまでの入力バイト数を調べる。一括読み込みとの上限の違いは
  [デコード設定](../../Siv3D/include/Siv3D/AnimatedImageDecodeOptions.hpp) を参照。

## QR コードの生成

[QR.hpp](../../Siv3D/include/Siv3D/QR.hpp) の `QR::MakeImage(U"https://siv3d.jp/")`
はセル配列の確保を省いて画像を作る。同じ内容を毎フレーム表示するなら、最初に作った
`Texture` を描く。複数のサイズや SVG が必要なら `QR::EncodeText` の結果を共有する。
符号化には [Nayuki の C 版](../development/third-party.md#qr-code-generator-library) を使う。

[v0.6.16](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/QR/SivQR.cpp) からの移行時は次の点に注意する。

- `EncodeNumber` と `EncodeAlnum` は `EncodeText` に統合した。入力を特定の文字種に制限する場合は呼び出し側で検査する。
  誤り訂正と最小バージョンは `{ .errorCorrection = QRErrorCorrection::Medium, .minVersion = 3 }` のように指定する。
- 非 ASCII のテキストに UTF-8 の ECI 26 を付けるため、以前と同じ内容でも必要なバージョンが上がる場合がある。
  Shift_JIS への変換や漢字モードは使わない。ECI を付けずにバイト列をそのまま渡す場合は
  `QR::EncodeBinary(blob)` または `QR::EncodeBinary(std::as_bytes(std::span{ bytes }))` を使う。
- 画像の既定のセルサイズは 16 から 8 ピクセルに変更した。従来と同じ倍率には `QR::MakeImage(qr, 16)` を使う。
  読み取り用の[周囲の余白](https://www.qrcode.com/en/howto/code.html)は引き続き 4 セル分。

## PPM 画像の読み込みと保存

標準の [PPMDecoder](../../Siv3D/include/Siv3D/ImageFormat/PPMDecoder.hpp) と
[PPMEncoder](../../Siv3D/include/Siv3D/ImageFormat/PPMEncoder.hpp) は
`ImageFormat::PPM` で [Netpbm の 3 形式](https://netpbm.sourceforge.net/doc/pnm.html) を扱う。
`Image{ U"input.ppm" }` で先頭の画像を読み、`image.save(U"output.ppm")` は v0.6 と同じ P3 で保存する。
`ImageEncoder::Encode(image, ImageFormat::PPM)` も P3。バイナリで保存するには
`PPMEncoder{}.save(image, U"output.ppm", PPMType::P6)` のように
[PPMType](../../Siv3D/include/Siv3D/PPMType.hpp) を明示する。指定した形式が拡張子に優先する。

| `Image::save` の拡張子 | 既定のテキスト形式 | バイナリ形式 | 保存する値 |
| --- | --- | --- | --- |
| `.ppm`、`.pnm` | P3 | P6 | RGB 各 8 ビット |
| `.pgm` | P2 | P5 | `Color::grayscale8()` |
| `.pbm` | P1 | P4 | `grayscale8() < 128` なら黒、それ以外は白 |

- 保存時は格納済みの RGB を使い、α を破棄する。読み込み時は α が 255 になる。
  [PBM](https://netpbm.sourceforge.net/doc/pbm.html) は 1 が黒、0 が白。v0.6 の P1・P4 は読み書きともに逆だった。
  旧版が保存した PBM は識別できないため、該当する素材は白黒を反転して移行する。
- PGM と PPM の最大値は 1～65535。`Image` では各成分を 0～255 に丸めて正規化する。
  16 ビット PGM（P2・P5、最大値 256 以上）には `ImageDecoder::DecodeGray16` が使える。
  値を 0～65535 に正規化し、`PPMEncoder` で `Grid<uint16>` を保存すると最大値 65535 の P5 になる。
- P4～P6 のヘッダ末尾で消費する空白は 1 文字だけ。CR に続く LF や、空白に続く `#` も画素として扱う。
  16 バイトに満たない画像（例として 14 バイトの 1×1 P6）も、先頭の形式と区切りから自動判定する。

### テキストの処理と測定

P3 の出力では 0～255 の十進表記と区切りを表から引き、画素単位で 70 文字以内に折り返す。
出力用バッファは 32 KiB。Blob は 1 画素最大 12 バイトとヘッダの合計を予約する。
読み込みは 16 KiB 単位で、1～3 桁と空白 1 文字の組をまとめて処理する。
コメント、先頭のゼロが多い数、バッファをまたぐ数にも対応する。
ファイル保存と Writer 出力は画像全体をテキストに展開せず、同じバッファを再利用する。

[Test_PPM.cpp](../../Test/Test_PPM.cpp) の性能テストは、同じ疑似乱数列から生成した 64×64、
1920×1080、3840×2160 の画像で P3 と P6 を往復し、メモリとファイルの読み書きを分けて
各 5 回の中央値、出力サイズ、Blob の容量を表示する。macOS では次のコマンドで測定できる。

```sh
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=PPM.benchmark.rgb'
```

Xcode の Release では両コーデックの実装ファイルに `-O3` を指定している。
Apple M2 で 1920×1080 の P3 をメモリから読み込む時間は、`-Os` の約 31.5 ms から約 22 ms に短縮した。
同じ画像を Blob に書き出す時間は約 3.1 ms、出力は 22,210,132 バイト。P6 は約 0.30 ms、6,220,817 バイトだった。
この P3 をコーデックに直接渡した場合、要求量を毎回処理する Reader の `read` は 1,356 回、
Writer の `write` はヘッダ込みで 680 回。画素の成分ごとに I/O を呼び出さずに済む。
ファイル保存時間はストレージとキャッシュの影響が大きいため、変換処理の比較にはメモリの結果を使う。

## TIFF 画像の読み込みと保存

[TIFFDecoder](../../Siv3D/include/Siv3D/ImageFormat/TIFFDecoder.hpp) は TIFF・BigTIFF の先頭ページを読み込む。
複数ページをアニメーションとして扱わない。画像情報のサイズと画素の並びはどちらも Orientation 適用後のもの。
非圧縮、LZW、Deflate、PackBits、白黒の CCITT に対応する。
JPEG 圧縮、CMYK、浮動小数点画像は対象外。[libtiff のビルド設定](../development/third-party.md#libtiff)

- 描画には通常の `Image{ U"sprite.tif" }` を使う。未乗算の透明画素の RGB も保持して再保存する場合は
  [PNG と同じ指定](#静止画の読み書きと移行)で読み書きする。
  libtiff の RGBA 変換は未乗算の RGB にもアルファを乗算し、90 度回転を処理しないため、
  [読み込み実装](../../Siv3D/src/Siv3D/ImageFormat/TIFF/TIFFDecoder.cpp) で元のサンプルから変換する。
- 高さマップなどの符号なし 16 ビットグレースケールは `ImageDecoder::DecodeGray16(path)` で
  `Grid<uint16>` に読み、`TIFFEncoder{}.save(grid, path)` で保存する。
  黒が 0、白が 65535 になるよう白黒の向きを揃える。`Image` を経由すると各成分が 8 ビットになる。
- `image.save(U"out.tiff")` は LZW で 1 ページの Classic TIFF を保存する。
  [TIFFEncoder](../../Siv3D/include/Siv3D/ImageFormat/TIFFEncoder.hpp) では
  `TIFFEncoder{}.save(image, path, TIFFCompression::Deflate)` のように圧縮方式を選べる。
  出力は未乗算の RGBA または不透明な RGB。LZW と Deflate では横方向の差分を取る。
  圧縮器が作業中に画素を書き換えるため、元画像を保持するにはストリップ単位のコピーが必要。

Reader の現在位置をオフセットの基準とし、先読みで入出力位置を変えずに各領域を参照する。
ストリップ形式のインターリーブ画像は 1 行ずつ展開する。
タイルと分離平面は全成分を合わせた 1 ブロックの作業領域を 256 MiB までとする。
libtiff 内部の割り当てにもハンドルごとに 1 回 256 MiB、合計 512 MiB の上限を設けている。

[TIFF のテスト](../../Test/Test_TIFF.cpp) は `TIFF.*` で実行できる。

## 減色と共通パレット

[ImageProcessing::QuantizeColors](../../Siv3D/include/Siv3D/ImageQuantization.hpp) は
未乗算 RGB で代表色を選び、元のアルファ値と乗算の有無を保つ。完全透明な画素は集計せず、
色数の上限を超えたときはアルファ値を重みに使う。乗算済み画像では同じ代表色からも
アルファ値によって異なる格納 RGB が生じる。未乗算の入力には `IsAlphaPremultiplied::No` を指定する。

配色を揃えるときは、複数の `ImageView` をまとめて `BuildPalette` に渡す。
全画素が完全透明なら代表色は空になる。パレットを編集して `ApplyPalette` に渡すこともできる。
同じ配色を繰り返し適用するなら [PaletteMapper](../../Siv3D/include/Siv3D/PaletteMapper.hpp)
で探索表と作業領域を再利用する。表は入力に現れた色域から順に構築する。
出力先を指定すれば、同じ画像や重なる部分領域でも中間のインデックス画像を必要としない。

[ディザリング](../../Siv3D/include/Siv3D/ImageDither.hpp) は自動減色では Floyd–Steinberg、
指定パレットではディザなしが既定。同じパレットで同じ座標の同じ色を保ちたい場合は
ディザなし、またはビューの左上を基準にした Ordered を使う。Floyd–Steinberg は
フレーム内の周囲の色が変わると結果も変わり得る。輪郭のほぼ透明な画素が隣の不透明な画素に
与える影響を抑えるため、誤差もアルファ値で重み付けする。誤差は次の画像に持ち越さない。

[共通の減色処理](../../Siv3D/src/Siv3D/ImageProcessing/ColorQuantization.cpp) は、
色数が上限に収まる場合に元の RGB を維持する。多色画像では RGB の二乗誤差が最も減る位置で
分割し、最近傍への再割り当てと重心の補正を行う。入力色が多い場合は集計を各成分 5 ビットの
区画にまとめる。区画の代表色には元の RGB の加重平均を使い、最後の色選択では 8 ビットの
各成分で距離を比較する。

## GIF 静止画の読み込みと保存

`Image{ U"input.gif" }` は [GIFDecoder](../../Siv3D/include/Siv3D/ImageFormat/GIFDecoder.hpp)
と Wuffs で GIF87a・GIF89a を読み込む。アニメーションの場合は先頭の合成済みフレームを返す。
全フレームが必要なら [DecodeAnimatedImage](../../Siv3D/include/Siv3D/AnimatedImageDecoder.hpp)、
逐次読み込みには [AnimatedImageReader](../../Siv3D/include/Siv3D/AnimatedImageReader.hpp) を使う。

- `image.save(U"output.gif")` と `ImageEncoder::Encode(image, ImageFormat::GIF)` は
  静止画を出力する。アルファ値 0～127 を透明、128～255 を不透明にする。
  未乗算の入力には末尾に `IsAlphaPremultiplied::No` を渡す。
- [GIFEncoder](../../Siv3D/include/Siv3D/ImageFormat/GIFEncoder.hpp) では
  `GIFEncodeOptions::maxColors` で透明色を含む上限を 2～256 色に指定する。既定は 256 色。
  オプションを使う場合は `GIFEncodeOptions::premultiplied` で入力のアルファ表現を指定する。
  透明画素の RGB は保存されない。上限を超えると既定で Floyd–Steinberg 法を使う。
  例えば `GIFEncoder{}.save(image, path, GIFEncodeOptions{ .maxColors = 16, .dither = ImageDither::None_ })`
  はディザなしで最大 16 色、透明画素があれば不透明部分は最大 15 色になる。

静止画の [GIF 保存](../../Siv3D/src/Siv3D/ImageFormat/GIF/GIFEncoder.cpp) では、PMA 入力のうち
透明色に割り当てない画素に半透明色があるかを先に調べる。該当する画素がなければ、
[共通の減色処理](#減色と共通パレット) で画素ごとに乗算解除の要否を判定する費用を省ける。
指定色数に収まる場合、減色処理は 1 回の走査でインデックスを確定する。
[cgif](../development/third-party.md#cgif) は GIF の構築と LZW 圧縮を担当する。
検証には `--test-case=ImageQuantization.*,*GIF*` で [減色](../../Test/Test_ImageQuantization.cpp)、
[静止画](../../Test/Test_GIF.cpp)、アニメーションの
[読み込み](../../Test/Test_AnimatedImage.cpp) と [出力](../../Test/Test_AnimatedGIF.cpp) を合わせて実行する。

## アニメーション GIF の出力

[AnimatedImage](../../Siv3D/include/Siv3D/AnimatedImage.hpp) がある場合は
`GIFEncoder{}.save(animation, U"output.gif")` で一括保存できる。
`GIFEncoder{}.encode(animation)` は `Blob` を返し、`encode(animation, writer)` は
`IWriter` の現在位置から書き込む。各フレームには同じ寸法の合成済み画像を渡す。

生成しながら保存する場合やスプライトシートの一部を順に使う場合は、
[AnimatedGIFWriter](../../Siv3D/include/Siv3D/AnimatedGIFWriter.hpp) に 1 枚ずつ渡す。
次の例は横に 8 コマ並べた画像から切り出し用の中間画像を作らずに出力する。

```cpp
bool SaveSpriteAnimation(const Image& sheet)
{
    AnimatedGIFWriter gif{ U"sprite.gif", Size{ 64, 64 } };
    if (not gif) { return false; }

    for (int32 i = 0; i < 8; ++i)
    {
        if (not gif.writeFrame(sheet(i * 64, 0, 64, 64), 100ms)) { return false; }
    }

    return gif.close();
}
```

`writeFrame()` から戻れば入力画像を再利用できる。ファイルは `close()` の成功で確定し、
失敗・破棄・`cancel()` では既存ファイルを保持する。借用した `IWriter` には出力途中のデータが残り得る。

- [保存設定](../../Siv3D/include/Siv3D/AnimatedGIFOptions.hpp) の既定は乗算済み入力、256 色、Ordered。
  固定背景のちらつきを抑えるには一括保存の既定の共通パレットを使う。場面ごとに配色が大きく
  変わる場合は `GIFPaletteMode::PerFrame` を選ぶ。逐次出力は既定でフレーム別に減色する。
  `palette` に未乗算 RGB を指定すると、パレットの自動生成より優先して全フレームで配色と探索表を共有する。
- 既定ではアルファ値 128 未満を透明にする。透明な画素を含む場合は、直前の不透明なコマの
  色が残らないよう、全コマで透明色を 1 色確保し、表示後に背景を復元する。
  逐次出力では後続のコマが未定なので、不透明な動画で全色と差分矩形を使うには `alphaThreshold = 0` を指定する。
- 表示時間は累積で 10 ms 単位に丸める。`(30_Hz).period()` なら 30、40、30 ms を繰り返し、
  30 枚で 1 秒になる。`playCount` は初回を含む総再生回数で、0 は無限再生。
  一括保存は `animation.playCount`（1 枚なら 1 回）、逐次出力は既定で無限再生になる。

先頭はループ開始時にも画面全体を描く。以降の矩形はディザの原点と誤差拡散を保つため全面を減色してから決める。
透明色を使わない場合は前のコマとの色の差を囲む。ローカルパレットでは同じ番号が異なる色を指すことがあるので
RGB で比較する。背景復元する場合は前のコマの絵が残らないため、今回の不透明画素をすべて囲む。
変化のない不透明なコマや全透明のコマも 1×1 で記録し、枚数と個別の表示時間を保つ。

[合成結果の検証](#減色とアニメーション画像の検証)には Wuffs に加えて ImageIO や Pillow を使う。
不透明から透明への切り替えを含め、透明画素の RGB は比較から除く。

## APNG の出力

半透明やグラデーションを保つには、同じ寸法の合成済みフレームを
[PNGEncoder](../../Siv3D/include/Siv3D/ImageFormat/PNGEncoder.hpp) に渡す。
`PNGEncoder{}.save(animation, U"loop.png")` は先頭のコマを通常の PNG としても読める
RGBA8 の APNG を作る。`encode(animation)` は `Blob` を返し、`encode(animation, writer)` は
枚数が分かっているのでシークできない出力先にも書き込める。

全コマをメモリに置かない場合は [AnimatedPNGWriter](../../Siv3D/include/Siv3D/AnimatedPNGWriter.hpp) を使う。
たとえば GIF を読みながら変換するときは、画像と表示時間をまとめて渡して同じバッファを再利用できる。
ループ指定のない GIF では、開いた直後の `reader.playCount()` はまだ 0 で、2 枚目を読むと 1 になる。
出力開始前に総再生回数が必要なので、この例では先に `GetAnimatedImageInfo()` でメタデータを走査する。

```cpp
bool ConvertGIFToAPNG(FilePathView src, FilePathView dst)
{
    const auto info = GetAnimatedImageInfo(src);
    if (not info) { return false; }

    AnimatedImageReader reader{ src, { .premultiplyAlpha = PremultiplyAlpha::No } };
    if (not reader) { return false; }

    AnimatedPNGWriter png{ dst, info->imageSize,
        { .premultiplied = IsAlphaPremultiplied::No, .playCount = info->playCount } };
    if (not png) { return false; }

    AnimatedImageFrame frame;
    for (;;)
    {
        const auto status = reader.readFrame(frame);
        if (status == AnimatedImageReadStatus::EndOfStream) { return png.close(); }
        if ((status == AnimatedImageReadStatus::Error) || not png.writeFrame(frame)) { return false; }
    }
}
```

- [保存設定](../../Siv3D/include/Siv3D/AnimatedPNGOptions.hpp) の既定は乗算済み入力と
  [静止 PNG と同じ圧縮設定](#png-の圧縮設定)。未乗算で読み書きすると、完全に透明な画素の RGB まで保てる。
- 逐次出力は `close()` で `acTL` の枚数と CRC を更新し、末尾に戻る。ファイルは成功時に確定する。
  借用する `IWriter` はシークが必要で、途中で失敗した場合も書き込んだデータが残る。
- `writeFrame(image, (60_Hz).period())` は表示時間を 1/60 秒で記録する。分子・分母が 16 ビットに
  収まらない場合は近い分数に丸め、誤差を後続のコマで補う。1 枚だけなら再生回数は 1 回になる。

先頭は全面、以降は未乗算 RGBA の変化を囲む矩形を `SOURCE` で上書きし、表示後は `NONE` で保持する。
透明に戻る画素も上書きするため残像が出ない。変化のないコマも 1×1 で記録する。
矩形探索・時間の補償加算・ファイル確定処理は [GIF と共通](../../Siv3D/src/Siv3D/ImageFormat/AnimatedImageOutput.hpp)。
圧縮には既存の libpng を使い、書き込みコールバックで `IDAT` のデータだけを取り出して
先頭では `IDAT`、以降は連番付きの `fdAT` として出力する。libpng 更新時は `PNG_IO_STATE_SUPPORTED`
と [チャンクの検証と往復テスト](../../Test/Test_AnimatedPNG.cpp) を確認する。

## WebP 静止画の読み込みと保存

[WebPDecoder](../../Siv3D/include/Siv3D/ImageFormat/WebPDecoder.hpp) は VP8・VP8L と、
アルファチャンネルなどを含む VP8X の静止画を読み込む。静止画は
Reader の現在位置から最大 30 バイトの先読みで画像情報を取得できる。画像本体の破損はデコード時に判明することがある。
デコードでは RIFF の宣言範囲だけを読み、RGBA を直接 `Image` に展開する。メタデータは再保存しない。

- ゲーム素材は `image.save(U"sprite.webp")` で可逆保存する。元の未乗算 RGB を残すには
  [PNG と同じ指定](#静止画の読み書きと移行)で読み書きする。
  完全透明な画素の RGB を維持するために [libwebp](../development/third-party.md#libwebp) の
  `exact` を有効にしている。[アルファの扱い](#アルファと色空間) も参照。
- 写真には `WebPEncoder{}.saveLossy(image, path, 90)` を使う。RGB を非可逆圧縮し、
  アルファ値は保持する。品質 100 でも RGB が変わり得る。
  v0.6 の [WebPEncoder](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/ImageFormat/WebP/WebPEncoder.cpp)
  での既定の保存方法に相当する。
- [WebPEncoder](../../Siv3D/include/Siv3D/ImageFormat/WebPEncoder.hpp) の `encode()` と
  `encodeLossy()` は Blob を返す。Writer を渡すと圧縮結果全体の Blob を作らずに書き出せる。
  libwebp のエンコード上限は各辺 16,383 px で、`Image` の上限より 1 px 小さい。

[WebP のテスト](../../Test/Test_WebP.cpp) は `WebP.*` で実行できる。
`WebPBenchmark.photo` は同じ `example/bay.jpg` を一度読み込み、PNG、可逆 WebP、
品質 90 の JPEG と非可逆 WebP の出力サイズとメモリへのエンコード時間（3 回の中央値）を比較する。
形式間で同じ品質値を指定しても知覚上の画質は一致しない。

Apple M2、macOS arm64、Debug の実行例（2560×1440、libwebp は Release ビルド）。
写真では可逆 WebP の圧縮に時間がかかる。連続した書き出しでは処理時間も考慮して方式を選ぶ。

| 出力 | バイト数 | エンコード時間 (ms) |
|---|---:|---:|
| PNG（既定） | 6,591,467 | 265 |
| WebP（可逆） | 3,889,492 | 2,649 |
| JPEG（品質 90） | 1,300,065 | 122 |
| WebP（非可逆、品質 90） | 1,178,532 | 459 |

## アニメーション WebP の読み込み

GIF・APNG と同じ API を使う。各フレームは差分や破棄指定を適用した後のキャンバス全体で、
可逆、非可逆、アルファ付き非可逆が同じファイルに混在していてもよい。

| 用途 | 呼び出し方 | 読み込む範囲 |
|---|---|---|
| サムネイルを作る | `Image{ path }` | 先頭の合成済み画像 |
| 複数フレームか調べる | `ImageDecoder::GetImageInfo(path)` | 最大 2 フレームのヘッダを調べ、2 枚以上なら `isAnimated` が true |
| 枚数や再生時間を調べる | `GetAnimatedImageInfo(path)` | 画素を展開せず全フレームを走査 |
| 短いアニメーションを繰り返し使う | `DecodeAnimatedImage(path)` | 全フレームを保持 |
| 長いアニメーションを順に処理する | `AnimatedImageReader reader{ path }` と `reader.readFrame(frame)` | 1 枚ずつ。渡した画像の領域を再利用 |

[一括読み込み](../../Siv3D/include/Siv3D/AnimatedImageDecoder.hpp) と
[逐次読み込み](../../Siv3D/include/Siv3D/AnimatedImageReader.hpp) は既定でアルファ乗算済みの画像を返す。
変換用に未乗算の RGBA が必要なら `.premultiplyAlpha = PremultiplyAlpha::No` を指定する。
[APNG への変換例](#apng-の出力) の入力にも使える。

- 静止 WebP の一括・逐次読み込みでは `NotAnimated`、情報取得の `GetAnimatedImageInfo()` では `none` になる。
  ANMF が 1 枚のファイルは受け付ける。一括読み込みと情報取得は 1 枚なら再生回数を 1 とし、
  逐次読み込みの `playCount()` は ANIM に記録された総再生回数（0 は無限）を返す。表示時間は 0 ms も保持する。
- [上限設定](../../Siv3D/include/Siv3D/AnimatedImageDecodeOptions.hpp) の `maxDecodedBytes` は
  一括なら全画像の合計、逐次なら 1 枚に適用する。`maxWorkingMemoryBytes` はキャンバス、出力 1 枚、
  圧縮フレームと合成用矩形のバッファを対象とし、libwebp の内部メモリは含めない。
- [読み込みテスト](../../Test/Test_AnimatedWebPDecoder.cpp) に加え、合成を変更したら
  外部ツールで作った部分フレームを `WebPAnimDecoder` の `MODE_RGBA` と比較する。
  初期背景と破棄した領域は透明黒とし、破棄範囲の右端・下端に隣接する画素や透明画素の RGB も確認する。

## アニメーション WebP の出力

同じ大きさのフレームを持つ `AnimatedImage` は [WebPEncoder](../../Siv3D/include/Siv3D/ImageFormat/WebPEncoder.hpp)
で保存できる。アニメーションの入力は GIF・APNG と同様に既定でアルファ乗算済み。
未乗算の RGBA をそのまま可逆保存する場合は [保存設定](../../Siv3D/include/Siv3D/AnimatedWebPOptions.hpp)
に `.premultiplied = IsAlphaPremultiplied::No` を指定する。

| 用途 | 一括保存 | メモリに出力 | 逐次出力の設定 |
|---|---|---|---|
| 図やゲーム画面を可逆保存 | `encoder.save(animation, path)` | `encoder.encode(animation)` | 既定 |
| 写真の RGB を非可逆圧縮 | `encoder.saveLossy(animation, path, 90)` | `encoder.encodeLossy(animation, 90)` | `{ .lossyQuality = 90 }` |

逐次出力は [AnimatedWebPWriter](../../Siv3D/include/Siv3D/AnimatedWebPWriter.hpp) に
合成済みの画像と表示時間を 1 枚ずつ渡す。[GIF の例](#アニメーション-gif-の出力) と同じく
`writeFrame()` の直後に画像を再利用でき、ファイルは `close()` の成功で確定する。
表示時間は累積でミリ秒に丸める。60 fps なら 17、16、17 ms を繰り返し、60 枚で 1 秒になる。

- [WebP のコンテナ](https://developers.google.com/speed/webp/docs/riff_container) には全体のバイト数が必要で、
  ファイルの上限は 4 GiB − 2 バイト。逐次出力に渡す `IWriter` はヘッダ更新のためにシークできる必要がある。
  一括出力の `encode(animation, writer)` と `encodeLossy(animation, writer, quality)` は
  シークできない場合に限って圧縮結果全体を一時的に保持する。
- 可逆では [APNG と共通の処理](../../Siv3D/src/Siv3D/ImageFormat/AnimatedImageCanvas.hpp) で
  未乗算 RGBA の差分を調べ、左上を偶数座標に広げて上書きする。同一画像も 1×1 で記録する。
  非可逆では部分更新による境界の色ずれを避けるため毎回全面を圧縮する。変化が局所的なら可逆の方が小さくなることがある。
- [出力テスト](../../Test/Test_AnimatedWebP.cpp) に加え、形式や圧縮設定の変更時は
  `WebPAnimDecoder` などで合成後の画素、各フレームの終了時刻と再生回数を照合する。
  非可逆では同品質の静止 WebP を画素の比較基準にする。

## PNG の圧縮設定

[PNGEncoder](../../Siv3D/include/Siv3D/ImageFormat/PNGEncoder.hpp) の RGBA8 の既定値は、
描画中の同期保存にかかる時間と出力容量の両方を考慮している。
`ScreenCapture` とショートカットは `Image::save()` と同じ登録済みエンコーダを使う。
拡張子だけを見て標準エンコーダを直接呼ぶと、アプリが差し替えたエンコーダを迂回してしまう。
[実行ツールの連番 PNG](../time/frame-capture.md#連続収録) は全コマの圧縮時間が効くため、
`PNGFilter::None_` とレベル 1 を明示する。

- `PNGFilter::Default` の候補は `Fast` に変わった。従来の RGBA8 の圧縮設定を指定するには
  `PNGFilter::All` とレベル 6 を使う。画素を照合するときは[保存時と同じアルファ表現](#静止画の読み書きと移行)で読み戻す。
- 16 ビットグレースケールは `All` とレベル 6 を維持する。libpng の書き込み時のバイト順変換は
  `png_write_info()` で深度が確定した後に指定する。以前の出力で上下バイトが入れ替わっている場合は、
  元の数値から再生成する。正しい PNG と識別できないため、読み込み側では補正しない。

設定を再評価するときは [PNGEncoder の往復テスト](../../Test/Test_PNGEncoder.cpp) に加え、
画面、写真、透過画像、規則的な模様で、同じ元画像から保存した時間とバイト数を比較する。
GPU からの取得と復号を計測から外し、合計に加えて画像ごとの容量増加も確認する。

## DDS の保存と読み込み

ゲーム素材をあらかじめ `image.save(U"sprite.dds")` で保存すると、
[`Texture{ U"sprite.dds" }`](../../Siv3D/include/Siv3D/Texture.hpp) は圧縮状態のまま読み込める。
既定は BC7 の速度優先で、縮小描画用に 1×1 までのミップマップを生成する。
保存する画像の幅と高さはそれぞれ 4 の正の倍数にする。例えば 12×8 は 6×4、3×2、1×1 と続く。
等倍でしか使わない場合は `BCnEncoder{}.saveBC7(image, path, GenerateMipmaps::No)` で基本画像だけを保存できる。

- **従来の BC3 を使う場合**。[BCnEncoder](../../Siv3D/include/Siv3D/ImageFormat/BCnEncoder.hpp) の
  `save()` と `encode()` も BC7 が既定。DXT5 が必要な場合は `saveBC3()`、`encodeBC3()` を明示する。
  `ImageFormat::BCn` のエンコーダは標準登録されているため、アプリ側の `ImageEncoder::Add<BCnEncoder>()` は取り除く。
- **アルファと色**。BC7 はアルファも非可逆圧縮する。DDS 入出力では追加のアルファ乗算を行わないので、
  標準の 2D 描画には乗算済みの素材を保存する。BC3・BC7 のミップは既定で補間後の RGB を A 以下に収めてから圧縮する。
  圧縮後までその関係を保証するものではない。各成分を独立に縮小するには `IsAlphaPremultiplied::No` を指定する。
  BC1・BC4・BC5 はアルファを使わず、常に各成分を独立に縮小する。
- **読み込み**。[BCnDecoder](../../Siv3D/include/Siv3D/ImageFormat/BCnDecoder.hpp) は 1 枚の 2D 画像を扱う。
  `Image` は基本画像だけを展開する。`Texture` は `desc.hasMipmap` にかかわらずファイルに記録された全段を使う。
  保存した BC7 は DX10 ヘッダ付きの BC7_UNORM で、sRGB として読むには `TextureDesc::MipmapSRGB` を指定する。
- **互換性**。複数段の DDS には [DDS_HEADER の仕様](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dds-header)
  に従い `DDSCAPS_COMPLEX` と `DDSCAPS_MIPMAP` を設定する。両フラグのない旧ファイルも宣言段数に従って読み込む。

### BC7 圧縮

`saveBC7()` と `encodeBC7()` の既定は `BC7Preset::PreferSpeed`。採用時の Apple M2 Release 計測では、
8 素材の DDS 出力が `PreferQuality` 比でミップなし 7〜27 倍、ミップあり 6〜16 倍速かった。
速度優先の導入前と同じ BC7 圧縮方式を使う場合は `BC7Preset::PreferQuality` を指定する。

速度優先では、全画素が不透明な 4×4 ブロックでモード 6 の P-bit を固定して α=255 を保つ。
α が 255 未満の画素があれば P-bit を最適化し、影や輪郭の階調を保つ。採用時の比較では、速度優先は
`siv3d-kun.png` の α テスト（しきい値 128）で原画と判定が異なる画素を 132 から 25 に減らした。
`windmill.png` の輝度 PSNR は品質優先が 47.99 dB、速度優先が 44.10 dB だった。
[bc7f の手法](https://richg42.blogspot.com/2026/12/bc7-encoding-search-problem-solved-with.html)・[更新手順](../development/third-party.md#basis-universal-bc7f)

同梱の 2 画像でミップ有無の所要時間とベースレベルの画質を再測定するには、Release で
[BCnEncoder.benchmark.presets](../../Test/Test_BCnEncoder.cpp) を実行する。

```sh
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=BCnEncoder.benchmark.presets'
```

```powershell
./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=BCnEncoder.benchmark.presets'
```
