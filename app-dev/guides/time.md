# 時間とアニメーション

| やりたいこと | 使う API | 動かせる作例 |
|---|---|---|
| ゲームを止めてメニューだけ動かす | [Scene](../../Siv3D/include/Siv3D/Scene.hpp) | [ポーズとスロー](#ポーズとスロー) |
| ゲームを一瞬止めて自動で再開する | [時計の選び方](#時計の選び方) | [ヒットストップ](#ヒットストップを自動で解除する) |
| 入力を画面に早く反映する | [EngineOption::FramePacing](../../Siv3D/include/Siv3D/EngineOption.hpp) | [入力の反応と表示間隔](#入力の反応と表示間隔) |
| 描画より細かい刻みでゲームを進める | [FixedStepClock](#固定刻みで更新する) | [航路とスロー再生](../../Test/Manual/CoastalRoute.md) |
| 同じフレーム内で処理時間を測る | [RealtimeStopwatch](../../Siv3D/include/Siv3D/Stopwatch.hpp) | [ソートの所要時間](#処理時間を測る) |
| 一度だけ広がる波紋、長さが変わる字幕 | [Timing](../../Siv3D/include/Siv3D/Timing.hpp) で進捗やフェードを求める | [波紋・字幕](../../Test/Manual/Timing.md) |
| 途中で止まる太陽と変わり続ける空 | [KeyframeTrack](../../Siv3D/include/Siv3D/KeyframeTrack.hpp) で位置や色の変化を時刻ごとに指定する | [昼夜](../../Test/Manual/KeyframeTrack.md) |
| 歩行や爆発の絵を切り替える | [スプライトシートの連番再生](#スプライトシートの連番再生) | [炎のループと寿命に沿った再生](../../Test/Manual/ImageProcessing.md) |
| 連番画像を 1 つのファイルにまとめる | [アニメーション画像の保存と変換](#アニメーション画像の保存と変換) | [シートから GIF を作る](../../docs/image/README.md#アニメーション-gif-の出力) |
| ホバーやドアの途中反転 | [Transition](../../Siv3D/include/Siv3D/Transition.hpp) で今の進捗から引き返す | [ドア・ホバー](../../Test/Manual/TransitionAndSmooth.md) |
| カーソルや HP の追従 | [Smooth](../../Siv3D/include/Siv3D/Smooth.hpp) で速度を引き継いで目標に近づく | [カーソル・HP](../../Test/Manual/TransitionAndSmooth.md) |

## ポーズとスロー

P キーでゲームを一時停止し、スペースキーを押している間は半速にする。
ボールはシーンの時間、暗転はシーンの停止や倍率の影響を受けないアプリの時間で動かす。

```cpp
# include <Siv3D.hpp>

void Main()
{
	Transition shade{ 200ms, 150ms };

	while (System::Update())
	{
		if (KeyP.down()) { Scene::SetPaused(not Scene::IsPaused()); }
		Scene::SetTimeScale(KeySpace.pressed() ? 0.5 : 1.0);

		const double x = (Scene::CenterF().x + 200 * Periodic::Sine1_1(4s));
		Circle{ x, Scene::CenterF().y, 40 }.draw();

		shade.update(Scene::IsPaused(), Scene::AppDeltaTime());
		Scene::Rect().draw(ColorF{ 0.0, 0.5 * shade.value() });
	}
}
```

停止と倍率は次のフレームから変わる。`Scene::IsPaused()` と `Scene::GetTimeScale()` は現在のフレームの値を返す。
ポーズ中もループと入力は続くので、操作や加点を止めるには `if (not Scene::IsPaused())` でゲームの更新を囲む。
[物理時計](physics2d.md#入力と固定更新を合わせる)の `advance()` はシーンの差分に従う。手動で呼ぶ `world.step()` は停止中も進む。

## 時計の選び方

ゲーム内の演出には [Stopwatch](../../Siv3D/include/Siv3D/Stopwatch.hpp)、制限時間には [Timer](../../Siv3D/include/Siv3D/Timer.hpp) を使う。
ポーズ中も動かす演出には `App` で始まる型、処理の所要時間や通信の期限には `Realtime` で始まる型を選ぶ。
どの型も個別の更新処理は不要。表は計測中で、時計自身の速度が等倍の場合を示す。

| 選ぶ基準 | シーン時間 | アプリ時間 | 実時間 |
|---|---|---|---|
| 経過時間を測る | `Stopwatch` | `AppStopwatch` | `RealtimeStopwatch` |
| 残り時間を測る | `Timer` | `AppTimer` | `RealtimeTimer` |
| 主な用途 | 移動、クールダウン | メニュー、ヒットストップの解除 | 処理時間の計測、タイムアウト |
| シーンのポーズ中 | 止まる | 進む | 進む |
| シーンの時間倍率 | 従う | 影響なし | 影響なし |
| 固定刻み・フレーム間隔の上限 | 従う | 従う | 影響なし |
| 同一フレーム内 | 進まない | 進まない | 進む |

例えば `Scene::SetFixedDeltaTime(60_Hz)` を指定すると、1 フレームの描画に 100 ms かかっても、次のフレームで `AppStopwatch` は 1/60 秒だけ進む。
シーンを半速にしていれば `Stopwatch` は 1/120 秒進み、`RealtimeStopwatch` は実際にかかった時間を示す。

すぐに計測を始めるには `StartImmediately::Yes` を指定する。`Stopwatch{}` と `Timer{ 1s }` は未開始、`Stopwatch{ 1s }` は 1 秒で一時停止した状態になる。
3 種類のストップウォッチには個別に `setSpeed()` を使える。

指定した時間が経ったかどうかは `Timer` の `reachedZero()` で判定する。
例えば 120 Hz の固定刻みで、`Timer timer{ (120_Hz).period() }` と `Stopwatch sw` の `start()` を同じフレームで呼ぶ。
等速なら 1 フレーム後に `timer.reachedZero()` は `true` になる。設定時間も経過時間も 8,333,333 ns に丸められるためだ。
`sw >= (120_Hz).period()` は、これよりわずかに長い 1/120 秒と比較するので、`true` になるのは 2 フレーム後。

一定の周期で処理を繰り返すには [FixedStepClock](#固定刻みで更新する) を使う。
満了のたびに `restart()` すると、周期を超えた分の時間が失われる。`FixedStepClock` はその端数を次のフレームに持ち越す。

### ヒットストップを自動で解除する

スペースキーでボールの動きを 200 ms 止める。解除を待つ時計に `Timer` を使うと、その時計も止まってしまう。
ここでは `AppTimer` で停止時間を測り、止まっている間に白い円を広げる。

```cpp
# include <Siv3D.hpp>

void Main()
{
	Stopwatch motion{ StartImmediately::Yes };
	AppTimer hitStop{ 200ms };

	while (System::Update())
	{
		const Vec2 pos = Scene::CenterF().movedBy(200 * Periodic::Sine1_1(3s, motion.sF()), 0);
		Circle{ pos, 32 }.draw(Palette::Orange);

		if (KeySpace.down())
		{
			hitStop.restart();
			Scene::SetPaused(true);
		}

		if (hitStop.isStarted())
		{
			const double t = hitStop.progress0_1();
			Circle{ pos, 32 + 60 * t }.drawFrame(4, ColorF{ 1.0, 1.0 - t });
			if (hitStop.reachedZero())
			{
				hitStop.reset();
				Scene::SetPaused(false);
			}
		}
	}
}
```

ボールだけを半速にするには `motion.setSpeed(0.5);` を使う。シーンも半速なら合わせて 0.25 倍になる。
速度を変えても経過時間は飛ばず、`restart()` 後も指定した速度が続く。

### 処理時間を測る

10 万個の数値を並べ替える時間をマイクロ秒で測る。配列の生成後に計測を開始し、ログ出力の前に値を読み取る。

```cpp
# include <Siv3D.hpp>

void Main()
{
	auto values = Array<double>::Generate(100'000, [] { return Random(); });

	const RealtimeStopwatch sw{ StartImmediately::Yes };
	values.sort();
	const double elapsedUs = sw.usF();

	Logger << U"Sort " << elapsedUs << U" µs, min " << values.front();
}
```

ここで `Stopwatch` や `AppStopwatch` を使うと、処理に何秒かかっても計測結果は 0 になる。
同様に、`System::Update()` を呼ばずに `Timer` や `AppTimer` の満了を待つループは終了しない。
ゲームでは毎フレーム満了を確認する。通信などで実時間の期限を設ける場合は `RealtimeTimer` を使う。
v0.6 の計測コードを移すときは[時計の移行時の注意](../../docs/time/clocks.md#移行時の注意)を参照。

## 入力の反応と表示間隔

Windows 版と macOS 版では、指定を省くと `Smooth` になり、一時的に処理が重くなっても表示間隔の安定を優先する。
照準やペン先の動きを画面に早く反映したいときは、`Main()` の外で `LowLatency` を指定する。

```cpp
# include <Siv3D.hpp>

SIV3D_SET(EngineOption::FramePacing::LowLatency);

void Main()
{
	while (System::Update())
	{
		Circle{ Cursor::PosF(), 24 }.drawFrame(2);
	}
}
```

VSync を有効にしたままカーソルを左右に動かし、カーソルの先端と円の中心のずれを見る。
`SIV3D_SET` の行を外すか、`SIV3D_SET(EngineOption::FramePacing::Smooth);` に変えて再ビルドし、同じ動きで比べる。
`LowLatency` では急な負荷で表示間隔が乱れることがある。VSync が有効なときは、負荷が続くと表示の安定を優先し、余裕が戻ると再び遅延を抑える。
ゲームの更新間隔を一定にするには、次の `FixedStepClock` を使う。

## 固定刻みで更新する

移動や衝突判定を毎秒 120 回にそろえるには [FixedStepClock](../../Siv3D/include/Siv3D/FixedStepClock.hpp) をループの外で作る。
物理ワールドなしでも使える。描画ごとに 1 回 `advance()` し、前後の状態を保持する。

```cpp
# include <Siv3D.hpp>

void Main()
{
	FixedStepClock clock{ 120_Hz };
	Vec2 previous{ 100, 200 }, current = previous;
	while (System::Update())
	{
		const auto frame = clock.advance();
		for (int32 i = 0; i < frame.count; ++i)
		{
			previous = current;
			current = Math::MoveTowards(current, Cursor::PosF(), 360.0 / 120);
		}
		Circle{ previous.lerp(current, frame.alpha), 16 }.draw();
	}
}
```

描画は 1 ステップ分遅れる。瞬間移動時は前後を同じ座標にし、再スタート時は `clock.reset()` で端数も消す。
入力を一度だけ反映する場合は[更新回数が 0 のフレーム](physics2d.md#入力と固定更新を合わせる)に注意する。

スロー再生には `clock.advance(Scene::DeltaTime() * 0.2)` のように渡す秒数を変える。
1 回の更新で動かす距離はそのままにする。既定の上限は 8 回で、超過分は `frame.droppedTime` 秒として返る。
例えば 120 Hz の更新を 10 fps で収録するときは `FixedStepClock clock{ 120_Hz, 12 };` で 12 回分を確保する。

以前の `P2StepClock` と `P2StepFrame` は `FixedStepClock` と `FixedStepFrame` に変わった。
個別にインクルードする場合は `<Siv3D/FixedStepClock.hpp>` を使う。`auto clock = world.makeClock();` の変更は不要。

## 描画速度に左右されずに収録する

撮影番号が分かっている場合は、[run.py で指定したコマを撮影](../README.md#指定したコマを撮影して終了する)できる。
動画や連番画像には [`--record` と `--start-frame`](../README.md#動画または連番-png-を収録する) を使う。例えば 60 Hz の 15 秒分は 0〜899 番。15 秒ちょうどの絵は 900 番になる。
アプリ内で撮影のタイミングを決めるときは次の方法を使う。

最初の `System::Update()` の前に `Scene::SetFixedDeltaTime(60_Hz);` を加えると、最初の絵は 0 秒、
以後は描画や画像の保存にかかる時間に関係なくアプリの時間が 1/60 秒ずつ進む。
ゲームを半速にしてもメニューは等速で進む。解除には `Scene::SetFixedDeltaTime(none);` を使う。
刻み幅は `Scene::GetMaxDeltaTime()` が上限。5 Hz で 0.2 秒ずつ進めたい場合は `Scene::SetMaxDeltaTime(0.2);` も指定する。

撮影番号は `Scene::FrameCount() - 1`。60 Hz で 1 秒後の絵だけを残すには、描画後に次の処理を加える。

```cpp
if ((Scene::FrameCount() - 1) == 60)
{
	ScreenCapture::SaveCurrentFrameTo(U"one-second.png");
	System::Exit();
}
```

次の `System::Update()` が描画と画像取得を済ませて false を返すまで、`break` や `return` を使わない。
コマ数をアプリ側で数えるなら `for (size_t i = 0; System::Update() && i < count; ++i)` の順にする。
`i < count` を先に判定すると、最終コマを描いた直後にループを抜け、最後の画像が保存されないことがある。
固定刻みはシーンとアプリの時計の両方に効く。`RealtimeStopwatch` や `RealtimeTimer` は実時間で進む。
実行ツールでキーの押下時間も揃えるには [`--input`](../README.md#キーとマウスの操作を再生する)、既定の乱数列も揃えるには [`--seed`](../README.md#乱数シードを固定する) を併用する。

## アニメーション画像の保存と変換

描いたコマが `Image` や `ImageView` として手元にあれば、生成しながら 1 枚ずつ保存できる。
例えば 60 fps で 3 秒のループなら、0～179 番の絵を `writer.writeFrame(frame, (60_Hz).period())`
で渡す。180 番は次の周の先頭なので含めない。書き込みのたびに戻り値を調べ、最後に `close()` の成功を確認する。

| 残したいもの | 逐次出力 | 選び方 |
|---|---|---|
| ドット絵や色数の少ないゲーム画面 | [AnimatedGIFWriter](../../docs/image/README.md#アニメーション-gif-の出力) | 透明と不透明の 2 段階。固定背景には共通パレットと Ordered を使う |
| 半透明の輪郭や 1/60 秒の表示時間 | [AnimatedPNGWriter](../../docs/image/README.md#apng-の出力) | RGBA を可逆で保存し、表示時間を分数で記録する |
| 部分的に動く UI や写真の連番 | [AnimatedWebPWriter](../../docs/image/README.md#アニメーション-webp-の出力) | 局所的な変化には差分を使う既定の可逆、写真には `{ .lossyQuality = 90 }` を試す |

GIF で全コマを保持せずに背景の色を揃えるには、代表的な数コマの `ImageView` を
[ImageProcessing::BuildPalette()](../../docs/image/README.md#減色と共通パレット) に渡す。
得られた配色を [AnimatedGIFWriterOptions](../../Siv3D/include/Siv3D/AnimatedGIFOptions.hpp) の
`palette` に指定して開く。既定では透明色を 1 色予約するので、代表色は最大 255 色にする。

保存後の枚数と 1 周分の時間は [GetAnimatedImageInfo()](../../Siv3D/include/Siv3D/AnimatedImageDecoder.hpp) で確認できる。
`Image{ path }` で読むと先頭の絵だけになる。全コマをまとめて編集するなら
`DecodeAnimatedImage()`、順番に変換するなら [AnimatedImageReader](../../Siv3D/include/Siv3D/AnimatedImageReader.hpp)
を使う。[GIF から APNG への変換例](../../docs/image/README.md#apng-の出力) のように
読み取った `AnimatedImageFrame` をそのまま渡すと、コマごとに異なる表示時間も出力に反映できる。
APNG や可逆 WebP で完全透明な画素の RGB まで残すには、読み込みを `.premultiplyAlpha = PremultiplyAlpha::No`、
書き込みを `.premultiplied = IsAlphaPremultiplied::No` に揃える。

## 同じ時刻で複数の動きを合わせる

シークや逆再生が必要なら、演出の開始からの経過時間を [Duration](../../Siv3D/include/Siv3D/Duration.hpp) で各描画に渡す。
100 ms ずつ遅れて広がる波紋では、波紋ごとに開始時刻を引いた値を半径と不透明度に使う。

```cpp
void DrawRipples(Duration t)
{
	for (int32 i : step(3))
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

色の変化の途中で暗く沈むのを避けたいときは、色のキーを [OKLab](../../Siv3D/include/Siv3D/OKLab.hpp) に変換しておく。
例えば赤から緑への中点は、`ColorF` の補間で `#808000`、OKLab で `#D0A800` になる。

```cpp
// ループの外で準備する
const KeyframeTrack<OKLab> signal{
	{ 0s, Palette::Red.toOKLab() },
	{ 1500ms, Palette::Lime.toOKLab(), EaseInOutSine },
};

// 描画ループ内。t は演出の開始からの経過時間
Circle{ 120, 80, 32 }.draw(signal(t).toColorF());
```

表示時間が変わる字幕には `Timing::FadeInOut` が使いやすい。例えば 8 フレームの字幕に前後 6 フレームずつのフェードを付けると、
フェードインが終わる前にフェードアウトが始まる。キーの順序を組み直すことなく両方を反映できる。

## スプライトシートの連番再生

[SpriteSheet](../../Siv3D/include/Siv3D/SpriteSheet.hpp) は等寸のコマを左上から横に数える。
[素材の作例](../../Test/Manual/ImageProcessing.md) では 0～3 が静止画、4～15 が炎。
画像 `atlas` と配置 `Sheet` から、ループの外で描画用のシートと連番を用意する。

```cpp
const SpriteSheet sheet{ atlas, Sheet };
const auto flame = sheet.clip(4, 12);
```

- 星は `sheet[0].drawAt(pos);`、炎は `flame.loopedAt(Scene::Time(), 12_Hz).drawAt(pos);` と描く。
  12 Hz は毎秒 12 コマ。複数のキャラクターの歩行を別々に始めるなら、各自の歩き始めからの経過時間を渡す。
- 停止と再開には [Stopwatch](#時計の選び方) の `elapsed()` を渡す。コマ送りは `flame[i]`。
  同じコマを本体と発光に使うなら、一度取り出した部分テクスチャを両方の描画に使う。
- 500 ms の爆発なら `blast.atProgress(Timing::Progress(t, 500ms)).drawAt(pos);`。
  最後のコマを残すか消すかは呼び出し側で決める。
- [粒子ごとの連番](procedural-image.md#粒子ごとに絵柄を選ぶ)は `particles.draw(flame, ParticleFrame2D::OverLife())` で各自の寿命に合わせ、
  `particles.draw(flame, ParticleFrame2D::Loop(12_Hz))` で生まれた時点から繰り返す。

外部の横 8 枚・縦 2 枚、各 32×48 px、余白なしの画像なら
`SpriteSheet actor{ Image{ U"actor.png" }, { { 32, 48 }, 8, 2 } };`。
例えば `actor.clip(6, 4)` は上段の末尾 2 枚と下段の先頭 2 枚をつなぐ。
読み込みや寸法を `if (actor)` で確認してから使う。ドット絵を整数倍に拡大するときは
`ScopedRenderStates2D sampler{ SamplerState::ClampNearest };` の範囲で左上を整数座標に合わせる。
回転や縮小を伴う場合は [余白とミップマップ](../../docs/image/README.md#スプライトシートの縮小と余白) を用意する。

## 入力で目標が変わるとき

- ドアの開閉で同じ曲線を引き返すには、`Transition` の進捗に往復とも同じイージングを使う。
- `SmoothDouble` で動かす HP ゲージが回復直後に下がるのを避けるには、目標の変更時だけ `hp.clearTarget().setTarget(next)` で速度を消す。
- 毎回 200 ms で到着させるなら、変更時の表示値と時刻を記録して `Timing::Progress(t - start, 200ms)` で補間する。`Smooth` の 200 ms は追従の滑らかさを決める時間。
- カメラが目標へ毎秒 360 の速さで移動する場合は [Math::MoveTowards](../../Siv3D/include/Siv3D/Interpolation.hpp) に 1 更新の最大移動量を渡す。`eye = Math::MoveTowards(eye, target, 360.0 * dt);`
- 遠いほど速く、近づくほどゆっくり追うなら `eye = Math::Damp(eye, target, rate, dt);`。目標が静止しているとき、`dt` 秒後の残りの距離は `exp(-rate * dt)` 倍。0.15 秒で半分にしたいなら `rate = Math::Ln2 / 0.15` を一度求めて使う。

## 衝突で演出を発生させる

[物理の固定更新](physics2d.md#入力と固定更新を合わせる)では、各ステップで [EffectGroup](../../Siv3D/include/Siv3D/EffectGroup.hpp) の `effects.advance(dt)` を呼んでから衝突の演出を追加し、描画時に `effects.update(0s)` を 1 回呼ぶ。
発光と原画に同じ絵を使うなら [GlowLayer2D](../../Siv3D/include/Siv3D/GlowLayer2D.hpp) で描画結果を再利用できる。

火花には `particles.draw({ .scale = scale(t), .alpha = { 1, 0, EaseOutQuad } })` のように、全体の倍率をトラック `scale` で、粒子ごとの消え方を [ParticleCurve](../../Siv3D/include/Siv3D/ParticleStyle2D.hpp) で指定できる。
物理・粒子・軌跡を巻き戻すには、時刻を戻すほかに状態の復元や再計算が必要になる。
