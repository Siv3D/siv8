# Box2D 3.2 の挙動と再検証条件

[Physics2D 実装案](proposals/box2d-3.md)の判断に使った [v3.2.0](https://github.com/erincatto/box2d/releases/tag/v3.2.0) 単体の追加試験。
表の結果は上流タグの値。同梱版には[一部の修正](../development/third-party.md#box2d)を先取りしている。
特記がなければ macOS arm64、Release 単精度、1 worker、60 Hz、4 サブステップ、長さの単位は m。
これらは上流の 1 単位/m での計測値。同梱版の初期値は [100 単位/m](../development/third-party.md#box2d)。
Siv3D から追試するときは[公開 API の単位](proposals/box2d-3.md#v06x-からの単位の移行)に合わせる。
次の安定版に替えるときは、公開 API の意味を保ちながら回避策を外せるか、同じ条件で確認する。
[衝突フック・多角形・SIMD・性能の比較](README.md)も参照。

## 物体の生成と編集

### 速度の基準点

無重力、密度 1、一辺 1 の正方形 2 個を局所中心 (0, 0) と (2, 0) に置いた。
質量 2、重心 (1, 0)、重心回りの慣性 2.333333。角速度 2 rad/s と線速度 (3, 4) を与える順序を比較した。

| 操作 | 重心速度 | 原点速度 |
|---|---|---|
| `b2BodyDef` に両速度を指定し、形状を追加 | (3, 6) | (3, 4) |
| 全形状と質量を確定して両速度を設定 | (3, 4) | (3, 2) |
| 直前の物体の右の密度を 3 に変更し、質量を更新 | (3, 5) | (3, 2) |

[生成時の線速度](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/types.h#L235-L236) は原点基準。
[質量再計算](https://github.com/erincatto/box2d/blob/v3.2.0/src/body.c#L527-L658) は重心の移動に合わせて線速度を補正する。
生成時に回転ロックと非ゼロの角速度を同時に渡すと、最初の更新で角速度が 0 になっても補正した線速度が残った。
休眠中または無効の状態で生成すると初速度を失う。手動で質量を上書きしても[ロック変更](https://github.com/erincatto/box2d/blob/v3.2.0/src/body.c#L1925-L1969)で形状から再計算された。

動的物体 1 個に準備済みの一辺 1 の正方形 n 個を局所中心 (i % 16, i / 16) に追加する生成時間を比較した。
質量更新を逐次 → 最後の 1 回にすると、8 個で 1.43 → 0.83、32 個で 13.87 → 4.68、128 個で 175.17 → 24.46 µs/物体。
単一形状は 0.16 → 0.17 µs。32 回予熱、各試行 32,768 / n 物体の平均、順番を交替した 7 試行の中央値。破棄は計時外。

### 位置と回転の精度

- [角度変換](https://github.com/erincatto/box2d/blob/v3.2.0/src/math_functions.c#L95-L181) には決定性を意図した近似がある。
  `b2MakeRot(10° 相当の rad)` の実角度は 10.0927°。位置だけを変えるつもりで毎回 `b2MakeRot(b2Rot_GetAngle(q))` を渡すと、
  物理更新 0 回でも 60 回後に 15.71°、600 回後に 36.34°。元の `q` を渡せば変化はなかった。実角度は倍精度の atan2 で測った。
  初期値から倍精度の cos / sin と `b2MakeRotFromUnitVector` を使い、倍精度の atan2 との往復を 600 回行うと 10.0000003° だった。
- 無重力・休眠無効、速度 0.1 m/s で +X へ 60 回進めると、単精度の変位は X = 0 で約 0.1、1,024 で 0.10254、
  4,096 で 0.08789、32,768 で 0。報告速度はすべて 0.1。[世界位置倍精度](https://github.com/erincatto/box2d/blob/v3.2.0/docs/large_worlds.md) ではすべて約 0.1。
- 同じ速度で接触しない 1 m 四方の物体を 100 × 100 個、間隔 2 m で動かした。
  単精度 → 世界位置倍精度で 1 worker は 0.350 → 0.454 ms/step、4 workers は 0.111 → 0.137 ms/step。
  移動イベント 1 件のサイズは 40 → 48 バイト。60 回予熱、180 回平均、各構成の最初の試行を除き、実行順を交替した 7 試行の中央値。
  位置の読み書きが多い場面は[接触主体の比較](README.md#単体での性能比較)よりも差が大きい。

### 休眠と移動床

- 並べた動的な円 16 個を 1 回更新し、先頭を無効化してもう 1 回更新。再有効化の直後に手動で眠らせると、
  以前の移動通知の添字で別の物体に `fellAsleep` が付いた。添字が通知数以上ならデバッグ時に assert する。
  Siv3D は更新直後に移動通知をコピーするが、その後の Box2D 内部の書き込みは防げない。
  [同梱版](../../Siv3D/src/ThirdParty/box2d/src/solver_set.c)は通知数と物体の ID・世代を照合する。1 / 4 workers で誤更新が消えた。
- 一辺 1 の箱を重力 9.8 で床に載せ、120 回後に静的な床を下へ 3 移すと、10 回後も箱が眠ったまま浮いた。
  [SetTransform](https://github.com/erincatto/box2d/blob/v3.2.0/src/body.c#L730-L782) だけでは接触が残る。
  [WakeTouching](https://github.com/erincatto/box2d/blob/v3.2.0/src/body.c#L1640-L1674) を併用すると次の更新で End が届き、落下した。
  逆に離れた静的な床を眠った箱に重ねた場合、移動の前後に WakeTouching を呼んでも新しい相手は起きず、箱を明示的に起こすと Begin が届いた。
- [SetTargetTransform](https://github.com/erincatto/box2d/blob/v3.2.0/src/body.c#L864-L922) は到達に必要な速度を設定する。
  運動学的物体へ 1 m 先を 1 回だけ指定すると、1 回後に 1 m、2 回後に 2 m。10 m と 90° を指定すると
  [速度制限](https://github.com/erincatto/box2d/blob/v3.2.0/src/solver.c#L96-L132)と近似積分により 1 回後は 6.667 m、約 44.4°。
  休眠時の 0.5 mm の指定は `wake=true` でも動かず、明示的に起こすと動いた。
  10° から X = 10、100° の同じ目標を毎回与えると、3 回後には X = 10、約 100°。120 回後には両速度が 0 になり休眠した。
- 静止した床の `tangentSpeed` を 0 から 1.25 に変えた。接触再利用の既定値では、箱を起こしても 60 回後の速度は 0。
  既存接触の生成後に物体の再利用を切っても同じ。床か箱の生成時に再利用を切り、変更時に接触相手を起こすと速さ 1.25 に達した。
  起床と合わせ、1 回だけ世界の再利用距離を 0 にして戻す方法でも反映された。後者はその回の全接触に影響する。

## 接触と通知

### 編集と破棄の順序

無重力、休眠無効、半径 0.5 の静的円と動的円を距離 0.99 に置いた。動的側で接触通知を有効にし、
両者でセンサー通知を有効にした。初回の更新後に編集したときの**次の更新**を比較した。1 / 4 workers で同じ結果。

| 更新間に行った操作 | 固体同士 | 静的側がセンサー |
|---|---|---|
| 片側または両側を破棄。両側の順序も入れ替える | 旧対の End | 旧対の End 1 件 |
| 同じ位置で作り直す | 旧対の End と新対の Begin | 同左。破棄から次の更新まで `GetSensorData` に旧 ID が残り得る |
| 訪問側を無効化して有効化、または mask を全ビットから 1 に変えて許可を維持 | 旧接触 ID の End と新接触 ID の Begin | 変化なし |
| custom filter の参照する値だけを許可から拒否に変える | 既存接触は残る | End |

[フィルターの変更](https://github.com/erincatto/box2d/blob/v3.2.0/src/shape.c#L1396-L1472) は接触を作り直し得る。
[センサー](https://github.com/erincatto/box2d/blob/v3.2.0/src/sensor.c#L290-L394) は前回と今回の集合の差をとる。
両者がセンサーなら A → B と B → A が別に届く。編集直後のイベント取得では前回分を再読してしまう。

同じ正の group で静的側の mask を 0 にすると、固体同士は接触し、通常センサーは検出せず、高速通過では検出した。
両側の mask を戻し FilterJoint で両者の衝突を無効にすると、固体と高速通過は抑止されたが通常センサーは検出した。
[固体の候補生成](https://github.com/erincatto/box2d/blob/v3.2.0/src/broad_phase.c#L165-L239)、
[通常センサー](https://github.com/erincatto/box2d/blob/v3.2.0/src/sensor.c#L148-L194)、
[連続判定](https://github.com/erincatto/box2d/blob/v3.2.0/src/solver.c#L178-L244) で絞り込みの順序と条件が異なる。

### ID の再利用

- 世界を作り直すと、元の世界 ID が無効でも旧物体・形状の `IsValid` が真になる場合がある。
  [ID](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/id.h#L39-L64) に世界の世代は含まれない。
- 同じセンサー内で、物理更新を挟まずに同じスロットの訪問者を破棄・生成し続けた。
  65,535 回と 65,537 回では旧 End と新 Begin が各 1 件、65,536 回では 16 bit の世代が一周し**両方 0 件**。
  公開 ID の世代を延ばしても、上流で消えた通知は復元できない。
- 前回の物理更新に存在した形状の `b2StoreShapeId` を保持し、同値の新しい物体ができた時だけ公開前に作り直すと、
  65,536 回のケースでも 1 回の再試行で両方届いた。
  半径 1 のセンサー内に局所 X = ±0.5、半径 0.1 の円 2 個を持つ物体を置き、片方の形状だけ交換しても再現した。
  再試行で旧 End と新 Begin が復活し、残した形状の ID と総質量は変わらなかった。1 / 4 workers で確認した。

### 高速センサー

- 半径 0.5 の動的円を同半径の静的センサー上で X = −2 → 0 → 2 → 4 と動かすと、Begin は 1 回目、End は 3 回目。
  −2 → 2 → −2 と往復させても 2 回目の Begin はない。通過を含めた検出が連続するため、回数や更新末の在室状態とは一致しない。
- 半径 0.1 の動的円を (−2, 0) から 240 m/s で +X へ進め、原点に同半径の静的センサーを置くと Begin は 1 件。
  経路から半径の和よりも遠い (0.15i, 0.205) に同半径のセンサーを 12 個（i = 0…11）追加すると 0 件。
  センサーを置く順を逆にしても再現した。訪問者は category 2、mask 1、センサーは category 1、mask 2 とし、
  同じ円・経路・訪問者のフィルターで `b2World_CastShape` を最後まで行うと、どちらも原点の 1 件だけを検出した。1 / 4 workers で確認。
- [候補の保存](https://github.com/erincatto/box2d/blob/v3.2.0/src/solver.c#L294-L311) は上限時刻と等しい場合を含む。
  [衝突しなかった候補](https://github.com/erincatto/box2d/blob/v3.2.0/src/distance.c#L1296-L1300) も 8 枠を使い得る。
  [結果の採用](https://github.com/erincatto/box2d/blob/v3.2.0/src/solver.c#L541-L549) では上限時刻と等しいものを除外する。

### 接触と空間検索

- 半径 0.5 の固体 2 個を距離 0.99 で接触させてから 1.03 に離すと、更新後も再利用した接触に 1 点が残り、
  分離距離 +0.03、法線力積 0、End なし。1.07 の試験では End が届いても `b2Contact_IsValid` は真で接触点 0 個だった。
- [円同士の接触](https://github.com/erincatto/box2d/blob/v3.2.0/src/manifold.c#L40-L68) では同心の場合も点が 1 個できる。
  [中心差の正規化](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/math_functions.h#L263-L276) の結果はゼロベクトルになる。
- 原点の半径 0.5 の円を同半径で照会すると、隙間 0.4 mm では検出、0.6 mm では検出なし。
  [OverlapShape](https://github.com/erincatto/box2d/blob/v3.2.0/src/physics_world.c#L2490-L2548) は長さ許容誤差の 1/10 を使う。
- 同じ位置に静的・運動学的・動的な円を 1 個ずつ作った。列挙の初回から終了を返しても、
  [OverlapAABB](https://github.com/erincatto/box2d/blob/v3.2.0/src/physics_world.c#L2436-L2446) と OverlapShape は各 3 回呼ばれた。
  木ごとに探索が始まるため。CastRay と CastShape で 0 を返すと各 1 回だった。
- [照会のマスク判定](https://github.com/erincatto/box2d/blob/v3.2.0/src/shape.h#L128-L131) も双方向。
  category が第 62 ビット、mask が第 59 ビット（いずれも 0 始まり）だけの物体は、
  既定の照会（category 1）では検出せず、照会の category と mask をともに全 64 bit にすると検出した。

## ジョイント

### 接続を解除した直後の衝突

無重力で半径 1 m の静的円と動的円を距離 1.99 m に置き、初期位置を保つ Revolute でつないだ。
接続先同士の衝突を無効にして 1 回更新し、両物体を残して接続を解除した。
`b2DestroyJoint` だけではその後 120 回の更新で Begin は 0 件。
直前に `b2Joint_SetCollideConnected(joint, true)` を呼ぶと次の更新で Begin が届いた。
[ジョイントの破棄](../../Siv3D/src/ThirdParty/box2d/src/joint.c#L790-L907)は物体を起こすが、
[衝突を再び許可する処理](../../Siv3D/src/ThirdParty/box2d/src/joint.c#L976-L1030)とは違い、動かない形状を再探索の対象にしない。
同じ物体対に衝突を禁止する接続がほかにも残っていれば、再探索しても固体の接触は発生しない。

### 設定を変えた後の力

静的な支点と 1 kg の一辺 1 の動的な正方形。無重力、形状同士の衝突なし、ウォームスタート有効を基準にした。

| 操作 | 60 回後の結果 | 比較条件 |
|---|---|---|
| Motor の目標 100 m/s、上限 6 N で 1 回進めて上限を 0 に変更 | 速度が 0.1 → 6.100014 m/s、反力 6 N | このジョイントだけ上限 0 で作り直すと 0.1 m/s を維持。世界全体のウォームスタート無効でも同じ |
| Pivot / Slider / Wheel / Distance のばねを 3 Hz、減衰比 0.7、初期偏差 0.01 rad または 0.01 m で 1 回進めて 0 Hz に変更 | 回転または軸方向の速度が約 0.0441 → 2.1936 | `EnableSpring(false)` で切ると 0.0441 を維持。Distance は 0 Hz と同時に同じ自然長を再設定 |
| 重力 10 m/s² で長さ 1 の Distance に吊るす。ばね有効・0 Hz・上限 1 で 60 回進めて上限を解除 | 静止したまま、反力 −10 N | 同じ自然長で `SetRestLength` も呼ぶと反力 0、速度 10 m/s |
| Distance の上下限をともに 2、ばね 3 Hz、自然長 1 で生成 | 長さ 1 に固定 | 自然長も 2 にすると長さ 2 |
| 180 回後に眠った Pivot のモーター目標を 3 rad/s に変更 | 角速度 0 | `b2Joint_WakeBodies` を呼ぶと 3 rad/s |
| Drag 用の運動学的支点に X = 0.1 の目標を初回だけ与える | 支点と物体は X = 6 | 毎回指定すると X = 0.1。Motor のばね 7.5 Hz、減衰比 1、上限 120 N |

Motor は並進・回転の速度制御とばねの全 4 系統で同様の残留を確認。ばねを 0 Hz にした場合も再現した。
[上限変更](https://github.com/erincatto/box2d/blob/v3.2.0/src/motor_joint.c#L62-L70) で前回の力積が残り、
[次の更新に適用](https://github.com/erincatto/box2d/blob/v3.2.0/src/motor_joint.c#L262-L304) されても
[上限 0 の解決](https://github.com/erincatto/box2d/blob/v3.2.0/src/motor_joint.c#L418-L443) は省略される。
Distance では [自然長と制限の setter](https://github.com/erincatto/box2d/blob/v3.2.0/src/distance_joint.c#L19-L48) で力積の扱いが異なり、
[ばねと固定長の切り替え](https://github.com/erincatto/box2d/blob/v3.2.0/src/distance_joint.c#L415-L444) は上下限にも依存する。

同梱版では [Motor](../../Siv3D/src/ThirdParty/box2d/src/motor_joint.c) と
[Distance](../../Siv3D/src/ThirdParty/box2d/src/distance_joint.c) の更新準備で無効な制約の力積を除く。
速度制御を止めた直後は前回の 6 N と 1 N·m が読め、次の更新から 0 N と 1 N·m。60 回後も並進速度は 0.1 m/s。
Distance は 0 Hz への変更後も速さ 0.0441 m/s、上限解除後は自然長の再設定なしで 10 m/s になった。
Pivot / Slider / Wheel は引き続き `EnableSpring(false)` が必要。

同梱版の cm 設定で、長さ 100 cm の Distance に 1 kg の物体を吊り、重力 980 cm/s²、60 Hz、4 分割で 1 秒進めた。
固定長では 100.01 cm。モーター用に固定長を解除し、ばね 0 Hz・制限なし・目標速度 0・力の上限 0 にすると 592.04 cm まで落ちた。
上限を 2,000 kg·cm/s² にすると 100.00 cm を保った。[距離ジョイントのテスト](../../Test/Test_Physics2DDistanceJoint.cpp)で、出力を設定する前に固定を解除しないことを確認する。

### 反力と破断判定

[比較プログラム](../../tools/box2d-joint-checks.c)は Box2D のみをリンクして実測値を標準出力に出す。
既知の問題が直ったときに検出できるよう、同梱版と更新候補の両方で実行する。macOS arm64 ではリポジトリ直下から次のように実行できる。
`box2d` を候補のソースルートに替えれば、同じ設定で比較できる。実行ファイルは一時ディレクトリに置く。

```sh
box2d=Siv3D/src/ThirdParty/box2d
out=$(mktemp -d)
xcrun clang -std=c17 -O2 -ffp-contract=off -DNDEBUG -I "$box2d/include" \
    tools/box2d-joint-checks.c "$box2d"/src/*.c -o "$out/joints" && "$out/joints"
```

無重力、100 単位/m、1 kg の正方形、60 Hz、4 分割。[上流の開発版](https://github.com/erincatto/box2d/tree/1b7aa84014e40caeb90cd80523d08f1473a2ebbc)
と同梱版で以下を確認した。どちらも Box2D 単体の結果で、Siv3D の `setFixedRotation()` による処理は含まない。

| 条件 | 同梱版 | 上流の開発版 |
|---|---|---|
| 静的支点と箱の中心を結び、目標 10 rad/s、上限 3,000 kg·cm²/s² で 1 回更新。箱の回転を固定して更新 | 支点・車輪とも角速度 0、モータートルクと反トルクは 3,000 | 同左 |
| 固定したまま目標を −10 rad/s、上限を 10 にして更新 | 支点・車輪とも 3,000 | 支点 10、車輪 3,000 |
| 固定解除後の最初の更新 | 両方とも −10、角速度 −0.0001 rad/s | 同左 |
| ばね 3 Hz、減衰比 0.7、支点の目標 +0.5 rad、スライダーの目標 +0.5 m。閾値 0.01 N·m / 0.01 N | 報告値 17.91 N·m / 107.47 N、通知は両方 0 件 | 17.91 N·m / 0 N、通知は両方 0 件 |
| 動的物体 1 個から別々の動的物体へ Motor を接続。目標 100 m/s、上限 6 N、閾値 5 N | 8 本なら通知 8 件。40 本では全て閾値以上だが通知は 20 件、制約グラフの overflow が 20 本 | 同左 |
| 静的支点に対する Motor の目標 0.02 m/s、上限 100 N、閾値 4 N | 通知 1 件、更新後は閾値未満 | 同左 |

- **回転固定**　両端が回転できない間はモーターの計算が省かれ、以前の力積が残る。
  開発版の [Pivot](https://github.com/erincatto/box2d/blob/1b7aa84014e40caeb90cd80523d08f1473a2ebbc/src/revolute_joint.c#L319-L334) は新しい上限で制限するが、
  [Wheel](https://github.com/erincatto/box2d/blob/1b7aa84014e40caeb90cd80523d08f1473a2ebbc/src/wheel_joint.c#L277-L288) には同じ処理がない。
  Siv3D では動的物体の回転を固定するときに限り、[接続中のジョイント](../../Siv3D/src/Siv3D/Physics2D/P2Box2D.c)を調べる。
  両端の回転慣性が 0 になったら以前の角力積だけを消す。並進の力積とモーターの設定は維持する。
  スライダーは固定中も相対角のずれに応じて新たにトルクを計算するので、固定中の照会結果を一律に 0 にはしない。
- **ばね**　[上流タグの支点とスライダー](https://github.com/erincatto/box2d/issues/1142)は報告値が両方 0。
  [同梱版の支点](../../Siv3D/src/ThirdParty/box2d/src/revolute_joint.c)と[スライダー](../../Siv3D/src/ThirdParty/box2d/src/prismatic_joint.c)は
  最終サブステップの反トルクと反力を返す。更新全体の速度変化から求めた平均は 22.05 N·m / 132.29 N で、比較には
  [1 サブステップの設定](../../Test/Test_Physics2DAxisJoint.cpp)を使う。閾値通知は別の計算を使う。
- **集中接続と瞬間的な超過**　[通常の処理](https://github.com/erincatto/box2d/blob/1b7aa84014e40caeb90cd80523d08f1473a2ebbc/src/joint.c#L1802-L1835)にある閾値判定が
  [overflow 側](https://github.com/erincatto/box2d/blob/1b7aa84014e40caeb90cd80523d08f1473a2ebbc/src/joint.c#L1731-L1745)にない。
  更新後の全件照会で補うと、サブステップ中だけの超過を見逃す。どちらも破断の確実な判定には使えない。
- [汎用のずれ量](https://github.com/erincatto/box2d/blob/v3.2.0/src/joint.c#L1290-L1399) も要注意。
  鉛直軸に沿って 1 m 自由に動ける Slider がずれ 1 m、B を +90°、局所枠を −90° に合わせた
  制限 ±0.1 rad の Pivot がずれ 1.4708 rad と報告した。型別の現在変位は 1 m、現在角は 0 rad、反力・トルクは 0。

## 固定更新の回数

[SceneTime](../../Siv3D/src/Siv3D/Scene/SceneTime.cpp#L22-L34) は ns 単位の時刻差を秒に変換し、上限を適用する。
上限変更の適用時点は [SceneTime のテスト](../../Test/Test_SceneTime.cpp) を参照。
描画 30 / 60 / 90 / 120 / 144 / 165 / 240 fps について、各フレームの絶対時刻を最寄りの ns に丸め、
差分を 60 秒分入力した。追い付き制限なし、物理 60 Hz のとき、`1.0f / 60` を double に拡張して刻みにすると
全て 3,599 回になった。`1.0 / 60` で毎フレーム整数回分を引く方法でも 165 / 240 fps は 3,599 回。
整数の境界で次の描画まで 1 回持ち越す例であり、毎分 1 回ずつ失うという意味ではない。

入力秒を ns に戻す際に 1 ns 未満の丸め残しを次回に渡し、整数の ns × 周波数を積算して 10⁹ ごとに 1 回とした。
物理 30 / 60 / 120 / 200 / 240 Hz、上の 7 種類の描画速度、時刻差と一定値 `1.0 / fps` の 2 種類を組み合わせた。
70 条件とも 60 秒で周波数 × 60 回、整数の余り 0 になった。1 回を 16,666,667 ns に固定する方法では 60 秒に 3,600 回入らない。

ただし合計が正しくても、60 fps・60 Hz で丸めた絶対時刻が 16,666,667 → 33,333,333 → 50,000,000 ns だと、
単純な切り捨てでは 1 → 0 → 2 回の繰り返しになった。2 フレーム目が境界の 1/3 ns 手前に来るため。
回数の判定に限って最寄りの ns への丸め幅（0.5 ns）を認め、先に進めた端数も符号付きで持ち越すと、
全 3,600 フレームで各 1 回。70 条件の各フレーム n で累計が `floor(n × 物理 Hz / 描画 fps)` に一致した。
これは時刻の量子化に対する試験で、実際の描画間隔の揺らぎには追い付きと補間で対応する。
