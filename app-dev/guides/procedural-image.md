# 画像を生成してゲームの演出に使う

- 演出を丸ごと試すには、[ゲーム中のイベント](#ゲーム中のイベントから出す)か[時間で動く作例](#時間に合わせて動かす)から選び、[動きと重なり方](#動きと重なり方を調整する)を調整します。
- 絵柄を作るには、[素材の選び方](#素材を選んで組み合わせる)と[素材ギャラリー](../../Test/Manual/ProceduralImage.md)で見た目を比較します。[ProceduralImage](../../Siv3D/include/Siv3D/ProceduralImage.hpp) で初期化時に作った画像は、粒子やアイテム、UI でテクスチャを共有できます。

`ProceduralImage::Star(64)` のように呼ぶと既定の版を使います。生成方法の版を選ぶには、
`namespace PI = ProceduralImage::v1;` と書き、画像も設定も `PI::Star(64)`、`PI::StarOptions` のように同じ版でそろえます。

## 作例をゲームに組み込む

[パーティクル作例集](../../Test/Manual/ParticleSystem2D.md#reuse-one-effect) から必要な `struct` を一つ選び、
`# include <Siv3D.hpp>` の下にコピーします。各作例は 1280×720 を想定しています。背景はゲーム側で描きます。

### ゲーム中のイベントから出す

例えばドット絵の爆発は、`PixelBurst` をコピーすると次のように使えます。プレビュー用の `Trigger` と `Repeating` は不要です。

```cpp
// Main() の中で、ループの外に用意する
PixelBurst fx;
FixedStepClock clock{ 120_Hz };

while (System::Update())
{
	for (auto i : clock.advance()) { fx.update(); }
	if (MouseL.down()) { fx.burst(Cursor::PosF()); }
	// ゲーム画面の上に重ねる
	fx.draw();
}
```

| 演出 | 構造体 | 発生させる呼び出し |
|---|---|---|
| ドット絵の爆発 | `PixelBurst` | `fx.burst(pos);` シーン上の位置を渡します。内部で低解像度の座標に変換します。 |
| 墨の斬撃 | `InkSlash` | `fx.slash(pos, -26_deg, fx.ink);` 筆の中心、角度、色を指定します。 |
| 水柱と着水の波紋 | `Splash` | `fx.burst(pos);` 水面の位置から水滴を飛ばします。 |
| [ダメージ・回復量の数字](game-fonts.md) | `CombatText` | `fx.show(pos, 350);` でダメージ、`fx.show(pos, 80, true);` で回復を表示します。 |

各作例は 1 回の `update()` で 1/120 秒進みます。ゲームに同じ刻みの更新ループがあればそこに入れます。
上の例では 1 フレームに更新が何回あっても、クリック 1 回で爆発は 1 回です。物理の衝突で発生させる場合は、
そのステップの `fx.update()` の後に追加します。次のヒットでも同じ `fx` を使えば、前の粒子も寿命まで残ります。

`InkSlash` は太い筆跡と、同じ反りの細い筆跡を重ねます。細い方を `PaintOptions::Gold()` で着色し、
`ImageProcessing::MultiplyAlpha()` で太い筆跡からはみ出す部分を消すと、かすれの隙間も残ります。

### 時間に合わせて動かす

花火 `Hanabi`、焚き火 `Ember`、花吹雪 `Petals`、魔法陣 `Sigil`、波面 `Current`、
虹の彗星 `SweetComet`、クラゲ `MoonJellies` は時刻を使います。
上の例で `fx` の型を置き換え、ループの外で `int32 tick = 0;` を用意します。
固定更新で `fx.update(++tick);`、描画で `fx.draw(tick / 120.0);` を呼びます。クリック処理は省きます。

- `Ember` は `fx.draw(tick / 120.0, pos);` で薪の位置を指定できます。炎だけを使う場合は [炎の連番](#炎のループを作る)を一度作って共有できます。
  周囲も照らす場合は、各コマの明るさを初期化時に記録し、`loopedIndexAt()` で炎と照明に同じコマ番号を使います。

## 動きと重なり方を調整する

| やりたいこと | 作例を変えるときの着眼点 |
|---|---|
| 移動する物体から粒を放つ | `SweetComet` のように [`update(pos, dt)`](../../Siv3D/include/Siv3D/ParticleSystem2D.hpp) に発生源の位置を渡すと、前の位置との間にも粒が出ます。ワープ時は `setEmitterPos(pos)` で起点を移します。 |
| 動きを保って光や尾を足す | 更新は 1 ステップに 1 回。大きさや色の変化を [描画スタイル](../../Siv3D/include/Siv3D/ParticleStyle2D.hpp) で変え、[同じ粒子群を重ね描き](#光点と光跡を重ねる)します。 |
| 花びらを揺らす、数字を跳ね上げる | `Petals` や `CombatText` は描画時に `particles()` を読みます。粒子が消えると添字は変わるので、揺れの位相や表示する値は発生時に `tag` に入れます。ビューは更新をまたいで保持しません。 |
| 煙の塊を一つの輪郭で囲む | `PixelBurst` は煙の粒をすべて一回り大きく描いてから、元の大きさで塗り直します。重なった部分に境界線が残らず、最後に明るい渦を描き込めます。 |

ドット絵の演出だけを低解像度にする場合は、`PixelBurst` のように透明な `RenderTexture` にまとめて描き、
最後に `SamplerState::ClampNearest` で整数倍に拡大します。シーンの大きさを変えるときは、縦横とも割り切れる倍率 `Scale` を選び、
`pixels` の寸法もシーンの縦横をその倍率で割った値に合わせます。

[標準のブレンド](../../Siv3D/include/Siv3D/BlendState.hpp) は描画先のアルファを保つので、
透明黒から始めるとアルファが 0 のまま残り、背景に重ねたときに色が加算されます。
煙が明るい背景でも手前に見えるよう、作例ではレイヤー内でアルファも合成しています。

## 流れ場と粒子の速度

[水流・霧・火の粉・引力の作例](../../Test/Manual/ParticleSystem2D.md#particle-flow-fields)では、
[`updateWithVelocity()`](../../Siv3D/include/Siv3D/ParticleSystem2D.hpp) で発生後の粒子の軌道を変えています。
水や煙を流れに乗せるには流速をそのまま返し、勢いを残す火の粉では `p.velocity.lerp(wind, 1 - std::exp(-k * h))` で風速 `wind` に近づけます。
`k` が大きいほど速く風になじみます。重力は発生時の `acceleration` で設定できます。

[`curl2D()`](../../Siv3D/include/Siv3D/PerlinNoise.hpp) はノイズの勾配を 90° 回転し、等高線に沿う流れを作ります。
例えば `noise.noiseWithGradient(p.pos / 128).curl2D() * 90` では、128 を増やすと渦が大きくなり、90 を増やすと流れが速くなります。
流れを時間で変えるには Z に時刻を渡します。更新終了時刻が `t` なら、関数が受け取る秒数 `h` を使って
`t - h` で各粒子の移動開始時刻を求めます。粒子の年齢を使うと、同じ場所でも発生時刻によって風が変わります。

## 光点と光跡を重ねる

[`SoftDot` と `Streak`](../../Siv3D/include/Siv3D/ProceduralImageLight.hpp) は白い画像なので、
同じテクスチャを使い回しながら描画時に色を変えられます。次の例では、一つの粒子群に淡い光と短くなっていく尾を重ねます。
クリックで別の位置にも火花が出ます。

```cpp
# include <Siv3D.hpp>

void Main()
{
	const Texture dot{ ProceduralImage::SoftDot(96) };
	const Texture streak{ ProceduralImage::Streak(96) };
	ParticleSystem2D sparks;
	const auto burst = [&](Vec2 pos)
	{
		sparks.emit(72, pos, { .speed = { 50, 310 }, .lifeTime = { 0.5, 1.4 }, .size = { 4, 11 } });
	};
	burst(Scene::Center());
	while (System::Update())
	{
		Scene::Rect().draw(Color{ 10, 9, 37 });
		sparks.update();
		if (MouseL.down()) { burst(Cursor::PosF()); }
		const ScopedRenderStates2D add{ BlendState::Additive };
		sparks.draw(dot, { .scale = 4, .alpha = { 0.35, 0 }, .tint = Palette::Orange });
		sparks.draw(streak, { .scaleY = { 6, 1 }, .tint = { Palette::White, Palette::Orange }, .alignToVelocity = true });
	}
}
```

- `SoftDot(96, { .falloff = 6 })` のように指数を上げると中心に光が集まります。細い光条や強い芯も欲しいときは `Sparkle` を使います。
- `Streak` は上に明るい先端、下に尾があります。移動方向を向くように描くと、明るい部分は粒子の中心より前に来ます。
- 波紋には `SoftRing(96)`、玉ボケには `SoftRing(96, SoftRingOptions::Bokeh())` を使います。内側の濃さは `fill` で調整できます。

## 星の輪郭と質感を選ぶ

白いシルエットなら描画時に色を変えられます。質感を焼き込むときは、同じマスクに別の配色を試せる
`Painted()`、手元の画像やシートの一部を直接着色する `Paint()` を使います。
生成結果はアルファ乗算済みです。そのまま `Texture` に渡します。

```cpp
# include <Siv3D.hpp>

namespace PI = ProceduralImage::v1;

void Main()
{
	const Image mask = PI::Star(160, { .bulge = 0.65, .tipRoundness = 0.48 });
	const Texture plain{ mask };
	const Texture metal{ PI::Painted(mask, { .surface = PI::PaintSurface::Metal }) };
	const Texture sticker{ PI::Painted(mask, PI::PaintOptions::Sticker()) };
	const Texture foil{ PI::Painted(mask, PI::PaintOptions::Gold()) };

	while (System::Update())
	{
		Scene::Rect().draw(Color{ 30, 24, 60 });
		plain.drawAt(100, 300, ColorF{ 0.78, 0.57, 1 });
		metal.drawAt(300, 300);
		sticker.drawAt(500, 300);
		foil.drawAt(700, 300);
	}
}
```

- 辺を外にふくらませるには `bulge` を正に、くびれさせるには負にします。先端と谷の丸みはそれぞれ `tipRoundness` と `valleyRoundness` で調整します。手描き風にするには `roughness` を上げ、`seed` を固定したまま丸みを比べます。
- 縁や影を付けずに質感を出すには、`surface` に `PI::PaintSurface::Resin`（樹脂）か `PI::PaintSurface::Metal`（金属）を指定します。`gloss` は省略すると材質に従います。光沢を消すには `paint.gloss = 0;`、材質の既定値に戻すには `paint.gloss = unspecified;` とします。
- `Sticker()` は白い縁と影のある樹脂、`Gold()` は明暗の帯が入った金箔です。`auto paint = PI::PaintOptions::Gold();` で設定を取り出し、`paint.bevel = 0.7;` にすると面取りが強調されます。
- 配色の向きは `gradientAngle`、光源の向きは `lightAngle` で別々に変えられます。例えば `paint.lightAngle = 35_deg;` で右上から光が当たります。`outline` は外側の縁の太さで、160 px の画像なら 0.025 で約 4 px です。影と縁が収まるよう、マスクの周りに透明域を残します。
- 光沢はマスクの起伏に沿います。元の RGB を使わないので、[任意の図形のマスク](../../Siv3D/include/Siv3D/ShapeMask.hpp) や透過 PNG にも使えます。多色の絵を保ったまま染めるには [Tint](../../Siv3D/include/Siv3D/ImageMask.hpp) が使えます。

## 炎のループを作る

1 枚だけなら `ProceduralImage::Flame(128)`、1 周分なら `ProceduralImage::FlameSheet(layout)` で作れます。
同じ炎を 2 色で作る場合は、`FlameGenerator` で熱の分布を一度だけ計算し、配色を変えて 2 本の連番を作ります。
次の例では、左の炎は 12 コマを 1 秒、右の青い炎は 1.5 秒で 1 周します。
配色だけを比較するときは、左右とも `12_Hz` にします。

```cpp
# include <Siv3D.hpp>

namespace PI = ProceduralImage::v1;

void Main()
{
	constexpr SpriteSheetLayout layout{ { 128, 128 }, 4, 3, 16 };
	const ColorGradient frost{
		{ 0, Color{ 69, 17, 170 } }, { 0.5, Color{ 12, 197, 242 } }, { 1, Color{ 235, 255, 255 } }
	};
	PI::FlameGenerator generator;
	const SpriteSheet fire{ generator.generateSheet(layout), layout };
	const SpriteSheet ice{ generator.generateSheet(layout, { .gradient = frost }), layout };
	generator.release();

	while (System::Update())
	{
		const double t = Scene::Time();
		fire.loopedAt(t, 12_Hz).drawAt(300, 300);
		ice.loopedAt(t, 8_Hz).drawAt(500, 300);
	}
}
```

2 本を作り終えたら、`release()` で熱の分布や作業領域を解放できます。生成済みのシートはそのまま再生できます。
`SmokeSheet`、`WispSheet`、`FlameSheet`、`ShockwaveSheet`、`LightningSheet`、`ShardSheet` は先頭の `phase` から 1 周を等分します。
同じ連番では `seed` を固定し、別の絵柄を用意するときに変えます。配色のアルファは素材の不透明度に掛かります。

## 炎の画風と煙の渦を調整する

カーソルを左から右に動かすと、炎は細かな揺らぎが残る形から、輪郭と色面を整理したアニメ調へ変わります。
煙は丸いふくらみから渦の目立つ形へ変わります。Space を押している間は同じ位相で見比べられます。

```cpp
# include <Siv3D.hpp>

namespace PI = ProceduralImage::v1;

void Main()
{
	PI::FlameGenerator fire;
	PI::SmokeGenerator smoke;
	fire.precompute();
	smoke.precompute();
	Image image{ 512, 256 };
	DynamicTexture preview{ image.size() };
	double phase = 0;
	while (System::Update())
	{
		Scene::Rect().draw(Color{ 22, 24, 31 });
		if (!KeySpace.pressed()) { phase += Scene::DeltaTime() * 0.5; }
		const double blend = Math::Saturate(Cursor::PosF().x / Scene::Width());
		fire.generate(image(0, 0, 256), { .phase = phase, .stylization = blend });
		smoke.generate(image(256, 0, 256), { .phase = phase, .advection = blend });
		if (preview.fill(image)) { preview.drawAt(Scene::Center()); }
	}
}
```

[生成器](../../Siv3D/include/Siv3D/ProceduralImageFields.hpp)は初回の生成時に必要な分布を用意します。
この例では `precompute()` で丸い煙と渦の両方を用意し、渦を混ぜ始める瞬間の待ち時間を省いています。
丸い煙だけを使うなら `ProceduralImage::SmokeSheet(layout)` で渦の計算を省けます。
事前計算しても生成時の既定値は変わりません。別のシードを試すときは `precompute(options)` と `generate(dst, options)` に同じ `options` を渡します。
画風が決まったら初期化時に `generateSheet()` で連番を作り、ゲーム中は `SpriteSheet` を再生します。

## 複数の連番をまとめて作る

[GenerateSheet](../../Siv3D/include/Siv3D/ProceduralImage.hpp) に描画関数を渡すと、絵柄ごとにコマを順に生成できます。
例えば 16 コマを 2 本に分け、光条が 4 本と 6 本のきらめきをそれぞれ 8 コマで回します。

```cpp
# include <Siv3D.hpp>

namespace PI = ProceduralImage::v1;

void Main()
{
	constexpr SpriteSheetLayout layout{ { 96, 96 }, 8, 2, 8 };
	const SpriteSheet glints{ PI::GenerateSheet(layout, [](MutableImageView cell, const PI::SheetFrame& f)
	{
		PI::Sparkle(cell, { .rayPairs = 2 + f.variant, .rayWidthScale = 2.4 - 1.5 * f.progress, .angle = 40_deg * f.progress });
	}, { .variants = 2 }), layout };
	ParticleSystem2D glitter;
	glitter.setEmitter(45_Hz, { .speed = { 50, 160 }, .lifeTime = { 1.0, 1.8 }, .size = { 40, 120 }, .tag = { 0, 1 } });
	while (System::Update())
	{
		Scene::Rect().draw(Color{ 35, 12, 60 });
		glitter.update(Scene::Center(), Scene::DeltaTime());
		glitter.draw(glints, ParticleFrame2D::OverLife(2));
	}
}
```

| 目的 | 関数に渡される値 | 8 コマの場合 |
|---|---|---|
| 絵柄ごとに形や配色を選ぶ | `f.variant` | 先頭の連番で 0、次の連番で 1 |
| コマごとに別のシードを使う | `f.index` | 各連番で 0～7 |
| 結晶の回転や煙の動きを繰り返す | `f.phase` | 0～7/8。次の先頭で 0 に戻る |
| 寿命に沿って 1 回だけ変化させる | `f.progress` | 0～1。末尾で目標に達する |

手持ちの画像に書くときは `PI::GenerateSheet(atlas, layout, generate, { .first = 4, .count = 16, .variants = 2 })`
のように範囲を指定します。各コマは余白を除いたビューです。生成後は `sheet.clip(4, 16)` を初期化時に切り出して使えます。
[素材ギャラリー](../../Test/Manual/ProceduralImage.md) では先頭に静止画を並べ、残りに連番を生成しています。

## 粒子ごとに絵柄を選ぶ

[ParticleSystem2D](../../Siv3D/include/Siv3D/ParticleSystem2D.hpp) にシートを渡すと、
同じ粒子群の中で絵柄や再生位置を変えられます。素材の生成と [連番の切り出し](time.md#スプライトシートの連番再生) は初期化時に行います。

| 使い方 | 描き方 |
|---|---|
| 全員に同じ静止画 | `particles.draw(sheet[3]);` |
| 4 種の花びらから発生時に選んだ 1 枚を保つ | 4 コマのシートと `.tag = { 0, 3 }` を用意し、`particles.draw(sheet);` |
| 衝撃波を寿命に合わせて 1 回再生する | `particles.draw(rings, ParticleFrame2D::OverLife());` |
| 火の粉が生まれるたびに先頭から繰り返す | `particles.draw(fire, ParticleFrame2D::Loop(12_Hz));` |

同時に出す粒子の動きをずらすには、`.phaseByTag = true` で開始コマを選びます。
次の例では、クリックした位置から青い炎が異なる開始コマで立ち上がります。Space を押している間は動きと連番が一緒に止まります。

```cpp
# include <Siv3D.hpp>

void Main()
{
	constexpr SpriteSheetLayout layout{ { 96, 96 }, 4, 3, 8 };
	const SpriteSheet fire{ ProceduralImage::FlameSheet(layout, {
		.gradient = ColorGradient{ { 0, Color{ 100, 33, 224 } }, { 0.5, Color{ 22, 216, 247 } }, { 1, Palette::White } }
	}), layout };
	ParticleSystem2D motes;
	const auto burst = [&](Vec2 center)
	{
		motes.emit(24, center, { .speed = { 40, 230 }, .direction = { -72_deg, 72_deg },
			.lifeTime = { 0.9, 1.8 }, .acceleration = { 0, -60 }, .size = { 48, 112 }, .tag = { 0, 11 } });
	};
	burst(Scene::Center());
	while (System::Update())
	{
		Scene::Rect().draw(Color{ 21, 12, 53 });
		if (!KeySpace.pressed())
		{
			motes.update();
			if (MouseL.down()) { burst(Cursor::PosF()); }
		}
		motes.draw(fire, ParticleFrame2D::Loop(12_Hz, { .phaseByTag = true }),
			{ .scale = { 1, 0.35 }, .alpha = { 1, 0, EaseInQuad } });
	}
}
```

- 焚き火のように火元が一つなら、炎の芯を根元に保ち、煙と火の粉を別の粒子群で飛ばします。
  [Ember](../../Test/Manual/ParticleSystem2D.md#particle-studies) は薪の間で `FlameSheet` を再生します。丸い煙と、渦を加えた煙を 12 コマずつ並べ、
  `.tag = { 0, 23 }` と `ParticleFrame2D::Loop(6_Hz, { .variants = 2, .phaseByTag = true })` を使います。
  偶数なら前半、奇数なら後半、整数の `tag / 2` が各連番の開始コマです。寿命再生でも `OverLife(2)` で絵柄を選べます。
- 静止画と異なる長さの連番を重ねるときは、[素材ギャラリー](../../Test/Manual/ProceduralImage.md)のように
  `draw(sheet, 選択関数, style)` を使います。関数は `const Particle2D&` を受け取り、そのシート内のコマ番号を返します。
  `-1` など範囲外の番号ならその粒子を省けます。絵柄が違っても半透明の重なりは追加順です。
- `size` はシートの外側の余白を除いた 1 コマの幅です。全員に同じスタイルを使うときも、
  `draw(sheet, { .scale = { 1, 0 } })` のように指定できます。タグの既定値は 0 で、抽選を追加すると後続の乱数列も変わります。

## 素材を選んで組み合わせる

| 表現 | 作り方 |
|---|---|
| 風、霊気、クラゲの触手 | [WispSheet](../../Siv3D/include/Siv3D/ProceduralImage.hpp) は下から上へ流れます。[Moon Jellies](../../Test/Manual/ParticleSystem2D.md#particle-studies) では上下反転した連番の位相をずらして重ねています。 |
| 水滴、絵の具の塊 | [Blob](../../Siv3D/include/Siv3D/ProceduralImageShapes.hpp) の丸い輪郭を `seed` で変え、`Paint` で光沢を付けます。 |
| 砂埃、花粉 | [Dust](../../Siv3D/include/Siv3D/ProceduralImageShapes.hpp) は細かな粒がまとまって動きます。個別に飛ばす光点には `SoftDot` が使えます。 |
| 紙吹雪、花吹雪 | [Petal・Leaf・Feather](../../Siv3D/include/Siv3D/ProceduralImageShapes.hpp) の幅や反りを変えて数コマ作り、粒子の発生時に選びます。 |
| 墨、絵の具、斬撃 | [Ink](../../Siv3D/include/Siv3D/ProceduralImageShapes.hpp) を飛沫に、[Brush](../../Siv3D/include/Siv3D/ProceduralImage.hpp) を払いに使います。横長の領域に生成すると筋の長い筆跡になります。 |
| 煙突の煙、星雲 | 煙突からは [Smoke](../../Siv3D/include/Siv3D/ProceduralImageFields.hpp) の丸い粒を少しずつ重ね、上がるほど大きく薄くします。星雲は `.advection = 0.78` で渦を加え、濃度ごとに色を変えます。[炎の画風と煙の渦を調整する](#炎の画風と煙の渦を調整する) |
| 宝石、結晶片 | [Gem](../../Siv3D/include/Siv3D/ProceduralImageGem.hpp) でカット石や原石の内部の反射を、[Shard](../../Siv3D/include/Siv3D/ProceduralImageLight.hpp) で回転する破片の大きな明暗を表現できます。[宝石を砕く](#宝石を砕く) |
| シャボン玉 | [Bubble](../../Siv3D/include/Siv3D/ProceduralImageLight.hpp) は `.lightAngle = 45_deg` で右上に光が映ります。光だけを動かすときは角度を変えた連番を用意し、膜の模様ごと回すときは描画時に回転させます。 |
| 閃光 | 破片と白い [Sparkle](../../Siv3D/include/Siv3D/ProceduralImageLight.hpp) を別々の寿命で重ねると、砕けた瞬間だけ強く光らせられます。 |
| 衝撃、放電 | [Shockwave](../../Siv3D/include/Siv3D/ProceduralImageFields.hpp) の模様は位相で動かし、輪全体の大きさは描画時に変えます。[Lightning](../../Siv3D/include/Siv3D/ProceduralImageLight.hpp) は両端を固定したまま揺らせます。 |

異なる素材を混ぜる場合は `Image atlas{ layout.size(), Color{ 0, 0 } };` を用意し、
`PI::Feather(atlas(layout.region(i)), { .seed = seed });` のように各領域に生成します。
8～16 px では羽根の切れ込みや筆跡の筋が見えにくくなるので、色や輪郭でも絵柄を区別できるようにします。
[ギャラリー](../../Test/Manual/ProceduralImage.md)の 3 キーで大きさを、B キーで背景とのコントラストを確認できます。
小さく描くときは[縮小と余白](../../docs/image/README.md#スプライトシートの縮小と余白)も確認してください。

### 宝石を砕く

[パーティクル作例集](../../Test/Manual/ParticleSystem2D.md#particle-studies) の 2 キーで、同じ色とシードを使った
`Shard` と `Gem` の 6 形状を見比べられます。原石は `Rough`、薄い断面を見せる破片は `Sliver`、
1 粒ずつ飛ばすなら `Grain`、小片の集まりをまとめて動かすなら `Chips` が向いています。
多数の絵柄を用意するときは、Q キーで `GemQuality::Fast` に切り替え、使う大きさで細い反射の違いを確認してください。

次の例ではクリックで宝石が砕け、破片がすべて消えると元に戻ります。
宝石と飛び散る破片に同じ基調色を使います。`ShardSheet` は破片の形を保ったまま 1 回転分の連番を作ります。

```cpp
# include <Siv3D.hpp>

namespace PI = ProceduralImage::v1;

void Main()
{
	const ColorF blue{ U"#168DE3" };
	const Texture gem{ PI::Gem(128, { .color = blue, .shape = PI::GemShape::Round }) };
	constexpr SpriteSheetLayout layout{ { 64, 96 }, 8, 2, 8 };
	const SpriteSheet pieces{ PI::ShardSheet(layout, { .color = blue }), layout };
	ParticleSystem2D shards;

	while (System::Update())
	{
		Scene::Rect().draw(Color{ 32, 35, 41 });
		shards.update();
		if (shards.isEmpty() && MouseL.down())
		{
			shards.emit(24, Scene::Center(), { .speed = { 130, 450 }, .lifeTime = { 0.6, 1.3 },
				.acceleration = { 0, 380 }, .size = { 12, 36 }, .rotation = { 0_deg, 360_deg },
				.angularVelocity = { -5, 5 }, .tag = { 0, 15 } });
		}
		if (shards.isEmpty()) { gem.drawAt(Scene::Center()); }
		else { shards.draw(pieces, ParticleFrame2D::Loop(24_Hz, { .phaseByTag = true })); }
	}
}
```

`angularVelocity` が画面内の回転を、16 コマの連番が奥行き方向の回転を受け持ちます。
24 Hz なら 1 秒間に 1.5 回転し、`tag` で破片ごとに開始コマがずれます。
