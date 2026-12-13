# v0.6 公式サンプルから見た Physics2D の使い勝手

**siv8 向けの設計レビュー。[形状別の生成](box2d-3.md#形状と材質)・[部品の追加](box2d-3.md#形状別の部品追加)と物体の設定チェーンは実装済み。「要補完」「不足」の改善案は未採用。**
[チュートリアル第 69 章](https://siv3d.github.io/ja-jp/tutorial4/physics2d/)、
[物理演算サンプル集](https://siv3d.github.io/ja-jp/samples/physics2d/)のリンク先を含む全項目と、
[ゲーム集](https://siv3d.github.io/ja-jp/samples/games/)の物理演算使用例を、[現在の公開ヘッダ](../README.md#公開ヘッダ)と照合した。
対象は物理演算を使う部分。周辺の描画・入力・アセット API を含むプログラム全体の移植は別途必要になる。

## 優先順位

1. **作ってすぐ使う。** [物体の設定チェーン](box2d-3.md#物体の寿命と配列)をジョイントに広げる。
   `setSpring(4, 0.7).setLimits(-5, 5)` のように連ねても、所有権と派生型の固有操作を保つ。
   一括設定の `setMotor` に加え、`setMotorSpeed` と `setMotorEnabled` で速度と有効状態を個別に変えられるようにする。
2. **物体を見て操作する。** 部品を個別に描画し、ワールド座標の図形を取り出せるようにする。ジョイント単体と回転の分かる円の描画も対象。
3. **今の接触相手を調べる。** 接地、衝撃の演出、力積によるダメージを別々に扱う。取得コストと重複・休眠時の意味を決めてから全体列挙を加える。

## チュートリアル

番号は[第 69 章のソース](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md)に対応する。
「維持」は呼び出し名が変わっても同じ操作を簡潔に書けるもの、「要補完」は手順が増えるもの、「不足」は直接対応する操作がないもの。

| 節 | 判定 | 呼び出し側での差と対処 |
|---|---|---|
| 69.1–3 クラス・更新・生成 | 維持 | `makeClock()` と `step()` で端数の管理が簡潔になる。旧作の更新周波数と時間の破棄条件は明示する。 |
| 69.4–5 削除 | 維持 | `release()` は `reset()`、配列の削除は `erase_all_if`。`if (body)` と `isValid()` は同じ判定。 |
| 69.6–7 表示・着色・地面 | 要補完 | ID が整数から世代付きの型になり、69.5 以降の表示と色分けの式が通らない。ID の書式化を用意し、色には ID 全体のハッシュを使う。比較には ID 自体を使う。 |
| 69.8 多様な形状 | 維持 | `createDynamicTriangle(pos, triangle)` などで局所図形を位置だけ変えて使える。折れ線は `P2Chain` で片面・両面を明示する。 |
| [69.9 図形取得](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md#L487-L664) | 不足 | `overlapPoint` で対象を選べても、選んだ部品だけの枠描画や図形の再利用ができない。回転した箱は `Quad`、多角形は穴と島を保つ。 |
| 69.10 材質 | 要補完 | 密度は直接指定できる。摩擦と反発は `.surface` が一段増える。組み合わせを使い回す例を示す。旧材質の位置引数は項目の取り違えが起きやすい。 |
| [69.11 初期状態](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/tutorial4/physics2d.md#L815-L844)・69.14 休眠 | 維持 | `setAngle`、`setVelocity`、`setAngularVelocity`、`setAwake` を生成に続けて書き、配列へ直接追加できる。 |
| 69.12–13 力・力積 | 維持 | 重心への適用は同じ。押し続ける力は物理更新ごとに与え、単発の力積を描画フレーム内の更新回数だけ繰り返さない。 |
| 69.15 重力 | 維持 | `setGravity` は休眠中の物体を自動で起こさない。旧例のように必要な物体を `setAwake(true)` で起こせる。 |
| 69.16 接地 | 要補完 | 地面の `getContacts(dst)` から相手を得られる。A/B の順序と複数部品の重複を利用者が毎回処理している。 |
| 69.17–18 支点・距離 | 要補完 | `createDynamicRect(pivot, rect).setAngularDamping(1)` で支点と減衰を指定できる。ジョイントの設定チェーンが必要。上下限は `setLimits(lower, upper)` で有効化まで済む。 |
| 69.19–20 スライダー・車輪 | 不足 | 上限と有効状態を維持して速度だけ変える `setMotorSpeed` がない。円の外周だけでは車輪の回転が見えない。 |
| 69.21 掴んで動かす | 維持 | `createDragJoint` に周波数・減衰比・力の上限をまとめられる。`setTarget`、`getAnchorB`、`getTarget`、`reset` で操作可能。 |
| 69.22 テクスチャ | 維持 | `createDynamicPolygon(pos, polygon)` で画像中心を原点にした局所形状を使える。世界座標版で面積重心に置き直すと絵がずれる。 |
| 69.23 干渉フィルター | 維持 | `{ .filter = team }` で材質の空引数が要らなくなる。読み出しは `shape().getFilter().category`。 |

## サンプル集

番号は[物理演算サンプル集のソース](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/physics2d.md)に対応する。

| 例 | 判定 | 移植時の要点 |
|---|---|---|
| 1 テンプレート | 要補完 | `P2World{ gravity }` のスカラー指定がなくなった。設定を使うなら `.gravity = { 0, gravity }`。 |
| 2 鉄球による破壊 | 維持 | 生成に `.setAwake(false)` を続けられる。形状のない支点は `createBody({ .pos = pivot })` で作れる。 |
| 3 Sketch to P2Body | 維持 | 世界座標の多角形を直接渡せば、重心計算と頂点の引き戻しを省ける。 |
| 4 台車 | 不足 | 車輪ジョイントのばね・可動範囲を連鎖させる。車輪の半径線とジョイントだけを描く操作が必要。 |
| 5 滑車の付いたかご | 維持 | `setFixedRotation(true)` でかごの回転を固定できる。接続時の距離と異なる長さは `setFixedLength(400)` で指定する。 |
| 6 Text to P2Body | 維持 | 片面の単一線分は `P2Chain::OneSided` に頂点 2 個を渡す。`createDynamicMultiPolygon(pos, glyph)` で文字の原点を保てる。 |
| 7 力による物体の移動 | 維持 | `setFixedRotation` は既存の X・Y ロックを保つ。生成時は `P2BodyDef::lockRotation` も使える。 |
| 8 衝突の検出 | 不足 | 全物体の継続中の接触対を直接列挙できない。物体ごとの照会では同じ対を 2 回拾う。 |
| 9 衝撃の検出 | 要補完 | 特定の物体の接触点に限定して力積を取得できる。休眠中に残った値を毎回加算しない仕組みが必要。 |
| [10 見下ろし型シューティング](https://github.com/Siv3D/Siv3D-Samples/blob/main/Samples/TopDownShooterP2/Main.cpp#L112-L118) | 維持 | 初速を設定して配列へ直接追加し、`back().id()` を登録する。ムーブ元の ID は空になる。敵の位置変更には `setPos(x, y)` が使える。 |
| [11 破壊ゲーム](https://github.com/Reputeless/games/blob/main/games/005/B.md#L119-L157) | 不足 | 発射速度は連鎖可能。塗りと枠線の連続描画、床の現在の `Quad` 取得が必要。 |
| 12 プラットフォーマー | 不足 | `setFilter` と `getContacts` で通過・着地判定は可能。床の線分を取得して独自描画する経路がない。通過床の応答判定には `setContactRule` も使える。 |
| [ゲーム 6 絵文字タワー](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L696-L815) | 維持 | `createDynamicMultiPolygon(pos, islands)` で複数の島を画像中心に合わせて置ける。繰り返し置く場合は `P2PreparedShape` を共有して分割を一度で済ませる。 |
| [ゲーム 8 ピンボール](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L1103-L1290) | 不足 | 回転板は `createDynamicRect(...).addRect(...)` で `const` 初期化できる。昇降機の速度・上限を保ったモーターの再開とジョイントの個別着色が必要。反発閾値の部品別指定は別途検討する。 |

## 実装判断に必要な差

- **時間**　旧例の刻みは 1/200 秒。siv8 は既定 60 Hz。`P2World{ { .frequency = 200 } }` で 30 fps を想定すると 1 フレームに 6～7 回必要になる。
  `makeClock()` の既定上限 4 では 1 秒に 120 回まで。`makeClock(8)` ならこの条件で追従できる。周波数を合わせてもソルバーや材質の差は残る。
- **原点と材質**　[旧ピンボールの支点とバンパー](https://github.com/Siv3D/siv3d.docs/blob/main/ja-jp/docs/samples/games.md#L1126-L1158)ではフリッパーの端を原点にし、特定の部品の反発閾値を 0.1 m/s にしている。
  世界座標の箱だけを渡すと原点は中央になる。閾値の換算値は 10 cm/s だが、ワールドに設定すると他の衝突にも効く。[単位の移行](box2d-3.md#v06x-からの単位の移行)も参照。
- **継続接触**　地面の上に乗り続けていても開始通知は 1 回。描画のたびに現在の状態が必要なら最後の更新結果を使い、物理更新がないフレームにも表示を保つ。
  まず対象物体の相手 ID を得る操作を用意し、全対が必要な場合だけワールドを走査する案を評価する。子形状単位の接触点と物体単位の重複除去を区別する。
- **衝撃**　[旧リスナーの力積](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2ContactListener.cpp#L33-L60)と `hits()` の接近速度は次元が違う。
  [接触点の力積](../../../Siv3D/include/Siv3D/Physics2D/P2Contact.hpp)には前の更新の結果が残ることもある。今の更新で解いた力積が必要な場合は、捕捉漏れ・重複・追加負荷を測ってから取得方法を決める。
- **描画**　`body.draw().drawFrame()` と個別ジョイントの描画を可能にする。旧[円のワイヤーフレーム](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2Circle.cpp#L50-L56)には回転を示す半径線がある。
  多角形の部品描画は準備済みの輪郭を再利用し、図形取得が不要な描画や点選択で世界座標の全頂点を作り直さない。
