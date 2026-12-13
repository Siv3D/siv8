# Physics2D の設計と実装計画

**Siv3D v0.8 向け。段階 5 の事前確保を実装し、macOS で統合評価。Windows x64 の配布検証と追加機能の採否は未確定。**
[導入範囲と計測](../README.md)、[設定変更や境界条件の検証](../box2d-behavior.md)、
[実装と検証の順序](#実装の順序と完了条件)を参照。
目標は、図形を置いて動かす数行のコードから、複合地形、接触制御、大量の物体の差分同期まで同じ API で扱えること。
通過床、移動床、コンベア、複合物体、片面の坂、キャスト、振り子、ドラッグとデバッグ描画を [操作用プログラム](../../../Test/Manual/Physics2D.md) で試せる。

## v0.8 での変更点

| 項目 | v0.8 | 旧コードを移すときの変更 |
|---|---|---|
| 所有権 | `P2Body` は移動専用。配列から消すと物体も消える | 共有コピーは廃止。参照を保持する用途は `P2BodyID`、所有の移動は `std::move` |
| 生成 | `createDynamicCircle` などの形状別の関数に寸法や図形を渡す | [図形の座標と原点](#形状と材質)を選べる。材質や通知は `P2ShapeDef` で指定 |
| 多角形 | 外周と穴から凸片を準備し、同じ物体に取り付ける | 描画用三角形と物理形状の 1 対 1 の対応を廃止 |
| 単位 | cm・kg・s・rad。等倍で 1 cm = 1 シーンピクセル | 座標とサイズをそのまま使える。+Y 下、正角は時計回り |
| 時間 | `step()` は固定時間の 1 回。描画との同期は任意の時計で行う | `update()` の暗黙の経過時間、旧反復数指定を廃止 |
| 衝突 | 計算中の判定、計算後のイベント、現在状態の照会を独立させる | 物体対は `getContactBodyPairs()` の呼び出し時に集計し、接触点や法線は形状対ごとに保持 |
| 費用 | Contact・Hit・応答フックは対象を指定。移動通知の変換は要求時のみ | 通常の形状はセンサーに検知される。検知用センサーの既定密度は 0 |

鉛直方向の重力は `P2World{ 980 }`、無重力は `P2World{ 0 }`。`P2World{ {} }` は空の設定を渡すため既定の下向き重力になる。
反発の速度閾値などは[単位の移行](#v06x-からの単位の移行)に注意する。

## 物体の寿命と配列

```cpp
P2World world;
Array<P2Body> balls;
balls << world.createDynamicCircle({ 400, 100 }, 20).setVelocity({ 300, -300 });
const auto selected = balls.front().id();

// 固定更新の後
balls.erase_all_if([](const P2Body& b) { return (b.getPos().y > 600); });
if (auto b = world.findBody(selected)) { b->draw(Palette::Orange); }
```

[旧チュートリアル](https://siv3d.github.io/ja-jp/tutorial4/physics2d/) や
[落下した箱やボールを消す例](https://siv3d.github.io/ja-jp/samples/physics2d/) で頻出する操作。
siv8 の [Array::erase_all_if](../../../Siv3D/include/Siv3D/detail/Array.ipp) は移動専用の要素を扱える。

| 方式 | 配列の要素を消すと | 別の場所に保持するときの注意 |
|---|---|---|
| [v0.6 の共有所有](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2BodyDetail.cpp#L31-L50) | 最後の参照なら破棄 | `auto selected = balls.front();` やラムダの値キャプチャでも物体と世界が生き続ける |
| ワールドに寿命を集約して ID だけを返す | 物体は残る | 一括管理や保持不要の地形には便利。配列からの削除に加え、物体の明示的な破棄が必要。消し忘れると衝突が残る |
| **推奨する移動専用の所有** | その要素の物体を破棄 | ID は寿命に影響しない。別の配列へ移すにはムーブが必要。所有者をコピーする抽出・初期化はできない |

- 物体の生成関数は `[[nodiscard]]` の `P2Body` を返す。戻り値を捨てるとその式の終わりで消える。
  空、移動元、`reset()` 後は無効。ID はコピーでき、所有権の取得や破棄には使えない。
  操作は `body.draw()` や `body.applyForce(f)` と直接書ける。関数には参照で渡し、抽出リストや衝突イベントには ID を使う。
  `Array<P2Body>` へは要素のコピーが必要な初期化リストを避け、生成結果を `<<` で追加する。
  `if (body)` は `body.isValid()` と同じ判定になる。
- [物体の設定・形状名付きの部品追加・力の適用](../../../Siv3D/include/Siv3D/Physics2D/P2BodyRef.hpp)は左辺値なら同じ型の参照、右辺値なら同じ型の値を返す。
  作成直後に `P2Body&` を返すと配列への追加にコピーが必要になり、`P2Body&&` では `auto&&` で受けた参照が文末で失効する。
  左辺値と右辺値のオーバーロードを分け、明示的オブジェクト引数で `P2Body` と `P2BodyRef` の区別を保つ。
  非所有の参照を一時的に使うときの誤警告を避けるため、戻り値の破棄に対する `[[nodiscard]]` は所有型に付ける。
- 設定は記述順に実行される。途中で例外が出れば作成中の一時物体は破棄されるが、既存の物体への変更は巻き戻らない。
  `setAwake(false)` の後で角度を変えると再び起きる。初期姿勢や休眠を生成時に確定するなら `P2BodyDef` を使う。
- ムーブ構築・代入は `noexcept`。代入先の旧物体を 1 回だけ破棄し、自己ムーブを考慮する。
  再確保やソートで物体は消えない。`erase_all_if` の詰め替え中にも破棄が起こるため、接触全体を見て判定する処理では
  先に消す ID を集める。物体の破棄は更新の外で行い、デストラクタからゲームのコールバックを呼ばない。
- `P2World` も移動専用。ワールドは Box2D の領域を所有し、個々の物体はその世界の存続範囲で `P2Body` が管理する。
  `clear()` やワールドの先行破棄は全体を失効させ、残った所有者の後始末は何もしない。ムーブ時は移動元の物体を引き継ぐ。
  ワールドごとに 1 つの寿命管理用の小さな領域を用意し、物体からは有効な実体を参照できるようにする。
  世界を閉じると実体を解放してこの参照を切る。物体ごとの `shared_ptr<P2BodyDetail>` や毎回の弱参照ロックを避ける。
- `world.findBody(id)` は `Optional<P2BodyRef>` を返す。非所有の操作用ビューは対象または世界の失効まで。
  `P2Shape` は物体所有の部品へのビュー。ジョイントは移動専用で、接続先の破棄でも失効し、物体の寿命を延ばさない。
  `world.findJoint(id)` で得る `P2JointRef` は型に依存しない非所有の参照。

## 基本の使い方

```cpp
P2World world;
const auto ground = world.createStaticRect({ 400, 500 }, { 640, 30 });
auto ball = world.createDynamicCircle({ 400, 100 }, 20,
    { .surface = { .restitution = 0.8 } });

auto clock = world.makeClock();
bool kick = false;

while (System::Update())
{
    kick |= KeySpace.down();
    const auto frame = clock.advance(Scene::DeltaTime());
    for (int32 i = 0; i < frame.count; ++i)
    {
        if (std::exchange(kick, false))
        {
            ball.applyLinearImpulse({ 0, -50 });
        }
        world.step();
    }

    ground.draw();
    ball.draw(Palette::Orange);
}
```

床は `ground` の生存中だけ存在する。円の半径は 20 cm で、等倍のシーンでは 20 px。
`Cursor::PosF()` で得た座標をそのまま使える。拡大や移動には [BasicCamera2D](../../../Siv3D/include/Siv3D/detail/BasicCamera2D.ipp) を使い、変換中にカーソルを読む。
物理計算はエンジン起動や描画に依存せず、テストやリプレイでは `world.step()` だけを必要回数呼ぶ。

### 固定更新と描画

- `P2WorldSettings` で整数の周波数とサブステップ数を作成時に指定する。既定は 60 Hz、4 サブステップ。
  `step()` は `b2World_Step` 1 回とその通知の確定まで。4 サブステップでも入力・通知は 1 回。旧 `update(dt, 6, 2)` に対応する反復数はない。
- `makeClock()` はワールドの刻みをコピーした独立の `P2StepClock` を返す。`advance(elapsed)` は物理を進めず
  `{ count, alpha, droppedTime }` を返す。追い付きは既定 4 回までとし、超過した整数回分を秒で報告、端数を次回へ残す。
  例として 60 Hz で余り 0 から 0.1 秒進めると 4 回、破棄は 2 回分。実時間との同期を捨てられない用途では自前で回数を決める。
- [回数の境界試験](../box2d-behavior.md#固定更新の回数)に合わせ、秒から最寄りの ns に戻す際に丸め残しを持ち越す。
  ns × 周波数を符号付き整数に積算する。回数は `(積算値 + 周波数 / 2) / 10⁹` の整数商で求め、最大 0.5 ns の先行を許す。
  積算値から超過も含む全回数 × 10⁹ を引き、負の端数も次回に持ち越す。補間用 `alpha` は残りを 10⁹ で割って下限 0 とする。
  長い入力は整数秒を先に分ける。合計に加えて、60 fps・60 Hz で各フレーム 1 回になることも確認する。
  Box2D 用の float 刻みは物理計算と目標速度の算出に限る。`droppedTime` は時計に渡された時間のうち捨てた分。
  [Scene 側の上限](../../../Siv3D/include/Siv3D/Scene.hpp#L225-L254)で既に切られた時間は含まない。物理側から上限設定を変更しない。
- 0 回なら入力を保留し、前回のイベントを再配信しない。停止中は時計も進めない。
  [上流の時間 0 の更新](https://github.com/erincatto/box2d/blob/v3.2.0/src/physics_world.c#L883-L1024) でも接触が変わるため呼ばない。
  連続力は各回の直前、力積は入力 1 回ごと。上例では次の更新までの複数の押下を 1 つにまとめる。
  移動床を時刻で駆動するときは各物理更新時刻の目標を渡す。リプレイは更新番号に入力を対応付ける。
- 補間は描画側の選択。必要な物体だけ前回と今回の姿勢を持ち、`alpha` で位置と最短角を補間する。
  生成・瞬間移動・休眠時は両端を同期する。物理への書き戻しや全物体の履歴確保を避ける。

## 衝突をカスタマイズする

### 下キーで足場を降りる

上の床との接触だけを拒否し、下の床には着地する。衝撃の処理は物理計算が終わってから行う。

```cpp
bool dropping = false;
constexpr double clearY = (410 + 18 + 2);
P2World world;
const auto upper = world.createStaticRect(RectF{ 250, 390, 300, 20 });
const auto lower = world.createStaticRect(RectF{ 250, 590, 300, 20 });
auto player = world.createBody(
    { .type = P2Dynamic, .pos = { 400, 200 }, .useContactRule = true },
    Circle{ 0, 0, 18 }, { .events = P2Event::Hit });

world.setContactRule([floorID = upper.id(), playerID = player.id(), &dropping]
    (const P2ContactContext& c) noexcept
{
    return !(dropping && c.isPair(floorID, playerID));
});

auto clock = world.makeClock();
bool requestDrop = false;
Array<Vec2> impacts;

while (System::Update())
{
    impacts.clear();
    requestDrop |= KeyDown.down();
    const auto frame = clock.advance(Scene::DeltaTime());
    for (int32 i = 0; i < frame.count; ++i)
    {
        const auto y = player.getPos().y;
        if (std::exchange(requestDrop, false) && (y <= clearY))
        {
            dropping = true;
            player.setAwake(true);
        }
        if (y > clearY) { dropping = false; }

        const auto events = world.step();
        events.forEachHit([&](const P2HitEvent& hit)
        {
            if (hit.approachSpeed > 200) { impacts << hit.point; }
        });
    }

    const auto transform = BasicCamera2D{ { 400, 300 }, 0.9 }.createTransformer();
    upper.draw();
    lower.draw();
    player.draw();
    for (const auto& point : impacts) { Circle{ point, 5 }.draw(Palette::Orange); }
}
```

この例は空中からも降下を予約できる。床の下面 410 cm に円の半径 18 cm と
[予測接触の距離](../../../Siv3D/src/ThirdParty/box2d/include/box2d/constants.h) 2 cm を足し、中心がそれを過ぎるまで拒否を続ける。
円が床を抜けた瞬間に解除すると、120 Hz で通過直後に床の下面との開始通知が再び届く場合がある。
下から跳び抜ける床では、更新前の足元の位置、床との相対速度、床側からの法線で判定する。
上昇中に法線が反転しても捕まらないよう、抜け切るまで状態を維持する。固定の片面地形には Chain も使える。
[上流の動く床](https://github.com/erincatto/box2d/blob/v3.2.0/samples/sample_character.cpp#L599-L660) も参照。

### 物理解決の前

| 用途 | 公開案 | 条件と費用 |
|---|---|---|
| 変わらない衝突層 | `P2Filter` | 64 bit の category / mask、符号付き 32 bit の group。通常は両方向のマスクを照合。固体同士で同じ非 0 group は正なら許可、負なら拒否。全対象は全 64 bit |
| 同じ所有者の物体を除外 | 生成時の custom filter と形状の `enableCustomFiltering` | 片側以上で有効にして候補を絞る。センサー・連続判定にも関与。既存の対を毎回再評価する用途には使えない |
| 通過可否を毎回決める | `setContactRule` と動的物体の `useContactRule` | 1 つの規則を `b2World_SetPreSolveCallback` の両経路につなぐ。拒否時は通常の PreSolve で `pointCount = 0`、連続判定の PreContinuous で `false` |
| 摩擦・反発の合成 | ワールド設定の合成関数 | 係数と 64 bit 材質 ID を受ける。既定は摩擦が幾何平均、反発が最大値。上流に context 引数がないためステートレスな関数に限定 |
| 低速でも跳ね返すバンパー | `P2Surface::restitutionThreshold` | [接触点ごとに判定](../README.md#部品ごとの反発閾値)。反発係数の合成と Hit の通知閾値は独立に設定できる |

- 判定関数はワールドが所有し、初回 `step()` 前に登録する。通知を読まない回も同じ規則を適用する。
  参照キャプチャの寿命は登録期間を覆うこと。判定に使う入力は更新の直前に確定する。規則がなければ上流に空フックを登録しない。
- `P2ContactContext` は通常・連続の別、両側の物体・部品 ID、子番号、タグ、A → B の法線を渡す。
  通常は単位ベクトル。[同心円など方向が定まらない場合](../box2d-behavior.md#接触と空間検索)はゼロを許す。
  A/B が逆転し得るため `isPair()` は順不同、`normalFrom(id)` は指定側からの向きとする。
  通常は起きている動的物体の接触点があるときに判定する。連続側の候補点は将来の衝突位置であり、着地の確定通知には使わない。
  センサーに応答はない。拒否した対の新規 Begin は発生しないので、通過自体の検知にはセンサーやキャストを使う。
- [接触再利用の実測](../README.md#衝突フックを左右する挙動)を踏まえ、対象の動的物体だけ生成時から
  `enableContactRecycling = false`、その固体部品には `enablePreSolveEvents = true` を設定する。追加部品にも引き継ぐ。
  判定に使う状態を変えたら対象を起こす。
- [コンベアの速度変更](../box2d-behavior.md#休眠と移動床)など `P2Shape::setSurface` による編集は
  [対象部品の接触だけ次回再計算する](../../../Siv3D/src/Siv3D/Physics2D/P2Box2D.c)。
  休眠解除だけでは既存の接触の材質が更新されず、フィルターの付け直しは接触 ID や通知を変えてしまう。
  対象を限定すれば、生成時からの再利用禁止やワールド全体の再利用距離の変更を避けられる。
- [計算中のフック](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/types.h#L1267-L1304) はワーカー上で並行実行され得る。
  読み取り専用の表を使い、ワールドの読み書き、描画、外部状態の更新、呼び出し順・回数への依存を禁止する。
  型消去は登録時の 1 回。const 呼び出し可能かつ `noexcept` を登録時に要求し、C 境界を例外が越えないようにする。

### 物理解決の後

- `step()` は `P2StepEvents` を返す。呼び出し元で `events.forEachHit(f)`、`for (const auto& hit : events.hits())` のどちらも使える。
  Contact の Begin / End、Sensor の Begin / End、Hit に同じ形式を用意する。
  コールバックはその場だけ借り、保持しない。種類間は利用側が呼んだ順、種類内は[上流の配列順](https://box2d.org/documentation/group__events.html)。
  全種類をまたぐ発生時刻順は復元できない。複数回走査でき、消費済みにはしない。
- 対象を指定した範囲は元の通知を参照し、順序と A/B の向きを保つ。接触・衝撃はどちら側でも対象にし、
  センサーは検出側、訪問側の順で指定する。センサー同士の逆向き通知を混ぜないため。
  一時的な絞り込み範囲や列挙中に消える物体への依存を避け、イテレータは比較に使う ID を保持する。
  `events.hits(player)` を多数の物体について繰り返すと走査が重複する。全体の処理には `events.hits()` を一巡する。
- ID と必要な値をワールドの再利用バッファに確定し、次の `step()`、`clear()`、ワールドの移動・破棄まで読み取り専用とする。
  得点加算、物体の追加・破棄、力積の適用は可能。後続の記録は変更しない。処理中に先に消えた物体は `findBody` で判別する。
  `forEach` 中の再帰更新と `clear()` は拒否する。例外が起きてもガードを戻し、完了済みの計算と記録を保つ。
  シーンの切り替えで世界ごと破棄された場合に備え、`forEach` の呼び出し単位で実体を保持する。
  `span` やイベントごとには所有権を持たせないため、範囲 for では利用側で世界の寿命を保つ。
- Contact と Hit は既定で無効。`P2Event::Contact | P2Event::Hit` で併用できる。
  静的な床を含めて片側の部品で有効にすれば届く。通知が必要な衝突を絞り込める側で有効にする。
  センサーと訪問者は両方の `enableSensorEvents` が必要。通常部品は既定で参加し、装飾物などは対象外にできる。
  通知の参加設定は形状生成時に決め、購読の開始・終了は確定済みのイベントを読む側で選ぶ。
  センサー同士は方向別の 2 件。センサーは双方向の category / mask を設定し、正の group による強制許可や
  ジョイントによる除外に頼らない。[通常と連続で判定が異なる](../box2d-behavior.md#編集と破棄の順序)ため、共通の除外条件には両経路で働くフィルターを使う。
- [Hit](https://github.com/erincatto/box2d/blob/v3.2.0/src/solver.c#L1758-L1829) は閾値を超える接近速度と正の総法線力積を満たす最速の点を、接触ごとに最大 1 件報告する。
  予測接触で分離距離が正の場合があり、点は更新後の推定位置。固体の連続衝突の通知は次の更新に遅れ得る。
  [通知回収](../../../Siv3D/src/Siv3D/Physics2D/P2Events.cpp)では該当する形状対の全接触点の `totalNormalImpulse` を合計する。箱の面が床に当たると 2 点に力積が分散するため。
  物体の破棄が可能な通知処理より先に値を確定する。Box2D が[接触 ID の失効を許容](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/types.h#L1138-L1164)するため、失効時も速度と位置を残す。
- 移動と入眠は件数が多い。`world.step(moves)` で呼び出し側の配列を指定したときだけ `b2World_GetBodyEvents` から変換する。
  変更のあった物体だけを外部の姿勢表に反映し、直接の姿勢変更は別途同期する。描画だけのアプリに全件コピーを課さない。

### 接触・センサー・検索の選び分け

| 知りたいこと | 経路 | 注意点 |
|---|---|---|
| 今回何が変わったか | `step()` のイベント | Begin に接触面は含まれない。End は物体破棄やフィルター変更でも発生 |
| 指定した組に開始通知が 1 件でもあるか | `if (events.contactBegins(player, belt))`、`if (events.sensorBegins(goal, player))` | 子形状ごとの通知を 1 更新中にまとめて判定。別の更新で継ぎ目を通ると再び成立し得る |
| 今回の衝撃の強さ | `step().hits()` の `approachSpeed` と `totalNormalImpulse` | [接近速度で通知を選別](../README.md#衝撃通知の力積)。低速の押し合いや静止中の荷重の測定には使えない |
| 固体同士が接触中か | `player.isTouching(ground)`、`feet.isTouching()` | センサーや衝突応答を拒否した対は含まない。予測接触や休眠中の接触は含む |
| ある物体や部品に接触中の相手 | `ground.getContactBodyIDs(dst)`、`belt.getContactBodyIDs()` | 複数の子形状が接触しても同じ物体は 1 件。通知の設定は不要 |
| ワールド全体で接触中の物体対 | `world.getContactBodyPairs(dst)`、`world.getContactBodyPairs()` | 固体の物体対ごとに 1 件。生成番号の小さい側が `a`。通知の設定は不要 |
| 足元を支えているか | `body.isGrounded()`、`feet.getGroundContact()` | 前回の接触対に現在の姿勢・速度を適用。[移動床の速度](../README.md#接地と移動床)を含む |
| 直前にセンサーが何を検出したか | `sensor.isOverlapping(player)`、`sensor.getOverlapBodyIDs(dst)`、子形状ごとの `sensor.getOverlaps(dst)` | [検出結果](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/box2d.h#L892-L900)には高速通過済み・破棄済みの相手も含まれ得る |
| 領域に出入りした物体 | [P2SensorTracker](../../../Siv3D/include/Siv3D/Physics2D/P2SensorTracker.hpp) の `entered()` と `exited()` | 必要なセンサーにだけ用意し、物理更新ごとに `update()` を呼ぶ |
| カーソル下の部品を 1 つ選ぶ | `world.pick(point)` | 候補間の優先順位は未指定。線分と折れ線は対象外 |
| 一定距離以内で最も近い形状を選ぶ | `world.findNearest(point, maxDistance)` | 線分や穴の内壁を含む。[形状上の最近点](../README.md#検索結果をそのまま使う)と距離を取得 |
| 今の位置に置くと何かに重なるか | `world.hasOverlap(area)` | 条件を満たす 1 件で判定。編集直後の状態も照会できる |
| 範囲内の全物体に力を加える | `world.overlapBodies(area)` | 物体ごとに 1 件。子形状やタグも必要なら `world.overlapShape(area)` |
| 静止したチェックポイントをいくつ横切るか | `world.shapeCastAll(...)` | 既知の直線経路を全件検索し、開始時の内外と論理部品ごとの重複を考慮。同じ通過をセンサー通知でも加算しない |

[旧リスナー](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2ContactListener.cpp) は物体対で最大 2 点を共有し、
複合形状では法線や点が上書きされた。新しい最小単位は物理形状の対で、論理部品と子番号を保持する。センサーと訪問者の向きも保存する。
フィルター変更で同じ対の End と Begin が同時に届く。固体は接触 ID で旧接触と新接触を区別し、
物体対の遷移が必要な場合だけ全子の増減を 1 更新分まとめて接触数の 0 ↔ 正を判定する。
物体単位で追跡するなら少なくとも片側の全対象部品で生成時から Contact を有効にする。
途中参加は編集前の更新直後に通知対象の対だけで初期化する。初回照会で全世界の追跡を開始しない。
[高速センサー](../box2d-behavior.md#高速センサー)は、通過対象が 1 個でも候補の上限で見逃したり、往復しても再進入が届かなかったりする。

接触詳細には `b2Body_GetContactData / b2Shape_GetContactData` を使う。個別取得は `b2Contact_IsValid` と `b2Contact_GetData` を組み合わせる。
End 後にも有効な接触や[正の隙間を持つ接触点](../box2d-behavior.md#接触と空間検索)がある。ID の有効性や点数だけで接地を判定しない。
更新後の点は重心とアンカーから復元し、基準の異なる PreSolve の生アンカーは公開しない。
`normalImpulse` とウォームスタート・サブステップ・反発込みの `totalNormalImpulse` を区別する。
休眠中の保持値を新たな衝撃として数えず、Hit 無効時の `normalVelocity` に依存しない。

接地判定では、前回の物理更新で応答を許可した固体の対に限り、現在の姿勢で接触面を求め直す。
車輪とともに古い接触点を回転させると、転がるだけで足場から離れたように見える。
両側の速度を足場表面の同じ点で評価すれば、円の自転は法線方向の離脱速度に影響しない。
衝突判定関数を再実行せず、接地を照会しない物体の更新費用も増やさない。[照会の費用](../README.md#接地判定の費用)を参照。

相手だけの[照会](../../../Siv3D/src/Siv3D/Physics2D/P2Contact.cpp)では、接触面のコピーと座標変換を避けるため、
既に表面の更新で使う [Box2D の接触リスト](../../../Siv3D/src/Siv3D/Physics2D/P2Box2D.c)を読む。
特定の相手との判定は候補の少ない側から始める。逆向きに辿っても部品の指定は元の照会側に適用する。
相手の重複除去に使う一時的な印は、同じワールドの直列利用と、印を付けてから消すまでに
追加の確保や利用者コードの呼び出しがないことを前提とする。判定関数内では照会せず、引数の `otherBody(id)` を使う。

全体列挙は呼び出し時にだけ行う。接触候補が少ない場合は Box2D の接触配列を走査し、離れた物体の走査を省く。
それ以外は起床中と休眠中の島から接触中の形状対を読む。複数の形状対が同じ物体対に属し得る場合だけ、
その照会中に有効な物体番号の組をハッシュ集合に入れ、重複を除いてから公開 ID に変換する。
出力の配列順は保証しない。物体を破棄してから保存済みの組を使う場合は `findBody()` で生存を確認する。
[測定条件と費用](../README.md#ワールド全体の接触対)も参照。

## 単位・形状・検索

### v0.6.x からの単位の移行

既定重力は `{ 0, 980 }` cm/s²。世界座標、局所寸法、検索の始点・距離、接触位置、ジョイントのアンカーはすべて cm。
スクリーン上の図形を等倍で配置するときは `Circle` や `Polygon` をそのまま渡せる。
[旧実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/Physics2D/P2Common.hpp)と同様、密度は kg/m² のまま受け取り、
Box2D との境界で kg/cm² に換算する。100 cm 四方、密度 1 の箱の質量は 1 kg。

[旧版の内部長さ設定](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/ThirdParty/box2d/b2_user_settings.h) は 16 単位/m だった。
同梱版では[初期値を 100 単位/m に固定](../../development/third-party.md#box2d)し、接触許容差も実際の縮尺に合わせる。
許容差やソルバーが変わるため、旧版と軌道が一致するとは限らない。

| 物理量 | v0.8 の単位 | 移行時の注意 |
|---|---|---|
| 長さ・速度・重力 | cm、cm/s、cm/s² | v0.6.x と同じ。m で用意したデータは 100 倍 |
| 力・線形力積 | kg·cm/s²、kg·cm/s | N、N·s での値を 100 倍。質量 1 kg に力積 100 を与えると速度が 100 cm/s 変わる |
| トルク・角力積・慣性モーメント | kg·cm²/s²、kg·cm²/s、kg·cm² | N·m、N·m·s、kg·m² での値を 10,000 倍。慣性は重心回り。原点回りは質量 × 局所重心距離² を加える |
| 反発と Hit の速度閾値 | cm/s | 旧版の反発閾値は m/s なので 100 倍。ワールドの既定は各 100 cm/s。反発は[部品ごとに指定可能](../v06-samples.md#移植時の注意点) |
| 角度・角速度・周波数 | rad、rad/s、Hz | v0.6.x と同じ |

例えば、重力 980、中心 (400, 100)、半径 20 のボールが Y = 500 の床に当たるたびに得点する処理を移す。
重力は既定値を使い、[固定更新](#固定更新と描画)の各回で接触開始を読む。接触中の全フレームでの加算を防げる。

```cpp
P2World world;
const auto floor = world.createStaticRect({ 400, 510 }, { 800, 20 });
const auto ball = world.createDynamicCircle({ 400, 100 }, 20,
    { .surface = { .restitution = 0.8 }, .events = P2Event::Contact });
int32 score = 0;
for (int32 i = 0; i < 120; ++i)
{
    if (world.step().contactBegins(ball, floor)) { ++score; }
}
```

この例では円と箱に各 1 個の子形状しかない。複数の凸片を持つ場合は
[内部辺と通知](#内部辺と通知)に従い、ゲーム上の 1 回を何で判定するか決める。

### 基準点と速度

- `getPos()` は物体原点。`getVelocity()` と初速度は重心基準で揃える。原点や足元の速度は点を指定して取得できるようにする。
  力と力積も、重心への `applyForce(f)` と世界座標での `applyForceAt(f, point)` のように区別する。
  `setVelocityX()` と `setVelocityY()` は追従を解除する直前の他方の成分を保つ。
  `approachVelocity()` と各軸版は、物理更新 1 回分の速度変化を上限に `Math::MoveTowards()` を適用する。
  呼び出すたびに速度が変わる。描画フレーム単位やサブステップ単位での適用を避ける。
- [同梱版の `b2World_Explode`](../../../Siv3D/src/ThirdParty/box2d/src/physics_world.c#L3117-L3228) はセンサーを含む子形状ごとに投影幅に応じた力積を加える。
  部品の数や多角形の分割によらず同じ速度変化を与えるには、`overlapBodies()` で物体を一度ずつ選び、重心に `applyVelocityChange()` を適用する。
  継続的な引き寄せは `applyAcceleration()` で更新ごとに与える。いずれも呼び出し時の質量で換算する。
- [偏心した物体の初速度](../box2d-behavior.md#速度の基準点)を保つため、最終姿勢・速度ゼロで作成し、
  形状と質量が確定した後に初速度と角速度を設定する。休眠・無効・静的な物体の非ゼロ初速度や、ロック方向の初速度は生成時に診断する。
  既存物体の形状追加や密度変更では原点の瞬間速度を保つため、回転中に重心速度は変わり得る。
  ロック変更で失われる手動の質量上書きは初期範囲から外す。
- `getAngle()` は [−π, π] に折り返す。位置だけを変える `setPos`、描画、局所変換は回転の cos / sin をそのまま使う。
  [角度への反復変換によるずれ](../box2d-behavior.md#位置と回転の精度)を避け、明示的な rad 指定時だけ倍精度で三角関数を計算して
  `b2MakeRotFromUnitVector` に渡す。標準数学関数の差を含む環境間の再現性は別に測る。
- 減衰・重力倍率・休眠・移動と回転のロック・bullet・連続判定の `safetyFactor` を扱う。
  bullet 同士の連続判定には依存しない。旧 `shiftOrigin` を全物体の瞬間移動で代用しない。

### 瞬間移動と目標追従

- `setTransform`、`setPos`、`setAngle` は経路の衝突を解かない瞬間移動。通常の速度を保ち、対象と移動前の接触相手を起こす。
  `setAngle` は物体の原点を保つため、重心がずれた物体では重心の世界座標が変わる。
  [静的な床の移設](../box2d-behavior.md#休眠と移動床)では新しい位置でも休眠中の動的物体を局所検索し、
  列挙後に起こす。公開の空間検索では category や mask が 0 の形状を見落とすため、
  [内部の動的ツリー](../../../Siv3D/src/Siv3D/Physics2D/P2Box2D.c)から候補を得て正の group を含む物理フィルターを適用する。
  利用者の判定関数は次の更新まで呼ばないので、拒否される相手が起きることはある。
  動的・運動学的物体は次の更新で接触相手を起こせる。初期配置や通常の更新には周辺検索を加えない。
- 移動床は運動学的物体を使い、`setTargetTransform` で指定した目標を保持する。変更時に起こし、追従中の ID だけを集め、
  各 `step()` の直前にその刻みで目標速度を再設定する。到着後も前の速度で進み続けないようにする。
  速度制限や角度の積分の影響があり、1 回での到着は保証しない。目標の変更時に起こし、同じ目標の再指定では休眠を保つ。
  回転の固定で目標に達しないまま休眠する場合がある。[移動と回転の制限](../../../Siv3D/src/ThirdParty/box2d/src/body.c#L1925-L1971)
  の変更だけでは追従を再開できないので、`setFixedRotation` は実際に固定状態を切り替えた時だけ物体を起こす。
  `stopTarget()`・瞬間移動・無効化で追従を解除し、追従用の両速度を消す。速度の明示指定も解除してから適用する。
  破棄時は追従リストから外す。将来の種別変更でも解除し、Drag の支点には同じ追従処理を使う。

### 形状と材質

| 用途 | 呼び出し例 | 物体の原点 |
|---|---|---|
| 種類を変数で指定 | `world.createCircle(type, pos, 20)` | `pos` が円の中心 |
| 中心と寸法で配置 | `world.createDynamicRect(pos, { 80, 20 })` | `pos` が長方形の中心 |
| 世界座標の図形を配置 | `world.createKinematicRect(Rect{ 0, 0, 81, 21 })` | 中心の (40.5, 10.5) |
| 局所図形を支点に配置 | `world.createDynamicRect(pos, RectF{ 0, -10, 80, 20 })` | `pos` が左辺中央 |
| 固定の検出領域 | `world.createStaticRectSensor(rect, { .tag = 1 })` | 長方形の中心 |
| 初期姿勢や複数部品を指定 | `world.createBody(def, parts)` | `def.pos` |

- 世界座標の図形だけを渡すと、面は穴を除く面積重心、線分は中点、折れ線は世界座標の (0, 0) が物体原点になる。
  `(origin, localGeometry)` では指定した世界座標に原点を置く。物体に部品を追加したり密度を変えたりしても原点は変わらない。
- `createStaticRect({ 400, 560 }, { 800, 40 })` は左上からの長方形と設定の組にも、原点と局所長方形の組にも解釈できる。
  [長方形を受け取る引数](../../../Siv3D/include/Siv3D/Physics2D/P2World.hpp)は世界・局所ともに `Rect` / `RectF` から型推論し、型名を省いた波括弧は中心と寸法に使えるようにした。
  局所図形には `createStaticTriangle({ 10, 20 }, Triangle{ 0, 0, 100 })` のように型名を添える。三角形で両方の型名を省くと、世界座標の図形と設定の組にも一致する。
- 種別指定と物体設定を同名にすると `createCircle({}, circle)` で意図が曖昧になるため、物体設定は `createBody` に集約する。
- `Sensor` を末尾に付けると、設定の `isSensor` だけを有効にした部品を作る。既定密度 0 では動的物体を単独で作れないため、`createDynamic…Sensor` は設けない。
  質量が必要なら `world.createCircleSensor(P2Dynamic, pos, 20, { .density = 1 })` のように指定する。

```cpp
auto actor = world.createBody(
    { .type = P2Dynamic, .pos = { 400, 200 } },
    {
        { P2Capsule{ Line{ 0, -20, 0, 20 }, 20 }, { .density = 2.0, .events = P2Event::Contact } },
        { RectF{ -16, 39, 32, 4 }, { .isSensor = true } }
    });
const P2ShapeID feet = actor.shape(1).id();
```

- `world.createBody(def)` で形状のない静的・運動学的物体、`world.createBody(def, parts)` で複数部品を持つ物体を作れる。
  `parts` は局所形状と部品設定の列。繰り返し配置する場合は `Array<P2BodyPart>` を共有できる。
  先に全体を検証し、[多角形と同じ一括計算](#多角形の準備)で質量を確定した後に初速度を与える。
  後から部品を追加する場合は[追加ごとの質量計算](../README.md#複合物体の一括生成)が必要になり、回転中は初速度の基準点にも影響する。
- `P2ShapeDef` は密度、表面、衝突層、通知、タグを名前で指定する。
  密度を材質と一緒に流用するとセンサーに質量が加わり、線分には正の密度を指定できない。
  表面だけを共有する場合は `P2Surface` を渡し、共通の生成設定から密度を既定に戻す場合は `withDensity(none)` を使う。
  [上流の既定値](https://github.com/erincatto/box2d/blob/v3.2.0/src/types.c#L61-L87) に合わせ固体の密度 1、摩擦 0.6、反発 0。
  旧来の摩擦 0.2、反発 0.1 が必要なら明示する。転がり抵抗、接線速度、材質 ID は表面に置く。
  センサーは既定密度 0 で、足元検知を加えても重心や慣性を変えない。動的物体には正の総質量が必要。

| 図形 | 物理形状と境界 |
|---|---|
| 円・矩形・三角形・四角形 | 円・箱・凸多角形を直接作る。凹四角形を凸包で埋めない |
| カプセル・角丸矩形 | 中心線と半径、または内側の箱と半径。外寸を保ち、中心線長 0 は円、角丸半径上限はカプセルや円 |
| 線・開線・閉線 | `Line` と `P2Chain::TwoSided` は両面の独立した線分でセンサーにも使える。`P2Chain::OneSided` は片面の静的地形用。線だけの動的物体は不可 |
| `Polygon / MultiPolygon` | 面を保つ凸分割。穴なしで凸、8 頂点以下ならまず 1 形状を試す。静的な境界だけを使う地形は明示的に Chain を選べる |

角丸長方形の衝突形状は外寸から半径を引いて作る。一方、[Box2D の質量と慣性](../../../Siv3D/src/ThirdParty/box2d/src/geometry.c#L319-L342)は
角の頂点を外へ移動して求める近似値で、外接長方形に近い。例えば密度 1 の 200 cm 四方では半径が 100 cm に近づくと質量は約 3.99 kg、
100 cm で円に切り替わると約 3.14 kg になる。カプセルの中心線は長さ 0 または 0.5 cm 超が必要で、角丸半径の上限ではこれが長短辺の差に当たる。

[片面の折れ線](../../../Siv3D/include/Siv3D/Physics2D/P2Chain.hpp)は各辺に前後の補助点を与える。左から右の辺の表は画面の上向き。
開線をつなぐ場合には相手側の頂点を補助点に指定する。両面の独立した線分は継ぎ目で引っかかり得る。
v3.2.0 の `b2CreateChain` は部品ごとの Contact、Hit、独自フィルターの設定を受け取れない。
[単独の ChainSegment](../../../Siv3D/src/ThirdParty/box2d/src/b2_shape.c#L360-L381) で同じ隣接情報を渡すと、各辺に設定を適用でき、
生成に失敗したときも辺ごとに取り消せる。片面はセンサーの検知対象にできる。

### 形状別の部品追加

```cpp
P2World world;
const auto spinner = world.createDynamicRect({ 300, 200 }, { 60, 6 })
    .addRect(6, 60)
    .setAngularVelocity(2);

auto box = world.createDynamicRect({ 200, 100 }, 40);
box.addCircleSensor(80).addRectSensor({ 0, 20 }, { 24, 4 }, { .tag = 2 });
const auto tip = box.addShape(Circle{ 0, -24, 4 });
box.shape(tip).setDensity(2);
```

- `addCircle` や `addRectSensor` などは[物体を返す](#物体の寿命と配列)。位置は局所座標で、省略すると物体原点に中心を置く。
  `addPreparedShape` と `addPreparedShapeSensor` は準備時の原点を保つ。島を複数含む `MultiPolygon` も 1 部品として扱う。
- `addShape / addSensor` は追加した部品の ID を返す。一時的な `P2Body` を通すと式の終わりで ID が失効するため、所有者には左辺値を要求する。
  `world.findBody(id).value()` などの一時的な `P2BodyRef` は元の所有者が残るため、図形の型を明示して ID を取得できる。
- `SizeF` は `Vec2` の別名で、`addRect(size, def)` は `addRect(center, size)` と競合する。原点を中心とする長方形には `addRect(w, h)` を使う。
  原点を省いた形式の一辺・幅・高さをすべて算術型から推論すると、空の波括弧が数値 0 に変換されない。
  `addRect(20, {})` は一辺 20 と既定設定、`addRect({}, 20)` と `addRect({}, { 20, 30 })` では先頭が局所原点になる。

### 多角形の準備

世界座標で 1 個置く場合は `world.createDynamicPolygon(polygon)`。局所座標のまま配置する場合は `world.createDynamicPolygon(origin, polygon)`。
繰り返し配置する場合は [P2PreparedShape](../../../Siv3D/include/Siv3D/Physics2D/P2PreparedShape.hpp) を使う。
描画用の輪郭と検証済みの凸片をワールドから独立した不変データとして共有し、配置ごとに姿勢・材質・タグを変えられる。
円や箱を直接渡す経路には汎用ビルダーや部品ごとの仮想クラスを使わない。

```cpp
P2World world;
const Polygon block{ { 0, 0 }, { 100, 0 }, { 100, 50 }, { 50, 50 }, { 50, 100 }, { 0, 100 } };
const auto piece = P2PreparedShape::Prepare(block, { 50, 50 });
if (!piece) { throw Error{ piece.error().message() }; }
Array<P2Body> blocks;
for (int32 i = 0; i < 10; ++i)
{
    blocks << world.createBody({ .type = P2Dynamic, .pos = { 150 * i, 100 } }, *piece);
}
```

1. **輪郭を入力にする。** [Polygon](../../../Siv3D/include/Siv3D/Polygon.hpp#L259-L300) の `outer() / inners()` を
   `Vec2` のまま物体の局所座標で扱う。世界座標からの変換が必要なら指定した原点を倍精度で先に引く。
   `vertices() / indices()` は描画専用で、[並べ替えたメッシュ](../../../Test/Test_Polygon.cpp#L141) や
   [座標精度によって穴が潰れる例](../../../Test/Test_Polygon.cpp#L879) がある。既存の描画用インデックスを輪郭に当てない。
2. **凸片を作る。** 空・自己交差・不正な穴を準備時に検出する。重複終点や形を変えない直線上の中間点を整理し、
   [上限 8 頂点](https://box2d.org/documentation/md_collision.html) で単一の凸形状になるものを先に処理する。
   [既存の Triangulate](../../../Siv3D/src/Siv3D/Polygon/Triangulate.cpp#L113-L129) で外周と穴から再構築した描画用メッシュを分割にも使う。
   共有辺で隣接を引き、結合後も単純・凸で上限内の片をまとめる。候補が複数なら細片の解消を優先し、同点は元の辺番号で決める。
   すべての組を総当たりせず、最小片数は保証しない。凹部や穴を凸包で埋めたり、隙間対策に片を重ねたりしない。
3. **成否を輪郭で判断する。** 最終候補を float に変換し、`b2ComputeHull` の点数と頂点、`b2ValidateHull` を確認してから
   `b2MakePolygon` を呼ぶ。各境界辺が残り、内部辺が逆向きに対を成し、面積と穴が保たれることを調べる。
   [薄い三角形の試験](../README.md#小さい形状と細い三角形) のように、単独で失敗する三角形も隣接片と結合できるので先に捨てない。
   局所的な対角線の変更や、穴なしで内点から全辺が見える場合は扇状分割も試す。「田」のように穴が横に並ぶと、
   Earcut が穴を結ぶ辺の中間点を除き、内部辺が対にならない場合がある。分割方向を最大 2 回変え、元の座標で検証する。
   表現できなければ特定できた島・輪郭・頂点を `P2Error` で返し、準備全体を失敗させる。近似や簡略化は呼び出し側が選ぶ。
4. **論理部品を保つ。** 1 回の追加に 1 個の `P2ShapeID` を割り当て、島・凸片を子番号で識別する。
   `MultiPolygon` は互いに面積の重ならない島を扱い、重複する面を一体として使う場合は先に和集合を求める。
   複数の子の生成と密度変更は全子で `updateBodyMass = false` とし、最後に `b2Body_UpdateMassFromShapes` を 1 回呼ぶ。
   [生成時間の比較](../box2d-behavior.md#速度の基準点)を踏まえ、単一形状の直接生成は通常の自動更新を使う。
   [同じ密度での早期終了](https://github.com/erincatto/box2d/blob/v3.2.0/src/shape.c#L1267-L1293) があるので最後の子に再計算を委ねない。
   追加・変更から戻った時点で質量、重心、慣性を取得できる。[分割ごとの費用と接触数](../README.md#凸片数と接触)も参照。

### 内部辺と通知

- [滑走とセンサーの試験](../README.md#分割がゲームの挙動に現れる例) を回帰条件にする。片を減らしても内部辺が残ることがある。
  滑走する静的地形には輪郭ごとの片面 Chain を使い、穴の向きは外周と逆にする。Chain は面内の検出や質量を持たない。
  静的物体でも面のセンサーや内部の点選択には凸片を用いる。動的な凹形状の継ぎ目を一律に PreSolve で無効化しない。
- 物理形状ごとの接触点・法線と生の通知は保持する。センサーの進入・退出は
  [物体 ID の集合の差](../README.md#センサーの照会と追跡)で求める。連続する検出で子が交代しても重複せず、
  穴を通って検出が途切れれば退出と再進入になる。離れた島でも 1 部品なら同じ領域として扱う。

### 描画と空間検索

- [部品の描画](../../../Siv3D/src/Siv3D/Physics2D/P2Shape.cpp)は物体ごとに姿勢を 1 回取得し、折れ線や多角形の共有データを直接使う。
  図形の種類は生成時の正規化後に決まり、センサーかどうかとともに部品の寿命中は変わらない。
  毎フレーム子形状から推定すると、子が 1 個の多角形や折れ線を三角形や線分と区別できない。
  物体の描画ではセンサーを省き、`findShape` などで明示した部品はセンサーも描く。
- [図形取得](../../../Siv3D/include/Siv3D/Physics2D/P2Shape.hpp)は、取得時の世界座標で独立した値を返す。
  長方形の回転は 4 頂点に反映できるが、角丸長方形は角の半径を保つため中心まわりの回転角を別に渡す。
  `Quad` は凸の場合だけ直接保持し、凹の場合は多角形の輪郭を使う。島の番号と凸分割の子番号は別物。
- 通常の描画の線幅は cm。塗りつぶしの対象が線分・折れ線の場合だけ画面上で約 1 ピクセルにする。
  `drawWireframe` でも分割線を省き、円の向きはその部品の中心から物体の局所 X 軸の正方向に示す。
  ジョイントの両端が重なる場合はピンを表示する。ドラッグの支点は次回更新前でも最新の目標を用いる。
- 距離ジョイントの `drawSpring` は、ピンが占める長さを引いて [線分のばね描画](../../../Siv3D/src/Siv3D/Line/SivLineSpring.cpp)に渡す。
  伸縮は巻き数を保ったまま山の間隔で示す。極端な圧縮では線の内側が交差し、半透明の線が重ね塗りになるため、その手前から振幅を下げる。
  折れ目の形は全ての山と谷で共有できる。既定は `JoinStyle::Bevel` で、`Round` を選んだときだけ表示倍率に応じて円弧を分割する。
  性能比較では、ピンを含む描画と線分単体を分け、線幅、表示倍率、接続点間の距離を揃える。
- [drawDebug](../../../Siv3D/src/Siv3D/Physics2D/P2DebugDraw.cpp) は `b2DefaultDebugDraw()` を初期化して可視範囲を渡す。
  分割線の幅、点の直径、接触法線の長さは画面単位。片面の折れ線の法線は Box2D の 20 cm を保つ。
  v3.2.0 は接触法線とスライダーの接続線の両方を `b2_colorDimGray` で渡す。法線の画面長補正を接続線に適用しないよう、
  ジョイントと接触法線を同時に表示する場合だけ走査を分ける。依存の更新時は[描画テスト](../../../Test/Test_Physics2DDebugDraw.cpp)で再確認する。
- 点を含む全件には `overlapPoint`、候補の列挙には `overlapAABB` を使う。凸形状の重なりは `overlapShape`、
  移動ベクトルを使う最短の掃引は `shapeCast`、全件の掃引は `shapeCastAll`。四角形の検索には凸のものを渡す。
  全件の取得は[出力配列を再利用](../README.md#検索結果をそのまま使う)して書き込んだ範囲を返し、値返し版からも同じ処理を呼ぶ。
  `P2QueryFilter` の category と mask は既定で両方とも全 64 bit。双方向で照合するため、mask が 0 の形状は対象外。
  全件は順不同。必要時のみ距離と ID で整列する。AABB は候補、形状の重なりにも上流の許容誤差がある。
- 最近点は [Box2D の半径補正](../../../Siv3D/src/ThirdParty/box2d/src/distance.c#L599-L608)で形状の内側でも表面に出るため、
  内部は点の包含判定で区別する。線分は単精度の端点補間で線上の点にも隙間が生じるため、検索位置から倍精度で射影する。
  上限 0 の場合も、実際に距離 0 の形状を検出するまで候補の探索を続ける。
- `overlapBodies` は子形状の絞り込み後に物体ごとにまとめる。接触相手の列挙と同じ物体スロットの印を使い、
  物体 ID の整列と再検索を省く。印を付けている間は利用者関数を呼ばず、例外時も出力済みの物体の印を戻す。
  返す `P2BodyRef` は物体を所有しない。範囲 for の途中で他の対象を破棄した場合は、次の参照の有効性を確認する。
- [木をまたぐ途中終了](../box2d-behavior.md#接触と空間検索)を保証するため、照会ごとに停止状態を保持し、終了後の利用者関数の再呼び出しを防ぐ。
  `forEachOverlap` は false、`forEachShapeCastHit` は `P2CastAction::Stop` で終了し、後者は `Clip` で距離も短縮できる。
  利用者関数からの同一世界への編集と更新は拒否する。デストラクタからの破棄は最も外側の列挙終了まで延期し、
  物体と接続したジョイントが両方破棄される場合はジョイントを先に処理する。
  出力配列の拡張を含めて例外は C 境界内で捕捉し、走査終了後に再送出する。
- `raycast / raycastAll / forEachRaycastHit` は [Ray2D](../../../Siv3D/include/Siv3D/Ray2D.hpp) と有限の最大距離を受ける。
  どの経路でも [始点の重なりを無視](https://github.com/erincatto/box2d/blob/v3.2.0/src/physics_world.c#L2672-L2688) する単位は物理形状。
  複合形状の内部からは別の子の内部辺に当たり得る。部品全体の除外は `P2ShapeID` で全子に適用する。
  元の輪郭から出口を求める用途は [Geometry2D の境界検索](../../geometry2d/README.md) に分ける。形状キャストの初期重なりは距離・法線がゼロになり得る。
  自分やセンサーを除く最短検索は列挙中に不採用を飛ばし、採用した距離だけで範囲を短縮する。最初の 1 件を捨てて終えない。
  キャストは現在の世界に対する掃引。移動する相手の相対運動まで再現しない。

### ジョイント

共通の[寿命・接続先・反力取得](../../../Siv3D/include/Siv3D/Physics2D/P2JointBase.hpp)をまとめ、操作は型別にする。
生成時は世界座標のアンカーと軸を受け、
両物体の初期姿勢を考慮して [ローカルフレーム](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/types.h#L610-L716) に変換する。
接続物体同士の衝突は既定で無効。両方の物体を残して接続を切る場合は[静止中の衝突の再開](../box2d-behavior.md#接続を解除した直後の衝突)に注意する。
動的物体を含まない接続は解決されないため、生成時に診断する。
接続先からその物体に関係するジョイントだけを辿れるようにし、[通常の更新](../README.md#モーター付きの支点)や破棄時の全件走査を避ける。

7 種とも作成に続けて設定できる。例えば `world.createWheelJoint(chassis, wheel, center, { 0, 1 }).setSpring(4, 0.7).setLimits(-5, 5)` をそのまま配列に入れられる。
共通操作の `setCollideConnected` を挟んでも派生型を保つ。[物体](#物体の寿命と配列)と同様に、一時オブジェクトの所有権は結果に移し、既存の変数からは参照を返す。

支点・スライダー・車輪・距離のモーターは `setMotor(speed, limit)` で初期設定する。
[振り子の操作例](../../../Test/Manual/Physics2D.md)のように `setMotorEnabled(false)` で駆動を止め、`setMotorSpeed(speed)` で目標速度だけを変更して `setMotorEnabled(true)` で再開できる。
`setMotor(speed, 0)` は目標速度を設定し、上限を 0 にして駆動を止める。上限 0 での有効化は `Error` を送出し、設定や物体の休眠状態を変えない。
駆動できないのに[距離ジョイントの固定長だけが外れる](../box2d-behavior.md#ジョイント)のを避け、他の 3 種も同じ条件に揃える。
目標速度 0 は上限の範囲で制動する。距離ジョイントでモーターを無効にしても固定長には戻らないため、その位置で固定するには `joint.setFixedLength(joint.getLength())` を使う。

| クラス | 対応と移行上の注意 |
|---|---|
| `P2PivotJoint` | Revolute。初期相対角を 0 とする。角度制限は上流で ±0.99π までに制限される |
| `P2DistanceJoint` | 固定長では上流の制限とモーターが効かないため、有効化時に固定を解除する。上下限が等しければ自然長も揃えて固定。ばね力は負が張力で、上限を 0 にすると押し返さない |
| `P2SliderJoint / P2WheelJoint` | Prismatic / Wheel。指定した軸を A 側の接続枠の X 軸に合わせる。サスペンションの変位速度には A の回転による軸方向の変化も含める |
| `P2DragJoint` | [公式のドラッグ](https://github.com/erincatto/box2d/blob/v3.2.0/samples/sample.cpp#L448-L482) と同様に内部の形状なし Kinematic と Motor の組。支点は物体数と移動通知から除き、対象先行破棄でも回収。無重力でも引けるよう既定の最大ばね力は作成時の質量 × 12,000 cm/s² |
| `P2MotorJoint / P2WeldJoint` | 速度・姿勢追従と溶接。Motor は上限とばねが既定でゼロのため、生成時に少なくとも 1 つの駆動を指定する。Weld のばねは 0 Hz で剛結に戻る |

旧 `setLinearStiffness(hz, ratio)` の周波数と減衰比を優先する。旧ばね定数や粘性係数をそのまま Hz や比に流用しない。
角度・変位は型別の取得関数や両端の世界座標の枠を使う。回転した枠で誤差が出る汎用のずれ量は公開しない。

[設定変更後も力が残る条件](../box2d-behavior.md#設定を変えた後の力)に対処する。v3.2.0 では次の方法を採り、上流の更新時に再評価する。

- 駆動や制限を変更したら両端を起こす。同じ値を毎フレーム指定しても休眠できるように、単精度への変換後に比較する。
  Pivot / Slider / Wheel のばね停止は明示的な無効化に変換する。
- Motor と Distance は[上流の修正](../../development/third-party.md#box2d)を取り込み、停止した駆動の力積だけを次の更新で除く。
  Motor の再生成は[運転を続ける軸](../../../Test/Test_Physics2DMotorJoint.cpp)の力積まで失うため避ける。
  Distance の有効な制限範囲を変更するときと固定長からの切り替え時には、旧制約の力積を自然長の再設定で消す。
- **力・トルクの閾値通知と自動破断は初期範囲から外す。** [ばね成分、集中接続、瞬間的な超過](../box2d-behavior.md#反力と破断判定)
  をいずれも検出できるまで保留する。更新後の全ジョイント走査では短いピークが消える。
  更新後の反力は `dt` 引数なしで取得できる。支点のばねトルクとスライダーの軸方向のばね力も含む。

## 組み込みと性能

### ID と実装境界

- 公開型は `Siv3D/include/Siv3D/Physics2D/` に置き、`Siv3D.hpp` から利用できるようにする。
  `Siv3D/src/Siv3D/Physics2D/` に寿命管理、ID 対応、イベント回収、形状準備、描画を分離する。C ヘッダを公開せず `b2Default*Def()` から定義を作る。
  形状準備は `Result<P2PreparedShape, P2Error>` で原因と部品位置を返す。簡易生成は同じ検証を使い、
  退化形状や別世界の接続は `Error` で伝える。部分生成時は作ったものだけ取り消す。
- [上流の物体 ID](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/id.h) は世界の世代を持たず、物体の世代は 16 bit。
  [公開 ID](../../../Siv3D/include/Siv3D/Physics2D/P2ID.hpp) ではワールドの識別子と種類別の生成番号を使う。
  ワールドを移動しても ID はそのまま。`clear()` はワールドの識別子を更新し、各種類の採番を 1 からやり直す。
  破棄した番号は再利用しない。内部のドラッグ支点は採番の対象外。生成に失敗した場合の欠番は許す。
- 物体・部品・ジョイントの型付き ID は 12 B。ワールド 32 bit、非公開の添字 24 bit、生成番号 40 bit を 32 bit ずつに分けて保持する。
  8 B では長時間の連続生成やワールドの再作成で上限が近く、16 B では大量の接触通知が大きくなる。
  接触の `P2ContactID` にはワールドと `b2StoreContactId` の全 3 語を保持する。接触専用の生成番号は割り当てない。
- [管理配列](../../../Siv3D/src/Siv3D/Physics2D/P2Slots.hpp)の直接参照で検索は O(1)。
  [空間検索中の破棄](../../../Siv3D/src/Siv3D/Physics2D/P2Query.cpp)では保留リストにつないだ後も ID を照合できる必要がある。
  生成番号とリンクを 64 bit に収めることで、管理枠の追加領域を従来と同じ 8 B に保つ。
  上限は種類別に 16,777,215 枠（内部支点・End 通知待ちを含む）、累計 1,099,511,627,775 番。毎秒 1 万件で約 3.5 年に相当する。
  ワールドはプロセス内で `clear()` を含めて累計 4,294,967,295 個まで。上限を超える操作は作成前に拒否する。
- 物理形状は `b2StoreShapeId` で論理部品・子番号・物体・タグに逆引きする。
  ネイティブ ID の内部構造や伸縮する配列の要素ポインタを使わない。更新中は対応表を固定する。
  前の実ステップに存在した形状を破棄したら次回の End 回収まで記録を残す。更新間に生まれて消えた形状は記録を解放する。
  デストラクタでの追加確保や End の合成は行わない。配信中に消した物体の End は次の実ステップで旧 ID を使って報告する。
  `clear()` と世界の破棄では保留分も破棄し、通知しない。
- [ネイティブ ID の周回](../box2d-behavior.md#id-の再利用)で End と Begin が両方消える場合がある。
  形状の逆引き登録で回収待ちのキーと衝突したら、公開前の生成を取り消して再試行する。再衝突は生成エラーとし、
  既存の記録を上書きしない。生成時の登録結果を使い、各更新での全形状の検査や履歴の無制限な蓄積を避ける。

### ビルドと並列実行

- [依存ライブラリの手順](../../development/third-party.md) に沿って MIT の LICENSE、`include/box2d` と
  [公式のソース一式](https://github.com/erincatto/box2d/blob/v3.2.0/src/CMakeLists.txt) を
  `Siv3D/src/ThirdParty/box2d/` に置く。サンプルやベンチの依存は含めない。
  `ThirdParty.md` と `LicenseList.hpp` を更新し、Xcode、Visual Studio と `.filters` で C17 と非公開の include パスを指定する。
  `msdfgen/core/Shape.cpp` と出力名が重ならないよう、両プロジェクトで `src/shape.c` を `src/b2_shape.c` として取り込む。
- [公式の浮動小数点設定](https://github.com/erincatto/box2d/blob/v3.2.0/CMakeLists.txt) に合わせ、
  Clang/GCC は `-ffp-contract=off`、MSVC は `/fp:precise`。高速演算による再結合を避ける。
  Apple Silicon は NEON。Windows x64 の要件は次節に示す。
- Box2D の C と直接ヘッダを読む C++ の間で `NDEBUG` と `B2_ENABLE_ASSERT` の設定を揃える。
  [ヘッダ側の assert](https://github.com/erincatto/box2d/blob/v3.2.0/include/box2d/base.h#L166-L173) だけ有効な組み合わせで
  `b2MakeRotFromUnitVector` を使うと `b2InternalAssert` がリンクできなかった。
  [Xcode の Release 設定](../../../macOS/OpenSiv3D.xcodeproj/project.pbxproj)では Box2D の C ファイルと
  [C++ 側の include 部分](../../../Siv3D/src/Siv3D/Physics2D/P2WorldDetail.hpp) に `NDEBUG` の指定を限定する。
- [精度と並列数の比較](../README.md#精度と並列数)から、C と C++ の双方で単精度に統一する。
  [世界位置倍精度](https://github.com/erincatto/box2d/blob/v3.2.0/docs/large_worlds.md)
  は `b2Pos` と世界変換の位置を拡張し、局所演算と AABB は float のまま。
  将来採用する場合は世界位置と局所ベクトルの変換を分け、検索の原点を対象近くに置いてから局所量を float にする。
- [内蔵スケジューラ](https://github.com/erincatto/box2d/blob/v3.2.0/docs/foundation.md) を使用。
  既定 1 worker、重い世界は生成時に `P2WorldSettings{ .workerCount = 4 }` などで指定する（呼び出し元込み、上限 32）。
  個々のタスクに `AsyncTask` を生成しない。世界の生成・破棄だけは共通の排他制御を行い、独立した世界の計算を直列化しない。
  同一世界の更新・編集・所有者の破棄は利用側で直列化し、Step 中に外部から照会しない。
  更新外の読み取り専用の並列キャストには照会ごとに独立した出力領域を渡し、ワールド共通の一時バッファを使わない。
- [事前確保](../README.md#ワールドの事前確保)は `P2World::getCapacityHint()` と `P2WorldSettings::capacity` で指定する。
  静的地形の追加でも接触作成を有効にし、ツリーの再構築を強制しない。

### x64 の配布条件

**AVX2 非対応環境での動作を必須とする。** [Box2D 3.2 の実行時選択](../README.md#x64-の-simd-選択) を使う。
[上流の MSVC 設定](https://github.com/erincatto/box2d/blob/v3.2.0/src/CMakeLists.txt#L185-L189) に従い、
`contact_solver_w8.c` だけに `/arch:AVX2` を設定する。判定側の `simd.c`、`contact_solver_w4.c`、共通処理、Siv3D 本体は従来の命令セットを保つ。
全体の AVX2 指定や SIMD の一律無効化はしない。

1. Debug / Release の実コンパイルオプションと両経路のリンクを確認する。ソース結合で専用指定をほかのファイルに波及させない。
2. AVX2 を使えない x64 実機または CPU 機能を制限した VM で、**同一の配布バイナリ**を起動する。
   `b2IsAVX2Available() == false` と、接触が多数あるシーンでの継続動作を確認する。アプリの起動だけで済ませない。
3. AVX2 対応機では通常実行と `b2World_EnableSSE2Fallback(world, true)` を比較する。
   [上流の試験](https://github.com/erincatto/box2d/blob/v3.2.0/test/test_determinism.c#L235-L265) と同じく各回の状態ハッシュを照合し、
   通知列も確認する。強制切り替えだけでは起動時や共通処理への AVX2 命令混入を検出できない。

[SIMD 比較](../../../Test/Test_Physics2DIntegration.cpp)と[ワーカー数の比較](../../../Test/Test_Physics2DEvents.cpp)は通常のテストに含める。
Windows では対応機で次を実行し、非対応機には同じリビジョンとビルド済みの `WindowsDesktop/App` を用意する。
非対応機では先に SHA-256 の一致を確認し、同じテストコマンドに `-SkipBuild` を付けて実行する。

```powershell
./WindowsDesktop/run-tests.ps1 -Configuration Release -TestArguments '--test-case=Physics2DSIMD.*,Physics2DBenchmark.step'
Get-FileHash ./WindowsDesktop/App/Siv3D-Test.exe -Algorithm SHA256
```

[テストレポート](../../development/README.md#windows)で `Box2D AVX2 available=` の値と結果を照合する。
描画を含む一括計測はフィルターを `'--test-case=Physics2D*'` に広げる。
macOS では `CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Physics2D*'` を使う。

## 実装の順序と完了条件

| 段階 | 実装範囲 | 次に進むための確認 |
|---|---|---|
| 1. 依存と寿命 | 安定タグの再確認と固定、C ビルド、ID、円・箱、力、固定更新、最小描画 | 非 AVX2 x64、質量・偏心力積と初速度、位置変更時の回転、カメラとカーソル、描画周波数と更新回数、別世界・古い ID、配列の再確保・詰め替え・移動・全消去、世界の先行破棄 |
| 2a. 通知と介入 | Contact、Hit、センサー、フィルター、通常・連続の応答フック、局所照会、移動通知 | 更新 0 回・複数回、通知の未読、配信中の破棄、同じ対の End と Begin、ID 周回、A/B 反転、通過床と高速衝突 |
| 2b. 移動と検出 | 瞬間移動、目標追従、接触中の材質変更、円のキャストと重なり | 休眠中の床の移設、追従停止、接線速度、センサーの往復・候補過多、上位ビット、途中終了と例外 |
| 3a. 多角形 | 輪郭からの準備、凸片結合、再分割、部品と子の対応 | 正八角形・L 字・枠・正 64 角形・文字の穴と質量分布、密度変更、失敗時の無変更。準備・反復生成・接触数・更新時間を別計測 |
| 3b. その他の形状と検索 | 複合部品、線、カプセル、角丸、キャスト、描画とデバッグ | センサー追加前後の重心、継ぎ目の滑走、表裏、子形状間の遷移、初期重なり・自分の除外 |
| 4. ジョイント | Pivot、Distance、Slider、Wheel、Drag、Motor、Weld | 回転済み物体の接続、振り子、車輪、ばね・モーター停止、ロープ解除、休眠復帰、無重力でのドラッグ、対象の先行破棄 |
| 5. 統合評価 | 配布精度、並列数、事前確保、移行例を確定 | 両デスクトップ環境で既定構成と高負荷時の費用、再現性、x64 の両経路を確認 |

[円・箱での計測結果](../README.md#siv3d-経由の費用)を段階 3 以降の型とバッファ構成に反映する。

段階ごとに `Test/Test_Physics2D*.cpp` で描画に依存しない検証を追加する。
目視と操作感は `Test/Manual/` の 1 本のプログラムに集約する。
[プロジェクト登録とホスト検証](../../../AGENTS.md) に従い、対象テストとホスト全体を実行する。

Release で同じ生成順、初期条件、更新列を使い、Box2D 直接呼び出し、ラッパー最小設定、既定設定、
生成と破棄、接触詳細取得、対象限定と全体のフック、描画投入を分けて測る。積み上げのほか、接触の大量発生・消滅、休眠主体、
多数のセンサー、高速移動、複合地形を含める。予熱後の中央値・p95、確保数、再利用接触数、
`b2World_GetProfile / GetCounters` と外側の経過時間を記録する。メモリの `byteCount` はプロセス全体の値。
定常状態でラッパーの不要な再確保がなく、通知のみの費用が全接触数に比例しないことを確認する。
特に同じ通知数で休眠中の接触を増やす試験と、[同時衝突](../README.md#通知対象を絞る効果)で通知数だけを変える試験を分ける。
1 / 2 / 4 workers の同一精度・同一入力で状態ハッシュ、世界識別子を除いたイベント列、入眠ステップを照合する。
性能の絶対値は合否判定に入れない。

### 独立した拡張候補

[キャラクター移動](https://github.com/erincatto/box2d/blob/v3.2.0/docs/character.md) はカプセルと平面制約を使う方式、
動的な Mover / Pogo の両方を別途試す。風・抵抗、反発の伝播も用途ごとに評価する。
接触点の選別や法線編集は通常の PreSolve だけの拡張候補。連続判定側には接触面のデータがない。
[記録・復元](https://github.com/erincatto/box2d/blob/v3.2.0/docs/recording.md) はまず開発用診断に限定する。
録画は custom filter、PreSolve、PreContinuous と併用できないため、未使用の空フックを常設しない。
実験段階のスナップショットには所有ハンドル、描画形状、user data、材質合成関数などの再構築が必要で、
版や精度をまたぐセーブ形式としては扱わない。
