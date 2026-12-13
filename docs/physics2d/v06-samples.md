# v0.6 の Physics2D サンプルを siv8 に移す

[チュートリアル第 69 章](https://siv3d.github.io/ja-jp/tutorial4/physics2d/)、
[物理演算サンプル集](https://siv3d.github.io/ja-jp/samples/physics2d/)、
[ゲーム集](https://siv3d.github.io/ja-jp/samples/games/)を移植するときは、まず単位、更新頻度、物体の原点を合わせる。
新規に書く場合は [Physics2D ガイド](README.md)と[実行できる操作例](../../Test/Manual/Physics2D.md)を参照する。

## 単位と換算

等倍描画では 1 cm が 1 ピクセル。世界座標、局所座標、接触点、ジョイントの接続点に同じ縮尺を使う。
[旧版の力や力積の引数](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2Body.cpp#L379-L463)はそのまま使える。
表の倍率は、m を基準に用意した値にだけ適用する。

| 物理量 | siv8 の単位 | 換算・確認例 |
|---|---|---|
| 長さ・速度・加速度 | cm、cm/s、cm/s² | m、m/s、m/s² の値を 100 倍。既定重力は下向きに 980 cm/s² |
| 密度 | kg/m² | 換算不要。100 cm 四方、密度 1 の箱は 1 kg |
| 力・線形力積 | kg·cm/s²、kg·cm/s | N、N·s の値を 100 倍。質量 1 kg の物体に力積 100 で速度が 100 cm/s 変わる |
| トルク・角力積・慣性モーメント | kg·cm²/s²、kg·cm²/s、kg·cm² | N·m、N·m·s、kg·m² の値を 10,000 倍。モーターの上限も力またはトルクの単位に従う |
| 角度・角速度・周波数 | rad、rad/s、Hz | 換算不要。時計回りが正 |
| 反発の速度閾値 | cm/s | [旧版](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2Common.hpp)の m/s の値を 100 倍。0.1 m/s は 10 cm/s |

- `getPos()` は物体原点、`getVelocity()` は重心の速度。旧 `applyForce(f, offset)` は `body.applyForceAt(f, body.getWorldCenter() + offset)` に移す。`applyLinearImpulseAt` の作用点も世界座標。
- `getInertia()` は重心回り。自由に回転できる物体で旧版の原点回りの値が必要なら `body.getMass() * body.getLocalCenter().lengthSq()` を加える。
- Box2D 内部の長さ設定は [16 単位/m](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/ThirdParty/box2d/b2_user_settings.h)から [100 単位/m](../development/third-party.md#box2d) に変わった。接触の許容差やソルバーも異なるため、同じ入力でも軌道は変わり得る。

## 更新と所有権

旧 `world.update(dt, ...)` の刻みは `P2WorldSettings::frequency` で指定する。既定は 60 Hz。
1 回の `step()` を分割する `subSteps`（既定 4）に旧版の速度・位置の反復回数を引き継ぐ必要はない。
旧例の 200 Hz を 30 fps で保つには 1 フレームに 6～7 回の更新が必要。
[時計](../../Siv3D/include/Siv3D/Physics2D/P2StepClock.hpp)の既定上限 4 では時間を捨てるため、ここでは 8 にする。

```cpp
P2World world{ { .frequency = 200 } };
auto clock = world.makeClock(8);
Array<P2Body> balls;

while (System::Update())
{
	if (MouseL.down())
	{
		balls << world.createDynamicCircle(Cursor::PosF(), 20).setVelocity({ 140, -300 });
	}

	const auto frame = clock.advance(Scene::DeltaTime());
	for (int32 i = 0; i < frame.count; ++i)
	{
		world.step();
	}

	balls.erase_all_if([](const P2Body& ball) { return (ball.getPos().y > 900); });
	for (const auto& ball : balls)
	{
		ball.draw(HSV{ ball.localID() * 137.5 });
	}
}
```

- `P2Body` とジョイントはムーブ専用。配列から消せばワールドからも消える。旧 `release()` は `reset()`。参照だけ欲しいときは `world.findBody(id)` を使う。
- [物体登録](https://github.com/Siv3D/Siv3D-Samples/blob/main/Samples/TopDownShooterP2/Main.cpp#L112-L118)には配列へ移した後の `balls.back().id()` を使う。ムーブ元の ID は空になる。表示や色分けにはワールド内の生成番号 `localID()` を使える。
- 押し続ける力は各 `step()` の前、単発の力積は入力ごとに 1 回だけ与える。質量に依存させない場合は `applyAcceleration` と `applyVelocityChange`。`setGravity` で重力を変えても休眠中の物体は起きないため、必要なら `setAwake(true)` を呼ぶ。

## 図形・材質・センサー

| 目的 | 書き方と注意点 |
|---|---|
| 手描きの輪郭を落とす | `world.createDynamicPolygon(polygon)` は世界座標の図形を受け取り、穴を除いた面積重心を原点にする |
| 絵文字を積む | 画像中心を原点とする局所図形を `world.createDynamicMultiPolygon(pos, islands)` に渡す。同じ絵を繰り返し使うときは [P2PreparedShape::Prepare](../../Siv3D/include/Siv3D/Physics2D/P2PreparedShape.hpp) で凸分割を共有する |
| [ピンボールのフリッパー](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L1126-L1158) | `world.createDynamicRect(pivot, RectF{ 0, -10, 80, 20 })` で左辺の中央を原点にする。世界座標の長方形だけを渡すと中心が原点になる |
| 図形を取り出す | 回転した長方形は `body.shape().getQuad()`、複数の島は `getMultiPolygon()`。円の回転を見るには半径線つきの `drawWireframe()`、外周だけなら `drawFrame()` |
| 検出だけ行う | `auto zone = world.createStaticCircleSensor(pos, r);` で領域を置く。直前の更新で検出した物体は `zone.shape().getOverlapBodyIDs()` で調べる。既存の物体には `body.addCircleSensor(localCircle)` で追加できる |

旧 `P2Material` の密度は [P2ShapeDef](../../Siv3D/include/Siv3D/Physics2D/P2ShapeDef.hpp) の `density` に、摩擦と反発は `surface` に指定する。
旧版は反発 0.1、摩擦 0.2 の順。siv8 は摩擦 0.6、反発 0 の順なので、旧版の既定値を使うならフィールド名を明記する。

```cpp
P2World table;
constexpr P2ShapeDef solid{ .density = 1, .surface = { .friction = 0.2, .restitution = 0.1 } };
const auto bumper = solid.withSurface({ .friction = 0.2, .restitution = 1, .restitutionThreshold = 10 });
const auto ball = table.createDynamicCircle({ 400, 80 }, 12, solid.withDensity(3));
const auto post = table.createStaticCircle({ 400, 320 }, 30, bumper);
```

`withSurface` は表面設定全体を置き換え、密度・フィルター・通知設定を保つ。
反発閾値は片側だけに指定するとその値を優先し、両側に指定すると小さい方、両側とも省略するとワールドの値を使う。
旧 `P2Filter` の `categoryBits`、`maskBits`、`groupIndex` は順に `category`、`mask`、`group`。
カテゴリとマスクは 64 ビット。全カテゴリを許可する場合は旧版の `0xFFFF` を省略し、既定の `mask` を使う。

## 接触と衝撃

旧 `world.getCollisions()` の用途に応じて、接触中の状態と更新ごとの通知を使い分ける。

| 目的 | siv8 の選択肢 |
|---|---|
| 接触中の物体対を処理する | `for (const auto& [a, b] : world.getContactBodyPairs())` で各組の ID を 1 度ずつ取得する。特定の床に絞るなら `floor.getContactBodyIDs(dst)` |
| 接触した瞬間だけ反応する | 片側以上に `.events = P2Event::Contact` を指定し、各 `step()` の戻り値で `if (events.contactBegins(a, b))` を調べる。物理更新がないフレームに前回の通知を再処理しない |
| 足場からジャンプする | 接触には隙間のある組も含む。接地は `player.isGrounded()`、移動床の速度を引き継ぐなら `if (const auto floor = player.getGroundContact()) { player.setVelocityY(floor->velocity.y - 500); }`。法線は足場からプレイヤー向き |
| [衝撃をダメージや音に使う](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/physics2d.md#L921-L948) | 片側以上に `.events = P2Event::Hit` を指定し、`events.hits(player)` または `events.hits()` を列挙する。`hit.point` を演出位置に使える |

[旧リスナー](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2ContactListener.cpp#L33-L60)は物体対の接触点ごとに力積を累積した。
[Hit](../../Siv3D/include/Siv3D/Physics2D/P2Events.hpp) は接近速度の閾値を超えた子形状対ごとの通知で、`totalNormalImpulse` はその対の全接触点の合計。
旧例の除数 4 は引き継がず、物体対ごとに `hit.bodyPair()` をキーとしてダメージには力積の和、音量には `approachSpeed` の最大値などを使う。
`hitEventThreshold` は反発閾値から独立しており、既定値はどちらも 100 cm/s。
[接触点の力積](../../Siv3D/include/Siv3D/Physics2D/P2Contact.hpp)を毎回加算すると休眠中に同じ値を繰り返し数え、更新後の `isAwake()` で絞ると入眠した回を取りこぼす。

## ジョイント

| v0.6 の呼び出し・目的 | siv8 の書き方 |
|---|---|
| `createDistanceJoint(a, p, b, q, length)` | `world.createDistanceJoint(a, b, p, q).setFixedLength(length)`。世界座標の接続点 `p` と `q` の初期距離で固定するなら `setFixedLength` は省略できる |
| `getCurrentLength()` | 現在の距離は `getLength()`、自然長は引き続き `getRestLength()` |
| `setLinearStiffness(hz, ratio)` | `setSpring(hz, ratio)`。周波数と減衰比を渡す。ばね定数・減衰係数の値は直接使えない |
| 車輪や昇降機の可動範囲 | `setLimits(lower, upper)` で指定と有効化を兼ねる。解除は `disableLimits()` |
| 車輪の `getJointLinearSpeed()` と `getJointAngularSpeed()` | `getSpeed()` は軸方向の速度、`getAngularVelocity()` は実際の相対角速度。`getMotorSpeed()` は目標角速度 |
| 反力と反トルク | [getReactionForce() と getReactionTorque()](../../Siv3D/include/Siv3D/Physics2D/P2JointBase.hpp) は刻み時間を渡さず呼ぶ。直近の計算値を返すため、更新途中の最大負荷を見逃すことがある |
| `P2MouseJoint` | [P2DragJoint](../../Siv3D/include/Siv3D/Physics2D/P2DragJoint.hpp)。掴める動的物体に専用のカテゴリを割り当て、`world.pick(cursor, filter)` で選んだら `world.createDragJoint(hit->body, cursor)` で掴む。移動は `setTarget(cursor)`、解除は `reset()` |

モーターの初回駆動には `setMotor(speed, limit)` で正の上限を与える。
駆動中の `setMotorSpeed(0)` は制動、`setMotorEnabled(false)` は駆動の解除、`setMotorEnabled(true)` は再開。上限 0 での再開は `Error`。
[距離ジョイント](../../Siv3D/include/Siv3D/Physics2D/P2DistanceJoint.hpp)は距離制限、ばね、モーターのいずれかを有効にすると固定長が解除され、すべてを無効にすると距離は自由になる。
現在の長さで再固定するなら `joint.setFixedLength(joint.getLength())` を呼ぶ。
