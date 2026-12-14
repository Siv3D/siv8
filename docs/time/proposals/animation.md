# アニメーションの記述支援

siv8 向けの未採用案。以下の `Animation` と `AnimationCurve` は仮称で、公開 API・収録リリースとも未定。
判断の単位は「どの入力から、何を、いつまで求めるか」。描画やゲームの更新順を変えず、時刻を受け取って値を返す部分から試す。

## 比較に使う場面

各行は試作の課題。リンクは出発点となる実例で、変更後の演出を含むものではない。
最初の設計ではピンボールを外し、最後に別の作例として当てはめる。

| 場面 | 具体的な操作・期待する結果 | 最初に試す書き方 |
|---|---|---|
| 統計グラフ | 9 本の棒を 150 ms ずつずらし、各 950 ms で伸ばす。高さと合計値が別々に動かない | 棒ごとに同じ式で局所時刻を求め、1 個の進捗を共有 |
| [コピー通知](../../../Test/Manual/PatternCollection.md) | 背景を停止中にも 100 ms で現れ、1.2 s 保ち、200 ms で消える。再クリックで再開 | UI の時計からの経過時間とフェード。再開の方針は呼び出し側 |
| 字幕・動画編集 | 先に決まった表示区間の両端だけを 6 フレームずつ薄くする。コマ送り・逆再生・短い字幕も試す | 全長指定と保持長指定を比較。短い場合の重なり方を暗黙に決めない |
| [マップ上の移動](../../../Test/Manual/Spline2D.md) | 経路の節点間隔を変えても等速移動を選べ、出発と到着を滑らかにもできる | 進捗を弧長へ変換し `Spline2DMeasure::pointAtDistance` に渡す |
| [波紋](../../../Test/Manual/ParticleSystem2D.md) | 3 本の輪を時間差で広げる。半径は減速、線幅と不透明度は線形。開始前は輪を描かない | `Progress` を共有。進捗 0 の初期姿勢と描画対象外を区別 |
| パズルの駒 | 盤上で移動しつつ拡大して少し行き過ぎ、着地時に元の大きさに戻す | 同じ時刻から位置と倍率を別に評価。`EaseOutBack` の振り越しを残す |
| ロゴ・タイトル | RGB を順番に点灯し、ロゴを拡大、静止、縮小する。全体の尺と一部の尺を変える | [v0.6 の作例](https://siv3d.github.io/ja-jp/samples/2d/#11-キーフレームアニメーション)を式とキー列の両方で再記述 |
| カメラ・照明 | カット中にパン、静止、ズームを重ねて空の色も変える。途中へ直接移動して確認 | `Vec2`、`double`、`ColorF` のキー列を同一時刻で評価 |
| [ローディング](../../../Test/Manual/TrailEffects.md) | 5 秒周期の末尾 0.3 秒だけ完成状態を維持。低速化して境界を確認 | `Periodic` と進捗。毎周の折り返しを一回限りの変化から分離 |
| 走るキャラクター | 往復の折り返しで向きを瞬時に反転。不均等なコマ長でも逆送りできる | 位置は連続値、向きとコマは時刻の比較。必要なら段階補間を別途評価 |
| ドア・ホバー | 開き途中に入力が反転し、現在位置から閉じる。開閉の所要時間も異なる | [Transition](../../../Siv3D/include/Siv3D/Transition.hpp) を基準にする |
| カーソル追従・HP バー | 移動中に目標が何度も変わる。速度を引き継ぐ追従と毎回指定時間で終わる補間を比較 | [Smooth](../../../Siv3D/include/Siv3D/Smooth.hpp) と開始値を取り直す方式を比較 |
| [粒子](../../../Siv3D/include/Siv3D/ParticleStyle2D.hpp)・[軌跡](../../../Siv3D/include/Siv3D/TrailMotion.hpp) | 粒子ごとの寿命と、時刻指定で多数の点を生成する軌跡。フレーム間のサンプルも再現 | `ParticleCurve` を維持。生成時刻から求める点の式だけを共通化 |
| スクロール連動の図解 | スクロール量で注釈と図の色を変える。逆方向へドラッグする | 時間に依存しない `Math::Saturate(Math::InvLerp(...))` と比較 |
| リズムゲーム・発生通知 | 更新が境界を飛び越えたときも発生は 1 回。停止中の再描画では 0 回 | ゲームの更新側で区間通過を管理。値の取得にコールバックを混ぜない |
| ピンボールで再評価 | 120 Hz の得点表示、マルチボールの帯、複数回の星の放出。スロー中にも演出と物理の位相が合う | 進捗・フェードと発生判定を分離。衝突や放出の tick を動かさない |

## 第 1 候補の呼び出し方

```cpp
// elapsed は Stopwatch::elapsed() などの Duration。i は符号付きの棒番号
const double u = Animation::Progress(elapsed - i * 150ms, 950ms);
const double height = Math::Lerp(0.0, targetHeight, EaseOutCubic(u));

// Effect のコールバックが受け取った double t は秒。現れる時間、保つ時間、消える時間の順
const double alpha = Animation::FadeInOut(t, 100ms, 1200ms, 200ms);

// 物理 tick は引き算を済ませてから相対時刻として使う
const double open = Animation::Progress(tick - startTick, 44);
```

- `Progress(elapsed, length)` は開始前に 0、終了以降に 1。長さ 0 は開始時に 1 へ切り替える。`Math::InvLerp` の外挿や引数順は変更しない。簡単な `Math::Saturate(t / 0.5)` なら現状でも短い。遅延、単位変換、長さ 0 を含む呼び出し全体で比べる。
- `FadeInOut(t, in, hold, out)` は 0 → 1 → 1 → 0。区間外は 0。出入りが 0 ならその端で即時切替、保持が 0 なら三角形、全て 0 なら常に 0。区間は開始を含み終了を含まない。長さは非負を前提にする。固定尺の字幕では `hold = total - in - out` が残るため、全長が既知の案とも比較する。同じ型・引数数で両解釈を提供しない。
- `double` 同士は同一単位。長さが [Duration](../../../Siv3D/include/Siv3D/Duration.hpp) のとき、経過時間には `Duration` または `Effect` などから来る秒の `double` を試す。複数の長さは単位付き同士か数値同士に揃える。`double t` に `t - 100ms` は書けないので `Duration{ t } - 100ms` の負担も評価する。
- `250ms / 500ms` は C++ の整数除算で 0。比を求める前に浮動小数へ変換する。`100ms + 200ms` と、各項を秒の `double` にしてからの加算は丸めが異なる。瞬時に消える境界を確認し、厳密な発生判定には整数の tick を残す。
- 時刻の暗黙取得、ヒープ確保、名前検索、対象への書き込みを行わない。補間前の進捗を制限し、イージング後の値は保つ。数値と `Vec2`、`ColorF` は [Math::Lerp](../../../Siv3D/include/Siv3D/Interpolation.hpp) と [Easing](../../../Siv3D/include/Siv3D/Easing.hpp) で組める。角度の最短経路は `LerpAngle`、意図的な多回転は通常の補間を選ぶ。
- 進捗だけで「まだ始まっていない」と「開始した瞬間」は区別できない。終了後に最後の値を保持する場合と、描画を打ち切る場合も分ける。`Effect` の終了や対象の所有は[既存の時間制御](../README.md#effect-の時間と描画)に任せる。任意時刻の値を再現できても物理・粒子・軌跡の履歴は復元されない。

### 既存 API だけで短く書ける例

地図の移動で出発と到着を滑らかにするなら `Math::Smoothstep(0.18, 2.78, t)` で秒の指定と緩急を兼ねられる。
3 秒で往復する車も `Math::Smoothstep(Periodic::Triangle0_1(3s, t))` で進捗が得られる。
進捗を線幅と半径に別の緩急で適用する波紋や、長さと遅延を単位付きで指定するグラフで、新しい式がどれだけ役立つかを比べる。

## 多段の変化と v0.6 からの移行

- [SimpleAnimation の実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/SimpleAnimation/SivSimpleAnimation.cpp)は名前で `double` の区間列を引き、内部時計から値を求める。区間前後の端値、隙間の直前値、途中からのループが有用。存在しない名前の 0、重なる区間の選択順、最初のループ終端だけ終端値になる挙動は移行時に注意する。
- ロゴとカメラの双方で時間の分岐が残れば、`AnimationCurve<T>` 1 本を 1 つの値とし、`scale(t)`、`position(t)` のように使う案を試す。時刻の昇順、キー間のイージングの所属、保持、同時刻の扱いを比較する。等しい値のキーを並べても、境界で瞬時に別の値に飛ぶ変化は表せない。初回は時刻比較で十分かを確かめる。保存したキー列を複数対象で共有し、評価時は確保しない。粒子用の固定長格納を一般化する費用は加えない。
- [EasingAB の実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/detail/EasingAB.ipp)は完了後の `start()` で端点を交換する。途中反転とは異なり、帰りも同じ緩急で進める。例えば帰路の 25% で `1 - EaseOutQuad(0.25)` は 0.5625、進捗を逆に読む `EaseOutQuad(0.75)` は 0.9375。`Transition` で置き換えられる範囲を見極め、完了後のトグルと移動中の目標変更を別々に試す。

## 他エンジン・ライブラリからの判断材料

| 参照先 | 試す点・保留する点 |
|---|---|
| [Unity の AnimationCurve](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/AnimationCurve.Evaluate.html) と [Bevy の Curve](https://docs.rs/bevy/latest/bevy/math/curve/trait.Curve.html) | 任意の位置から値を得る。入力範囲外の扱いを明示し、複雑な曲線合成は必要性が出てから検討 |
| [Godot の Tween](https://docs.godotengine.org/en/stable/classes/class_tween.html) と [DOTween](https://dotween.demigiant.com/documentation.php) | 手動補間、直列、並列、指定位置への挿入。まず局所時刻の共有とずらしで同じ演出を記述し、対象の寿命や競合を管理する仕組みの必要性を判定 |
| [Unreal Engine の Timelines](https://dev.epicgames.com/documentation/en-us/unreal-engine/timelines-in-unreal-engine) | 数値・ベクトル・色の同期とイベントを比較。シーク時の再発火やスキップの方針を値の取得に持ち込まない |
| [Tweeny](https://mobius3.github.io/tweeny/) | C++ で到達値と所要時間を順に書く方式。連鎖記法と時刻を直接並べる方式で、途中の尺変更の手間を比べる |
| [Flutter の Interval](https://api.flutter.dev/flutter/animation/Interval-class.html) と [Remotion の interpolate](https://www.remotion.dev/docs/interpolate) | UI の時間差と、フレームを入力にした映像の多点補間を検証。時間の単位を正規化率に固定しない |

## 採否の決め方

1. 棒グラフ、通知、波紋、経路移動を現行式と候補で並べる。宣言、更新、終了判定も含めて、重複する式、単位変換、長さ変更時に直す箇所、保持する状態を比較する。単に式が長くなる箇所は既存 API を使う。
2. 同じ入力を順再生・逆順・飛び飛びに与え、停止、負の局所時刻、境界直前と直後、長さ 0、異なるフレームレートでの値と見た目を確認する。変化する入力を使った Release 計測で手書き式との差と評価時の確保を調べる。
3. 独立した複数の用途で改善がある機能だけを公開候補に絞る。ロゴ、カメラ、字幕でキー列と式を比較し、入力で動くドア・追従は別に判断する。最後にピンボールと未使用の作例で再検証する。公開時には[作業項目](../../../TODO.md)とこの提案を整理する。
