# アニメーションの記述支援

siv8 向けの途中反転・目標変更に関する未採用案。公開 API・収録リリースとも未定。
[Timing と KeyframeTrack](../README.md) で時刻から値が決まる場面と、入力や前のフレームの速度に依存する場面を分ける。

## 比較に使う場面

[Timing](../../../Test/Manual/Timing.md) と [KeyframeTrack](../../../Test/Manual/KeyframeTrack.md) の作例を出発点に、次の場面で追加機能が役立つかを比べる。ピンボールは最後に別の作例として当てはめる。

| 場面 | 具体的な操作・期待する結果 | 最初に試す書き方 |
|---|---|---|
| 統計グラフ | 9 本の棒を 150 ms ずつずらし、各 950 ms で伸ばす。高さと合計値が別々に動かない | 棒ごとに同じ式で局所時刻を求め、1 個の進捗を共有 |
| [コピー通知](../../../Test/Manual/PatternCollection.md) | 背景を停止中にも 100 ms で現れ、1.2 s 保ち、200 ms で消える。再クリックで再開 | UI の時計からの経過時間とフェード。再開の方針は呼び出し側 |
| 字幕・動画編集 | 先に決まった表示区間の両端だけを 6 フレームずつ薄くする。コマ送り・逆再生・短い字幕も試す | `Timing::FadeInOut` で両端の傾きを維持。ピークを優先する場合は両端を全長の半分以内に短縮 |
| [マップ上の移動](../../../Test/Manual/Spline2D.md) | 経路の節点間隔を変えても等速移動を選べ、出発と到着を滑らかにもできる | 進捗を弧長へ変換し `Spline2DMeasure::pointAtDistance` に渡す |
| [波紋](../../../Test/Manual/ParticleSystem2D.md) | 3 本の輪を時間差で広げる。半径は減速、線幅と不透明度は線形。開始前は輪を描かない | `Timing::Progress` を共有。進捗 0 の初期姿勢と描画対象外を区別 |
| パズルの駒 | 盤上で移動しつつ拡大して少し行き過ぎ、着地時に元の大きさに戻す | 同じ時刻から位置と倍率を別に評価。`EaseOutBack` の振り越しを残す |
| ロゴ・タイトル | RGB を順番に点灯し、ロゴを拡大、静止、縮小する。全体の尺と一部の尺を変える | [v0.6 の作例](https://siv3d.github.io/ja-jp/samples/2d/#11-キーフレームアニメーション)を式とキー列の両方で再記述 |
| カメラ・照明 | カット中にパン、静止、ズームを重ねて空の色も変える。途中へ直接移動して確認 | `KeyframeTrack<Vec2>`、`KeyframeTrack<double>`、`KeyframeTrack<ColorF>` を同一時刻で評価 |
| [ローディング](../../../Test/Manual/TrailEffects.md) | 5 秒周期の末尾 0.3 秒だけ完成状態を維持。低速化して境界を確認 | `Periodic` と進捗。毎周の折り返しを一回限りの変化から分離 |
| 走るキャラクター | 往復の折り返しで向きを瞬時に反転。不均等なコマ長でも逆送りできる | 位置は連続値、向きとコマは時刻の比較。必要なら段階補間を別途評価 |
| ドア・ホバー | 開き途中に入力が反転し、現在位置から閉じる。開閉の所要時間も異なる | [Transition](../../../Siv3D/include/Siv3D/Transition.hpp) を基準にする |
| カーソル追従・HP バー | 移動中に目標が何度も変わる。速度を引き継ぐ追従と毎回指定時間で終わる補間を比較 | [Smooth](../../../Siv3D/include/Siv3D/Smooth.hpp) と開始値を取り直す方式を比較 |
| [粒子](../../../Siv3D/include/Siv3D/ParticleStyle2D.hpp)・[軌跡](../../../Siv3D/include/Siv3D/TrailMotion.hpp) | 粒子ごとの寿命と、時刻指定で多数の点を生成する軌跡。フレーム間のサンプルも再現 | 粒子ごとの `ParticleCurve` と演出全体の `KeyframeTrack` を併用 |
| スクロール連動の図解 | スクロール量で注釈と図の色を変える。逆方向へドラッグする | 時間に依存しない `Math::Saturate(Math::InvLerp(...))` と比較 |
| リズムゲーム・発生通知 | 更新が境界を飛び越えたときも発生は 1 回。停止中の再描画では 0 回 | ゲームの更新側で区間通過を管理。値の取得にコールバックを混ぜない |
| ピンボールで再評価 | 120 Hz の得点表示、マルチボールの帯、複数回の星の放出。スロー中にも演出と物理の位相が合う | 進捗・フェードと発生判定を分離。衝突や放出の tick を動かさない |

## v0.6 からの移行と途中反転

- [SimpleAnimation の実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/SimpleAnimation/SivSimpleAnimation.cpp)は名前で `double` の区間列を引き、内部時計から値を求める。区間前後の端値、隙間の直前値、途中からのループが有用。存在しない名前の 0、重なる区間の選択順、最初のループ終端だけ終端値になる挙動は移行時に注意する。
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

1. ドアの開閉やホバーでは往路と復路の途中で入力を何度も反転し、現在の値や速度がどう引き継がれるかを比べる。追従するカーソルや HP バーでは移動中に目標を変え、指定時間で終わることと滑らかさの優先順位を決める。
2. [Transition](../../../Siv3D/include/Siv3D/Transition.hpp) や [Smooth](../../../Siv3D/include/Siv3D/Smooth.hpp) を使う場合と比べ、保持する状態、停止と再開、異なる更新頻度での挙動を確認する。
3. 独立した複数の用途で改善がある機能だけを公開候補に絞る。最後にピンボールと未使用の作例で再検証する。公開時には[作業項目](../../../TODO.md)とこの提案を整理する。
