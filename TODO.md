# Implementation TODO

実装を保留している API や、設計判断が必要な項目を記録する作業補助ファイルです。

- 公開ヘッダごとに、関連する項目をトピック単位でまとめます。
- 実装に着手できるよう、保留理由と決めるべき契約を記録します。
- 実装とテストが完了したトピックは、このファイルから削除します。
- 完了項目の履歴は残さず、未完了項目だけを維持します。

## AI エージェントによるアプリ開発支援

- **開発効率の評価**。短い作例、入力を伴うゲーム、ファイル処理で、初回成功率、API 調査量、修正回数、検証の待ち時間を測る。
- **Windows の MP4 出力**。[単独作例の連続収録](docs/time/frame-capture.md#連続収録)に Media Foundation の利用を検討する。
- **API の発見と誤用防止**。[公開ヘッダ](Siv3D/include/Siv3D.hpp)の宣言・Doxygen と作例を、用途や型名から少量ずつ引けるようにする。宣言だけでは分からない対応状況、v0.6 との差、コンパイルを通る誤用の案内をアプリ制作用のエージェントスキルでどう補うか検討する。

### デモ収録・リプレイ・比較

- **アプリからの動画書き出しと実時間録画**。画像を渡して動画を作る API の公開範囲を検討する。実時間録画では処理が追いつかない場合のコマ落ちと音声同期の扱いを決める。
- **入力と再現性**。入力の変化、乱数シード、物理ステップと描画フレームの対応を記録する。長押しなど実時計を使う入力の扱いを決める。[物理ワールドの復元](docs/physics2d/design.md#更新とコールバック)に依存せず、同じ条件での再生時に得点・イベント・座標が最初にずれた箇所を特定する。
- **比較と性能計測**。同一コマの画像差分、動画の同期再生・コマ送り、イベントへの移動を共通化する。性能は収録と別に測り、[FrameMetrics](Siv3D/include/Siv3D/FrameMetrics.hpp) の描画回数・三角形数・CPU 時間を集計する。GPU 実行時間は CPU 側の待ち時間と区別して取得方法を検討する。

## `Siv3D/include/Siv3D/Profiler.hpp`

- [フレーム計測](Siv3D/src/Siv3D/Profiler/CProfiler.cpp)で最初の `userUpdateTimeUs` は開始時刻が未記録のため、ループ開始前の処理時間を含む。自動集計では `frameIndex == 0` を除外し、初回の計測値の扱いを決める。

## `Siv3D/include/Siv3D/PCG64.hpp`

- [シード列用コンストラクタ](Siv3D/include/Siv3D/detail/PCG64.ipp)が `DefaultRNG{ 12345 }` と、非 `const` の `DefaultRNG rng` からの `DefaultRNG copy{ rng };` でも選ばれる。Apple Clang では前者は縮小変換、後者は `generate` がないためコンパイルに失敗する。整数シード・コピーとシード列を区別する制約を検討し、整数リテラルと `uint64` の乱数列、コピー元の状態維持、シード列と保存状態からの構築を確認する。

## `Siv3D/include/Siv3D/DrawableText.hpp`

- [テキストレンダリングの集中検証](docs/renderer2d/text-layout.md)で、縦書きのアンカー指定による計測と描画のずれ、末尾空行の高さが Bitmap と MSDF で異なる問題、省略後の幅超過を解消し、回帰テストを追加する。矩形の高さが 1 行に満たない場合や省略記号だけでも収まらない場合の契約も確認する。

## `Siv3D/include/Siv3D/Anchor.hpp`

- `Anchor::Name` を 9 個の定数以外の値で構築すると、[文字列化](Siv3D/src/Siv3D/Anchor/SivAnchor.cpp)で名前の配列を範囲外参照する場合がある。定数の使い勝手を保ったまま不正な値の構築を防げるか検討し、9 通りの名前と位置の往復を検証する。

## `Siv3D/include/Siv3D/PrintBuffer.hpp`

- [ムーブ元の破棄](Siv3D/src/Siv3D/PrintBuffer/SivPrintBuffer.cpp)で空の `formatData` を逆参照し得る。明示的なムーブと [`Print << value`](Siv3D/include/Siv3D/detail/Print.ipp) の戻り値のコピー省略が行われない場合に、ムーブ先だけが 1 回出力することを確認する。

## Physics2D

- [操作例](Test/Manual/Physics2D.md)を実際のマウスとキーボードで試し、加減速と移動床でのジャンプのタイミング、振り子の切り替え、部品をつかめる距離、上昇気流・引き寄せ・吹き飛ばしの操作感を確認する。
- [Windows x64 の配布条件](docs/physics2d/performance.md#x64-の配布条件)を AVX2 非対応実機か CPU 機能を制限した VM で検証する。対応機で検証した Release 版と実行ファイルの SHA-256 が一致することを確かめ、起動、`Box2D AVX2 available=0`、大量接触時の継続動作を確認する。

## `Siv3D/include/Siv3D/Trail.hpp`

- 多層描画の負荷が問題になったら、[帯の構築と転送の費用](docs/geometry2d/trail.md#帯の接合と描画費用)を分けて測る。構築が支配的な場合、幅で変わる接合やユーザー関数の評価回数を保ちながら、層間で共有できる計算を検討する。
- 転送が支配的な場合、Renderer2D の[書き込み専用バッファ](docs/renderer2d/README.md#measuring-cpu-writes-to-upload-buffers)へ直接生成する効果を検証する。可変の出力数とバッチ境界を扱う複雑さに見合うかで採否を決める。

## `Siv3D/include/Siv3D/LineString.hpp`

### 可変幅・先細りの GPU 描画

- [Trail の接合と描画費用](docs/geometry2d/trail.md#帯の接合と描画費用)を参考に、LineString / Bezier2/3 / Spline2D の可変幅描画 API を設計する。
- 幅配列と点列の対応、弧長と時間による補間の違い、幅 0・負の幅、重複点、接合部と線端、閉じ目の契約を決める。内側の反転や半透明の重複をどこまで許容するか、テクスチャ座標と再利用可能な生成処理も含めて評価する。
- 既存の一定幅描画へ分岐や幅補間の費用を加えず、再利用可能な作業領域と直接頂点生成を使う。

## `Siv3D/include/Siv3D/Shape2D.hpp`

- パーティクルにも使える図形の種類を増やす。花びら、葉、破片などを候補に、既存の図形の変形で十分なものと専用の生成関数が役立つものを[粒子の作例](Test/Manual/ParticleSystem2D.md)で見極める。
- `Texture` に変換した塗りと枠（`Arg::thickness`）の両方で、縮小時の見分けやすさ、回転の中心、速度に向きを合わせたときの見え方を確認し、各図形の原点と基準方向を決める。

## アニメーションの記述支援

- [指定時間で到着する補間](docs/time/proposals/animation.md#指定時間で到着する補間)の専用型 `Tween<T>` は保留。`KeyframeTrack` や `Timing` で再指定・即時反映・終了判定が複数の用途で重複する場合に再検討する。

## `Siv3D/include/Siv3D/PointsPerCircle.hpp`

- **優先して確認**。大きな分割数を指定したとき、[Circle::asPolygon()](Siv3D/src/Siv3D/Circle/SivCircle.cpp) と [Ellipse::asPolygon()](Siv3D/src/Siv3D/Ellipse/SivEllipse.cpp) で 16 ビットの添字が周回し、範囲外に書き込むおそれがある。生成する頂点数の上限と超過時の扱いを決め、円弧、扇形、角丸矩形でも同じ問題がないか確認する。

## 2D 描画の拡張検討

- [拡張提案](docs/geometry2d/proposals/drawing-extensions.md)の用途・設計条件を基に採否を判断する。対象リリースと実装時期は未定。
- 四隅別角丸枠や Shape2D / Polygon 枠の LineStyle、楕円弧の矢印、LineString / 図形枠の JoinStyle は、自然な退化境界と半透明の見た目、描画の準備費用を比較する。
- 形状生成や複合パスは、保存形状と既存の変換・点列生成で不足する具体的な用途を確認してから設計する。

## `Siv3D/include/Siv3D/Texture.hpp` / `TextureRegion.hpp`

- **角丸の半径**。200×100 の `Texture` を `TextureRegion{ texture }.rounded(80)` で描くと輪郭が崩れる。[テクスチャ全体](Siv3D/src/Siv3D/Texture/SivTexture.cpp)と[部分テクスチャ](Siv3D/src/Siv3D/TextureRegion/SivTextureRegion.cpp)の半径の扱いを揃え、短辺の半分を超える場合と負の値で、戻り値と描画結果を検証する。
- **1 引数の `resized()`**。200×100 の `texture.resized(80)` は 80×40、`TextureRegion{ texture }.resized(80)` は 80×80 になる。長辺指定と正方形指定のどちらに揃えるか、既存の呼び出しと `fitted()` の用途を確認して決める。
- **部分テクスチャの変形順序と境界**。`stretched()` は反転後に正の値を渡すと参照範囲が縮み、拡縮後も元画像の画素単位で UV が動く。どの座標系で各辺を動かすか、幅・高さが 0 または負のときの `fitted()` と再切り出しの扱いも含めて決める。
- **設定と実際の画素形式**。`CreateR8G8B8A8_Unorm_SRGB()` の既定設定や `Grid<Color>` に `TextureDesc::MipmapSRGB` を指定した場合に `isSRGB()` と `format().isSRGB()` が食い違う。BCn を含めて `getDesc()` が返す設定と実際の形式の関係を整理し、Metal と D3D11 で検証する。
- **空のテクスチャ**。`mipSize(0)` は `{ 0, 0 }` を返す一方、`size()` や `mipLevels()` は代替画像の情報を返す。読み込み失敗時の描画とサイズ照会でどこまで代替画像を使うか決める。

## `Siv3D/include/Siv3D/TextureFormat.hpp`

- [画素形式の対応表](Siv3D/src/Siv3D/TextureFormat/SivTextureFormat.cpp)で BC1・BC3・BC7 の sRGB 形式でも `isSRGB()` が `false` になる。通常形式と sRGB 形式の各組で判定を検証する。`Texture::getDesc()` との整合性とは別に、`TextureFormat` 単体で再現する。
- 同じ表で `R8G8_Unorm` の名前が `RG8_Unorm` になっている。`R16_Float` の OpenGL 形式と `R16G16_Unorm` の OpenGL・WebGPU 形式も、チャンネル数と正規化の有無が一致するか確認する。

## `Siv3D/include/Siv3D/Theme.hpp` / SimpleGUI

- [既定テーマ](Siv3D/src/Siv3D/GUI/CGUI.cpp)の `Warm`・`Ocean`・`Forest`・`Sunset`・`Lavender` は `Light` と同じ配色で、`Compact`・`Large` も標準と同じ寸法になっている。プリセットの提供範囲を決め、ボタン、チェックボックス、プログレスバーの表示と判定領域を確認する。

## `Siv3D/include/Siv3D/Emoji.hpp`

- [絵文字の描画](Siv3D/src/Siv3D/Emoji/CEmoji.cpp)で、範囲外のサイズにより画像が空になった場合や `SkCanvas::MakeRasterDirectN32()` が失敗した場合に、無効なキャンバスを参照する可能性がある。`Emoji::CreateImage()`、シルエット、`Texture{ emoji, size }` での失敗時の扱いを決め、サイズの境界を検証する。

## RenderTexture / DepthTexture

### RT 画像処理の追加候補

- [操作候補と重要度](docs/renderer2d/proposals/texture-processing.md#操作の候補と重要度)から、GaussianBlurH/V、輪郭・影・Bloom、custom Blit、mask 生成・複数画像合成を用途別に評価する。重要度 A の全件を採用する前提にはしない。
- Compute は保留。具体的な用途で、書き込み属性・中間画像・最終コピーまで含む利益が導入と保守の複雑さに見合う場合に再検討する。

### 個別描画用のエンジン提供シェーダ（RT 操作とは別途検討）

- [提供形の検討](docs/renderer2d/proposals/texture-processing.md#効果の提供形)を基に、Grayscale / Saturation / ColorMatrix は `ScopedCustomShader2D` に渡せるテクスチャ描画用 PS を候補にする。定数型・slot、PMA と描画色の処理順序、対象となる描画を決める。図形・模様・MSDF 文字へ一つの PS が自動適用できる前提にはせず、通常描画すべてに効果処理の費用を加える設計から始めない。
- RGBShift / 色収差 / Pixelate は region・単位、mask / Dissolve / Displacement / LUT は補助 texture の設定・復元を先に評価する。このシェーダ群と補助 texture API は RT 操作の初期実装の完了条件には含めない。

### 具体的な用途が必要になった時点で再開する拡張

- 3D 描画の深度テスト・共有・参照の要件と合わせて、独立した `DepthTexture` を設計する。最初は単一サンプルの D32_Float を候補とし、色と独立したクリア、シェーダ参照、read-only 利用、reversed-Z の投影・比較・クリア値をそろえる。深度の resolve・Hi-Z の min/max 縮小を色のミップ生成と混同しない。
- 色の描画先配列に任意の深度 1 枚を組み合わせる指定を設計する。色・深度のサイズとサンプル数の適合性を検証し、深度の共有・読み取り専用利用の契約を決める。
- 3D 描画キューの導入時に、clear・ミップ生成・読み戻しが発行すべき保留描画の範囲を決める。現在の 2D Flush を無条件の 2D / 3D Flush に広げず、操作順序と不要な発行の費用を評価する。resolve の明示呼び出し・自動 Flush なしは維持する。
- 異なるブレンドが必要な具体的な MRT パスができた時点で、出力別ブレンド指定を設計する。alpha-to-coverage などパス全体の設定と、各出力のブレンド・書き込みマスクを分離する。

## `Siv3D/include/Siv3D/Image.hpp`

- [Image のアルファ乗算解除](Siv3D/src/Siv3D/Image/SivImage_SIMD.cpp)と [Color::unpremultiplied()](Siv3D/include/Siv3D/detail/Color.ipp) で丸め結果が異なる。例として R=7、A=14 のとき前者は 127、後者は 128 になる。全成分値とアルファ値の組で一致させるか、SIMD を含む処理費用も考慮して決める。
- [整数の寸法を受け取るコンストラクタ](Siv3D/include/Siv3D/detail/Image.ipp)で `Size` への変換が範囲検査に先行し、`(uint64{ 1 } << 32) + 1` を一辺に渡すと 1×1 の画像になる。変換前に範囲外の寸法を除外するか検討し、生成関数の呼び出し有無も確認する。
- [メンバ関数の拡張案](docs/image/proposals/member-functions-and-views.md)を基に、v0.6 の復元と v0.8 の追加を段階的に進める。初期候補は grayscale → mosaic → Gaussian。[view と矩形 copy / fill の共通基盤](docs/image/README.md)へ接続し、各機能で全体画像・ROI・結果画像版を揃える。
- 複数画素を混ぜる処理と非線形の色調補正の追加前に、既存の `IsAlphaPremultiplied` を用いた straight / premultiplied alpha の指定と既定値を決める。近傍 filter では ROI の外側を読む範囲、border、出力の重複、作業領域の再利用を決める。旧 paint / stamp の合成規則は ImagePixel の Source Over と区別して採否を判断する。
- 既存の SIMD 処理の aligned 前提を ROI に持ち込まず、scalar / SSE / AVX2 / NEON と自動 vectorize を比較する。拡縮は既存の stb_image_resize2 経路を優先して評価する。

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

- **Circle arc の線端重複**。[共通ギャラリー](Test/Manual/ImageWriting.md)に記載された GPU キャップの重複を、短い弧・全周直前などで検証し、修正範囲を判断する。Image の一度だけの合成を参照しつつ、GPU 側の独立した作業として扱う。

## `Siv3D/include/Siv3D/JSON.hpp`

### 数値変換と入力検証

- `get<T>()` / `getOpt<T>()` / `getOr<T>()` は数値の範囲を検査しない。`256` → `uint8` は `0`、浮動小数点数から整数への範囲外変換は未定義動作になり得る。既存変換を互換性のため残すか、検査付き API を別に設けるか決める。頻繁に使われる取得処理へ範囲・非有限値の分岐を追加する前に明示的な承認を得る。
- 厳密な JSON 構文検査を必要とする用途には、コメントの受理と重複キーの扱いを選べる API が必要。深さ・入力サイズ制限とストリーミング対応は、想定する非信頼入力の規模から設計する。通常の DOM 読み込みとバリデータを混同しない。

### 保存時の既存ファイルの保護

- `save()` / `saveMinified()` で、一時ファイルを使った原子的な置換により保存失敗時も既存ファイルの内容を保持するか決める。

### BSON の互換性と検証

- 同梱ライブラリは `INT64_MAX` を超える `uint64` を BSON の型コード `0x11` で出力するが、標準では Timestamp を意味する。既存の往復互換性と外部 BSON 実装との相互運用を分け、拒否・文字列化・明示的拡張のいずれにするか決める。
- BSON reader は document length を読み捨て、文字列終端や boolean のバイト値の検証も十分でない。厳密なバイナリ入力検証を保証するなら、上流の対応状況を確認し、基盤 parser の更新または修正として扱う。ラッパ側で別の BSON parser を重ねない。

### 参照と例外の契約

- 子要素は親を所有しない参照。親の寿命終了や object/array の構造変更後に使うと無効になる。安全な長期保持は `clone()` で行えるが、所有する `JSON` と借用する view を型で分ける設計は別途検討する。常時 shared ownership を追加する前に費用と既存 API への影響を評価する。
- 編集・flatten・書式化・バイナリ出力などは基盤ライブラリの例外を返す一方、Parse/Load/get 等は `Error` へ変換する。例外体系を統一する場合はユーザー定義 serializer / reader の例外も含めた境界を決める。

## `Siv3D/include/Siv3D/Network.hpp` / macOS の到達性

- `HasInternetConnectivity()` は同期問い合わせの動作を維持するため、非推奨の `SCNetworkReachability` の2呼び出しに限って警告を抑制している。[Apple の移行方針](https://developer.apple.com/documentation/systemconfiguration/scnetworkreachability-g7d)に沿って `NWPathMonitor` へ移行する際は、監視の開始・終了、初回通知前の戻り値、更新の同期、IPv4 / IPv6 と VPN の扱いを決める。呼び出しごとの監視生成や通知待ちをフレームループへ持ち込まない。接続成否は実際の通信結果で判断する既存契約を維持する。

## `Siv3D/include/Siv3D/Keyboard.hpp` / macOS の入力

- JIS / US の記号キーの対応を配列に合わせる。現在の変換表には `;`、`:`、`=`、`^`、`@`、括弧などの不整合があり、`0xDE` は未割り当て。`0xDC` の backslash / yen の統合も、JIS の `]` と yen の区別までは解決しない。物理配列と入力ソースのどちらで判定するか、切り替え・複数キーボードをどう扱うかを先に決める。既存 Input コードの意味と保存済みキー設定との互換性を維持する。
- Caps Lock の物理的な押下とロック状態の公開契約を分けて検討する。Fn / Globe は通常のキーイベントと同じではなく、`flagsChanged:` と OS のショートカット設定を含めた設計が必要。単にトークンを追加して対応済みとはしない。
- 1 フレーム内の押下・解放の取りこぼし対策は、イベント蓄積と `down()` / `up()` の同時成立の契約を決めてから行う。入力ソース変更後のキー名更新、IME の文字入力、メディア・輝度キーの収集も別途設計する。

## `Siv3D/include/Siv3D/Window.hpp` / macOS のスクリーン座標

- 全画面中の OS 表示倍率・解像度・リフレッシュレート変更と、物理的なモニター切断・再接続を検証する。残った画面で表示・操作を続けられ、再接続後も全画面往復と設定維持ができること。native detach の自動検査とは区別する。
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

## `Siv3D/include/Siv3D/MSL.hpp` / ShaderGroup

- [MSL::FromSource() からの頂点シェーダ作成](Siv3D/src/Siv3D/MSL/SivMSL.cpp)で、エントリーポイントを省略すると `PS` を選ぶ。`VS` のみ定義したソースでは作成に失敗する。HLSL と既定名を揃え、[ShaderGroup のテスト](Test/Test_ShaderGroup.cpp)で頂点・ピクセルそれぞれの明示指定と省略を確認する。

## Renderer2D / レンダーステート

- [ScopedRenderStates2D](Siv3D/src/Siv3D/ScopedRenderStates2D/SivScopedRenderStates2D.cpp) に同じステージ・スロットを 2 回指定すると、破棄後に 1 回目の設定が残る。重複を許すかを決め、元の状態への復元と入れ子を検証する。
- 同クラスで範囲外のスロットを指定すると、`Error` の送出前に適用したブレンドや配列の先行要素が残る。構築に失敗しても変更前の状態を保てるようにし、単独指定と組み合わせ指定で確認する。
- Apple Clang ではビットフィールドを含む `std::bit_cast` を定数評価できず、`SamplerState`・`BlendState`・`DepthStencilState` の `operator ==` を `static_assert` で使えない。実行時のビット比較を保ったまま定数評価に対応する必要があるか検討する。
- [D3D11 のサンプラー](Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/SamplerState/D3D11SamplerState.cpp)は `ComparisonFunc` を設定するが、比較用フィルタを選択していない。`SamplerState::compareFunction` を使う比較サンプリングが意図どおり動くか実機で確認する。

## Renderer2D / Triangle・Quad の JoinStyle

- 実アプリの描画負荷で CPU コマンド投入と GPU 実行を個別に計測する。形状生成のマイクロベンチマーク倍率を FPS や GPU の速度向上率として扱わない。

## Renderer2D / 組み込みシェーダ最適化

- **低優先度**。WARP の `MSDFFont.atlas_dimensions` で Print 用シェーダの比較が失敗する。同じグリフを 128×128 と 768×256 のアトラスから描画すると、線形サンプリングの微小な差が coverage の平方根で増幅され、最大 11/255 の差が出る。現行の 1 階調許容を維持し、実際の Print 表示で画質上の問題が確認された場合に描画方法を再検討する。
- [D3D11 / Metal 統合計画](docs/renderer2d/proposals/shader-optimization-plan.md)の初期 3 段階（A2 Truchet、A1 Pattern 色加算、A4 MSDF 除算）は、D3D11 の変更前後の描画 A/B、両バックエンドの GPU 時間評価を残している。中間命令の削減を実行時間の改善率とみなさず、描画比較と安定した反復計測を踏まえて最終判断する。新たな最適化の着手前には方針・変更箇所・期待結果を説明して承認を得る。
- Truchet の配置分岐は D3D11 の `[branch]` を先に測り、Metal に同じ変更が必要とは仮定しない。
- Triangle の skew 共通化と Weave の微分共有は画質差を評価してから判断する。Pattern UV の VS 移動、背景色・MSDF 寸法の CPU 前計算、Metal の half / アドレス空間変更は、残る負荷と互換性・状態管理の費用を根拠に再評価する。
- Windows の起動時の全シェーダ再コンパイルと保存は開発中は維持する。安定後にコンパイル済みシェーダへ移行する際、配布バイナリの生成・更新漏れを防ぐ手順を同時に整える。Metal の初回 PSO 費用は別途計測し、頻出組み合わせの事前生成、必要なら Binary Archive を検討する。

## `Siv3D/include/Siv3D/BigInt.hpp` / `Siv3D/include/Siv3D/BigFloat.hpp`

### 数値文字列の受理範囲

- 入力互換性に関わるため、以下を拒否するか、既存の受理範囲として公開するかを決める。
  - 両型は埋め込み NUL 以降を無視する。例えば `std::string_view{ "12\0x", 4 }` は 12 になる。
  - BigInt は空文字列、`"-"`、`"0x"` を 0 として受理する。非 ASCII の UTF-32 入力（例: `U"１２"`、`U"12あ"`）も 0 になる。
  - BigFloat は `"nanX"` など NaN 表記の後ろに文字が付いた入力を NaN として受理する。
- BigInt の基数接頭辞・先頭 0（16 進・8 進）や、両型の符号・空白の扱いも含め、コンストラクタと文字列代入で共通の文法を定める。
- 検査を追加する場合は入力走査のコストを確認し、正常入力・不完全な表記・埋め込み NUL・UTF-32 入力を両型でテストする。

### 不正な文字列を代入したときの状態

- 現在は BigInt が例外後に 0 になり、BigFloat は元の値を保持する。両型とも再代入は可能。
- BigInt も元の値を保持する契約へ揃えるかを決める。変更する場合は確保・コピーのコストと例外時の保証を確認する。

## `Siv3D/include/Siv3D/Quaternion.hpp`

### Squad 補間

- `squad()` と制御点生成 API の引数構成を設計する。
- 毎回制御点を再計算せず、補間区間ごとに制御点を再利用できる形にする。
- DirectXMath の `XMQuaternionSquad()` と `XMQuaternionSquadSetup()` の利用を前提にする。
- 単位クォータニオンの事前条件、符号の選択、補間係数をクランプするかを明文化する。
- 出力参照形式にするか、制御点を保持する専用型を導入するかを決める。

## `Siv3D/include/Siv3D/Mat3x2.hpp` / `Transformer2D`

- **カーソル補正と逆変換**。`Transformer2D{ Mat3x2::Scale(0), TransformCursor::Yes }` のように合成行列が非可逆になると、[カーソルの逆行列計算](Siv3D/src/Siv3D/Cursor/CursorTransform.cpp)で `inverse()` の前提条件を満たせない。アサート無効時には [座標の更新](Siv3D/src/Siv3D/Cursor/CursorState.hpp)で NaN を整数に変換する未定義動作を確認した。倍率が 0 になるフレームでの入力の扱いと、復帰時の座標・移動量を決め、描画だけの変換と区別して検証する。
- **中心指定の拡大縮小**。[`Scale(Float2, center)`](Siv3D/include/Siv3D/detail/Mat3x2.ipp) と他の `Scale()`・`scaled()` で平行移動項の丸めが異なる。倍率 `0.4f`、中心 `{ 400, 300 }` などで厳密比較に差が出るため、計算式の統一と回帰テストを検討する。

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

### API 表面の整理

- `Plane` / `Grid` の UV、Box 系の scalar / vector と UV mapping の組み合わせを options へ集約するか、実利用コードと宣言数を比較して決める。単に型数を増やすだけの options 化は行わない。

### Builder の配置入力と失敗

- `Mesh3DPlacement` 付き add 関数は、形状生成後に配置変換を適用している。`Vec3`、offset + quaternion、`Mat4x4` から作られた placement について、非有限 offset、非単位 quaternion、非アフィンまたは非有限 matrix を、既存内容を変更する前に拒否する契約を検討する。
  - `NumericRange` は非有限値や float 範囲外、`InvalidArgument` は非単位 quaternion や非アフィン matrix に使用できる。新しい error code は、呼び出し側が既存分類と区別して処理する必要が確認された場合だけ追加する。
  - 全 transformed add に検証を加える実行時コストを測り、頻繁な追加処理へ例外入力対策の分岐を追加してよいか判断する。
- 大量の add 結果を逐次検査する用途向けに、最初の失敗を収集する外部ヘルパ、builder の診断 sink、現状の `Mesh3DAddResult` のどれが最小かを実利用コードで比較する。builder が暗黙に失敗状態を持つ設計は、再利用時の状態を増やすため慎重に扱う。

### 点列入力の準備と厳密性

- 計算上 0 を意図した `Revolve` の微小な正の端点半径は開口リングになり、float 演算で縮退三角形を生む場合がある。生成三角形の追加検証を行うか、厳密な 0 を要求する現契約と警告だけに留めるか、実行時コストを含めて決める。
- `Polygon` / `Loft` 断面の winding 正規化、サンプリングした曲線の連続重複点除去、円形断面生成を、Mesh3D 固有 API ではなく 2D geometry / 点列 utility として提供できるかを先に調べる。
- `Extrude`、`Loft`、`Sweep` で連続重複点を一律に自動除去する案は、入力ミスを隠すこと、属性対応をずらすこと、追加コストを伴うため採用しない。必要なら明示的な前処理 API とする。

### 端面制御

- `Cylinder`、`Cone`、`ConicalFrustum`、`Extrude` で、始端・終端を選択的に生成しない用途を評価する。
- `BoxShell::openFaces`、部分 `Revolve` の `CloseEnds`、`CloseRing`、`CloseBottom` はそれぞれ異なる位相操作である。名前だけを統一せず、各操作の意味と組み合わせを整理してから型を設計する。
- `Mesh3DEndCaps` を他の generator へ流用する場合、経路の始端・終端という意味が底面・上面などの固有名より明確かを確認する。名前だけを統一するためには使わない。
- 追加する場合は cap の winding、法線、UV、hard edge、頂点・三角形数、および Builder の失敗時非変更保証を既存規約に合わせる。

### 利用例

- `HeightField()` の `Grid<float>` 入力と callable 入力の使い分け、OBJ / MTL で相対テクスチャパスを使う例は、Doxygen と将来の manual test のどちらに置くか決める。
- `Cylindrical` / `Spherical` の配置例、および接合部には `Box`、露出部には `ChamferedBox` / `RoundedBox` を使う指針は、サンプル拡充時の候補とする。

### 入力形式と追加候補

- `Image` overload を追加する場合は、チャネルまたは輝度変換、正規化範囲、Y scale / offset、行方向、HDR 入力の範囲を決める。
- 扇形・扇形環は既存の `Circle::pieAsPolygon()` / `arcAsPolygon()` を優先する。未三角形化の円弧点列が必要な用途だけを、`outer()`、`PointsPerCircle`、`QualityFactor` と比較して評価する。円弧単体の分割数指定、角度の基準、全周と開弧の端点規約の不足が実証されるまで新 API は追加しない。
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
