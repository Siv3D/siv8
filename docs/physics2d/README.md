# Physics2D

Siv3D v0.8 では [Box2D v3.2.0](../../Siv3D/src/ThirdParty/box2d) を使用する。
[公開 API](../../Siv3D/include/Siv3D/Physics2D/P2World.hpp) と
[通過床・移動床・コンベア・穴あきの枠と落下位置のプレビュー](../../Test/Manual/Physics2D.md) を参照。
円・箱・カプセル・角丸長方形・多角形・線分・折れ線を組み合わせた物体を作成し、描画できる。
力と力積、固定更新、衝突前の判定、更新後の通知、接触とセンサーの局所照会、点・AABB・凸形状の検索とレイに対応する。
ジョイントは [後続の設計案](proposals/box2d-3.md#ジョイント) を参照。

- [寿命と配列](proposals/box2d-3.md#物体の寿命と配列) / [所有権と物体のテスト](../../Test/Test_Physics2D.cpp)
- [更新と描画](proposals/box2d-3.md#固定更新と描画) / [固定更新のテスト](../../Test/Test_Physics2DClock.cpp)
- [判定と通知](proposals/box2d-3.md#衝突をカスタマイズする) / [イベントのテスト](../../Test/Test_Physics2DEvents.cpp)
- [移動と休眠](proposals/box2d-3.md#瞬間移動と目標追従) / [目標追従](../../Test/Test_Physics2DMotion.cpp)・[瞬間移動](../../Test/Test_Physics2DTeleport.cpp)・[材質変更](../../Test/Test_Physics2DSurface.cpp)のテスト
- [検索条件と結果](../../Siv3D/include/Siv3D/Physics2D/P2Query.hpp) / [空間検索](../../Test/Test_Physics2DQuery.cpp)・[点選択とキャスト](../../Test/Test_Physics2DCast.cpp)のテスト
- [形状と材質](proposals/box2d-3.md#形状と材質) / [複合物体](../../Test/Test_Physics2DGeometry.cpp)・[折れ線](../../Test/Test_Physics2DChain.cpp)・[デバッグ描画](../../Test/Test_Physics2DDebugDraw.cpp)のテスト
- [多角形の準備](../../Siv3D/include/Siv3D/Physics2D/P2PreparedShape.hpp) / [分割と描画](../../Test/Test_Physics2DPolygon.cpp)・[子形状と部品の操作](../../Test/Test_Physics2DParts.cpp)のテスト
- [依存の更新とローカル変更](../development/third-party.md#box2d) / [配布時の検証](proposals/box2d-3.md#x64-の配布条件)

Box2D 単体の追加の検証条件は
[生成と編集](box2d-behavior.md#物体の生成と編集)、[接触と通知](box2d-behavior.md#接触と通知)、
[ジョイント](box2d-behavior.md#ジョイント)、[固定更新](box2d-behavior.md#固定更新の回数) にまとめた。

## 比較の基準

- [Siv3D v0.6.16 の公開 API](https://github.com/Siv3D/OpenSiv3D/tree/v0.6.16/Siv3D/include/Siv3D/Physics2D) と
  [実装](https://github.com/Siv3D/OpenSiv3D/tree/v0.6.16/Siv3D/src/Siv3D/Physics2D)。
  [同梱の Box2D 2.4 系](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/ThirdParty/box2d/common/b2_settings.cpp#L28) は
  C++ の物体・fixture のポインタと接触リスナーを使用。3 系は形状が fixture の役割も担い、操作対象を ID で渡す。
  [チュートリアル](https://siv3d.github.io/ja-jp/tutorial4/physics2d/) と
  [着地・通過床などのサンプル](https://siv3d.github.io/ja-jp/samples/physics2d/) が移行の基準になる。
- [Box2D v3.2.0](https://github.com/erincatto/box2d/releases/tag/v3.2.0)。
  [2.4 から 3.0 への移行ガイド](https://box2d.org/documentation/md_migration.html) は
  C API、ID、データの連続配置、サブステップ、イベント配列への移行を把握するのに役立つ。
  フックの型やジョイントはその後も変わったため、[3.2 の変更点](https://box2d.org/documentation/md_release__notes__v320.html)
  とタグの [types.h](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/types.h)、
  [box2d.h](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/box2d.h) を優先する。

## 衝突フックを左右する挙動

1/60 秒、4 サブステップ、スリープ無効で、円側の接触・Hit・PreSolve 通知を作成時から有効にした（後付け試験を除く）。
依存を更新するときも同じ場面で比較する。

| 場面 | v3.2.0 での観測 | 設計上の意味 |
|---|---|---|
| 静的な床に半径 0.5 m の動的円を載せ、120 回更新 | 接触再利用が既定の設定では PreSolve が 1 回、再利用が 119 回。円の生成時から再利用を切ると PreSolve が 120 回 | 静止中の入力で床を降りたい場合は、対象を生成するときに設定する |
| 60 回後に同じ接触の設定を変更 | 再利用を切っても既存接触の PreSolve は増えない。再利用なしで後から PreSolve を有効化しても既存接触は 0 回 | 通知先の登録と、接触を作る際の形状・物体設定を分ける |
| 厚さ 0.25 m の静的な板から中心まで 2 m の円を、重力なしで板へ 240 m/s で移動 | 1 回目は PreContinuous のみ、2 回目に Begin と Hit。PreContinuous で拒否すると通過 | 両方の判定経路が必要。衝突予定時刻の候補を着地通知に使わない |
| 同じ板をセンサーに変更 | 両形状で通知を有効にすると 1 回目に進入、2 回目に退出。円側の通知を切ると両方 0 回 | ステップ末に重なっていない通過も報告される |
| 接触中の物体を破棄して次の更新を実行 | End が届いたときに破棄した形状と接触の ID は無効 | 破棄前の ID 対応を保持する |
| 中心を物体原点から右へ 2 m ずらした円を別の円に鉛直に接触させる | [アンカーの X 成分](https://github.com/erincatto/box2d/blob/v3.2.0/src/contact.c#L550-L651) は PreSolve で 2 m、更新後の GetData で 0 m | 前者は物体原点、後者は重心からの世界軸での相対量 |

再利用の判定は [接触作成](https://github.com/erincatto/box2d/blob/v3.2.0/src/contact.c#L286-L385) と
[接触更新](https://github.com/erincatto/box2d/blob/v3.2.0/src/physics_world.c#L528-L591) の両方にある。
既定距離は 5 cm。相対移動、回転、物体の大きさに依存し、材質の再合成も省略される。

[通過床の設計例](proposals/box2d-3.md#衝突をカスタマイズする) に相当する 2 段の床でも確認した。
この試験ではスリープを有効にし、重力 9.8 m/s²、半径 0.18 m の円、厚さ 0.2 m の床を中心 Y = 4 m と 6 m に置く。
円だけ接触再利用を切り、180 回更新して上段で眠った円を起こして上段との接触を拒否すると、直後の更新で End が届いた。
中心が Y = 4.28 m を越えてから拒否を解除し、下段に着地した。単精度・世界位置倍精度の各構成内で
1 / 2 / 4 workers の最終状態ハッシュが一致した。

[連続衝突](https://github.com/erincatto/box2d/blob/v3.2.0/src/solver.c#L138-L451) では高速な通常形状が静的センサーを、
bullet は他の非 bullet センサーも掃引する。移動するセンサー自身には掃引がなく、連続判定のセンサー候補は高速物体あたり最大 8 件。
高速に 12 枚を横断する実験では 8 件だった。さらに[横切る対象が 1 個でも検出を逃した例](box2d-behavior.md#高速センサー)がある。
静的な検知領域の通過を数える場合は、既知の直線経路を明示して形状キャストを行い、開始時の重なりは別に判定する。

## x64 の SIMD 選択

[v3.2 の変更点](https://box2d.org/documentation/md_release__notes__v320.html) でビルド時の `BOX2D_AVX2` 指定が廃止された。
[simd.c](https://github.com/erincatto/box2d/blob/v3.2.0/src/simd.c#L50-L96) は CPUID で AVX と OSXSAVE、
XGETBV で XMM / YMM 状態の OS サポート、CPUID で AVX2 を確認する。
結果はキャッシュされ、[ワールド作成時](https://github.com/erincatto/box2d/blob/v3.2.0/src/physics_world.c#L281) に幅が決まる。
[接触ソルバー](https://github.com/erincatto/box2d/blob/v3.2.0/src/contact_solver.c#L745-L833) は
対応時に幅 8 の AVX2、それ以外の x64 では幅 4 の SSE2 を呼ぶ。Siv3D 側での再判定は不要。

macOS で下記の Release 単精度ビルドに `-DCMAKE_OSX_ARCHITECTURES=x86_64` を加え、
`nm bin/test` で W4 / W8 の両ソルバー、`otool -tvV` で W8 の YMM 命令を確認した。
`arch -x86_64 bin/test` を Rosetta で実行すると、この環境では自動で幅 4 が選ばれ、実行されたテストはすべて成功した。
`SIMDWidthTest` と `RecordingSIMDWidthTest` は比較対象の幅 8 が使えずスキップされた。

同梱の C ソースでも `-arch x86_64 -O3 -DNDEBUG -ffp-contract=off` で衝突を検証した。
Rosetta で `b2IsAVX2Available()` が偽のとき、4 workers の自動選択と 1 worker の幅 4 固定を比較。
動的な箱 65,536 個を 32,768 組に分けて同時に衝突させ、各組から Begin、Hit、End が 1 件ずつ届き、
24 回更新後の位置・速度・回転のハッシュが一致した。幅 8 の明示指定時も幅 4 を使用した。
共通部と W4 のオブジェクトに AVX 命令はなく、リンク後も YMM の使用は W8 の関数内に限られた。
[Windows x64 の配布条件](proposals/box2d-3.md#x64-の配布条件) は MSVC の実際のビルドで確認する。

## Siv3D 経由の費用

macOS arm64、Apple Clang 21、`-O3 -DNDEBUG -ffp-contract=off`、単精度、1 worker、60 Hz、4 サブステップ。
同じ順序で生成し、直接呼び出しと Siv3D 経由の実行順を交互に入れ替えた。
以下は 120 回予熱後に 180 回計測した平均の 9 試行中央値、括弧内は全計測の p95。単位は µs/step。
描画とスリープを無効にし、最終位置の単精度ビット列のハッシュで両経路を照合した。

| 場面 | Box2D 直接 | Siv3D |
|---|---:|---:|
| 非接触 10,000 体 | 325.5 (439) | 324.8 (441) |
| 同じ場面で移動通知 10,000 件を取得 | 326.1 (437) | 392.3 (514) |
| 10 段 × 100 列の箱 | 104.2 (114) | 104.0 (116) |
| 同じ積み上げの 1 列だけに応答判定 | 105.7 (118) | 104.5 (115) |
| 全列に応答判定 | 173.3 (190) | 176.1 (192) |

一辺 1 m の箱を水平間隔 2 m で置く。非接触は無重力、100 × 100 個に X 方向 0.1 m/s の初速度を指定する。
移動通知の直接取得は配列の参照まで、`step(moves)` は用意した配列への ID・位置・角度・入眠の変換を含む。
積み上げは静的な床 1 枚と重力 +9.8 m/s²。応答判定は両経路とも対象の接触再利用を切り、常に許可する。
数 µs の差よりも、判定の対象を限定できるかの影響が大きい。別途 `operator new` と `b2SetAllocator` で数えた
定常更新中の確保は表の全条件で 0 回だった。

### 通知と照会の切り分け

- **一定の通知数**。無重力で 16 個の箱の底を床から 0 m と 0.08 m の間で毎回移し、
  Begin と End を交互に 16 件ずつ発生させた。位置変更を除き、各試行 2,000 回測定。
  別の床に接触したまま眠る箱を 0 / 1,000 / 10,000 個追加すると、直接は 2.58 / 2.61 / 2.71 µs、
  Siv3D は 2.75 / 2.83 / 2.90 µs。移動量を 1.5 m に広げると Box2D の候補対の更新自体が重くなる。
  通知回収の費用を比べる際は広域判定のツリー更新を分ける。
- **接触詳細**。上表の 100 列で `getContacts(dst)` の配列を再利用した。最上段 100 体だけの 100 件と、
  全 1,000 体で両側から数えた 1,900 件を比較。照会だけで直接 1.54 / 14.31 µs、
  Siv3D 6.40 / 61.82 µs。`P2Contact` は ID、タグ、世界座標での点と力積などを含み、
  この環境で 264 B（`b2ContactData` は 132 B）。詳細は必要な物体や接触に限って読む。
- **一斉に出入りする場合**。静的な床と箱 1,000 個の最初の接触と全破棄直後の更新だけを計時。
  16 回予熱、各試行 60 回。全件購読時は直接 259.6 / 0.14 µs、Siv3D 271.1 / 16.9 µs。
  購読なしでも破棄後の更新は Siv3D で 8.3 µs。破棄済み ID の対応は End を変換した後に解放する。
- **生成と破棄**。非接触の箱 1,000 個を同じ世界で繰り返し生成・破棄。16 回予熱、各試行 80 回。
  1 組あたり直接 391 µs、Siv3D 455 µs。間に更新を 1 回入れると 451 / 515 µs。
  後者では予熱後も両方で Box2D が 1 組に 1,000 回確保し、Siv3D 側の追加確保は 0 回だった。

### 目標追従と空間検索

macOS arm64、Apple Clang 21、単精度、`-ffp-contract=off`。一辺 1 m の箱 100 × 100 個を中心間隔 2 m で並べた。

- **目標追従**。運動学的物体、1 worker、60 Hz、4 サブステップ、C は `-O3`、C++ は `-O2`。
  X の移動量 0 と +0.03125 m を交互に指定し、目標指定と更新を合わせて 120 回予熱後に 200 回平均の 7 試行中央値を測った。
  移動対象 1 / 100 / 10,000 体で直接 0.68 / 4.83 / 451 µs、Siv3D 0.69 / 5.39 / 519 µs。
  全体が休眠しても、目標を 10,000 体で保持すると再指定に約 46 µs かかる。到着後に追従が不要なら `stopTarget()` で外せる。
- **円の検索**。静的物体、C・C++ とも `-O3 -DNDEBUG`。静的ツリーを 1 回更新し、両経路で出力配列を再利用した。
  64 回ごとに経路を入れ替えてスレッド CPU 時間を測定。1,280 回予熱後、12,800 回平均の 9 試行中央値を 3 組取り、
  その中央値を示す。各条件 100,000 回の別計測で、予熱後の C++ と Box2D の確保は 0 回だった。

| 検索条件 | Box2D 直接 µs/回 | Siv3D µs/回 |
|---|---:|---:|
| 半径 2.2 m、重なり 9 件 | 1.160 | 1.253 |
| 半径 0.2 m、箱の間から右へ 32 m、最短 1 件 | 0.627 | 0.650 |
| 同じ経路で全 16 件 | 3.314 | 3.495 |
| 同じ長さで衝突なし | 0.754 | 0.766 |

直接取得は形状 ID、キャスト時は点・法線・移動割合を含む。Siv3D では物体・部品 ID とタグなどを復元し、
キャスト時には距離も返す。点や法線を利用しない件数確認でも、検索コールバックの途中終了で変換量を抑えられる。

### 複合物体の一括生成

同じ物体を `createBody` で最初の円から作って残りを `addShape` する場合と、あらかじめ用意した
[P2BodyPart](../../Siv3D/include/Siv3D/Physics2D/P2BodyPart.hpp) の配列を渡す場合を比べた。
macOS arm64、Apple Clang 21、`-O3 -DNDEBUG -ffp-contract=off`、単精度。順序を入れ替えた 19 試行の中央値。単位は ms。

| 部品数 / 物体 | 逐次追加 | 一括生成 | 同じ世界で再生成（逐次 → 一括） |
|---:|---:|---:|---:|
| 2 | 0.402 | 0.406 | 0.359 → 0.355 |
| 4 | 0.790 | 0.726 | 0.728 → 0.670 |
| 8 | 1.746 | 1.494 | 1.637 → 1.385 |
| 16 | 4.067 | 3.168 | 3.778 → 2.848 |
| 32 | 10.573 | 6.798 | 9.855 → 6.089 |

半径 0.1 m の円と一辺 0.2 m の正方形を交互に 8 列、中心間隔 0.3 m で並べる。動的物体 512 個を 64 列、間隔 4 m で生成。
ワールド作成、部品の準備、所有配列の予約は計測外。再生成では更新を挟まず所有配列を空にしてから計時する。
各条件で質量・重心・慣性が一致した。部品が少ないと一括計算の差は小さく、部品が増えるほど再走査を省く効果が大きい。
同じ配置で単一形状を直接 `createDynamic` する費用も一括生成の導入前後で比較した。
2,048 体の初回生成は半径 0.5 m の円が 0.825 → 0.837 ms、一辺 1 m の箱が 0.931 → 0.931 ms だった。

## 単体での性能比較

[公式ベンチマーク](https://github.com/erincatto/box2d/blob/v3.2.0/benchmark/main.c#L359-L435) と
[場面定義](https://github.com/erincatto/box2d/blob/v3.2.0/shared/benchmarks.c) を使用。
macOS arm64、Apple Clang 21、Release、NEON、1/60 秒、4 サブステップ。
単位は ms/step。生成と最初の更新を除いた各実行の平均を求め、条件ごとに 3 実行の中央値を示す。
描画、Siv3D への変換、ユーザー処理は含まない。

| 場面 | 単精度 1 worker | 単精度 4 workers | 世界位置倍精度 1 worker | 世界位置倍精度 4 workers |
|---|---:|---:|---:|---:|
| `many_pyramids`（22,001 物体） | 5.314 | 2.210 | 5.702 | 2.271 |
| `joint_grid`（19,800 ジョイント） | 3.366 | 1.080 | 3.885 | 1.198 |
| `queries`（直列の空間検索を含む） | 6.420 | 6.058 | 6.517 | 6.073 |

精度を変えると軌道や接触数も変わる。特に `queries` では最終接触数が異なり、数値型だけの費用差には分解できない。
並列化は接触・ジョイントの解決に効いた。直列の検索が支配的な場合の改善は小さい。

別途、静的な線上に一辺 1 m の正方形を 10 段に積み、スリープ無効、単精度、120 回の予熱後に計測した。
1 山（床込み 56 物体、2,000 回平均の 5 試行中央値）は 1 → 4 workers で 13.44 → 22.56 µs/step。
100 山（5,501 物体、300 回平均の 5 試行中央値）は 1.236 → 0.405 ms/step。
後者を 1 worker で、空の PreSolve と対象物体の再利用無効化を組み合わせて比較すると、
底の 1 物体だけ指定した場合は 1.247 ms、全動的物体に指定すると 2.258 ms だった。
この差には接触の再計算も含まれる。対象を限定できることが重要になる。

同じ 100 山の静止接触で、Begin から得た 14,500 個の ID をすべて `b2Contact_IsValid` で確認し、
`b2Contact_GetData` で法線力積の合計を取るだけでも更新後に約 0.10〜0.11 ms を要した
（1 / 4 workers、240 回平均の 5 試行中央値を 2 組）。新規通知がない場合も発生する直列処理なので、
全接触の詳細を読む経路とイベントだけを読む経路の差を測る。

### 通知対象を絞る効果

同じ単精度・1 worker・スリープ無効で、通知の設定だけを変更した。静止時は上記の 100 山を 120 回予熱し、
200 回平均の 7 試行中央値。衝突時は 1 枚の水平な線に半径 0.05 m の円を 0.2 m 間隔で 5,500 個並べ、
接した位置から床へ 3 m/s で動かす最初の 1 回の 30 試行中央値。条件の実行順を循環させ、各条件の最初の試行を除いた。
どちらも `b2World_Step` のみを計時。センサーへの参加は `enableSensorEvents` で、場面にセンサー自体は置いていない。

| 形状の設定 | 静止時 ms | 衝突時 ms | 衝突時の Begin / Hit 件数 |
|---|---:|---:|---:|
| すべて無効 | 1.239 | 1.392 | 0 / 0 |
| センサーへの参加のみ | 1.231 | 1.382 | 0 / 0 |
| 参加 ＋ 全動的物体に Contact | 1.224 | 1.415 | 5,500 / 0 |
| 参加 ＋ 全動的物体に Contact と Hit | 1.261 | 1.442 | 5,500 / 5,500 |
| 参加 ＋ 100 個に 1 個だけ Contact と Hit | 1.226 | 1.386 | 55 / 55 |

各場面内で最終状態ハッシュは全条件で一致した。時間差の小さい項目は試行のばらつきに重なる。
対象の限定で確実に変わるのは後段で変換・配信する件数。センサーを実際に配置した費用と Siv3D の配信費用は別に測る。

### 公式ベンチマークの再測定

再測定は v3.2.0 の展開先で CMake の `Release`、`BOX2D_SAMPLES=OFF`、`BOX2D_UNIT_TESTS=ON`、
`BOX2D_BENCHMARKS=ON` を指定し、`BOX2D_DOUBLE_PRECISION=OFF` と `ON` を別々にビルドする。
macOS の Unix Makefiles ではビルド先の `bin/test`、`bin/benchmark -b=many_pyramids -t=4 -w=1 -r=1`
を使用し、`-b` と `-w` を表に合わせて替える。CSV は実行ディレクトリに出るので一時領域で実行する。
最小値採用の影響を避け、1 回ずつ交互に実行して標準出力の合計時間を「steps − 1」で割る。

## 多角形の分割方法による違い

[v0.6.16 の P2Polygon](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2Polygon.cpp#L18-L46) は
元の Polygon を描画し、三角形ごとに同じ物体へ fixture を追加した。重複・欠落のない分割なら凹部、穴、質量分布を表せる。
一方、正密度の動的物体では[追加のたび](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/ThirdParty/box2d/dynamics/b2_body.cpp#L185-L199)に
[全 fixture の質量を再計算](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/ThirdParty/box2d/dynamics/b2_body.cpp#L285-L349)した。
空の物体に n 枚追加すると累計 n(n+1)/2 枚を走査する。

### 凸片数と接触

同じ `P2World` で、[Earcut](../../Siv3D/src/ThirdParty/Earcut/earcut.hpp) の各三角形を別の島にした `MultiPolygon` と、
元の `Polygon` を [自動分割](../../Siv3D/src/Siv3D/Physics2D/P2Partition.cpp) した場合を比較した。どちらも 1 部品で質量更新は 1 回。
macOS arm64、Clang `-O3 -DNDEBUG -ffp-contract=off`、Box2D v3.2.0 単精度、1 worker、スリープ無効、重力 +Y に 9.8 m/s²、60 Hz、4 サブステップ。
静的な `RectF{ -3, 0, 771, 1 }` の上辺に動的物体 512 個を 1.5 m 間隔で載せ、密度 1、Contact 有効とした。

| 形状（三角形 → 自動分割） | 自動分割の準備 µs/個 | 片数 / 物体 | 接触数 | 512 個の生成 ms | 更新 ms/step |
|---|---:|---:|---:|---:|---:|
| 正八角形、外接半径 0.5 m、底辺が水平 | 0.92 | 6 → 1 | 2,048 → 512 | 1.087 → 0.242 | 0.167 → 0.053 |
| 1 m 四方の右上 1/4 を除いた L 字 | 9.49 | 4 → 2 | 2,048 → 1,024 | 0.750 → 0.437 | 0.164 → 0.090 |
| 1 m 四方に同心の 0.5 m 四方の穴 | 14.21 | 8 → 4 | 2,048 → 1,536 | 1.495 → 0.736 | 0.173 → 0.131 |

`Prepare` は同じ多角形から 1,024 回生成・破棄した平均。ワールド・床の生成と配列の予約を済ませ、
準備済みの形状を共有した `createBody` と、120 回予熱後の 240 回平均の `step` を分けて測り、順番を循環させた 9 試行の中央値を取った。
最終回の `getContacts` を動的物体側で合計した。接触数には底辺に触れる片の数も影響する。
各行で質量、局所重心の各成分、重心回りの慣性の差はそれぞれ SI 単位で 10⁻⁶ 未満。
同じ床・同じ凸片で Box2D の C API を直接呼んだ更新時間は順に 0.053、0.090、0.131 ms/step。

### 分割がゲームの挙動に現れる例

- **継ぎ目**。幅 12 m、高さ 1 m の床の上辺に 1 m 間隔の頂点を置き、両端の下に 2 頂点を加えて Earcut で分割。
  一辺 0.5 m、回転自由の箱を (1, −0.25) m から右へ 4 m/s、摩擦 0 で 120 回動かすと、途中で回転し移動量は 1.97 m。
  床を 1 枚の箱、または同じ上辺の片面 Chain にすると、いずれも 8.00 m。初期 X を 1.1 m に変えると三角形でもほぼ 8 m 進んだ。
  [公式 FAQ](https://github.com/erincatto/box2d/blob/v3.2.0/docs/questions.md#L145-L151) と同様に、引っかかりは初期条件にも依存する。
- **センサー**。上表の枠を原点中心の静的センサーにし、半径 0.04 m の円を重力なしで左から右へ 1 m/s で通す。
  Y = 0.375 m では途切れずに枠を通るが、進入は三角形で 4 件、台形でも 3 件。Y = 0 では穴を挟み実際の進入は 2 回。
  各更新で子の増減をまとめ、重なり数の 0 → 正を数えるといずれの分割でもそれぞれ 1 回、2 回になった。
- **レイ**。原点中心の正八角形の内部 (−0.3, 0.02) m から右へ 1.3 m の最短レイを飛ばすと、
  1 片ではヒットなし、三角形では X ≈ −0.0083 m の内部辺にヒットした。始点を含む子以外も同じ部品を構成しているため。

### 小さい形状と細い三角形

[凸包計算](https://github.com/erincatto/box2d/blob/v3.2.0/src/hull.c#L78-L270) は近接点やほぼ共線の頂点を落とす。
底辺 1 m の二等辺三角形では高さ 10 mm で空、11 mm で 3 頂点。1 m 四方の一辺の中央を外へ 9 mm 出した五角形は 4 頂点になった。
空の凸包を [b2MakePolygon](https://github.com/erincatto/box2d/blob/v3.2.0/src/geometry.c#L57-L65) に渡すと、
assert 無効時には一辺 1 m の正方形になり得る。[旧 Set](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/ThirdParty/box2d/collision/b2_polygon_shape.cpp#L151-L159) にも退化時の箱への置換がある。

外接半径 0.5 m の正 64 角形（最初の頂点の偏角 π/64）では Earcut の 62 枚中 48 枚が
`b2ComputeHull` と `b2ValidateHull` の検査を通らなかった。中心からの扇状分割では全 64 枚が通り、
密度 1 で質量 0.78413755 kg（理論値約 0.78413712 kg）。円でよい場合は円形状が 1 個で済む。

[準備処理](proposals/box2d-3.md#多角形の準備)では単精度の局所輪郭を基準に分割後の面積を検査する。
頂点が潰れなくても原点から遠い細部の寸法には丸め誤差が生じる。世界座標からは輪郭に近い原点を引いてから単精度化する。
また、外周に頂点で接する穴や細長い櫛状の輪郭など、`Polygon` として有効でも境界を保った凸分割ができず失敗する場合がある。

## 次の安定版で再確認する項目

- 開発版では [PreSolve 対象の再利用抑止](https://github.com/erincatto/box2d/pull/1129)、
  [アンカーの基準点修正](https://github.com/erincatto/box2d/issues/1132) が入った。
  物体単位の回避策やアンカー変換を残すかはオフセット形状と継続接触で判断する。
- [タスク API](https://github.com/erincatto/box2d/pull/1133) と
  [移動・回転ロック](https://github.com/erincatto/box2d/pull/1138) も変更されている。
  タグ更新時は [差分](https://github.com/erincatto/box2d/compare/v3.2.0...main) から対象を絞り、採用タグで確かめる。
- [休眠物体への風の適用](https://github.com/erincatto/box2d/issues/1131) の修正状況を確認する。
  [ジョイントの設定変更・反力と閾値](box2d-behavior.md#ジョイント) はばね、制約の集中、短いピークを分けて再検証する。
