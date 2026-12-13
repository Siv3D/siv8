# v0.6 公式サンプルから見た Physics2D の使い勝手

[チュートリアル第 69 章](https://siv3d.github.io/ja-jp/tutorial4/physics2d/)、
[物理演算サンプル集](https://siv3d.github.io/ja-jp/samples/physics2d/)のリンク先を含む全項目と、
[ゲーム集](https://siv3d.github.io/ja-jp/samples/games/)の物理演算使用例を、[現在の公開ヘッダ](README.md#公開ヘッダ)と照合した。
対象は物理演算を使う部分。周辺の描画・入力・アセット API を含むプログラム全体の移植は別途必要になる。

## チュートリアル

番号は[第 69 章のソース](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md)に対応する。

| 節 | 呼び出し側での差と対処 |
|---|---|
| 69.1–3 クラス・更新・生成 | `makeClock()` と `step()` で端数の管理が簡潔になる。旧作の更新周波数と時間の破棄条件は明示する。 |
| 69.4–5 削除 | `release()` は `reset()`、配列の削除は `erase_all_if`。`if (body)` と `isValid()` は同じ判定。 |
| 69.6–7 表示・着色・地面 | `font(body.localID())` で生成番号を、`font(body.id())` でワールドを含む [ID](../../Siv3D/include/Siv3D/Physics2D/P2ID.hpp) を表示できる。色分けには `HSV{ body.localID() * 137.5 }` を使える。 |
| 69.8 多様な形状 | `createDynamicTriangle(pos, triangle)` などで局所図形を位置だけ変えて使える。折れ線は `P2Chain` で片面・両面を明示する。 |
| [69.9 図形取得](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md#L487-L664) | `world.findShape(hit.shape)` で選んだ部品だけを `drawFrame` で囲める。長方形は回転を保つ `getQuad()`、穴や島を含む多角形は `getMultiPolygon()` で取得する。 |
| 69.10 材質 | [操作例](../../Test/Manual/Physics2D.md)では衝突層と通知を共通にして `solid.withDensity(3)` や `solid.withSurface({ .restitution = 0.55 })` を渡す。旧材質と `P2Surface` は摩擦と反発の並びが逆なので、名前を指定する。 |
| [69.11 初期状態](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md#L815-L844)・69.14 休眠 | `setAngle`、`setVelocity`、`setAngularVelocity`、`setAwake` を生成に続けて書き、配列へ直接追加できる。 |
| 69.12–13 力・力積 | 押し続ける力は物理更新ごとに与え、単発の力積は 1 回だけ適用する。質量によらず動かすなら `applyAcceleration` と `applyVelocityChange` を使う。 |
| 69.15 重力 | `setGravity` は休眠中の物体を自動で起こさない。旧例のように必要な物体を `setAwake(true)` で起こせる。 |
| 69.16 接地 | 足場の有無は `player.isGrounded()`、特定の床との接触は `player.isTouching(ground)`、床に触れている物体の一覧は `ground.getContactBodyIDs()` で調べる。 |
| 69.17–18 支点・距離 | `createDynamicRect(pivot, rect).setAngularDamping(1)` で支点と減衰を指定できる。ジョイント作成に `.setLimits(lower, upper)` を続けて上下限を有効にできる。 |
| 69.19–20 スライダー・車輪 | `setMotorSpeed` で上限と有効状態を保って速度だけ変えられる。`wheel.drawWireframe(2)` で回転も見える。 |
| 69.21 掴んで動かす | 動的物体の層を `if (const auto hit = world.pick(point, filter))` で選び、`world.createDragJoint(hit->body, point)` で掴む。`setTarget` で動かし、`reset` で離す。 |
| 69.22 テクスチャ | `createDynamicPolygon(pos, polygon)` で画像中心を原点にした局所形状を使える。世界座標版で面積重心に置き直すと絵がずれる。 |
| 69.23 干渉フィルター | `{ .filter = team }` で材質の空引数が要らなくなる。読み出しは `shape().getFilter().category`。 |

## サンプル集

番号は[物理演算サンプル集のソース](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/physics2d.md)に対応する。

| 例 | 移植時の要点 |
|---|---|
| 1 テンプレート | `P2World{ gravity }` は数値なら Y 方向、`Vec2` なら任意の方向。更新頻度なども変えるときは `P2WorldSettings` を渡す。 |
| 2 鉄球による破壊 | 生成に `.setAwake(false)` を続けられる。形状のない支点は `createBody({ .pos = pivot })` で作れる。 |
| 3 Sketch to P2Body | 世界座標の多角形を直接渡せば、重心計算と頂点の引き戻しを省ける。 |
| 4 台車 | 車輪ジョイント作成に `.setSpring(4, 0.7).setLimits(-5, 5)` を続けられる。`joint.draw(2, color)` で可動範囲と現在位置を表示できる。 |
| 5 滑車の付いたかご | `setFixedRotation(true)` でかごの回転を固定できる。接続時の距離と異なる長さは `setFixedLength(400)` で指定する。 |
| 6 Text to P2Body | 片面の単一線分は `P2Chain::OneSided` に頂点 2 個を渡す。`createDynamicMultiPolygon(pos, glyph)` で文字の原点を保てる。 |
| 7 力による物体の移動 | `setFixedRotation` は既存の X・Y ロックを保つ。生成時は `P2BodyDef::lockRotation` も使える。目標速度に向かって加減速させる場合は `approachVelocity` を使う。 |
| 8 衝突の検出 | `for (const auto& [a, b] : world.getContactBodyPairs())` で、接触中の 2 物体の ID を 1 組ずつ取得できる。 |
| [9 衝撃の検出](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/physics2d.md#L921-L948) | 対象部品で `P2Event::Hit` を有効にし、`world.step().hits()` で `hit.totalNormalImpulse` をダメージに、`hit.point` を表示位置に使う。速度閾値と換算係数は調整する。 |
| [10 見下ろし型シューティング](https://github.com/Siv3D/Siv3D-Samples/blob/main/Samples/TopDownShooterP2/Main.cpp#L112-L118) | 初速を設定して配列へ直接追加し、`back().id()` を登録する。ムーブ元の ID は空になる。敵の位置変更には `setPos(x, y)` が使える。 |
| [11 破壊ゲーム](https://github.com/Reputeless/games/blob/main/games/005/B.md#L119-L157) | 初速を設定して配列に追加し、`body.draw().drawFrame(2, color)` で描画できる。床の現在の図形は `floor.shape().getQuad()` で取得する。 |
| 12 プラットフォーマー | 床の線分は `floor.shape().getLine()` で取り出せる。通過床には `setContactRule`、[移動床からのジャンプ](README.md#接地と移動床)には `getGroundContact()` と `setVelocityY()` を使う。 |
| [ゲーム 6 絵文字タワー](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L696-L815) | `createDynamicMultiPolygon(pos, islands)` で複数の島を画像中心に合わせて置ける。繰り返し置く場合は `P2PreparedShape` を共有して分割を一度で済ませる。 |
| [ゲーム 8 ピンボール](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L1103-L1290) | 回転板は `createDynamicRect(...).addRect(...)` で `const` 初期化できる。昇降機は `setMotorEnabled(true)` で再開し、ジョイントを個別に着色できる。バンパーの生成時に `{ .surface = { .restitution = 1.0, .restitutionThreshold = 10 } }` を渡す。 |

## 移植時の注意点

- **時間**　旧例の刻みは 1/200 秒。siv8 は既定 60 Hz。`P2World{ { .frequency = 200 } }` で 30 fps を想定すると 1 フレームに 6～7 回必要になる。
  `makeClock()` の既定上限 4 では 1 秒に 120 回まで。`makeClock(8)` ならこの条件で追従できる。周波数を合わせてもソルバーや材質の差は残る。
- **原点と材質**　[旧ピンボールの支点とバンパー](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L1126-L1158)ではフリッパーの端を原点にし、特定の部品の反発閾値を 0.1 m/s にしている。
  世界座標の箱だけを渡すと原点は中央になるため、支点の座標と局所座標の箱を渡す。反発閾値は[単位を換算](proposals/box2d-3.md#v06x-からの単位の移行)し、バンパーだけに 10 cm/s を指定する。
  [旧版の合成](https://github.com/erincatto/box2d/blob/v2.4.1/include/box2d/b2_contact.h#L48-L52)は両側の値の小さい方を使う。siv8 は片側だけに指定すると、その値がワールドの既定値を上回っても有効になる。
- **継続接触**　地面の上に乗り続けていても開始通知は 1 回。物理更新がない描画フレームにも最後の更新結果を使う。
  ワールド全体の固体の接触対は `world.getContactBodyPairs(dst)`、物体・部品ごとの相手は `getContactBodyIDs(dst)` で得られる。
  センサーの検出結果は物体ごとに `getOverlapBodyIDs(dst)`、子形状ごとに `getOverlaps(dst)` で取得する。
  [正の隙間が残る接触](box2d-behavior.md#接触と空間検索)もある。`isGrounded()` は隙間と離れる速さも調べる。
  `getGroundContact()` の法線は足場からプレイヤー向きで、`contact.normalFrom(player.id())` とは逆向きになる。
- **衝撃**　[旧リスナー](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2ContactListener.cpp#L33-L60)は物体対の接触点ごとに力積を累積した。
  [Hit](proposals/box2d-3.md#接触センサー検索の選び分け) は速度閾値を超えた子形状対ごとに全接触点の総法線力積を記録する。旧例の除数 4 をそのまま移植しない。
  特定の物体に絞る場合は `events.hits(player)` で列挙する。多数の物体対を処理する場合は `events.hits()` を一巡し、
  `hit.bodyPair()` をキーにして、例えば音量用の最大接近速度やダメージ用の力積の和を求める。
  キーは `getContactBodyPairs()` と同じ生成番号順になる。`hit.normal` は元の A → B の向きなので、
  集計した組の `a` からの法線が必要なら `hit.normalFrom(pair.a)` を使う。
  [接触点の力積](../../Siv3D/include/Siv3D/Physics2D/P2Contact.hpp)には前の更新の結果が残ることもある。
  同梱版の既定設定（60 Hz、4 サブステップ）で静的な床の上に一辺 100 cm、質量 1 kg の箱を置くと、
  30 回目の更新で `fellAsleep` が届いた。接触点の `totalNormalImpulse` の和はその回も続く 2 回も 16.33 kg·cm/s だった。
  更新後の `isAwake()` だけで選ぶと入眠した回を取りこぼす。毎回の接触対から加算すると休眠中も同じ値を数える。
- **描画**　旧[円のワイヤーフレーム](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2Circle.cpp#L50-L56)と同様に `drawWireframe` は半径線を含む。`drawFrame` は外周だけを描く。
  [部品単位の描画](proposals/box2d-3.md#描画と空間検索)では、穴のある多角形も元の輪郭を直接使える。
