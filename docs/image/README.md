# Image

`Image` は CPU 上の RGBA8 画像を所有する。公開 API の契約は
[Image.hpp](../../Siv3D/include/Siv3D/Image.hpp) と
[ImageView.hpp](../../Siv3D/include/Siv3D/ImageView.hpp)、
[MutableImageView.hpp](../../Siv3D/include/Siv3D/MutableImageView.hpp) に置く。

- [メンバ関数の棚卸しと矩形領域の処理基盤案](proposals/member-functions-and-views.md):
  v0.6.16 との対応、v0.8 の追加候補、共通 kernel と SIMD の検討。
  view と矩形 copy / fill の基盤は実装済み。初期案は grayscale → mosaic → Gaussian の順。
  色調補正・filter などは未採用。
- [PPM・PGM・PBM](#ppm-画像の読み込みと保存) の入出力、v0.6 からの移行と性能測定。
- [所有と借用](../array/array-like.md): 要素・行・列のアクセスと寿命。
- [2D 図形の Image 書き込み](../geometry2d/image-writing.md): 図形の rasterize と合成。
- [stb_image_resize2 の保守](../development/third-party.md#stb_image_resize2):
  `ImageProcessing::Resize` と mipmap 生成に使う実装。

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
atlas(32, 16, 64, 48).fill(Color{ 255, 128, 64, 160 });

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

`overwrite` はコピー先の寸法を変えずに書き込む。`copyTo` は所有画像の寸法を合わせ、
可能な場合は既存の確保を再利用する。自分の部分領域を `copyTo` する場合は、
source が無効になる前に一時画像へコピーする。
既存の `image.overwrite(image, pos)` の自己コピー no-op は維持している。
同じ画像内の移動には上のように view を使う。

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
  alpha / R-B の SIMD kernel は引き続き全体 Image 専用で、非整列の view へは転用していない。
- `unpremultiplyAlpha()` の表には、`A > 0` なら `255 / A` を小数部 16 ビットの
  固定小数点数に切り上げた値を、`A == 0` なら 0 を格納する。
  これにより、乗算結果の小数部がちょうど 0.5 のときも四捨五入できる。
  画素ごとの除算は不要で、8 ビットの色成分とアルファ値の全 65,536 通りについて
  `Color::unpremultiplied()` との一致をテストする。

## 検証と測定

[Test_ImageView.cpp](../../Test/Test_ImageView.cpp) が借用・constness、clipping、異なる stride、
領域外の画素不変、重複コピー、出力再利用を確認する。
[Image の isolated checks](../development/README.md#isolated-image-checks-on-macos) は
view も ASan / UBSan の対象にし、確保回数とコピー先の確保失敗時の保持を検証する。

macOS ではリポジトリルートから、Xcode の build を sandbox 外で実行する。

```sh
./macOS/run-tests.sh '--test-case=~[benchmark]Image.*,~[benchmark]ImageView.*'
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=ImageView.benchmark.copy_fill'
./macOS/run-tests.sh
```

opt-in benchmark は以前の全体 fill / 行コピーを比較用に残し、小画像・中画像・大画像と
非整列 ROI で呼び出し全体を測る。画像の確保は計測外。出力はテストの標準出力で、
保存する場合は `/tmp/siv8-image-view-benchmark.log` などを明示してリダイレクトする。
ハードウェア依存の時間を correctness の合否条件にしない。
Windows の実行・最適化設定は [開発ガイド](../development/README.md#build-and-test) に従う。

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

## PNG の圧縮設定

[PNGEncoder](../../Siv3D/include/Siv3D/ImageFormat/PNGEncoder.hpp) の RGBA8 の既定値は、
描画中の同期保存にかかる時間と出力容量の両方を考慮している。
`ScreenCapture` とショートカットは `Image::save()` と同じ登録済みエンコーダを使う。
拡張子だけを見て標準エンコーダを直接呼ぶと、アプリが差し替えたエンコーダを迂回してしまう。
[実行ツールの連番 PNG](../time/frame-capture.md#連続収録) は全コマの圧縮時間が効くため、
`PNGFilter::None_` とレベル 1 を明示する。

- `PNGFilter::Default` の候補は `Fast` に変わった。従来の RGBA8 の圧縮設定を指定するには
  `PNGFilter::All` とレベル 6 を使う。圧縮設定でバイト列が変わるため、画素の照合には
  `PremultiplyAlpha::No` で読み戻した画像を使う。
- 16 ビットグレースケールは `All` とレベル 6 を維持する。libpng の書き込み時のバイト順変換は
  `png_write_info()` で深度が確定した後に指定する。以前の出力で上下バイトが入れ替わっている場合は、
  元の数値から再生成する。正しい PNG と識別できないため、読み込み側では補正しない。

設定を再評価するときは [PNGEncoder の往復テスト](../../Test/Test_PNGEncoder.cpp) に加え、
画面、写真、透過画像、規則的な模様で、同じ元画像から保存した時間とバイト数を比較する。
GPU からの取得と復号を計測から外し、合計に加えて画像ごとの容量増加も確認する。

## BC7 圧縮

`encodeBC7()` の既定は `BC7Preset::PreferSpeed`。採用時の Apple M2 Release 計測では、8 素材の DDS 出力が
`PreferQuality` 比でミップなし 7〜27 倍、ミップあり 6〜16 倍速かった。従来の出力を使う場合は `PreferQuality` を指定する。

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
