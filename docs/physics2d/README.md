# Physics2D

Siv3D v0.8 への導入を検討中。[設計の判断と呼び出し例](proposals/box2d-3.md)、
[実装順と完了条件](proposals/box2d-3.md#実装の順序と完了条件)、[TODO](../../TODO.md) を参照。
以下は Siv3D に組み込む前の Box2D 単体での調査結果。個別の検証条件は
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
[Windows x64 の配布条件](proposals/box2d-3.md#x64-の配布条件) は MSVC の実際のビルドで確認する。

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

以下は **Box2D v3.2.0 で分割方法だけを比較**したもの。三角形は [siv8 同梱の Earcut](../../Siv3D/src/ThirdParty/Earcut/earcut.hpp)、
少数の凸片は同じ輪郭に対し手で指定した。自動結合の達成値や旧版との速度比を表す測定ではない。
macOS arm64、Release 単精度、1 worker、スリープ無効、重力 +Y に 9.8 m/s²、60 Hz、4 サブステップ。
動的物体 512 個を 1.5 m 間隔で水平な 1 本の線に載せ、密度 1、Contact 有効、質量更新は各物体の最後に 1 回。
準備済みの物理形状から 512 個を生成する時間と、120 回予熱後の 240 回平均の更新時間を分離し、順番を循環させた 9 試行の中央値を取った。
接触数は最終回の `b2Body_GetContactData` を動的物体側で合計した。

| 形状（三角形 → 少数の凸片） | 片数 / 物体 | 接触数 | 生成 ms | 更新 ms/step |
|---|---:|---:|---:|---:|
| 正八角形、外接半径 0.5 m、底辺が水平 | 6 → 1 | 2,048 → 512 | 0.972 → 0.198 | 0.163 → 0.051 |
| 1 m 四方の右上 1/4 を除いた L 字、凹頂点から左下へ分割 | 4 → 2 | 2,048 → 1,024 | 0.671 → 0.377 | 0.161 → 0.089 |
| 1 m 四方に同心の 0.5 m 四方の穴、対応する角をつないだ台形 4 個 | 8 → 4 | 2,048 → 1,536 | 1.370 → 0.654 | 0.172 → 0.130 |

各行で質量、局所重心の各成分、重心回りの慣性の差はそれぞれ SI 単位で 10⁻⁶ 未満。
接触数は底辺に触れる片の数にも左右され、片数だけでは決まらない。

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
密度 1 で質量 0.78413755 kg（理論値約 0.78413712 kg）。[多角形の実装案](proposals/box2d-3.md#多角形の準備)では
細片の処理を分割時の課題として扱う。円でよい場合は円形状が 1 個で済む。

## 次の安定版で再確認する項目

- 開発版では [PreSolve 対象の再利用抑止](https://github.com/erincatto/box2d/pull/1129)、
  [アンカーの基準点修正](https://github.com/erincatto/box2d/issues/1132) が入った。
  物体単位の回避策やアンカー変換を残すかはオフセット形状と継続接触で判断する。
- [タスク API](https://github.com/erincatto/box2d/pull/1133) と
  [移動・回転ロック](https://github.com/erincatto/box2d/pull/1138) も変更されている。
  タグ更新時は [差分](https://github.com/erincatto/box2d/compare/v3.2.0...main) から対象を絞り、採用タグで確かめる。
- [休眠物体への風の適用](https://github.com/erincatto/box2d/issues/1131) の修正状況を確認する。
  [ジョイントの設定変更・反力と閾値](box2d-behavior.md#ジョイント) はばね、制約の集中、短いピークを分けて再検証する。
