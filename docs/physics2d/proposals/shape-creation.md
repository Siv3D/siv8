# Physics2D の部品追加とジョイントの設定チェーン

**siv8 向けの提案。未採用。** [形状別の生成](box2d-3.md#形状と材質)と[物体の設定チェーン](box2d-3.md#物体の寿命と配列)は実装済み。
[公式サンプル](v06-samples.md)にある回転板や車輪を、取り付けから設定まで一続きに書けるようにする。

## 提案する書き方

```cpp
P2World world;
auto floor = world.createStaticRect({ 400, 560 }, { 800, 40 });
const auto spinner = world.createDynamicRect({ 300, 200 }, { 60, 6 })
    .addRect(RectF{ -3, -30, 6, 60 });
const auto pivot = world.createPivotJoint(floor, spinner, spinner.getPos())
    .setLimits(-30_deg, 30_deg);

auto box = world.createDynamicRect({ 200, 100 }, 40).setAngle(30_deg);
box.addCircleSensor(80).addRectSensor({ 0, 20 }, { 24, 4 }, { .tag = 2 });
```

## 部品の追加

- `addCircle`、`addRect` などは物体を返す。`box.addCircle(10).addRect(20)` のように連ねられる。
  名前付きの物体では同じ型の参照、右辺値では同じ型の値を返し、`P2BodyRef` は非所有のままにする。
- 部品の ID が必要なときは `const auto feet = box.addSensor(RectF{ -12, 18, 24, 4 });` と書いて `box.shape(feet)` で取得する。
  `addShape / addSensor` はこの用途に残し、直後に所有者を失う一時的な `P2Body` からの呼び出しを防ぐ。
- 形状名と `Sensor` 接尾辞は生成関数と揃える。図形は物体原点を基準とする局所座標で扱う。
  `MultiPolygon` は複数の島を持つ 1 部品。`addPreparedShape(prepared)` では準備時の原点を維持する。
  最初から部品が揃っていれば、[一括生成](../README.md#複合物体の一括生成)で質量を一度だけ計算する。

| 形状 | 局所配置 | 局所原点を中心とする省略形 |
|---|---|---|
| 円 | `(center, r)`、`(circle)` | `addCircle(r)` |
| 正方形・長方形 | `(center, side)`、`(center, size)`、`(rect)` | `addRect(side)`、`addRect(w, h)` |
| その他 | 対応する図形を 1 個 | 図形内で位置を指定 |

`SizeF` は `Vec2` の別名。`addRect(size, def)` と `addRect(offset, size)` の競合を避けるため、中心を省く長方形は `addRect(w, h)` とする。
高さは算術型から推論し、`addRect(side, {})` の空の設定が高さ 0 と解釈されるのを防ぐ。センサーにも同じ規則を使う。

## ジョイントの設定

- 物体と同じ戻り値の規則に従い、`setSpring(4, 0.7).setLimits(-5, 5)` の途中で派生型の固有操作を失わないようにする。
- モーターは一括設定の `setMotor` に加え、`setMotorSpeed` と `setMotorEnabled` を用意し、速度だけを変えても上限や有効状態を保つ。
