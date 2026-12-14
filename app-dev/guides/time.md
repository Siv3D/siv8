# 時間とアニメーション

| 作りたい動き | 使う API | 動かせる作例 |
|---|---|---|
| 一度だけ広がる波紋、長さが変わる字幕 | [Timing](../../Siv3D/include/Siv3D/Timing.hpp) で進捗やフェードを求める | [波紋・字幕](../../Test/Manual/Timing.md) |
| 途中で止まる太陽と変わり続ける空 | [KeyframeTrack](../../Siv3D/include/Siv3D/KeyframeTrack.hpp) で位置や色の変化を時刻ごとに指定する | [昼夜](../../Test/Manual/KeyframeTrack.md) |
| ホバーやドアの途中反転 | [Transition](../../Siv3D/include/Siv3D/Transition.hpp) で今の進捗から引き返す | [ドア・ホバー](../../Test/Manual/TransitionAndSmooth.md) |
| カーソルや HP の追従 | [Smooth](../../Siv3D/include/Siv3D/Smooth.hpp) で速度を引き継いで目標に近づく | [カーソル・HP](../../Test/Manual/TransitionAndSmooth.md) |

## 同じ時刻で複数の動きを合わせる

シークや逆再生が必要なら、演出の開始からの経過時間を [Duration](../../Siv3D/include/Siv3D/Duration.hpp) で各描画に渡す。
100 ms ずつ遅れて広がる波紋では、波紋ごとに開始時刻を引いた値を半径と不透明度に使う。

```cpp
void DrawRipples(Duration t)
{
	for (int i : step(3))
	{
		const auto elapsed = t - i * 100ms;
		const double alpha = Timing::FadeInOut(elapsed, 800ms, 50ms, 600ms);
		if (alpha == 0) { continue; }
		const double u = Timing::Progress(elapsed, 800ms);
		Circle{ Scene::Center(), 10 + 120 * EaseOutCubic(u) }.drawFrame(3, ColorF{ 1.0, alpha });
	}
}
```

ループの外で位置用の `KeyframeTrack<Vec2>` と色用の `KeyframeTrack<ColorF>` を作り、両方に同じ `t` を渡す。
この組み合わせなら、座標の小数部分とイージングで範囲を超えた色を保てる。位置だけ止めたい区間の両端には同じ座標のキーを置く。
点滅も同期させるなら [Periodic](../../Siv3D/include/Siv3D/Periodic.hpp) に秒を渡す。`Periodic::Sine0_1(2_Hz, t.count())` は 1 秒に 2 周し、`t` を固定すると止まる。

表示時間が変わる字幕には `Timing::FadeInOut` が使いやすい。例えば 8 フレームの字幕に前後 6 フレームずつのフェードを付けると、
フェードインが終わる前にフェードアウトが始まる。キーの順序を組み直すことなく両方を反映できる。

## 入力で目標が変わるとき

- ドアの開閉で同じ曲線を引き返すには、`Transition` の進捗に往復とも同じイージングを使う。
- `SmoothDouble` で動かす HP ゲージが回復直後に下がるのを避けるには、目標の変更時だけ `hp.clearTarget().setTarget(next)` で速度を消す。
- 毎回 200 ms で到着させるなら、変更時の表示値と時刻を記録して `Timing::Progress(t - start, 200ms)` で補間する。`Smooth` の 200 ms は追従の滑らかさを決める時間。
- 一定速なら [Math::MoveTowards](../../Siv3D/include/Siv3D/Interpolation.hpp) に 1 更新の最大移動量を渡す。

## 衝突で演出を発生させる

[物理の固定更新](physics2d.md#入力と固定更新を合わせる)では、各ステップで [Effect](../../Siv3D/include/Siv3D/Effect.hpp) の `effect.advance(dt)` を呼んでから衝突の演出を追加し、描画時に `effect.update(0s)` を 1 回呼ぶ。
発光と原画に同じ絵を使うなら [GlowLayer2D](../../Siv3D/include/Siv3D/GlowLayer2D.hpp) で描画結果を再利用できる。

火花には `particles.draw({ .scale = scale(t), .alpha = { 1, 0, EaseOutQuad } })` のように、全体の倍率をトラック `scale` で、粒子ごとの消え方を [ParticleCurve](../../Siv3D/include/Siv3D/ParticleStyle2D.hpp) で指定できる。
物理・粒子・軌跡を巻き戻すには、時刻を戻すほかに状態の復元や再計算が必要になる。
