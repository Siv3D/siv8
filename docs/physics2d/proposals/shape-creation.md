# Physics2D の物体生成と部品追加

**siv8 向けの提案。物体の設定チェーンは実装済み。形状別の生成・追加とジョイントのチェーンは未採用。**
[現行の生成 API](box2d-3.md#形状と材質) を[公式サンプルの用途](v06-samples.md)から見直す。
変数で渡した図形も関数名から判別でき、生成から姿勢・速度の設定、配列への追加までを 1 つの式で書けるようにする。

## 提案する書き方

```cpp
P2World world;
Array<P2Body> balls;
balls << world.createDynamicCircle({ 400, 100 }, 20).setVelocity({ 300, -300 });
auto box = world.createDynamicRect({ 200, 100 }, 40).setAngle(30_deg);
auto floor = world.createStaticRect({ 400, 560 }, { 800, 40 });
auto lift = world.createKinematicRect(RectF{ 100, 350, 160, 16 });
auto goal = world.createStaticRectSensor(RectF{ 720, 460, 60, 80 }, { .tag = 1 });

const auto spinner = world.createDynamicRect({ 300, 200 }, { 60, 6 })
    .addRect(RectF{ -3, -30, 6, 60 });
const auto pivot = world.createPivotJoint(floor, spinner, spinner.getPos())
    .setLimits(-30_deg, 30_deg);

box.addCircleSensor(80).addRectSensor({ 0, 20 }, { 24, 4 }, { .tag = 2 });
```

| 意図 | 呼び出し | 座標 |
|---|---|---|
| 種別が決まっている | `world.createDynamicCircle(pos, r)` | 世界 |
| 種別を変数で渡す | `world.createCircle(type, pos, r)` | 世界 |
| 支点や画像中心に原点を置く | `world.createDynamicRect(origin, localRect)` | 原点は世界、図形は局所 |
| 最初から指定の姿勢・速度で作る | `world.createBody(def, localCircle)` | `def.pos` が世界座標、図形は局所 |
| 複数部品をまとめて取り付ける | `world.createBody(def, parts)` | 各部品は局所 |
| 既存の物体に取り付ける | `body.addCircle(offset, r)` | 局所 |

生成関数は物体を所有する `P2Body` を返す。変数や配列に保持し、破棄時に物体も消える規則を維持する。
形状別の関数では最後に `P2ShapeDef` を省略可能な引数として受け取り、密度、材質、フィルター、タグを名前で指定する。
初めから部品が揃っていれば、一括生成で質量を一度だけ計算する。[複合物体の一括生成](../README.md#複合物体の一括生成)を参照。

## チェーンと寿命

- [物体の設定・力・力積と同じ戻り値の規則](box2d-3.md#物体の寿命と配列)を形状名付きの `add…` に広げる。
  ジョイントの設定も同様に、`setSpring(4, 0.7).setLimits(-5, 5)` のように続けられる。派生型の固有操作を途中で失わない。
- モーターは一括設定の `setMotor` に加え、`setMotorSpeed` と `setMotorEnabled` を用意し、速度だけを変えても上限や有効状態を保つ。
- 追加操作には戻り値で区別できない 2 つの用途がある。`box.addCircle(10).addRect(20)` は物体を返し、部品を個別に追うときは
  `const auto feet = box.addSensor(RectF{ -12, 18, 24, 4 });` と書いて `box.shape(feet)` で取得する。
  `addShape / addSensor` はこの ID 取得用に残し、直後に所有者を失う一時的な `P2Body` からの呼び出しを防ぐ。

## 形状と引数

形状名は `Circle`、`Rect`、`RoundRect`、`Capsule`、`Triangle`、`Quad`、`Polygon`、`MultiPolygon`、`Line`、`Chain`。
`createStatic…`、`createKinematic…`、`createDynamic…`、`create…(type, …)`、`add…` に共通の名前を使う。
`MultiPolygon` は複数の島を持つ 1 部品。作成済みの `P2PreparedShape` は局所座標と原点を保って `createBody(def, prepared)`、`addPreparedShape(prepared)` で使う。

| 形状 | 簡易生成と追加で受ける引数 | 追加時に局所原点を中心とする省略形 |
|---|---|---|
| 円 | `(center, r)`、`(circle)` | `addCircle(r)` |
| 正方形・長方形 | `(center, side)`、`(center, size)`、`(rect)` | `addRect(side)`、`addRect(w, h)` |
| その他 | 対応する図形を 1 個。カプセルは `P2Capsule`、折れ線は `P2Chain` | 図形内で位置を指定 |

中心と寸法を渡す形式は cm 単位。`Rect` / `RectF` を直接渡すときは左上からの配置をそのまま使う。
世界座標の図形を単独で渡す場合の原点は現行どおり、面は穴を除く面積重心、線分は中点、折れ線は世界原点とする。
簡易生成には `(worldOrigin, localGeometry)` も用意する。`createDynamicMultiPolygon(pos, islands)` なら各島を移動した配列を作らず、画像内の原点を保てる。
`createDynamicRect(pos, { 40, 20 })` は中心と寸法、`createDynamicRect(pos, RectF{ 0, -10, 40, 20 })` は左辺中央を支点とする局所配置になる。
`Line` と `Chain` 単体では質量を持てないため `createDynamicLine` と `createDynamicChain` は設けない。
片面の折れ線は静的物体の固体部品に限る。

## センサー

- 固定領域は `createStaticRectSensor(rect)`、追従する領域は `createKinematicCircleSensor(pos, r)`、足元判定は `addRectSensor(offset, size)`。
  種別を変数で渡すときは `createCircleSensor(type, pos, r)`。通常と同じ形状引数を使う。
- `Sensor` 接尾辞は渡された設定の `isSensor` だけを true にする。既定密度は 0。タグ、フィルター、明示した密度を保ち、呼び出し側の設定を書き換えない。
  センサーの検出には両側の `enableSensorEvents` が必要。片面の折れ線は検出対象にできる。
- 単独の動的物体には正の総質量が必要。既定設定で必ず失敗する `createDynamic…Sensor` は設けない。
  センサーのみで動的物体を作るときは `world.createDynamicCircle(pos, r, { .density = 1.0, .isSensor = true })` のように質量を持たせる。
  種別を変数で渡す場合も同じ条件を適用する。

## オーバーロードの境界

- `createCircle(P2BodyType, Circle)` と `createCircle(P2BodyDef, Circle)` を併設すると、`createCircle({}, circle)` が前者を選び、局所原点を意図しても円の中心が原点になる。
  設定を渡す関数は `createBody` に統一し、`createBody({}, circle)` の意味を保つ。
- `createStaticRect({ 400, 560 }, { 800, 40 })` は `(Vec2, SizeF)` と `(RectF, P2ShapeDef)` の両方が候補になる。
  既存の長方形を受ける側は `Rect` / `RectF` から型推論する制約付きオーバーロードにし、型名のない波括弧を中心と寸法に使えるようにする。
- `SizeF` は `Vec2` の別名。`addRect(size, def)` も同様に `addRect(offset, size)` と競合するため、中心を省く長方形は `addRect(w, h)` とする。
  高さは算術型から推論し、`addRect(side, {})` の空の設定が高さ 0 と解釈されるのを防ぐ。センサーでも同じ規則を使う。

## 採用時の移行と検証

1. `createStatic / createKinematic / createDynamic` を形状別に置き換える。空の物体・単一の局所形状・複合物体の `createBody`、ID を返す `addShape / addSensor` を維持する。
2. 関数名が増えるため、`P2World` の生成関数は種別ごとに区切り、同じ形状の通常版とセンサー版を隣に並べる。公開宣言ごとに日本語 Doxygen を書き、`detail/*.ipp` から共通の処理へ転送する。直接作れる円や箱を部品配列に変換しない。
3. [操作例](../../../Test/Manual/Physics2D.md)、テスト、設計資料を移行する。波括弧と型付き変数に加え、`const auto` 初期化、配列への直接追加と削除、非所有参照、例外時の寿命、原点、質量、通知、タグを検証する。
