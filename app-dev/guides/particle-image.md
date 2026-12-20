# 粒子の絵柄を作る

[ParticleImage](../../Siv3D/include/Siv3D/ParticleImage.hpp) は粒子、アイテム、UI などに使える
透明な画像を作ります。初期化時に生成して、描画中はテクスチャを共有します。
[素材ギャラリー](../../Test/Manual/ParticleImage.md) では同じ位置と動きの粒子で見た目を比較できます。

## 星の輪郭と質感を選ぶ

白いシルエットなら描画時に色を変えられます。質感を焼き込むときは、同じマスクに別の配色を試せる
`Painted()`、手元の画像やシートの一部を直接着色する `Paint()` を使います。
生成結果はアルファ乗算済みです。そのまま `Texture` に渡します。

```cpp
# include <Siv3D.hpp>

namespace PI = ParticleImage;

void Main()
{
	const Image mask = PI::Star(160, { .bulge = 0.65, .tipRoundness = 0.48 });
	const Texture sticker{ PI::Painted(mask, PI::PaintOptions::Sticker()) };
	const Texture foil{ PI::Painted(mask, PI::PaintOptions::Gold()) };
	const Texture plain{ mask };

	while (System::Update())
	{
		Scene::Rect().draw(Color{ 30, 24, 60 });
		plain.drawAt(200, 300, ColorF{ 0.78, 0.57, 1 });
		sticker.drawAt(400, 300);
		foil.drawAt(600, 300);
	}
}
```

- 辺を外にふくらませるには `bulge` を正に、くびれさせるには負にします。先端を残したいときは `tipRoundness = 0`。谷の丸みは `valleyRoundness` で調整します。
- `auto paint = PI::PaintOptions::Sticker();` として配色や縁を変えられます。例えば `paint.outline = 0.025;` なら 160 px の画像で約 4 px の縁です。影と縁が収まるよう、マスクの周りに透明域を残します。
- 光沢はマスクの起伏に沿います。元の RGB を使わないので、[任意の図形のマスク](../../Siv3D/include/Siv3D/ShapeMask.hpp) や透過 PNG にも使えます。多色の絵を保ったまま染めるには [Tint](../../Siv3D/include/Siv3D/ImageMask.hpp) が使えます。

## 炎のループを作る

同じ形の 12 コマを使い、左の炎は 1 秒、右の青い炎は 1.5 秒で 1 周します。
同じ形で配色だけを比較するときは、左右とも `12_Hz` にします。

```cpp
# include <Siv3D.hpp>

namespace PI = ParticleImage;

void Main()
{
	constexpr SpriteSheetLayout layout{ { 128, 128 }, 4, 3, 16 };
	const ColorGradient frost{
		{ 0, Color{ 69, 17, 170 } }, { 0.5, Color{ 12, 197, 242 } }, { 1, Color{ 235, 255, 255 } }
	};
	const SpriteSheet fire{ PI::FlameSheet(layout), layout };
	const SpriteSheet ice{ PI::FlameSheet(layout, { .gradient = frost }), layout };

	while (System::Update())
	{
		const double t = Scene::Time();
		fire.loopedAt(t, 12_Hz).drawAt(300, 300);
		ice.loopedAt(t, 8_Hz).drawAt(500, 300);
	}
}
```

`SmokeSheet`、`FlameSheet`、`ShockwaveSheet`、`LightningSheet` は先頭の `phase` から 1 周を等分します。
手でコマを作るときは `i / double(count)` を使えばループの境目で同じ絵が 2 回続きません。
同じ連番では `seed` を固定し、別の絵柄を用意するときに変えます。配色のアルファは素材の不透明度に掛かります。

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
	const SpriteSheet fire{ ParticleImage::FlameSheet(layout, {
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

- 焚き火のように火元が一つなら、芯のある `FlameSheet` は薪の位置で 1 枚だけ再生し、煙と火の粉を粒子で飛ばすと、明るい芯が空中に散るのを防げます。
  [Ember](../../Test/Manual/ParticleSystem2D.md#particle-studies) は煙を 12 コマずつ 2 種類並べ、
  `.tag = { 0, 23 }` と `ParticleFrame2D::Loop(6_Hz, { .variants = 2, .phaseByTag = true })` を使います。
  偶数なら前半、奇数なら後半、整数の `tag / 2` が各連番の開始コマです。寿命再生でも `OverLife(2)` で絵柄を選べます。
- 静止画と異なる長さの連番を重ねるときは、[素材ギャラリー](../../Test/Manual/ParticleImage.md)のように
  `draw(sheet, 選択関数, style)` を使います。関数は `const Particle2D&` を受け取り、そのシート内のコマ番号を返します。
  `-1` など範囲外の番号ならその粒子を省けます。絵柄が違っても半透明の重なりは追加順です。
- `size` はシートの外側の余白を除いた 1 コマの幅です。全員に同じスタイルを使うときも、
  `draw(sheet, { .scale = { 1, 0 } })` のように指定できます。タグの既定値は 0 で、抽選を追加すると後続の乱数列も変わります。

## 素材を選んで組み合わせる

| 表現 | 作り方 |
|---|---|
| 紙吹雪、花吹雪 | [Petal・Leaf・Feather](../../Siv3D/include/Siv3D/ParticleImageShapes.hpp) の幅や反りを変えて数コマ作り、粒子の発生時に選びます。 |
| 墨、絵の具、斬撃 | [Ink](../../Siv3D/include/Siv3D/ParticleImageShapes.hpp) を飛沫に、[Brush](../../Siv3D/include/Siv3D/ParticleImage.hpp) を払いに使います。横長の領域に生成すると筋の長い筆跡になります。 |
| 漫画の煙、星雲 | [Smoke](../../Siv3D/include/Siv3D/ParticleImageFields.hpp) の roughness と softness を両方低くすると輪郭のはっきりした雲になります。両方を高くし、濃度ごとに色を変えると渦が際立ちます。 |
| 結晶、シャボン玉、閃光 | [Shard・Bubble・Sparkle](../../Siv3D/include/Siv3D/ParticleImageLight.hpp) に反射や光条を描き込みます。色違いの結晶と白い閃光を別々の寿命で重ねると、砕けた瞬間だけ強く光らせられます。 |
| 衝撃、放電 | [Shockwave](../../Siv3D/include/Siv3D/ParticleImageFields.hpp) の模様は位相で動かし、輪全体の大きさは描画時に変えます。[Lightning](../../Siv3D/include/Siv3D/ParticleImageLight.hpp) は両端を固定したまま揺らせます。 |

異なる素材を混ぜる場合は `Image atlas{ layout.size(), Color{ 0, 0 } };` を用意し、
`PI::Feather(atlas(layout.region(i)), { .seed = seed });` のように各領域に生成します。
8～16 px では羽根の切れ込みや筆跡の筋が見えにくくなるので、色や輪郭でも絵柄を区別できるようにします。
[ギャラリー](../../Test/Manual/ParticleImage.md)の 3 キーで大きさを、B キーで背景とのコントラストを確認できます。
小さく描くときは[縮小と余白](../../docs/image/README.md#スプライトシートの縮小と余白)も確認してください。
