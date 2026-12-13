# v0.6 公式サンプルから見た Physics2D の使い勝手

**siv8 向けの設計レビュー。「不足」の改善案は未採用。**
[チュートリアル第 69 章](https://siv3d.github.io/ja-jp/tutorial4/physics2d/)、
[物理演算サンプル集](https://siv3d.github.io/ja-jp/samples/physics2d/)のリンク先を含む全項目と、
[ゲーム集](https://siv3d.github.io/ja-jp/samples/games/)の物理演算使用例を、[現在の公開ヘッダ](../README.md#公開ヘッダ)と照合した。
対象は物理演算を使う部分。周辺の描画・入力・アセット API を含むプログラム全体の移植は別途必要になる。

## チュートリアル

番号は[第 69 章のソース](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md)に対応する。
「維持」は同じ用途の処理を簡潔に書けるもの、「不足」は直接対応する操作がないもの。

| 節 | 判定 | 呼び出し側での差と対処 |
|---|---|---|
| 69.1–3 クラス・更新・生成 | 維持 | `makeClock()` と `step()` で端数の管理が簡潔になる。旧作の更新周波数と時間の破棄条件は明示する。 |
| 69.4–5 削除 | 維持 | `release()` は `reset()`、配列の削除は `erase_all_if`。`if (body)` と `isValid()` は同じ判定。 |
| 69.6–7 表示・着色・地面 | 維持 | `font(body.localID())` で生成番号を、`font(body.id())` でワールドを含む [ID](../../../Siv3D/include/Siv3D/Physics2D/P2ID.hpp) を表示できる。色分けには `HSV{ body.localID() * 137.5 }` を使える。 |
| 69.8 多様な形状 | 維持 | `createDynamicTriangle(pos, triangle)` などで局所図形を位置だけ変えて使える。折れ線は `P2Chain` で片面・両面を明示する。 |
| [69.9 図形取得](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md#L487-L664) | 維持 | `world.findShape(hit.shape)` で選んだ部品だけを `drawFrame` で囲める。長方形は回転を保つ `getQuad()`、穴や島を含む多角形は `getMultiPolygon()` で取得する。 |
| 69.10 材質 | 維持 | [操作例](../../../Test/Manual/Physics2D.md)では衝突層と通知を共通にして `solid.withDensity(3)` や `solid.withSurface({ .restitution = 0.55 })` を渡す。旧材質と `P2Surface` は摩擦と反発の並びが逆なので、名前を指定する。 |
| [69.11 初期状態](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md#L815-L844)・69.14 休眠 | 維持 | `setAngle`、`setVelocity`、`setAngularVelocity`、`setAwake` を生成に続けて書き、配列へ直接追加できる。 |
| 69.12–13 力・力積 | 維持 | 重心への適用は同じ。押し続ける力は物理更新ごとに与え、単発の力積を描画フレーム内の更新回数だけ繰り返さない。 |
| 69.15 重力 | 維持 | `setGravity` は休眠中の物体を自動で起こさない。旧例のように必要な物体を `setAwake(true)` で起こせる。 |
| 69.16 接地 | 維持 | `ground.getContactBodyIDs()` で相手を 1 体ずつ取得する。特定の物体との接触なら `player.isTouching(ground)` で調べられる。 |
| 69.17–18 支点・距離 | 維持 | `createDynamicRect(pivot, rect).setAngularDamping(1)` で支点と減衰を指定できる。ジョイント作成に `.setLimits(lower, upper)` を続けて上下限を有効にできる。 |
| 69.19–20 スライダー・車輪 | 維持 | `setMotorSpeed` で上限と有効状態を保って速度だけ変えられる。`wheel.drawWireframe(2)` で回転も見える。 |
| 69.21 掴んで動かす | 維持 | `createDragJoint` に周波数・減衰比・力の上限をまとめられる。`setTarget`、`getAnchorB`、`getTarget`、`reset` で操作可能。 |
| 69.22 テクスチャ | 維持 | `createDynamicPolygon(pos, polygon)` で画像中心を原点にした局所形状を使える。世界座標版で面積重心に置き直すと絵がずれる。 |
| 69.23 干渉フィルター | 維持 | `{ .filter = team }` で材質の空引数が要らなくなる。読み出しは `shape().getFilter().category`。 |

## サンプル集

番号は[物理演算サンプル集のソース](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/physics2d.md)に対応する。

| 例 | 判定 | 移植時の要点 |
|---|---|---|
| 1 テンプレート | 維持 | `P2World{ gravity }` は数値なら Y 方向、`Vec2` なら任意の方向。更新頻度なども変えるときは `P2WorldSettings` を渡す。 |
| 2 鉄球による破壊 | 維持 | 生成に `.setAwake(false)` を続けられる。形状のない支点は `createBody({ .pos = pivot })` で作れる。 |
| 3 Sketch to P2Body | 維持 | 世界座標の多角形を直接渡せば、重心計算と頂点の引き戻しを省ける。 |
| 4 台車 | 維持 | 車輪ジョイント作成に `.setSpring(4, 0.7).setLimits(-5, 5)` を続けられる。`joint.draw(2, color)` で可動範囲と現在位置を表示できる。 |
| 5 滑車の付いたかご | 維持 | `setFixedRotation(true)` でかごの回転を固定できる。接続時の距離と異なる長さは `setFixedLength(400)` で指定する。 |
| 6 Text to P2Body | 維持 | 片面の単一線分は `P2Chain::OneSided` に頂点 2 個を渡す。`createDynamicMultiPolygon(pos, glyph)` で文字の原点を保てる。 |
| 7 力による物体の移動 | 維持 | `setFixedRotation` は既存の X・Y ロックを保つ。生成時は `P2BodyDef::lockRotation` も使える。 |
| 8 衝突の検出 | 維持 | `for (const auto& [a, b] : world.getContactBodyPairs())` で、接触中の 2 物体の ID を 1 組ずつ取得できる。 |
| [9 衝撃の検出](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/physics2d.md#L921-L948) | 維持 | 対象部品で `P2Event::Hit` を有効にし、`world.step().hits()` で `hit.totalNormalImpulse` をダメージに、`hit.point` を表示位置に使う。速度閾値と換算係数は調整する。 |
| [10 見下ろし型シューティング](https://github.com/Siv3D/Siv3D-Samples/blob/main/Samples/TopDownShooterP2/Main.cpp#L112-L118) | 維持 | 初速を設定して配列へ直接追加し、`back().id()` を登録する。ムーブ元の ID は空になる。敵の位置変更には `setPos(x, y)` が使える。 |
| [11 破壊ゲーム](https://github.com/Reputeless/games/blob/main/games/005/B.md#L119-L157) | 維持 | 初速を設定して配列に追加し、`body.draw().drawFrame(2, color)` で描画できる。床の現在の図形は `floor.shape().getQuad()` で取得する。 |
| 12 プラットフォーマー | 維持 | 床の線分は `floor.shape().getLine()` で取り出せる。通過床の応答判定には `setContactRule`、接地判定には `getContacts` を使える。 |
| [ゲーム 6 絵文字タワー](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L696-L815) | 維持 | `createDynamicMultiPolygon(pos, islands)` で複数の島を画像中心に合わせて置ける。繰り返し置く場合は `P2PreparedShape` を共有して分割を一度で済ませる。 |
| [ゲーム 8 ピンボール](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L1103-L1290) | 不足 | 回転板は `createDynamicRect(...).addRect(...)` で `const` 初期化できる。昇降機は `setMotorEnabled(true)` で再開し、ジョイントを個別に着色できる。反発閾値の部品別指定はできない。 |

## 実装判断に必要な差

- **時間**　旧例の刻みは 1/200 秒。siv8 は既定 60 Hz。`P2World{ { .frequency = 200 } }` で 30 fps を想定すると 1 フレームに 6～7 回必要になる。
  `makeClock()` の既定上限 4 では 1 秒に 120 回まで。`makeClock(8)` ならこの条件で追従できる。周波数を合わせてもソルバーや材質の差は残る。
- **原点と材質**　[旧ピンボールの支点とバンパー](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L1126-L1158)ではフリッパーの端を原点にし、特定の部品の反発閾値を 0.1 m/s にしている。
  世界座標の箱だけを渡すと原点は中央になる。閾値の換算値は 10 cm/s だが、ワールドに設定すると他の衝突にも効く。[単位の移行](box2d-3.md#v06x-からの単位の移行)も参照。
- **継続接触**　地面の上に乗り続けていても開始通知は 1 回。物理更新がない描画フレームにも最後の更新結果を使う。
  ワールド全体の固体の接触対は `world.getContactBodyPairs(dst)`、物体・部品ごとの相手は `getContactBodyIDs(dst)` で得られる。
  センサーの検出結果は `getOverlaps(dst)` で別に取得する。
  [正の隙間が残る接触](../box2d-behavior.md#接触と空間検索)もある。足元の支持判定では `getContacts(dst)` の
  `contact.normalFrom(player.id())` で下向きの法線を選び、接触点の分離距離や相対速度も確認する。
- **衝撃**　[旧リスナー](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2ContactListener.cpp#L33-L60)は物体対の接触点ごとに力積を累積した。
  [Hit](box2d-3.md#接触センサー検索の選び分け) は速度閾値を超えた子形状対ごとに全接触点の総法線力積を記録する。旧例の除数 4 をそのまま移植しない。
  物体対ごとに 1 回だけ処理したい場合は、その更新の通知を物体 ID の順序を揃えてまとめる。音量には最大接近速度、ダメージには力積の和などを使える。
  [接触点の力積](../../../Siv3D/include/Siv3D/Physics2D/P2Contact.hpp)には前の更新の結果が残ることもある。
  同梱版の既定設定（60 Hz、4 サブステップ）で静的な床の上に一辺 100 cm、質量 1 kg の箱を置くと、
  30 回目の更新で `fellAsleep` が届いた。接触点の `totalNormalImpulse` の和はその回も続く 2 回も 16.33 kg·cm/s だった。
  更新後の `isAwake()` だけで選ぶと入眠した回を取りこぼす。毎回の接触対から加算すると休眠中も同じ値を数える。
- **描画**　旧[円のワイヤーフレーム](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2Circle.cpp#L50-L56)と同様に `drawWireframe` は半径線を含む。`drawFrame` は外周だけを描く。
  [部品単位の描画](box2d-3.md#描画と空間検索)では、穴のある多角形も元の輪郭を直接使える。
