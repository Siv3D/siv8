# Physics2D

Siv3D の 2D 物理演算には `# include <Siv3D.hpp>` から使える [P2World](../../Siv3D/include/Siv3D/Physics2D/P2World.hpp) を使う。
**等倍で 1 cm がシーン上の 1 ピクセル**。+Y は下、角度は時計回りが正の rad、既定重力は下向きに 980 cm/s²。密度は kg/m²。
横から見た場面は `P2World world;`、見下ろし型や無重力の場面は `P2World world{ 0 };` で始められる。

- **新しく書く**　[床とボールだけの Main](../../Siv3D/include/Siv3D/Physics2D.hpp) から始める。入力・衝突・描画を組み合わせるなら[移動床、すり抜け、振り子、ドラッグの操作例](../../Test/Manual/Physics2D.md)。
- **v0.6 のコードを移す**　[単位と換算、更新ループ、材質、getCollisions() の置き換え](v06-samples.md)。旧版のサンプルと Box2D の C API では、単位や引数の並びが異なる。
- **エンジンを変更する**　[設計と関連テスト](design.md)、[性能と配布検証](performance.md)、[Box2D 更新時の再検証](box2d-behavior.md)、[同梱版の変更点](../development/third-party.md#box2d)。

## 物体を作って保持する

`auto ball = world.createDynamicCircle({ 400, 100 }, 20).setVelocity({ 120, 0 });` のように、作成結果を必ず保持する。
[所有する P2Body](../../Siv3D/include/Siv3D/Physics2D/P2Body.hpp) とジョイントはムーブ専用。
`Array<P2Body>` から物体を消すと接続されたジョイントも消える。物体の操作は[非所有の P2BodyRef との共通宣言](../../Siv3D/include/Siv3D/Physics2D/P2BodyRef.hpp)にある。

| 目的 | 選ぶ API と判断の目安 |
|---|---|
| 床・移動床・落下物 | `createStaticRect`、`createKinematicRect`、`createDynamicRect`。種類を変数で渡すなら `createRect(type, …)` |
| 位置と回転の基準を決める | 図形だけなら世界座標。`createDynamicPolygon(polygon)` は穴を除いた面積重心を原点にする。原点と図形の組や `createBody(def, shape)` では図形は局所座標 |
| 初期姿勢・速度・回転固定をまとめる | [P2BodyDef](../../Siv3D/include/Siv3D/Physics2D/P2BodyDef.hpp) で `.type = P2Dynamic` などを指定。省略時は静的物体 |
| 複合物体 | 初めから揃う部品は [P2BodyPart の一括作成例](../../Siv3D/include/Siv3D/Physics2D/P2BodyPart.hpp)。後から付けるなら `body.addCircle(20).addRectSensor({ 0, 20 }, { 24, 4 })`。ID が欲しいなら `addShape`、`addSensor` |
| 凹形・穴・複数の島 | 同じ輪郭を何度も使うなら [P2PreparedShape::Prepare](../../Siv3D/include/Siv3D/Physics2D/P2PreparedShape.hpp) の成功結果を共有。`MultiPolygon` は全島で 1 部品 |
| 滑らかな斜面・壁 | [P2Chain::OneSided](../../Siv3D/include/Siv3D/Physics2D/P2Chain.hpp) で静的な地形を作る。左から右へ進む辺は上側が表。両面の線分列や線のセンサーには `TwoSided` |
| 跳ねる床・コンベア | [P2ShapeDef](../../Siv3D/include/Siv3D/Physics2D/P2ShapeDef.hpp) の `surface`。ゲーム中は `shape.setSurface(surface)`。反発の閾値と衝撃通知の閾値は独立 |

**照合には `id()`、表示には `localID()`。** 最初のワールドの 2 番目の物体なら `B1:2` と `2`。
物体・部品・ジョイントは別々に採番し、削除した番号は再利用しない。`world.clear()` でワールド番号が変わる。
[型付き ID](../../Siv3D/include/Siv3D/Physics2D/P2ID.hpp) を保存して `if (auto body = world.findBody(id))` で取得すれば、破棄済みの相手を除ける。

## 入力と固定更新を合わせる

[ワールド設定](../../Siv3D/include/Siv3D/Physics2D/P2WorldSettings.hpp)は既定で [120 Hz、1 更新を 2 分割](performance.md#更新頻度とサブステップ数)。
描画ループの外で `auto clock = world.makeClock();` を作り、各フレームで `for (auto _ : clock.advance()) { world.step(); }` と書ける。
[時計](../../Siv3D/include/Siv3D/Physics2D/P2StepClock.hpp)はワールドの更新頻度を引き継ぎ、1 フレームの更新回数を既定で 8 回までに制限する。
一定の 60 fps なら毎フレーム 2 回、120 fps なら 1 回。これより速い場合や描画間隔が揺れる場合には 0 回のフレームもある。

1. **描画フレームの先頭**で入力を読む。`clock.advance()` は `Scene::DeltaTime()` を使う。半速なら `clock.advance(Scene::DeltaTime() * 0.5)`。どちらも 1 フレームにつき 1 回だけ呼ぶ。
   補間する場合は `const auto frame = clock.advance();` として `for (auto i : frame)` で更新する。`i` は 0 から `frame.count - 1` までの `int32`。
2. **各更新の前**に力や目標速度を与える。動く床の目標は物理更新ごとの時刻から求める。ジャンプや力積は[次の更新まで入力を保持](../../Siv3D/include/Siv3D/Physics2D.hpp)して最初の 1 回だけ反映する。
3. **`const auto events = world.step();` の直後**に通知を使い切り、追跡中のセンサーを更新する。同じフレームの次の `step()` でも前のビューは失効する。移動や入眠を外部データに反映する場合だけ `step(moves)` を使う。
4. **全更新の後**に描画する。補間するなら直近 2 回の姿勢を保存し、`frame.alpha` を描画にだけ使う。生成・瞬間移動時は両方を同じ姿勢に揃える。

更新頻度だけを変えるなら `P2World world{ 90_Hz };`。`P2World world{ 90 };` は鉛直方向の重力を指定する。
分割数も変えるなら `P2World world{ { .frequency = 90_Hz, .subSteps = 3 } };`。[固定更新の周波数](../time/README.md#物理演算での制約)は整数 Hz で指定する。
`auto clock = world.makeClock(6);` なら 90 Hz で最大 6 回、既定の 120 Hz で 8 回と同じ約 66.7 ms 分まで追い付ける。
上限を超えて捨てた秒数は `frame.droppedTime` で確認できる。1 回に満たない端数は次のフレームへ持ち越す。

| 操作 | 使い分け |
|---|---|
| 左右に加速する | `player.approachVelocityX(240, 1'500)` は Y 速度を保つ。見下ろし型で斜めも同じ加速にするなら `approachVelocity(target, acceleration)` |
| 移動床に乗る | 運動学的物体の `setTargetTransform(pos, angle)` は到着後も目標を保つ。停止は `stopTarget()`。プレイヤーの横速度を毎回 0 に近づけると床に運ばれる分も打ち消す |
| ジャンプする | `player.isGrounded()`。移動床なら `if (const auto g = player.getGroundContact()) { player.setVelocityY(g->velocity.y - 420); }` で接地点の上下速度を引き継ぐ。[傾斜や上方向の指定](../../Siv3D/include/Siv3D/Physics2D/P2GroundContact.hpp) |
| 押す・弾く | 継続なら `applyForce`、一度なら `applyLinearImpulse`。質量によらず同じ効果なら `applyAcceleration`、`applyVelocityChange`。回転も与える `applyForceAt` などの作用点は世界座標 |

## 衝突を制御するか、結果を使うか

**衝突の判定関数は最初の `step()` より前に登録し、効果音・得点・破棄は各更新後に実行する。** 判定関数は並列に呼ばれ得る。
`noexcept` で読み取りだけを行い、物理 API を呼ばない。A/B の順序に依存せず、[判定引数](../../Siv3D/include/Siv3D/Physics2D/P2ContactContext.hpp)の `isPair()` で組を判別する。`setContactRule()` では `normalFrom(playerID)` で法線の向きも揃えられる。

| 知りたいこと・したいこと | 選ぶ API と結果の単位 |
|---|---|
| どの組を衝突候補にするか | 通常は `P2Filter` の `category` と `mask`。タグなども必要なら `enableCustomFiltering` と `setCustomFilter()`。既存の接触を入力で切り替える用途には向かない |
| キーで床をすり抜ける | 動的物体の `useContactRule` を有効にして [setContactRule() の例](../../Siv3D/include/Siv3D/Physics2D/P2World.hpp)に従う。休眠中なら起こす。床を抜けるまで拒否を維持 |
| 今回、新しく触れた子形状の対があるか | 片側で `P2Event::Contact` を指定し `if (events.contactBegins(player, floor))`。別の部品が接触中でも成立する。終了時の相手には保存した ID を使う |
| 衝撃音やダメージ | 片側で `P2Event::Hit` を指定し [events.hits(ball)](../../Siv3D/include/Siv3D/Physics2D/P2Events.hpp) を列挙。音量には `approachSpeed`、質量や反発も反映するなら `totalNormalImpulse`。ヒット位置は `point` |
| いま接触中か | `player.isTouching(wall)`、相手の一覧は `player.getContactBodyIDs()`。休眠・予測接触を含む。接地や描画時点の重なりには専用の判定を使う |
| 接触点ごとに調べる | `player.getContacts()` の各要素から [getPoints()](../../Siv3D/include/Siv3D/Physics2D/P2Contact.hpp)。点を読む間は元の接触情報を保持する |
| 接触中の全ペアを一度ずつ処理する | `for (const auto& [a, b] : world.getContactBodyPairs())`。物体 ID の組ごとに 1 件。通知の有効化は不要。前回の集合との差から物体単位の開始・終了も判定できる |

**衝撃は子形状の対ごと**。複合物体や多角形の衝突では、同じ 2 物体の間に複数届く。
次の例では台車の左右の円が同時に床に当たっても、1 更新につき物体対ごとに 1 行だけ音量の目安を出力する。
`events.hits()` を一巡して最大接近速度を集める。単に通知を 1 件ずつ関数に渡すなら `events.forEachHit(f)` も使える。

```cpp
const P2WorldSettings settings{};
P2World world{ settings };
const auto floor = world.createStaticRect(RectF{ 0, 300, 800, 20 });
const auto cart = world.createDynamicCircle({ 350, 100 }, 20, { .events = P2Event::Hit })
    .addCircle({ 100, 0 }, 20, { .events = P2Event::Hit });
HashTable<P2BodyIDPair, double> speeds;
for (int32 i = 0; i < settings.frequency.count(); ++i) // 1 秒間
{
    speeds.clear();
    const auto events = world.step();
    for (const auto& hit : events.hits())
    {
        auto& speed = speeds[hit.bodyPair()];
        speed = Max(speed, hit.approachSpeed);
    }
    for (const auto& [pair, speed] : speeds)
    {
        Print << pair.a << U" vs " << pair.b << U"  " << Math::Saturate(speed / 800.0);
    }
}
```

## センサーと空間検索を選ぶ

- **ゴールや継続効果**　`auto zone = world.createStaticCircleSensor(pos, r);` と [P2SensorTracker](../../Siv3D/include/Siv3D/Physics2D/P2SensorTracker.hpp) を保持する。各更新後に `update()` し、`entered()`、`current()`、`exited()` で物体ごとに扱う。継ぎ目で得点が重複しない。直前の検出一覧だけなら `zone.shape().getOverlapBodyIDs()`。両側で `enableSensorEvents` が必要。
- **現在位置での範囲効果**　空き判定は `hasOverlap`、子形状単位は `overlapShape`、物体単位は `overlapBodies`。`overlapAABB` は余白を含む候補。検索にはセンサーも含む。[自分を除く吹き飛ばしと配列の再利用](../../Siv3D/include/Siv3D/Physics2D/P2Query.hpp)。
- **マウスで掴む**　点を含む任意の 1 件は `pick`、描画順で決めるなら `overlapPoint` の全件から選ぶ。掴める動的物体の部品だけに `.filter = { .category = 4 }` を割り当て、`world.findNearest(cursor, 12, { .mask = 4 })` で探す。細い物体の近くを押しても [hit->point を支点にできる](../../Siv3D/include/Siv3D/Physics2D/P2DragJoint.hpp)。
- **経路上の障害物**　線は `raycast`、幅がある場合は `shapeCast`。開始位置の重なりも必要なら別に調べる。[高速センサー](box2d-behavior.md#高速センサー)は通過も検出し得るが、通過回数や更新末の在室状態を保証しない。

全件が必要なら `raycastAll` や `shapeCastAll`。距離順は保証されない。`forEachRaycastHit` などで候補を選別する場合は、不採用なら `P2CastAction::Continue`、採用した位置より手前を探すなら `Clip`、探索を終えるなら `Stop` を返す。
検索コールバック中に同じワールドは変更できない。`for (auto& body : world.overlapBodies(area))` の本体は検索が終わっているので力を加えられる。
出力配列を使い回す場合も `world.overlapBodies(area, buffer, filter)` から返る範囲をそのまま使い、配列の変更前に読み終える。

## ジョイントと描画

[ジョイント](../../Siv3D/include/Siv3D/Physics2D/P2Joint.hpp)は接続点や軸を世界座標で渡す。振り子は `createPivotJoint`、リフトは `createSliderJoint`、
[車輪とサスペンション](../../Siv3D/include/Siv3D/Physics2D/P2WheelJoint.hpp)は `createWheelJoint`。`setMotor(speed, limit)` の速度 0 は制動、`setMotorEnabled(false)` は駆動の解除。
姿勢や速度に追従させるなら `createMotorJoint`、相対姿勢を固定するなら `createWeldJoint`。

- [距離ジョイント](../../Siv3D/include/Siv3D/Physics2D/P2DistanceJoint.hpp)は固定長から開始し、`setSpring(4_Hz, 0.7)` でばねにできる。最大長だけ制限するなら `createRopeJoint`。`drawSpring()` は巻き数を保って伸縮し、折れ目は既定の `JoinStyle::Bevel` と丸い `JoinStyle::Round` を選べる。
- `body.draw()` はセンサーを除く。`drawFrame()` は輪郭、`drawWireframe()` は円の半径線も描く。部品ごとの色やセンサーの表示には `body.shapes()` を列挙して [P2Shape](../../Siv3D/include/Siv3D/Physics2D/P2Shape.hpp) を描く。
- `world.drawDebug()` は子形状ごとの輪郭を描く。[描画設定](../../Siv3D/include/Siv3D/Physics2D/P2DebugDraw.hpp)に `{ .drawJoints = true, .drawContactNormals = true, .drawChainNormals = true }` を渡せば、可動範囲や法線も確認できる。
