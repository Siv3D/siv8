# Implementation TODO

実装を保留している API や、設計判断が必要な項目を記録する作業補助ファイルです。

- 公開ヘッダごとに、関連する項目をトピック単位でまとめます。
- 実装に着手できるよう、保留理由と決めるべき契約を記録します。
- 実装とテストが完了したトピックは、このファイルから削除します。
- 完了項目の履歴は残さず、未完了項目だけを維持します。

## AI エージェントによるアプリ開発支援

- **目的から引ける作例の検証**。[目的別の入口](app-dev/README.md#目的から選ぶ)から、API 名を使わず「カメラで追う」「図形の片側が消える」「時間表示を中央に置く」「最終コマを残す」を引き、初回のコードが目的を満たすか試す。見つからない場合は検索語を入口に、見つけても誤用する場合は単位や境界の例を該当ガイドに補う。
- **開発効率の評価**。短い作例、入力を伴うゲーム、ファイル処理で、初回成功率、API 調査量、修正回数、検証の待ち時間を測る。
- **SDK 配布時の API 検索**。SDK の構成が決まったら、同じ版の[公開ヘッダ](Siv3D/include/Siv3D/)・[アプリガイド](app-dev/README.md#api-の探し方)・[作例](Test/Manual/)をアプリ側から検索できるか確認する。配布範囲外へのリンクや開発用ツールの扱いを決める。

### ゲームの画面設計とプロモーション映像（PV）の制作

- **高解像度のオフスクリーン収録**。小さなウィンドウで操作しながら、表示サイズに依存せずに 1920×1080 や 3840×2160 の映像を収録したい。[現在の収録](app-dev/README.md#動画または連番-png-を収録する)は `Scene::RenderResolution()` を使うため、まず[シーンの論理座標](docs/renderer2d/scene-high-resolution.md#six-common-uses)を保ったまま収録用の `RenderTexture` に直接描く作例を試す。表示と収録でゲームの更新を二重に行わず、文字・細線の鮮明さ、入力位置と描画の一致、メモリ使用量を確認する。
- **おすすめ日本語フォントの見本集**。[英数字の見本](app-dev/guides/game-fonts.md)と[再生成手順](tools/preview/game-fonts/README.md)を参考に、タイトル、会話、細かな UI、縦書き、PV のテロップに向く書体を選ぶ。ゴシック・丸ゴシック・明朝などで同じ和文と英数字混じりの文を実際の表示サイズで描き比べる。同梱書体と[外部書体](app-dev/guides/game-fonts/catalog.md)を区別し、入手先・再配布条件・容量・欠字を案内する。

### デモ収録・リプレイ・比較

AI エージェントが修正前後のアプリに同じ操作を行い、結果が変わった箇所を特定できるようにする。次の順に取り組む。

1. **撮影結果の比較ツール**。2 回分の[撮影結果](app-dev/README.md#指定したコマを撮影して終了する)を `result.json` のコマ番号で対応付け、時刻・両画像・差分・変化した領域を一覧にする。欠けたコマと寸法違いは別に示す。間引き撮影で最初に差が見つかったら、直前の一致からそのコマまでを連番で再撮影できるようにする。
2. **実プレイの入力記録**。手動操作で見つけた不具合を再現できるよう、固定 FPS でアプリが受け取ったキー、マウスボタン、カーソルのシーン座標、ホイールの変化を [`--input` で再生できる形式](app-dev/README.md#キーとマウスの操作を再生する)に保存する。FPS、シーンサイズ、[開始時の乱数シード](app-dev/README.md#乱数シードを固定する)、フォーカス喪失も記録する。長押しやドラッグを再生し、押したコマ・離したコマ・操作対象が元の実行と一致するかを確かめる。
3. **ゲーム内イベントと映像の照合**。画面に現れる前の状態のずれを追えるよう、アプリ側で指定したイベントの発生や得点・位置などの値をコマ番号とともに記録する。2 回の実行を比較し、最初の不一致から前後の画像や動画へ移動できるようにする。物理演算を使う場合は物理ステップと描画フレームの対応も残し、[物理ワールドの復元](docs/physics2d/design.md#更新とコールバック)に依存せずに比較する。

### 動画出力と性能計測

- **アプリからの動画書き出しと実時間録画**。画像を渡して動画を作る API の公開範囲を検討する。実時間録画では処理が追いつかない場合のコマ落ちと音声同期の扱いを決める。
- **動画の比較と性能計測**。動画の同期再生・コマ送りを共通化する。性能は収録と別に測り、[FrameMetrics](Siv3D/include/Siv3D/FrameMetrics.hpp) の描画回数・三角形数・CPU 時間を集計する。GPU 実行時間は CPU 側の待ち時間と区別して取得方法を検討する。

## フレームの表示間隔

- [Metal の表示待ち](docs/renderer2d/frame-pacing.md#評価方法)を固定高リフレッシュレート、ProMotion、更新頻度の違う画面間の移動で実測する。実効周期が変わる場面と、途中送信が続いて負荷を測れない場面で低遅延への復帰を確認する。

## テキストレンダリング

- **harfbuzz-gpu の調査**　[輪郭を直接描く方式](https://github.com/harfbuzz/harfbuzz/releases/tag/14.0.0)を Metal と D3D11 で試作する。字形と配置をそろえて、小さな和文や拡大・回転した文字の画質を [Bitmap・MSDF](docs/renderer2d/text-layout.md#横書きの計測と描画) と比べる。初回の準備時間、再描画時の GPU 時間、メモリ使用量を測り、[輪郭・影](docs/renderer2d/msdf-font.md#textstyle-units-and-migration)や[独自シェーダ](docs/renderer2d/msdf-font.md#mtsdf-alpha-and-custom-shaders)との両立を調べる。
- **Windows の代替書体の性能**　[長い RTL の連結と LTR の欠字](docs/renderer2d/text-rendering-baseline.md#windows-での追加測定)でばらついた処理時間を、同じ書体・ビルド条件で旧版と交互に測る。
- **手動確認**　[手紙の作例](Test/Manual/TextSelection.md)で実際にドラッグして幅を変え、Cmd / Ctrl + C でコピーした本文・画像の代替文を貼り付けて確認する。
- **台本のマークアップ**は初回公開と切り離して[将来の候補](docs/renderer2d/proposals/text-rendering.md#台本と書式)とする。まず[会話文の作例](Test/Manual/RichTextLayout.md)を題材に、台本の読み込み時に `RichText` を組み立てる方法と `append()` で直接書く方法を比べる。プレイヤー名などの挿入値は文字どおりに扱い、台本上のエラー位置と選択・文字送りに使う本文位置を区別する。
- [段落内の双方向処理](docs/renderer2d/proposals/text-rendering.md#段落内の双方向処理)は初回公開と独立して、SheenBidi の試作を実際の書記素分割、複数書体、アイコン、幅変更と組み合わせて検証する。追加の保持量と配布条件を調べる。
- **[縦書きの拡張](docs/renderer2d/proposals/vertical-text-layout.md)**　書式付きラベルの読み方向、可変枠の高さ指定、縦中横と欧文の自動回転を検討する。
- [区間別の独自効果](docs/renderer2d/proposals/text-rendering.md#台本と書式)、[ルビ](docs/renderer2d/proposals/text-rendering.md#組版と編集) は具体的な作例から個別に検討する。言語は引き続き [BCP 47 タグ](docs/renderer2d/text-line.md#字形を決める境界と色を決める境界)で指定し、`TextLanguage` の定数化は必要な範囲が明確になるまで保留する。

### RichText の書式

[下線・取り消し線](docs/renderer2d/text-line.md#背景色下線取り消し線)の軽微な表示差。全角空白で[線と影を分けて確認](docs/renderer2d/README.md#comparing-2d-effects)し、[価格表示と縦書きの作例](Test/Manual/RichTextDecoration.md)でも見比べる。

- [ ] **区間の継ぎ目**　40 px の隣接区間で影を `{ 7, 8 }` と `{ -7, 8 }` にずらすと境界の数 px が二重に暗くなる。縦書きで 40 px と 20 px を並べて `Outline(0, 10)` を付けると、半透明の取り消し線に隣の輪郭が透ける。
- [ ] **短い線端**　40 px の全角空白 2 文字で `characterSpacing = -39` とし、`Outline(4, 5)` の色だけを切り替えると先頭の約 1 px が薄くなる。塗りと輪郭で内縁の幅をそろえる。
- [ ] **ぼかした影**　半透明の線では `SoftShadow({ 0, 0 }, 3)` などの影が塗りの下に透ける。文字と線の濃さをフェード中にそろえる。

**書式の追加と切り離す変更**

- [ ] **文字色の移行**　`Optional<Color>` への移行は独立して行う。[`style.color->a` の単位](docs/renderer2d/proposals/text-rendering.md#文字色と装飾色)、`none`、明示的な透明色、描画時のアルファ乗算を確認し、[移行案内](docs/renderer2d/text-layout.md#テキスト描画-api-の移行)を更新する。
- [ ] **保持量**　[言語タグ](docs/renderer2d/proposals/text-rendering.md#区間ごとの言語)、[空の書体と配置後の保持量](docs/renderer2d/proposals/text-rendering.md#保持量と残る確認項目)は、5 機能を組み合わせた使用例で必要性を再評価する。

## Windows のテスト実行

- Release の通常試験で XML が途中で途切れることがある。終了コード 0 の場合も[診断手順](docs/development/README.md#windows-incremental-build-failures)に従い、再発時は実行ファイルと PDB、シード、ログ、取得できればダンプを保全する。再ビルド前に同じバイナリとシードで再現性を調べ、XML に最後に記録された試験名だけで原因を判断しない。

## Physics2D

- [操作例](Test/Manual/Physics2D.md)を実際のマウスとキーボードで試し、加減速と移動床でのジャンプのタイミング、振り子の切り替え、部品をつかめる距離、上昇気流・引き寄せ・吹き飛ばしの操作感を確認する。
- [Windows x64 の配布条件](docs/physics2d/performance.md#x64-の配布条件)を AVX2 非対応実機か CPU 機能を制限した VM で検証する。対応機で検証した Release 版と実行ファイルの SHA-256 が一致することを確かめ、起動、`Box2D AVX2 available=0`、大量接触時の継続動作を確認する。

## `Siv3D/include/Siv3D/Mesh2D.hpp`

- 帯の色・UV を保つ位置更新が必要になったら、[動く海岸線](Test/Manual/CoastalRoute.md)のように `Grid` を直接更新できる場合と [分割の再判定が必要な場合](docs/geometry2d/README.md#band-triangulation) で費用を比較する。断面数・閉路・分割方式が変わったときに古い属性を別の頂点へ引き継がない契約を検討する。

## `Siv3D/include/Siv3D/Trail.hpp`

- 多層描画の負荷が問題になったら、[帯の構築と転送の費用](docs/geometry2d/trail.md#帯の接合と描画費用)を分けて測る。構築が支配的な場合、幅で変わる接合やユーザー関数の評価回数を保ちながら、層間で共有できる計算を検討する。
- 転送が支配的な場合、Renderer2D の[書き込み専用バッファ](docs/renderer2d/README.md#measuring-cpu-writes-to-upload-buffers)へ直接生成する効果を検証する。可変の出力数とバッチ境界を扱う複雑さに見合うかで採否を決める。

## `Siv3D/include/Siv3D/Stroke.hpp`

- [可変幅ストローク](docs/geometry2d/README.md#variable-width-strokes)の閉路を扱う場合は、点ごとの幅で末尾と先頭の接合を決める。テクスチャを扱う場合は、幅を評価する時刻と模様を置く距離を分け、[Trail の UV](docs/geometry2d/trail.md#生成時刻残り寿命道のり)と揃える。
- ベジェの自動分割は中心線が直線でも途中で太くなる場合を含め、幅の節を保持しながら両縁の誤差と関数の評価回数を制御できるか検討する。

## アニメーションの記述支援

- [指定時間で到着する補間](docs/time/proposals/animation.md#指定時間で到着する補間)の専用型 `Tween<T>` は保留。`KeyframeTrack` や `Timing` で再指定・即時反映・終了判定が複数の用途で重複する場合に再検討する。

## 2D 描画の拡張検討

- **`Mesh2D` の重ね描き。** ポスター（地色・動く網点・文字）と円弧ゲージ（残量・目盛り）で、合成順を保って[直接描画と固定部分の再利用](app-dev/guides/paths.md#変形するメッシュの塗り方)を比較する。
  描画面積・更新頻度・拡大率を変え、頂点転送量とオーバードローを分けて測る。再記録を含む GPU 時間、半透明の縁や細字の画質、必要なシェーダーの種類から、共通 API にする利点を判断する。
- **[曲線の輪郭](docs/geometry2d/proposals/drawing-extensions.md#曲線の輪郭を使う描画)。** ズーム時に塗りと枠をそろえる分割と、葉先など特定区間の装飾を、保存した多角形や元の曲線を使う方法と比較する。
- **[細い色帯の点滅](docs/geometry2d/proposals/drawing-extensions.md#細い色帯の点滅を減らす)。** 画素より細い光を動かし、画素内の平均色を使う効果と配色の転送量・描画負荷を確認する。
- [描画スタイルと矢印](docs/geometry2d/proposals/drawing-extensions.md#描画スタイルと矢印)では、四隅別角丸枠や Shape2D / Polygon 枠の LineStyle、楕円弧の矢印、LineString / 図形枠の JoinStyle を対象に、自然な退化境界と半透明の見た目、描画の準備費用を比較する。
- 形状生成や複合パスは、保存形状と既存の変換・点列生成で不足する具体的な用途を確認してから設計する。
- 花びら・葉・破片の絵柄には [ProceduralImage](app-dev/guides/procedural-image.md#素材を選んで組み合わせる) を使える。`Shape2D` への追加は、輪郭の加工や枠の描画などで頂点が必要な用途が出たら、既存図形の変形と比較する。

## `Siv3D/include/Siv3D/Texture.hpp`

- **画像の部分更新**。`texture.fillRegion(canvas(rect), rect)` のように [DynamicTexture](Siv3D/include/Siv3D/DynamicTexture.hpp) を `ImageView` から更新する API を検討する。既存の更新処理には行間隔を渡せる。空のテクスチャへの `fill()` は新規作成になるため、`Texture`・`RenderTexture` と合わせて、行間に余白がある入力からの作成方法とコピーの費用も確認する。
- **D3D11 での sRGB 設定の確認**。[`Texture.srgb_factory_descriptors`](Test/Test_TextureMipmap.cpp) を D3D11 で実行し、固定の画素形式と異なる sRGB 設定を明示した場合の `Texture` と `DynamicTexture` の挙動を確認する。
- **空のテクスチャ**。`mipSize(0)` は `{ 0, 0 }` を返す一方、`size()` や `mipLevels()` は代替画像の情報を返す。読み込み失敗時の描画とサイズ照会でどこまで代替画像を使うか決める。

## `Siv3D/include/Siv3D/TextureFormat.hpp`

- [画素形式の対応表](Siv3D/src/Siv3D/TextureFormat/SivTextureFormat.cpp)で `R16G16_Unorm` の WebGPU 形式が `RG16Uint` になっている。対象の WebGPU ヘッダで正規化形式の対応を確認し、未対応の場合の扱いを決める。

## `Siv3D/include/Siv3D/Theme.hpp` / SimpleGUI

- [既定テーマ](Siv3D/src/Siv3D/GUI/CGUI.cpp)の `Warm`・`Ocean`・`Forest`・`Sunset`・`Lavender` は `Light` と同じ配色で、`Compact`・`Large` も標準と同じ寸法になっている。プリセットの提供範囲を決め、ボタン、チェックボックス、プログレスバーの表示と判定領域を確認する。

## RenderTexture / DepthTexture

### RT 画像処理の追加候補

- [操作候補と重要度](docs/renderer2d/proposals/texture-processing.md#操作の候補と重要度)から、GaussianBlurH/V、輪郭・影・Bloom、custom Blit、mask 生成・複数画像合成を用途別に評価する。重要度 A の全件を採用する前提にはしない。
- Compute は保留。具体的な用途で、書き込み属性・中間画像・最終コピーまで含む利益が導入と保守の複雑さに見合う場合に再検討する。

### 個別描画用のエンジン提供シェーダ（RT 操作とは別途検討）

- [提供形の検討](docs/renderer2d/proposals/texture-processing.md#効果の提供形)を基に、Grayscale / Saturation / ColorMatrix は `ScopedCustomShader2D` に渡せるテクスチャ描画用 PS を候補にする。定数型・slot、PMA と描画色の処理順序、対象となる描画を決める。図形・模様・MSDF 文字へ一つの PS が自動適用できる前提にはせず、通常描画すべてに効果処理の費用を加える設計から始めない。
- [GradientMap](docs/renderer2d/proposals/texture-processing.md#濃度から配色を選ぶ-gradientmap-の評価) は、粒子の合成と地形・ヒートマップの配色で既存のカスタム PS と比較する。階調の精度と配色を繰り返し使う費用から標準提供の要否を判断する。
- RGBShift / 色収差 / Pixelate は region・単位を検討する。mask / Dissolve / Displacement / LUT は [補助テクスチャを使う作例](Test/Manual/ScopedCustomShader2D.md#using-a-second-texture)と比べて標準提供の要否を判断する。

### 具体的な用途が必要になった時点で再開する拡張

- 3D 描画の深度テスト・共有・参照の要件と合わせて、独立した `DepthTexture` を設計する。最初は単一サンプルの D32_Float を候補とし、色と独立したクリア、シェーダ参照、read-only 利用、reversed-Z の投影・比較・クリア値をそろえる。深度の resolve・Hi-Z の min/max 縮小を色のミップ生成と混同しない。
- 色の描画先配列に任意の深度 1 枚を組み合わせる指定を設計する。色・深度のサイズとサンプル数の適合性を検証し、深度の共有・読み取り専用利用の契約を決める。
- 3D 描画キューの導入時に、clear・ミップ生成・読み戻しが発行すべき保留描画の範囲を決める。現在の 2D Flush を無条件の 2D / 3D Flush に広げず、操作順序と不要な発行の費用を評価する。resolve の明示呼び出し・自動 Flush なしは維持する。
- 異なるブレンドが必要な具体的な MRT パスができた時点で、出力別ブレンド指定を設計する。alpha-to-coverage などパス全体の設定と、各出力のブレンド・書き込みマスクを分離する。

## `Siv3D/include/Siv3D/Image.hpp`

- [CPU 画像処理](docs/image/README.md#画像の生成と加工)の性能を調べるときは、非整列の view、連続した画像、出力先・作業領域の再利用を分けて測る。SIMD 専用経路は自動ベクトル化と比較し、既存の aligned 前提を view に持ち込まない。
  ARM64 の [アルファ変換](Siv3D/src/Siv3D/Image/SivImage_SIMD.cpp)では、特に `unpremultiplyAlpha()` の表引きと NEON による計算を比較する。採用には[全成分値とアルファ値の組み合わせ](Test/Test_Image.cpp)での一致を確認する。
- **[`BoxBlur()`](Siv3D/include/Siv3D/ImageFilter.hpp) の省メモリ化**。入力と同じ大きさの中間画像（16 バイト/画素）を確保する[現行実装](Siv3D/src/Siv3D/ImageProcessing/SivImageFilter.cpp)と、縦方向の計算に必要な行だけを保持する方式を比較する。入出力の重複の有無、`ImageBorder` の各設定、両方のアルファ表現で出力画素の一致を確認し、画像サイズと半径を変えてピークメモリと処理時間を測る。
- 広い半径の Gaussian の高速近似は誤差を比較し、採用する場合は明示的に選べる形にする。

### v0.6 から未移植の画像処理

[移行ガイド](docs/image/README.md#v06-からの移行)の既存機能で満たせる用途を確認し、画質、アルファの扱い、CPU 負荷から個別に採否を決める。

| v0.6.16 の API | 次に検討すること |
|---|---|
| `spread` / `spreaded` | [Spread の設計案](docs/image/proposals/spread.md)に沿って矩形・円内の分布と Nearest・Linear を比較する。小数半径、seed、境界の既定値を決め、連続変形用の `Displace` は別途評価する。 |
| `medianBlur` | 点状ノイズの除去に使う。透明画素を順位に含めるか、成分別に中央値を取るか、実在する色を選ぶかを決める。 |
| `bilateralFilter` | 輪郭を残す平滑化で、色距離の定義、半透明画素の重み、半径に伴う計算量を比較する。 |
| `Laplacian` | 二次微分の符号を保持する出力形式と、輪郭の強さを画像に変換する方法を決める。 |
| `Canny` | `Sobel` で得る勾配の強さに加え、細線化と上下の閾値による輪郭の接続が必要な用途を確認する。 |
| `EdgePreservingFilter` | 写真の広い範囲を平滑化する際に、`bilateralFilter` と画質・処理時間を比較する。 |
| `DetailEnhance` | `Sharpen` との比較で、細部の強調と輪郭周辺のハローやノイズの増幅を評価する。 |
| `Stylization` | 写真をイラスト風にする作例で、平滑化・階調削減・輪郭の合成を専用 API にまとめる利点を確認する。 |
| `SSIM` | 画像比較で使う色空間、チャンネルごとの集計、透明部分と画像端の扱いを決める。 |
| `Inpaint` | 局所的な画像修復のマスク指定、探索半径、半透明の境界での RGB とアルファの復元方法を決める。 |

## アニメーション GIF の容量最適化

[アニメーション GIF 出力](docs/image/README.md#アニメーション-gif-の出力)の追加候補。固定背景、スクロール、透明なスプライトで容量と処理時間を比較する。

- **矩形内の符号化**。不変画素の透明化は透明色の空きと LZW 圧縮率の悪化を考慮する。ローカルパレットを使用色だけに詰め直す場合は、透明色と減色済みの RGB を維持して再割り当ての費用を測る。
- **同一コマの統合**。復号後の枚数と個別の表示時間が変わるため、明示的に選ぶ方式とするか検討する。合計が 655.35 秒を超えるときの分割や、短い表示時間を補正するプレイヤーでの見え方を確認する。
- **圧縮候補の比較**。全面と差分を両方圧縮して小さい方を選ぶ効果が、追加の処理時間と一時記憶に見合うか調べる。
- **先読みと複数コマの最適化**。次のコマの透明部分から背景復元の要否を選ぶ方法と、複数コマにわたり矩形を探索する方法を評価する。ループ境界の合成結果、逐次出力での保留枚数と書き込み失敗を通知する時点を検討する。

## 2D 図形の Image 書き込み

今後の検証と機能拡張を扱う。採用済みの単色描画の仕様・API 対応表・再現可能な測定方法は [Image 書き込みガイド](docs/geometry2d/image-writing.md)を参照。
`.draw()` との差は機能単位で扱い、画素一致のために Image 書き込みの速度を落とさない。
再開時は継続検証を優先する。機能拡張・追加最適化の候補は、具体的な用途や測定結果に基づいて別途着手する。

### 継続検証

- **手動確認**。[共通ギャラリー](Test/Manual/ImageWriting.md)で CPU / GPU の輪郭と alpha を確認する。Bezier / Spline の品質・分割上限、Spline の閉じ目と線端、Triangle / Quad の内外枠と中央配置の JoinStyle も含め、実際に操作・確認した条件を記録する。自動テストやサンプルの構文検査と区別する。

### 将来の機能拡張候補

- **Line の破線・LineStyle**。最初の範囲を Line の paint / overwrite に限定し、各パターン、位相、端点、短い区間の仕様と最小 API を決める。線端と破線断片の重複を一度だけ合成し、既存の実線の性能も比較する。その後、LineString / 曲線、図形の枠へ段階的に広げ、曲線の分割点配置に依存しない長さ基準と閉じ目の位相を検討する。
- **LineString などへの JoinStyle 拡張**。最初は開いた折れ線・閉じた輪郭を対象に、既定値と線端・結合部の合成規則を決める。その後、Polygon / Shape2D の枠、Bezier / Spline の折り返しや cusp への適用を検討する。真の角と曲線近似の分割点を区別し、分割品質の変更で不自然な角が現れないようにする。Image と GPU は幾何的な意味を共有し、長い点列の一時確保、自己交差、穴、多重合成の費用を個別に評価する。

### 用途・測定結果に応じて選ぶ候補

- **変換付き描き込み・wireframe・添字付き三角形**。Polygon 等の変換済みコピーを作らない描き込みや、Shape2D の GPU と同じ添字付きメッシュを描く用途を評価する。Shape2D の頂点列を輪郭として塗る既存契約を保ち、添字付きメッシュは別 API として三角形の重複・共有辺・半透明の合成規則を決める。
- **グラデーション・頂点色・パターン・影**。利用頻度と補間・座標・alpha の仕様を先に決め、一種類ずつ採否を判断する。単色描画の共通経路へ一律に費用を加えない。
- **実用途に基づく追加最適化**。同じ画像への反復描画に加え、初期 alpha の異なる描画先やアプリ相当の呼び出し列を測定する。短い区間を多数連ねた Spline は、[曲線統合ベンチマーク](docs/geometry2d/bezier-drawing.md#spline-and-image-integration-costs)で密度分割の変換費用が頂点削減の効果を上回るケースを優先して切り分ける。CPU の準備・ラスタライズ・合成、一時確保、GPU 実行時間を区別する。再利用可能な公開コンテキストやキャッシュは、既存の [分離計測](tools/benchmarks/image-stroke-profile/profile.cpp)で費用と再利用の効果を確認してから検討する。

### GPU 側の追加調査

- **部分円弧の線端重複**。[共通ギャラリー](Test/Manual/ImageWriting.md)の短い弧や全周直前の弧で、GPU 描画時の線端と本体の重なりを検証する。Image の一度だけの合成を参考に、線端形状とグラデーションを保つための処理費用を見積もる。

## オーディオ再生

実装を再開するときは、[ゲームでの使い方](app-dev/guides/audio.md)と [ECHO DIVE](app-dev/samples/EchoDive/Main.cpp) で現在の操作を確認し、[変更箇所に応じた検証](docs/audio/README.md#checking-playback-changes)を選ぶ。

### 再生操作の拡張候補

- **実行時に曲数が決まる同期再生**。[AudioTrackGroup](Siv3D/include/Siv3D/AudioTrackGroup.hpp) を配列や範囲から構築できるようにする。元の配列を破棄した後も各トラックを保持し、空・無効・同じトラックの重複は初期化リストと同じ扱いにする。
- **複数パートを重ねる BGM**。[アレンジの切り替え](app-dev/guides/audio.md#曲を切り替える)に加え、ドラムやベースを同時に聴かせる場合にどのパートの終了で全体を止めるか決める。同じバスの一部だけをフェードする需要があれば、グループのフェードと各曲の音量・切り替えをどう重ねるか検討する。
- **ポーズメニュー**。UI 音を残して一時停止する範囲を決める。全体・バス・個別の停止理由が重なったとき、メニューを閉じても元から一時停止中の音は再開しない。別バスにまたがる同期グループとフェードの扱いも決める。
- **効果音の連打と停止**。まず [`activeVoiceCount()`](Siv3D/include/Siv3D/SoundEffect.hpp) で新しい音を見送る作例を試す。古い順や優先度で入れ替える場合は、入れ替えに失敗したときの挙動と `Voice` の無効化時点を決める。個別・素材単位のフェード停止では、フェード中の音を発音数に含めるか決める。
- **ループする効果音**。同じ素材から車両ごとに異なる速度・音量で反復再生する例を検討する。`Voice` を手放しても再生が続く現在の仕様では、無限ループを誰が停止し、発音枠を回収するか決める必要がある。
- **再生失敗の診断**。枠不足、設定値の範囲外、出力の失敗、復号エラーをゲーム側で区別できるようにする。連続失敗時の警告は状態変化や集計で伝え、合成中のログ出力を避ける。
- **極端な音量での合成**。振幅 0.5、各音量 `3e38` の 4 声を重ねると加算でオーバーフローし、マスター音量 0 で NaN になる。仮想出力だけで検証し、入力波形の振幅と各段の倍率の扱いを決める。
- **周回数と音楽に合わせた予約**。[ループ区間](docs/audio/README.md#loop-boundaries)を実際に再生して折り返した回数を取得したい。シークや再スタートでの初期化を決める。拍・小節に合わせた切り替えや離脱では、先読み済みの折り返し、変速、締切に間に合わない要求を扱う。
- **パンと変速**。指定時間での変化と半音単位の指定を検討する。変速時の音質改善は、高域の減衰・折り返し雑音と多重発音時の CPU 負荷を比較する。長さを保った音程変更は処理遅延も含めて別に評価する。

### 解析・入力・音作りの候補

- **音量計と FFT**。まずクリップ前のマスターの左右ピークを確認できるようにする。バスごとの RMS・波形・FFT は観測位置、ミュートの反映、時間窓、更新されていない結果の識別を決める。再生中の取得と `WaveView` の任意区間の解析で処理を共有し、観測していないときの負荷を測る。
- **録音と動的な PCM 供給**。[マイク入力のバッファ](docs/audio/README.md#offline-processing-and-device-buffers)は読み遅れで失ったフレームを区別する。ライブ再生は全長やシークを前提にせず、供給待ち・無音・終了を区別し、供給側が停止した場合にも解放できるようにする。
- **バスエフェクト**。フィルタ、ディレイ、リバーブ、セリフ中に BGM を下げる処理など、ゲームで必要な例から処理順と状態の寿命を決める。入力が止まった後の残響、バイパス時の切り替え、ミュート時の処理を検討する。
- **素材管理**。名前付き素材や非同期ロードでは、ファイルの読み込み、逐次復号用の全長確定、初回再生の準備完了を区別する。共有する素材と独立した再生位置の寿命、読み込みのキャンセルと解放を決める。

### 実測に基づく調査

- **待機中の先読み**。[復号ワーカー](Siv3D/src/Siv3D/Audio/AudioStreamWorker.cpp) は先読みが満杯でも定期的に起きる。準備済み・一時停止中の起床回数と CPU 時間を測り、休止を延ばした場合の再開・シークの応答と 4 倍速での欠落を比較する。
- **公開 API 経由の計測**。[同期再生と曲の切り替えのベンチ](tools/benchmarks/audio-playback/Main.cpp) は指定フレームに予約する内部経路を使う。`AudioTrackGroup` でも同条件の合成を測り、予約再生に残す処理と公開経路で共有できる処理を確認する。
- **遅延を注入しない場合のまれな欠落**。[実機ベンチ](docs/audio/README.md#first-playback-stream-load-and-recovery) の `--load 60 8 4 0 16384 --serial` で旧容量・直列時の現象を調べる。再現時は曲別の読み込み時間と間隔に加え、復号処理の所要時間とスレッドの実行間隔を分けて記録し、既定の容量・並列動作でも起きるか確認する。
- **無音の同期レイヤー**。実機で合成負荷が問題になった場合に限り、区間全体で無音が確定する層の積和を省く効果を調べる。原音位置、小数位相、先読みの消費、不足判定を保ち、再び聞こえる最初の PCM と通常の 1 曲再生の負荷を比較する。
- **計測用ビルドの分離**。[macOS の計測ツール](tools/benchmarks/audio-playback/build.py)で[一時チェックアウトごとの DerivedData](docs/development/README.md#temporary-macos-builds)を指定できるようにする。Windows では [Release のリンクマップ](tools/benchmarks/audio-playback/build.ps1)と[実行時カウンタ](tools/benchmarks/audio-playback/Wait.hpp)で、計測対象の復号・合成処理が使われたことを確認できる範囲を調べる。

## 音声ファイルの入出力

### Windows の AAC で残る課題

- **[ADTS の先頭と短い入力](docs/audio/README.md#aac-lc-import)**。保存して読み戻すと先頭の信号が欠ける場合と、数パケットの入力でヘッダーを取得できても PCM が得られない場合を分けて調べる。同じファイルを別のデコーダーでも読み、欠落が起きる段階を特定する。ADTS には M4A の編集リストがないため、無音を追加すると再生位置に影響する。
- **[M4A の復号長](docs/audio/README.md#m4a-export)**。Media Foundation が前後の余白を含めて返す場合に、元の区間を特定できる条件を調べる。[同じファイルを両 OS で復号](docs/audio/README.md#cross-platform-codec-checks)し、編集リストを適用済みの出力を二重に切り詰めないようにする。

### MP3 の不規則な入力

- **音声の先頭**。ID3v2 のサイズに含まれないゼロ埋めや連続するタグがあると、[逐次復号](docs/audio/README.md#mp3-decoding)は形式を明示しても失敗し、一括復号では Info の 1 パケット分だけ長くなることがある。実素材で必要になったら、情報取得・一括復号・逐次復号で先頭位置をそろえ、探索量を制限する。
- **音声の終端**。末尾を 1 バイト削ると、一括復号で短い Wave が返ることがある。LAME の余白に欠損が収まると、1 パケット欠けても復号後の長さだけでは検出できない。[逐次復号の終端検査](Test/Test_MP3Reader.cpp)を一括復号にも適用する範囲を、正常な VBR や末尾タグとの互換性、総数のない長尺素材の走査コストから決める。

### `AudioDecoder` と `Wave` の拡張候補

- **メタデータ**。ID3、Vorbis Comment、FLAC、M4A の曲名・アーティストなどを共通に扱う範囲を決める。[`GetAudioInfo()`](Siv3D/include/Siv3D/AudioDecoder.hpp) の軽さを保ち、カバー画像の取得や全体走査が必要な平均ビットレートの計算は個別に選べるようにする。
- **ループ情報の書き出し**。[読み込み時の区間](docs/audio/README.md#embedded-loop-intervals)を WAV の `smpl` と Vorbis・Opus・FLAC のタグに保存する場合、レート変換時の端点の丸め方を決め、再読み込み後の反復位置を検証する。
- **原音の一部だけを `Wave` に復号**。プレビューや切り出しに[逐次復号器](docs/audio/README.md#streaming-playback)を再利用し、区間の両端と末尾の PCM を全復号後の切り出しと照合する。長尺の Opus・MP3 では初回の遠距離シークと再訪のコストを分けて測る。
- **AAC-LC の逐次再生**。[Windows の先頭と復号長](#windows-の-aac-で残る課題)を先に調べる。同じ ADTS・M4A を両 OS で開き、先頭・シーク先・末尾が同じ原音フレームを指す条件を明確にする。

### 保留中の形式と追加候補

- **macOS の MP3 保存は保留**。
- **既存形式の拡張**。M4A 内の ALAC、浮動小数点 PCM の AIFF-C 保存、Ogg FLAC を用途に応じて検討する。コンテナを共有する場合は読み込み時の識別と保存時の既定形式を分けて決める。
- **複数の音声ストリームと多チャンネル入力**。[Ogg](docs/audio/README.md#ogg-vorbis-and-opus) の連結・多重化に対応する場合は、ストリームの選択と途中でのレート変更をどう扱うか決める。3 チャンネル以上の入力では、ステレオへの変換と各チャンネルを保持する用途を分けて検討する。
- **WMA**。[`AudioFormat`](Siv3D/include/Siv3D/AudioFormat.hpp) の列挙値だけでは入出力できない。対象 OS と必要な互換性を先に決める。

## `Siv3D/include/Siv3D/JSON.hpp`

### 入力検証

- 厳密な JSON 構文検査を必要とする用途には、コメントの受理と重複キーの扱いを選べる API が必要。深さ・入力サイズ制限とストリーミング対応は、想定する非信頼入力の規模から設計する。通常の DOM 読み込みとバリデータを混同しない。

### 符号が異なる整数の比較

- 同梱の `ordered_json` が符号なし整数を符号付きに変換して比較するため、`JSON::Parse("[-1]") == JSON::Parse("[18446744073709551615]")` が true になる。入れ子と大小比較の整合も考慮し、基盤ライブラリ側で符号の異なる整数同士を比較する処理を見直す。

### 保存時の既存ファイルの保護

- `save()` / `saveMinified()` に [AtomicFileWriter](docs/filesystem/binary-file-io.md#単一ファイルの原子的な保存) を使うか決める。親ディレクトリの自動作成を維持しつつ、失敗時の既存ファイル保護と、リンク・置換時の属性に関する互換性を検討する。

### BSON の互換性と検証

- 同梱ライブラリは `INT64_MAX` を超える `uint64` を BSON の型コード `0x11` で出力するが、標準では Timestamp を意味する。既存の往復互換性と外部 BSON 実装との相互運用を分け、拒否・文字列化・明示的拡張のいずれにするか決める。
- BSON reader は document length を読み捨て、文字列終端や boolean のバイト値の検証も十分でない。厳密なバイナリ入力検証を保証するなら、上流の対応状況を確認し、基盤 parser の更新または修正として扱う。ラッパ側で別の BSON parser を重ねない。

### 参照と例外の契約

- 子要素は親を所有しない参照。親の寿命終了や object/array の構造変更後に使うと無効になる。安全な長期保持は `clone()` で行えるが、所有する `JSON` と借用する view を型で分ける設計は別途検討する。常時 shared ownership を追加する前に費用と既存 API への影響を評価する。
- 編集・flatten・書式化・バイナリ出力などは基盤ライブラリの例外を返す一方、Parse/Load/get 等は `Error` へ変換する。例外体系を統一する場合はユーザー定義 serializer / reader の例外も含めた境界を決める。

## `Siv3D/include/Siv3D/XML.hpp`

- 文書の新規作成と編集を追加する際は、読み取り専用の要素や走査範囲が共有する文書の寿命を維持する。要素の削除や移動後に既存の参照をどう扱うか、混在するテキストのどこを置き換えるかを先に決める。

## `Siv3D/include/Siv3D/Network.hpp` / macOS の到達性

- `HasInternetConnectivity()` は同期問い合わせの動作を維持するため、非推奨の `SCNetworkReachability` の2呼び出しに限って警告を抑制している。[Apple の移行方針](https://developer.apple.com/documentation/systemconfiguration/scnetworkreachability-g7d)に沿って `NWPathMonitor` へ移行する際は、監視の開始・終了、初回通知前の戻り値、更新の同期、IPv4 / IPv6 と VPN の扱いを決める。呼び出しごとの監視生成や通知待ちをフレームループへ持ち込まない。接続成否は実際の通信結果で判断する既存契約を維持する。

## HTTP クライアント

- Windows 10 1709・11 と最低対応版を含む macOS で、[配布前の確認](docs/network/README.md#配布前の確認)を行う。既定の証明書検証、実際の DNS 遅延時の中止と終了、配布依存、Release での接続再利用と低速保存時のフレーム時間を確認する。
- Windows ではシンボリックリンクを作成できる環境で `AtomicFileWriter.RejectLinkedFile` と `ZIPDisk.RejectLinkedParent` を実行する。
- [multipart 送信と SSE](docs/network/proposals/http-client.md) は利用例に応じて個別に採否を決める。

## `Siv3D/include/Siv3D/Keyboard.hpp` / macOS の入力

- JIS / US の記号キーの対応を配列に合わせる。現在の変換表には `;`、`:`、`=`、`^`、`@`、括弧などの不整合があり、`0xDE` は未割り当て。`0xDC` の backslash / yen の統合も、JIS の `]` と yen の区別までは解決しない。物理配列と入力ソースのどちらで判定するか、切り替え・複数キーボードをどう扱うかを先に決める。既存 Input コードの意味と保存済みキー設定との互換性を維持する。
- Caps Lock の物理的な押下とロック状態の公開契約を分けて検討する。Fn / Globe は通常のキーイベントと同じではなく、`flagsChanged:` と OS のショートカット設定を含めた設計が必要。単にトークンを追加して対応済みとはしない。
- 1 フレーム内の押下・解放の取りこぼし対策は、イベント蓄積と `down()` / `up()` の同時成立の契約を決めてから行う。入力ソース変更後のキー名更新、メディア・輝度キーの収集も別途設計する。

## [TextInput](Siv3D/include/Siv3D/TextInput.hpp)

- [UpdateText()](Siv3D/src/Siv3D/TextInput/SivTextInput.cpp) で、挿入しない改行の前後で書記素境界を補正すると、後続の入力が既存の文字を飛び越える。`SingleLine` で `U"🇯🇵"` の先頭に `U"\U0001F1FA\r\U0001F1F8"` を同一フレームに入力すると、地域指示記号は U・J・S・P の順になり、カーソルは 4 に移る。改行を除いて一括挿入した場合と同じ `U"🇺🇸🇯🇵"`、位置 2 になるよう修正する。`\u2028` でも再現する。[回帰テスト](Test/Test_TextInput.cpp) では、削除操作の前に書記素境界を補正する既存の挙動も保つ。
- GUI 基盤の見直しとテキスト入力以外の GUI 部品の整備を進めた後、[テキスト編集の設計案](docs/window/proposals/text-editing.md) を単行の自作入力欄と SimpleGUI の両方で試す。書記素単位の移動、範囲選択、選択の置換、コピー・切り取り・貼り付け、入力先の切り替えを優先する。
- [Clipboard::SetText](Siv3D/include/Siv3D/Clipboard.hpp) で書き込みの成否を `bool` で返す。切り取り時の削除と作例のコピー完了表示は成功時だけ行う。
- [ゲームとチャットの切り替え](Test/Manual/TextInput.md) では、Windows 11 の Microsoft IME と macOS 標準の日本語入力（ライブ変換 OFF）で全画面の候補表示を確認済み。Windows は部分確定と変換中のフォーカス復帰、macOS はライブ変換 ON での全画面の候補表示と Cmd+Tab 後の復帰を確認する。
- 変換中の入力ソース変更、異なる表示倍率の画面間の移動、Google 日本語入力・ATOK・中国語・韓国語での候補表示とキー処理、欧文のデッドキーを使った手入力を確認する。
- 再変換に必要な本文・選択・文節位置の OS との同期を、アプリ内の選択置換とは別に検討する。Windows では TSF のテキストストアを候補とする。候補一覧の自前描画は標準表示で解決できない用途が出たときに再検討する。

## `Siv3D/include/Siv3D/Window.hpp` / macOS のスクリーン座標

- 全画面中に OS の表示倍率・解像度・リフレッシュレートを手動変更し、設定の保持と入力位置を確認する。外部モニターの切断後に枠をドラッグし、物理的な再接続後のサイズ維持、ホバー、クリック、実キーのショートカットを[実機で確認する](Test/Manual/SceneHighResolution.md)。
- macOS の `Cursor::ClipToWindow()` は現在設定値だけを保持する。実際の移動制限を実装する際は、ダイアログの表示中やアプリの非アクティブ時に制限を解除し、ゲームにフォーカスが戻ってから再適用する。
- 最小サイズ設定後に異種 DPI 間を手動移動し、枠ドラッグの下限が backing pixel 指定を維持することを確認する。上下・左右配置の連続ドラッグとポインター座標も目視確認する。手順は [手動テスト](Test/Manual/SceneHighResolution.md) に集約する。

## `Siv3D/include/Siv3D/Scene.hpp`

### 描画の境界・失敗時の検証

- 有効な MSAA 列挙値が GPU 非対応となる環境で、`SceneMSAA.invalid_or_unsupported_preserves_scene` による `Error` と以前の状態の維持を確認する。
- Intel iGPU の `ScenePresentation.D3D11.scaling_filter_and_buffer_reuse` では、2×2 シーンを 750×750 に Nearest 拡大した境界が 1 ピクセル左に寄る。D3D11 のテクスチャ座標精度と照合し、厳密一致を保証するか、観測位置を見直すか決める。Linear・MSAA resolve・バッファ再利用とは切り分け、許容差を一律に緩めない。
- GPU 確保失敗後の状態維持と再試行を、D3D11 の確保段階と実際に確保が失敗する環境で検証する。Metal の [Configure / MSAA](Test/Test_SceneAllocationFailure.cpp)・[Window → Scene](Test/Test_WindowSceneSync.cpp) の失敗注入検査とは区別する。

### 残る手動確認

[共通プログラム](Test/Manual/SceneHighResolution.md) を使い、確認した設定・操作・モニター条件だけを完了扱いにする。描画、ホバー・クリック、復帰位置・寸法、SceneConfig の維持を確認する。

| 対象 | 未確認の条件・組み合わせ |
| --- | --- |
| Windows / D3D11 | 全 6 設定 × API / Alt+Enter 往復・混在の目視網羅。特に Fixed / SceneSize と PixelArt の異種 DPI 移動、最大化・最小化復元。真上・真下の独立配置、全画面中の複数回モニター移動後の復帰 |
| macOS / Metal | 異種 DPI 移動、最大化・最小化復元、全画面。実キーの Control+Command+F、メニューと緑ボタンの実クリック（緑ボタンは最大化） |
| 両方 | OS 倍率変更、横長・縦長・シーンより小さいウィンドウへの連続リサイズ、右ドラッグ中の解像度方針切り替え |

## Renderer2D / 影と光彩

- **NVIDIA / D3D11 での `drawGlow()` の一時的な増光（低優先度）**。黒地の RGBA8・4× MSAA で、中心を半画素ずらした 4×4 の正方形を 2 倍表示で多数描く。白い光彩（`blur = 0.0625`）に不透明な黒い本体を重ねると、まれに隣り合う 2 辺が 1 フレームだけ明るくなる。
  [再読み出しと再 resolve](docs/renderer2d/README.md#comparing-2d-effects)で結果は変わらず、MSAA の一部のサンプル値にも差がある。実際のアプリでちらつきが問題になったら、通常描画と単純な加算描画を対照に、水平・垂直位置を独立に変えて GPU・ドライバーによる差を調べる。
- 細線や小円の揺れが目立つ場合は、[移動とぼかし幅の変化を分けて検証する](docs/renderer2d/proposals/shadow-and-glow.md#動かしたときの安定性)。
- [影と多色光彩の記録共有、枠線の光彩、内側の影](docs/renderer2d/proposals/shadow-and-glow.md)は、既存 API での負荷や表現上の制約が具体化したものから再検討する。

## Renderer2D / レンダーステート

- [D3D11 のサンプラー](Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/SamplerState/D3D11SamplerState.cpp)は `ComparisonFunc` を設定するが、比較用フィルタを選択していない。`SamplerState::compareFunction` を使う比較サンプリングが意図どおり動くか実機で確認する。

## Renderer2D / Triangle・Quad の JoinStyle

- 実アプリの描画負荷で CPU コマンド投入と GPU 実行を個別に計測する。形状生成のマイクロベンチマーク倍率を FPS や GPU の速度向上率として扱わない。

## Renderer2D / 組み込みシェーダ最適化

- **低優先度**。WARP の `MSDFFont.atlas_dimensions` で Print 用シェーダの比較が失敗する。同じグリフを 128×128 と 768×256 のアトラスから描画すると、線形サンプリングの微小な差が coverage の平方根で増幅され、最大 11/255 の差が出る。現行の 1 階調許容を維持し、実際の Print 表示で画質上の問題が確認された場合に描画方法を再検討する。
- [D3D11 / Metal 統合計画](docs/renderer2d/proposals/shader-optimization-plan.md)の初期 3 段階（A2 Truchet、A1 Pattern 色加算、A4 MSDF 除算）は、D3D11 の変更前後の描画 A/B、両バックエンドの GPU 時間評価を残している。中間命令の削減を実行時間の改善率とみなさず、描画比較と安定した反復計測を踏まえて最終判断する。新たな最適化の着手前には方針・変更箇所・期待結果を説明して承認を得る。
- Truchet の配置分岐は D3D11 の `[branch]` を先に測り、Metal に同じ変更が必要とは仮定しない。
- Triangle の skew 共通化と Weave の微分共有は画質差を評価してから判断する。Pattern UV の VS 移動、背景色・MSDF 寸法の CPU 前計算、Metal の half / アドレス空間変更は、残る負荷と互換性・状態管理の費用を根拠に再評価する。
- Windows の起動時の全シェーダ再コンパイルと保存は開発中は維持する。安定後にコンパイル済みシェーダへ移行する際、配布バイナリの生成・更新漏れを防ぐ手順を同時に整える。Metal の初回 PSO 費用は別途計測し、頻出組み合わせの事前生成、必要なら Binary Archive を検討する。

## `Siv3D/include/Siv3D/Quaternion.hpp`

### Squad 補間

- `squad()` と制御点生成 API の引数構成を設計する。
- 毎回制御点を再計算せず、補間区間ごとに制御点を再利用できる形にする。
- DirectXMath の `XMQuaternionSquad()` と `XMQuaternionSquadSetup()` の利用を前提にする。
- 単位クォータニオンの事前条件、符号の選択、補間係数をクランプするかを明文化する。
- 出力参照形式にするか、制御点を保持する専用型を導入するかを決める。

## `Siv3D/include/Siv3D/Mat3x3.hpp`

### 3D 回転した平面の射影行列生成

- [ポストカードの手動テスト](Test/Manual/ScopedQuadWarp2D.md) では、矩形を Quaternion で回転し、四隅を透視投影して `TryHomography()` に渡す処理を呼び出し側で組み立てている。矩形・3D 回転・焦点距離・表示中心から行列を生成するヘルパーの必要性を評価する。API 名・配置・採用は未決定で、具体案は `docs/renderer2d/proposals/` にまとめて採否を判断する。
- `ScopedQuadWarp2D` の描画状態管理と行列生成の責務を分け、回転中心、座標系・回転順、焦点距離、同次座標 W が 0 以下になる場合や退化時の失敗契約を決める。四隅からホモグラフィを解く方法と回転・射影から直接行列を作る方法を、計算量と既存 API の再利用の観点で比較する。頻繁に呼ばれる処理へ例外入力対策を追加する場合は事前に承認を得る。

## `Siv3D/include/Siv3D/Mat4x4.hpp`

### 値返しの行列分解

- `decompose()` の結果を値で返す API を検討する。
- scale, rotation, translation と成功・失敗を表現する戻り値用の型を設計する。
- 既存の出力参照形式を canonical implementation とするかを決める。

### 法線変換

- 線形部分の逆転置による法線変換 API を設計する。
- 特異行列の場合の結果と、変換後に正規化するかを決める。
- 単一法線とストリーム変換の両方が必要かを検討する。

### View / Projection 行列

- Look-at、透視投影、正射影の生成 API を設計する。
- 左手・右手座標系、深度範囲、Reverse-Z の規約を Camera3D と合わせて決める。

### 平面に対する反射

- `InfinitePlane` の実装後に `Reflect()` の追加を検討する。
- 平面の正規化を事前条件にするか、関数内で正規化するかを決める。

### 平面への影

- 点光源と平行光源を区別する `Shadow()` API を設計する。
- DirectXMath に渡す光源ベクトルの w 成分を、点光源では 1、平行光源では 0 とする契約を明文化する。

## `Siv3D/include/Siv3D/Mesh3D.hpp`

### Mesh3D 系の重点点検

- [モデリングの作例](docs/mesh3d/README.md#executable-manual-tests)から、単体生成、Builder での連続追加、Assembly の配置・焼き込み、OBJ 出力までを通して点検する。呼び出し方や失敗時の扱いを簡潔にできる場合は、互換性を破る変更も候補とする。
- 形状ごとに、寸法や分割数の境界での面の向き、縮退、法線・接線、UV の連続性を確認する。配置や合成後の数値範囲と失敗時の既存データの扱いも比較し、共通化の効果と生成コストを評価する。

### API 表面の整理

- `Plane` / `Grid` の UV、Box 系の scalar / vector と UV mapping の組み合わせを options へ集約するか、実利用コードと宣言数を比較して決める。単に型数を増やすだけの options 化は行わない。

### Builder の配置入力と失敗

- `Mesh3DPlacement` は変換後の行列だけを保持するため、元の `Quaternion` が単位長かどうかは配置付き add 関数で判別できない。構築時の検査の要否、許容誤差、失敗の伝え方と追加コストを検討する。
- 大量の add 結果を逐次検査する用途向けに、最初の失敗を収集する外部ヘルパ、builder の診断 sink、現状の `Mesh3DAddResult` のどれが最小かを実利用コードで比較する。builder が暗黙に失敗状態を持つ設計は、再利用時の状態を増やすため慎重に扱う。

### 点列入力の準備と厳密性

- `Revolve` の微小な開口リングで生じ得る縮退三角形の追加検査は、実際の影響と検査コストを確認してから採否を決める。
- サンプリングした曲線の連続重複点除去と円形断面生成を、2D geometry / 点列 utility として提供できるかを先に調べる。
- `Extrude`、`Loft`、`Sweep` で連続重複点を一律に自動除去する案は、入力ミスを隠すこと、属性対応をずらすこと、追加コストを伴うため採用しない。必要なら明示的な前処理 API とする。

### 端面制御

- `Cylinder`、`Cone`、`ConicalFrustum`、`Extrude` で、始端・終端を選択的に生成しない用途を評価する。
- `BoxShell::openFaces`、部分 `Revolve` の `CloseEnds`、`CloseRing`、`CloseBottom` はそれぞれ異なる位相操作である。名前だけを統一せず、各操作の意味と組み合わせを整理してから型を設計する。
- `Mesh3DEndCaps` を他の generator へ流用する場合、経路の始端・終端という意味が底面・上面などの固有名より明確かを確認する。名前だけを統一するためには使わない。
- 追加する場合は cap の winding、法線、UV、hard edge、頂点・三角形数、および Builder の失敗時非変更保証を既存規約に合わせる。

### 利用例

- OBJ / MTL で相対テクスチャパスを使う例は、Doxygen と将来の manual test のどちらに置くか決める。
- `Cylindrical` / `Spherical` の配置例、および接合部には `Box`、露出部には `ChamferedBox` / `RoundedBox` を使う指針は、サンプル拡充時の候補とする。

### 入力形式と追加候補

- `Image` overload を追加する場合は、チャネルまたは輝度変換、正規化範囲、Y scale / offset、行方向、HDR 入力の範囲を決める。
- 扇形・扇形環は既存の `Circle::pieAsPolygon()` / `arcAsPolygon()` を優先する。未三角形化の円弧点列が必要な用途だけを、`outer()`、`PointsPerCircle`、`CurveQuality` と比較して評価する。円弧単体の分割数指定、角度の基準、全周と開弧の端点規約の不足が実証されるまで新 API は追加しない。
- double-sided plane、torus arc、torus knot、superellipsoid は利用例が明確になった時点で評価する。
- `RegularPrism` は `Extrude()`、rounded cylinder は `Revolve()` での代替を優先する。

### レンダリング層への依存

- 3D レンダリング側の設計が固まるまで、`Mesh3D::draw()` は追加しない。
- レンダリング統合時に `Vertex3D` の GPU レイアウト、頂点カラー、index の上限と primitive-restart 値、CPU メッシュと GPU リソースの責務を再確認する。
  - 1 モデル内の複数色・材質という実利用要求を、頂点カラー、submesh / material range、別のモデル層のどこで表現するか決める。`Vertex3D` への color 追加を前提にしない。
### 低優先度のレビュー残件

- `append()` が入力ごとに O(triangle count) の `validate()` を行うコストを、信頼済みメッシュを大量合成する実例が出た時に再評価する。
- default 引数と scalar overload、`Shape2D` からの Extrude / Sweep は、実利用上の不足が確認された場合に API 全体として設計する。

### OBJ 入力

- Wavefront OBJ の入力 API を設計して実装する。
- OBJ の位置、UV、法線の独立したインデックスを `Vertex3D` の単一インデックスへ統合する規約を決める。
- 材質ライブラリ、複数オブジェクト、材質割り当てを扱う前に、材質情報を持たない単一メッシュである `Mesh3D` とは別のモデルまたはシーン層を設計する。

### 変形・編集

- Tube の経路点別 radius と Sweep の経路点別 scale / twist で表現できない、生成後メッシュに対する汎用変形の責務を再評価する。法線・接線の再計算、部品範囲との関係、および bend 用経路生成との役割分担を先に決める。
- 頂点溶接、フラット・スムーズ境界の分割、細分割などの編集機能を検討する。

## `Siv3D/include/Siv3D/Mesh3DAssembly.hpp`

### 組立データの利用と編集

- 登録順に依存しない reparent や部品削除は、実利用で必要性を評価してから追加する。ID の安定性、古い ID の扱い、子の扱い、再利用ストレージと階層走査のコストを同時に設計する。
- 形状内の側面・端面などへの材質割り当ては v0.8.1 以降に再評価する。三角形への材質割り当てを先に設計し、generator の面役割はその後に検討する。
- 部品 ID と入力輪郭・経路区間を関連づける明示的な診断、および接触・間隔の期待値を指定する開発時検査を設計する。

### モデリング支援の機能候補

API 名や実装方針は未確定。寸法・配置・配色の変更時に、記述量と修正漏れが減るかを評価する。

- **取り付け座標系の未対応用途。** 空間曲線の端面について、経路に沿った断面軸の輸送と取り付け座標系の受け渡しを評価する。平面経路のレシピで使う一定の断面軸を一般化しない。専用の AnchorID や文字列検索は、通常の戻り値構造体と既存の Align / SweepOptions で不足する契約が実証されてから検討する。`setMesh()` による自動追従や常時評価する制約機構は前提にしない。
- **優先: モデリング用の診断。** [プレビューガイド](docs/mesh3d/preview.md) の接写・部品選択を使い、意図した接触・支持・通行空間の検査を評価する。部品の同一性は名前でなく PartID で保持する。頂点の存在だけで開口を判定せず、対象の面や線分との交差を使う検査を、既知の正常・異常入力で確認する。Siv3D の描画 API を先行確定せず、開発用の補助ツールとして設計する。
- **次点: 別 Assembly への部品一式の組み込み。** 同一 Assembly 内の再利用には `cloneSubtree()` を使う。別モデルへの組み込みは、まず通常の C++ 関数で Assembly に部品を追加し、根と関節の ID を返すレシピを試す。不足する場合に、別 Assembly からの取り込み、MeshID / MaterialID / PartID の対応、繰り返し取り込む際の共有データの重複防止と材質の置換範囲を設計する。単体メッシュの登録・配置を一度で済ませる便利関数は、既存の共有形状利用を損なわないかを見てから判断する。
- **v0.8.1 以降: 1 つの形状内の面ごとの材質。** 立体的な装飾は独立した部品として表現し、単なる塗り分けでは重ねた薄板を必要としない表現を検討する。箱の面、面取り部分、円柱の側面・端面を題材とし、三角形の番号に依存せず材質を割り当て、分割数変更後も意味を保てることを評価する。generator の面識別と、Assembly / bake / OBJ の材質範囲の責務を合わせて設計する。

色違いは現在の MaterialID と `setMaterial()`、等間隔配置は通常のループ、左右反転は親 Part の鏡映で表現できる。専用のパレット型・配列配置 API・対称モデリング API は、これらで不足する具体例が出るまで追加しない。

## Mesh3D モデリング支援の設計検討

- 開いた格子曲面の公開契約は未確定。[格子曲面の試作案](docs/mesh3d/proposals/open-grid-surface.md)を基に、出力領域の再利用、対角線、UV、hard edge、HeightField との共有範囲を検討する。閉曲面・極点・自己交差修復を同時に扱わない。
- 面の材質割り当ては v0.8 の作業対象から外し、v0.8.1 以降に再評価する。再開時は [面ごとの材質設計案](docs/mesh3d/proposals/face-materials.md) の比較ケースで内部表現を評価する。三角形への割り当てと generator の面役割を分離し、形状差し替え時と bake / export の契約を決めてから公開型を追加する。
- 軸からのフレーム生成、誤差による分割数指定、形状登録と部品追加の一体化は保留する。既存の quaternion / quality API とサンプルのヘルパーで不足する根拠を先に確認する。Builder の暗黙の失敗状態は追加しない。
