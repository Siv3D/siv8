# Physics2D の性能と配布検証

[使い方](README.md)に沿って実装したら、[Release で物理更新・通知の処理・描画投入を分けて測る](#release-で再測定する)。
物理更新が重ければ接触を再計算する範囲と並列数、ロードが重ければ形状の共有と事前確保を見直す。

以下は macOS arm64、Apple Clang、NEON での比較例。特記のない計測は単精度、1 worker、60 Hz、4 サブステップ、休眠無効。
通常のゲームでは休眠も有効にして測る。機種・配置・接触数で変わる時間をテストの合否条件には使わない。

## 精度と並列数

既定は**単精度、1 worker、接触再利用あり**。重い場面で [P2WorldSettings](../../Siv3D/include/Siv3D/Physics2D/P2WorldSettings.hpp)
の `workerCount` を 2、4 と変え、遅いフレームも比較する。呼び出し元を含めて最大 32。
Box2D 内蔵のスケジューラを使い、共通の排他制御は[ワールドの生成・破棄](../../Siv3D/src/Siv3D/Physics2D/P2World.cpp)に限る。
独立したワールドは並列に更新できる。同じワールドの更新・編集・所有者の破棄は直列化し、更新中は外部から照会しない。

同梱の C ソースで動的物体の半数を 100 cm 四方の箱の 4 段積み、1/4 を支点で回す長さ 100 cm の棒
（3 rad/s、最大 25 N·m）、残りを重力を受けず 10 cm/s で進む半径 50 cm の円とした。
重力 +980 cm/s²、120 回予熱後に 240 回計測し、順番を変えた 6 試行の中央値（p95）を µs/step で示す。

| 動的物体 | 1 worker | 2 workers | 4 workers |
|---:|---:|---:|---:|
| 64 | 7.4 (7.9) | 9.8 (10.6) | 27.8 (40.5) |
| 512 | 53.5 (61.4) | 44.8 (51.6) | 83.9 (100.3) |
| 4,096 | 402 (452) | 230 (253) | 146 (168) |

4,096 体・1 worker で接触の再利用を切ると 402 → 531 µs。`b2Profile::collide` の平均は 19 → 150 µs。
Box2D 単体で世界位置を倍精度にすると 402 → 458 µs、`transforms` の平均は 58 → 103 µs、移動通知は 40 → 48 B/件。
局所演算と AABB は float のままなので、将来採用する場合も世界位置と局所量の変換を分け、対象近くに原点を置いてから局所量を float にする。

**低速の演出は物理原点の近くに置く。** 100 単位/m、等倍、無重力で X = 409,600 cm から
右へ 10 cm/s で 1 秒間進めると、期待値 10 px からのずれは 60 Hz で −0.625 px、120 Hz で +1.250 px。
更新頻度を上げると 1 回の変位が小さくなり、1 cm/s、120 Hz では同じ位置から動かない。カメラを移動しても物理座標の丸めは変わらない。

## ワールドの事前確保

同じステージを作り直すときは、接触やセンサーの通知が出揃った場面で `world.getCapacityHint()` を保存し、
次回の `P2WorldSettings::capacity` に渡す。元のワールドを破棄しても使え、予約量を超えて成長できる。
`clear()` は作成時の予約量を維持する。物体の所有配列や `step(moves)` の出力配列は利用側で再利用する。

`b2World_GetMaxCapacity` が返す最大接触数は新規接触を探す前の値なので、初回更新後は現在数も使う。
逆引き表には運動学的物体や凸片を含む実際の子形状数を反映する。部品数からの推測や、確保サイズがあふれる外部入力を避けるための設計。

後述の 4,096 体の積み上げで、2 更新後の予約量を使うとワールド作成から初回更新終了までの中央値は 3.40 → 3.16 ms。
別計測では C++ の確保が 57 → 7 回、Box2D が 5,175 → 5,014 回、成長時に解放する領域を含む累積要求量は
19.43 → 9.65 MB。どちらも予熱後 120 回の更新中に追加確保はなかった。

静的地形をまとめて追加するときも `invokeContactCreation` を維持する。静的な正方形 8,192 枚と動的円 32 体で、
接触作成を省いても初回更新終了まで 3.145 → 3.122 ms。さらに `b2World_RebuildStaticTree` を加えると 3.585 ms。
更新済みの静止した円に重ねて静的な円を追加すると、接触作成を省いた場合は再構築しても 120 回後まで Begin が届かなかった。

## 通知と接触照会

- **介入する物体を絞る。** `P2BodyDef::useContactRule` を有効にした動的物体は接触の再利用が無効になる。
  箱を 10 段積んだ山 100 組（5,500 体）で、Box2D 単体の更新は通常 1.236 ms。
  空の PreSolve と再利用無効化を底の 1 体だけに適用すると 1.247 ms、全動的物体では 2.258 ms。
- **受け取る件数を絞る。** 円 5,500 個を同時に床に当て、Contact と Hit の購読を 100 個に 1 個にすると、
  Begin と Hit が各 5,500 → 55 件になった。更新時間の差が小さくても後段の変換と配信は減る。
  `events.hits(player)` は索引を持たず通知を順に探す。多数の組を集計するなら `hit.bodyPair()` をキーに全件を一巡する。
- **衝撃は Hit の `totalNormalImpulse` を使う。** 無重力で 1 kg の回転固定の箱を 400 cm/s で床に当て、反発を 0 にすると、
  1 / 4 / 8 サブステップで 2 点の `normalImpulse` の和は 400 / 0 / 0、総法線力積はすべて 400 kg·cm/s だった。
  衝撃 1,024 件の回収は力積込みで 17.28 µs、利用側で `getContact()` から合算すると 41.46 µs。

継続中の接触は必要な情報だけ照会する。次は更新を除き、出力配列を再利用した比較。

| 目的 | 詳細から抽出・物体ごとに照会 | 専用 API |
|---|---:|---:|
| 床に 256 体、特定の 1 体と接触中か | 28.9 ns | `isTouching(floor)` 7.1 ns |
| 床の 512 接触から相手 256 体を列挙 | 16.5 µs | `getContactBodyIDs(dst)` 2.1 µs |
| 全 4,096 体で 4,096 組を取得 | 94.0 µs | `world.getContactBodyPairs(dst)` 34.7 µs |
| 同じ物体数で接触が 32 組だけ | 21.1 µs | `world.getContactBodyPairs(dst)` 0.24 µs |

全体照会は重複を除く前の形状対の数だけ出力領域を予約する。複合物体では物体対の数を大きく上回る場合がある。
水平床に 64 点で接触する場合、最初の有効な点で判定を終えられる `isGrounded()` は 25.8 ns、
`getGroundContact()` は 34.2 ns。斜面で最も上向きの面を選ぶ場合は接触数に比例する。

## 部品ごとの反発閾値

`P2Surface::restitutionThreshold` は片側だけが指定すればその値、両側が指定すれば小さい方、両側とも省略すればワールドの値を使う。
回転中の箱の両端では接近速度が異なる。反発係数の合成関数には速度が渡らないため、[同梱版のソルバー](../development/third-party.md#box2d)で接触点ごとに判定し、Hit 用の速度は保つ。

箱 5,500 体、14,500 接触、反発係数 0.5、ワールドの閾値 100 cm/s。対応前後の `b2World_Step` の中央値は
個別指定なしで 1,464 → 1,462 µs、対応後に全箱に 10 cm/s を指定した場合で 1,457 → 1,480 µs。
`P2Surface` は 40 → 56 B。生成後は形状の空き領域を使い、`b2Shape` と `b2ContactSim` の大きさを維持した。

上流を更新するときは[材質変更時の接触再計算](https://github.com/erincatto/box2d/pull/1137)に注意する。
子形状ごとに全接触を走査する実装では、1 物体の円 1,024 個が別々の円に接触中に `tangentSpeed` を全件変更すると、
v3.2.0 の約 5 µs から約 3 ms に増えた。[部品単位の一括処理](../../Siv3D/src/Siv3D/Physics2D/P2Surface.cpp)と休眠解除を再確認する。

## センサーと空間検索

- 円を 2 個ずつ持つ 256 体がセンサー内にあるとき、`isOverlapping()` は 4.7 ns、`getOverlapBodyIDs(dst)` は 1.95 µs。
  `getOverlaps(dst)` から空判定や ID の抽出・整列・重複除去を行うと 2.07 / 3.13 µs。
  `P2SensorTracker` は観測時点の物体 ID 集合を比較する。[子形状の切り替わり](box2d-behavior.md#多角形の準備)による一時的な退出を避けられる。
- 円を 1 個ずつ持つ 512 体に加速度を与えるまでの時間は ID 列挙と `findBody()` で 7.88 µs、参照配列を作ると 10.35 µs。
  全物体の生成後に 2 個目の円を追加すると ID の整列が必要になり 19.08 / 12.75 µs に逆転する。比較では部品の追加順を揃える。
- 静的な箱 10,000 個の場面で、点に重なる 16 件からの選択は全件取得 832 ns、`pick` 113 ns。
  円の重なり 9 件では全件取得 707 ns、`hasOverlap` 116 ns、該当なしでは 60 / 74 ns。
  円のキャストは全 16 件で 3.495 µs、最短 1 件で 0.650 µs。大量の候補を途中で打ち切れる場合に差が大きい。

## 形状と部品の数

同じ多角形を繰り返し配置する場合は [P2PreparedShape](../../Siv3D/include/Siv3D/Physics2D/P2PreparedShape.hpp) を共有する。
三角形を個別の島とする `MultiPolygon` と、元の `Polygon` の[自動分割](box2d-behavior.md#多角形の準備)を比較した。
どちらも 1 部品、質量更新は 1 回。密度 1 の動的物体 512 個を静的な床の上に 150 cm 間隔で並べ、準備・生成・更新を別々に計時した。

| 形状（三角形 → 自動分割） | 準備 µs/個（自動） | 片数/体 | 接触数 | 生成 ms | 更新 ms/step |
|---|---:|---:|---:|---:|---:|
| 外接半径 50 cm の正八角形 | 0.92 | 6 → 1 | 2,048 → 512 | 1.087 → 0.242 | 0.167 → 0.053 |
| 100 cm 四方から右上 1/4 を除いた L 字 | 9.49 | 4 → 2 | 2,048 → 1,024 | 0.750 → 0.437 | 0.164 → 0.090 |
| 100 cm 四方の中央に 50 cm 四方の穴 | 14.21 | 8 → 4 | 2,048 → 1,536 | 1.495 → 0.736 | 0.173 → 0.131 |

複合物体は `P2BodyPart` の配列を `createBody` に渡すと、部品追加のたびに質量を再計算せずに済む。
円と正方形を交互に持つ 512 体の生成は逐次追加 → 一括で、2 部品は 0.402 → 0.406 ms、32 部品は 10.57 → 6.80 ms。
列挙は `shapes()` なら先頭からのたどり直しを省ける。256 部品の ID 集計は `shape(i)` の反復で 61.1 µs、`shapes()` で 1.58 µs。

## Release で再測定する

リポジトリ直下からホストに合うコマンドで[統合ベンチマーク](../../Test/Test_Physics2DIntegration.cpp)の更新・描画投入・ID 検索・事前確保を測る。
前節までの個別比較はそれぞれの条件で別途計測したもの。機能テストも含めるときはフィルターを `'--test-case=Physics2D*'` に広げる。

```sh
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Physics2DBenchmark.*'
```

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=Physics2DBenchmark.*'
```

`Physics2DBenchmark.step` のうち 4,096 体の結果を示す。100 cm 四方の箱を 16 段、列間隔 200 cm で積み、重力 +980 cm/s²。
Xcode Release で 120 回予熱後に 240 回計測した中央値（p95）。単位は µs/step。
`step(moves)` は配列を再利用しても ID・位置・角度・入眠の変換を含む。移動通知が不要なら `step()` を使う。

| workers | Box2D 直接 | `step()` | `step(moves)` |
|---:|---:|---:|---:|
| 1 | 433 (476) | 434 (475) | 473 (512) |
| 2 | 237 (267) | 238 (260) | 278 (301) |
| 4 | 147 (177) | 147 (166) | 191 (203) |

- `.draw` のカメラ変換と全 4,096 体の CPU 描画投入は 566 (793) µs/frame。GPU 完了と画面更新を含まない。
  `Graphics2D::Flush()` だけでは頂点・インデックスの書き込み位置が戻らない。計時外で毎回 `System::Update()` を呼び、三角形数も照合する。
- `.findBody` は 4,096 / 65,536 個の ID を固定シードで並べ替え、全件有効と 8 個に 1 個が失効した場合を測る。
  表示値は 1 周の µs。1,000 倍して ID 数で割ると結果の有無の判定と参照解放を含む ns/件になる。
- `.capacity` は生成と初回更新を測る。別途確保を調べる場合は `operator new` と `b2SetAllocator` を分ける。
  `b2World_GetCounters` の `byteCount` はプロセス全体の値。`b2World_GetProfile` と外側の経過時間を併記する。
- 通知変換の費用は同じ通知数で休眠中の接触を増やす試験と、同時衝突で購読数だけ変える試験に分ける。
  16 件ずつ Begin と End を交互に発生させると、休眠接触 0 → 10,000 件で 2.75 → 2.90 µs/step。
  床との距離は 0 と 8 cm を往復させる。移動量を大きくすると広域判定のツリー更新が混ざる。
- 比較時は初期条件・生成順・更新列を揃え、条件の実行順を入れ替える。同一精度の 1 / 2 / 4 workers で
  `b2World_GetStateHash`、ワールド識別子を除く通知列、入眠ステップを照合する。

運動学的物体 10,000 体が眠っていても目標の再指定は約 46 µs/step。追従が不要になったら `stopTarget()` で解除する。
ジョイントの接続管理も生成・破棄時に済ませ、更新時の全件走査を避ける。支点 2,048 個をモーターで回す場面で Box2D 直接 349.1 µs、`step()` 349.3 µs。

## x64 の配布条件

**AVX2 非対応機でも同じ配布バイナリを使えること。** Box2D 3.2 の [simd.c](../../Siv3D/src/ThirdParty/box2d/src/simd.c) が
CPUID で AVX と OSXSAVE、XGETBV で XMM / YMM 状態の OS サポート、CPUID で AVX2 を確認する。
判定をキャッシュし、ワールド作成時に接触ソルバーを幅 8 の AVX2 または幅 4 の SSE2 に決める。Siv3D での再判定は不要。

[Visual Studio](../../WindowsDesktop/Siv3D.vcxproj) では `contact_solver_w8.c` だけに `/arch:AVX2` を付ける。
Debug / Release の実際のオプションと両経路のリンクを確認し、ソース結合や最適化で判定側・共通処理・幅 4 に
AVX 命令が混入しないようにする。Windows x64 の AVX2 対応機で次を実行する。

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=Physics2DSIMD.*,Physics2DBenchmark.step'
Get-FileHash ./WindowsDesktop/App/Siv3D-Test.exe -Algorithm SHA256
```

1. 対応機では通常実行と `b2World_EnableSSE2Fallback` による強制切り替えで、各更新の状態ハッシュと Begin / Hit / End の列を照合する。
2. AVX2 非対応の実機か CPU 機能を制限した VM に、同じリビジョンとビルド済みの `WindowsDesktop/App` を用意する。
   SHA-256 の一致を先に確認し、同じテストコマンドに `-SkipBuild` を付けて実行する。
3. [テストレポート](../development/README.md#windows)で `Box2D AVX2 available=` が対応機で真、非対応機で偽になることと、大量接触時の継続動作を確認する。
   対応機での強制切り替えだけでは起動時や共通処理への命令混入を検出できない。

## Box2D 単体との比較

同梱版は C17、Clang で `-ffp-contract=off`、MSVC で `/fp:precise` を維持する。
単体計測では `-O3 -DNDEBUG -ffp-contract=off` を使用した。C と直接ヘッダを読む C++ の間で精度、
`NDEBUG` と `B2_ENABLE_ASSERT` を揃える。ヘッダ側だけ assert が有効だと `b2InternalAssert` のリンクに失敗し得る。

[公式ベンチマーク](https://github.com/erincatto/box2d/blob/v3.2.0/benchmark/main.c)は v3.2.0 の展開先で CMake の
`Release`、`BOX2D_SAMPLES=OFF`、`BOX2D_UNIT_TESTS=ON`、`BOX2D_BENCHMARKS=ON` とし、
`BOX2D_DOUBLE_PRECISION=OFF` と `ON` を別々にビルドする。macOS の Unix Makefiles ではビルド先の
`bin/test` と `bin/benchmark -b=many_pyramids -t=4 -w=1 -r=1` を使う。CSV は実行ディレクトリに出るので一時領域で実行する。

`-b` と `-w` を変えて交互に 1 回ずつ実行し、合計時間を `steps − 1` で割った値の 3 試行中央値を取る。
単精度で 1 → 4 workers にすると `many_pyramids` は 5.314 → 2.210、`joint_grid` は 3.366 → 1.080、
直列の空間検索を含む `queries` は 6.420 → 6.058 ms/step。精度を変えると軌道や接触数も変わるため、
数値型だけの費用差と解釈しない。
