# 経路に沿って動かす

曲線上の**位置だけ**なら `pointAtDistance()`、車や船の**向きも**必要なら
[`sampleAtDistance()`](../../Siv3D/include/Siv3D/Spline2DMeasure.hpp) を使います。
[経路の編集](../../Test/Manual/Spline2D.md)と[島を周回する船](../../Test/Manual/CoastalRoute.md)で試せます。

直線やカーブを順に足すなら [`Spline2DBuilder`](../../Siv3D/include/Siv3D/Spline2DBuilder.hpp) の
`lineTo()`、`quadTo()`、`cubicTo()` に必要な制御点と終点を渡し、最後に `build()` で経路を取り出します。
すでに三次ベジェの列があるなら、直線部分を [`Bezier3::FromLine(a, b)`](../../Siv3D/include/Siv3D/Bezier3.hpp)
で作り、カーブと一緒に `Spline2D::FromBezierSegments()` に渡せます。
直線上では `t = 0.25` が始点から 1/4 の位置になります。

## 距離から位置と接線を求める

`Spline2DMeasure` は経路を所有します。経路を作ったときと編集したときに準備し、移動中は使い回します。
例えば時計回りの周回路に標識を立てるなら、進行方向の右が内側です。

```cpp
const auto s = route.sampleAtDistance(distance, DistanceMode::Wrap);
const Vec2 inside = s.point + s.tangent.getPerpendicularCW() * 20;
```

`distance` に `speed * Scene::DeltaTime()` を足すと、曲がり方によらずほぼ一定の速さで進みます。
距離の単位は座標と同じです。`FromCatmullRom(points, CloseRing::Yes)` は終点と始点を曲線でつなぎ、
`DistanceMode::Wrap` は全長で距離を折り返します。開いた経路に Wrap を使うと終点から始点に飛びます。
区間の接続点では[距離検索の規則](../../Siv3D/include/Siv3D/Spline2DMeasure.hpp)で接線が決まります。
`s.tangent.isZero()` のときは前の向きを保つと、静止した区間で急に上を向きません。

## 点から経路上の進行距離を求める

車の位置 `pos` に最も近いコース上の点を [`route.project(pos)`](../../Siv3D/include/Siv3D/Spline2DMeasure.hpp)
で求めます。コースを作ったときに用意した `Spline2DMeasure` を各車の更新で使い回せます。

```cpp
if (const auto hit = route.project(pos))
{
    progress = hit->distanceAlong;                   // 始点からの道のり
    speedAlong = velocity.dot(hit->tangent);         // コースの進行方向の速度
    lateral = hit->tangent.cross(pos - hit->point);  // 進行方向の右が正
}
```

折れ目では、同じ道のりでも前後の区間で向きが変わります。最近点での向きには `hit->tangent` を使います。
接線がゼロのときは進行方向を決められず、上の式では `speedAlong` と `lateral` がともに 0 になります。
開いた経路の端からまっすぐ先に進むと、横方向のずれ `lateral` は 0 のままでも端点からは離れます。
経路から距離 `r` 以内にいるかは `hit->distanceSq <= r * r` で判定できます。

閉路の始点を通過すると道のりは 0 に戻ります。周回数は別に数えます。
自己交差では、最近点が別の枝に移ると道のりも飛ぶことがあります。

## 向きを合わせる

画面の右が +X、下が +Y です。角度はラジアンで、次の 2 通りはどちらも時計回りに増えます。

| 素材の正面 | 方向 `v` から角度へ | 角度 `a` から単位ベクトルへ |
|---|---|---|
| 上 | `v.getAngle()` | `Circular{ 1.0, a }.toVec2()` |
| 右 | `std::atan2(v.y, v.x)` | `Circular3{ 1.0, a }.toVec2()` |

角度を指定した割合だけ近づけるなら `Math::LerpAngle(from, to, t)`。
1 秒あたりの旋回角を制限するなら、[`Math::DeltaAngle`](../../Siv3D/include/Siv3D/Interpolation.hpp) で回転方向を選びます。

```cpp
const double limit = 90_deg * dt;
heading += Clamp(Math::DeltaAngle(heading, target), -limit, limit);
```

350° から 10° への差は +20°。真後ろはどちらから回っても同じ距離です。
`DeltaAngle(0, π)` は −π、`DeltaAngle(0, −π)` は +π を選びます。
常に半開区間 [−π, π) に収める目的には `Math::NormalizeAngle(angle, 0.0)` を使います。

## 閉じた輪郭を塗りつぶす

アイコンの一部分を後で直すなら、その境目で区間を分けます。
例えば次のしおりは、下端の切り込みの深さだけを `depth` で変えられます。

```cpp
const double depth = 16.0;
const auto path = Spline2DBuilder{ { 0, 0 } }
    .lineTo({ 60, 0 }).lineTo({ 60, 90 })
    .quadTo({ 30, 90 - 2 * depth }, { 0, 90 })
    .build(CloseRing::Yes);
const Polygon mark = path.toPolygon();
// 描画ループ内
mark.draw(Vec2{ 100, 50 }, Palette::Orange);
```

`build(CloseRing::Yes)` は最後の点から始点までを直線で閉じます。曲線で閉じたいときは、
その終点に始点と同じ変数を渡します。始点に近い別の点を渡すと、短い直線が残ります。
手持ちの区間を `FromBezierSegments(..., CloseRing::Yes)` に渡す場合は、閉じる区間も用意します。

移動や回転だけなら、作成済みの `Polygon` を `draw(offset, color)` や
`drawTransformed(angle, pos, color)` で繰り返し描けます。描画先で 1 単位が最大 4 px になるなら、
`path.toPolygon(0.5 / 4)` でずれの目標を約 0.5 px に設定できます。
形を変えたら曲線から作り直します。[葉とチケット](../../Test/Manual/Spline2DBuilder.md)では
向かい合う曲線の中間に葉脈を描き、マウスに近い切り込みだけを深くしています。

## 輪郭が消えるとき

[Polygon](../../Siv3D/include/Siv3D/Polygon.hpp) の外周は時計回り、穴は反時計回りで、始点を末尾に重ねません。
左右対称の部品を同じ順序で作ると、片方だけ向きが逆になります。
外周の生成後に [`Geometry2D::EnsureClockwise(points)`](../../Siv3D/include/Siv3D/Geometry2D/IsClockwise.hpp)
を呼ぶと、先頭を固定して必要な場合だけ反転できます。色や UV を別の配列で持つ場合は、
戻り値が true のときに同じ範囲を反転します。

まだ空になる場合は `Polygon::Validate(points)` で原因を調べます。
`path.toPolygon()` ではまず `path.isClosed()` を確認します。閉じていれば、
同じ精度で `toLineStringAdaptive()` を呼び、得られた点列に上の向きの調整と検証を試します。
分割が粗いと、元の曲線にあった細いすき間が消えることもあります。
逆に細かくし過ぎると、検証結果が `Ok` でも構築時の 65,535 頂点の上限を超えることがあります。

`SelfIntersections` は、例えば急カーブで各点を法線方向に大きく動かし、隣の断面と交差した場合に発生します。
移動量を減らすか、[船の作例](../../Test/Manual/CoastalRoute.md)のように中心から輪郭までを結ぶ線が互いに交差しない形なら、
中心に向かって同じ割合で縮める方法もあります。

## 中心線に沿って幅を変える

手描きの線は [`LineString`](../../Siv3D/include/Siv3D/LineString.hpp) に点を加えるたびに、同じ添字に全幅を記録します。
離れた場所から描き直すときは線を分けます。幅 0 の点はくびれとしてつながります。

```cpp
path.drawStroke(widths, ink); // widths は点数と同じ長さの Array<double>
path.drawStroke(18, 0, ink, { .startCap = LineCap::Round }); // 道のりの中点で幅 9
```

始終幅を使うと、点が偏っていても一定の割合で細くなります。形を変えない開いたスプラインなら、
あらかじめ `spline.toLineStringAdaptive(path)` で点列を作り、毎フレーム幅だけを指定できます。

[水柱の作例](../../Test/Manual/ParticleSystem2D.md#particle-studies)のように時刻と幅を対応させるには、
二次・三次ベジェの `drawStroke(分割数, 関数)` で媒介変数 t を使います。関数から
[`StrokeSample{ 幅, 左の色, 右の色 }`](../../Siv3D/include/Siv3D/Stroke.hpp) を返すと、
進行方向に対する左右の縁も塗り分けられます。[動く作例](../../Test/Manual/VariableStroke.md)では白い点が評価位置です。

## 帯の両縁を動かす

水際やリボンの両縁を結ぶには [`Mesh2D::Band`](../../Siv3D/include/Siv3D/Mesh2D.hpp) を使います。
面グラフなら同じ時刻の下限と上限を同じ添字に置き、点数をそろえます。

```cpp
// lower と upper は LineString。形が固定ならループの外で作っておく
Mesh2D graph = Mesh2D::Band(lower, upper);
graph.setColor(ColorF{ 0.2, 0.8, 0.7, 0.5 });
graph.draw();
```

幅方向の断面を `Array<Line>` で渡すこともできます。始点が U = 0、終点が U = 1、V は区間番号に比例します。
閉じるときは `Mesh2D::Band(sections, { .closeRing = CloseRing::Yes })` とし、末尾に先頭の断面を追加しません。

既定では凹みに応じて対角線を切り替えます。変形の途中で模様が跳ねるときは、
各区間を [4 三角形で結ぶ方法](../../Test/Manual/Mesh2DBand.md) を試してください。

```cpp
Mesh2D ribbon;
while (System::Update())
{
    // sections の各断面を動かす
    ribbon.setBand(sections, { .split = BandSplit::WeightedFan }).draw(texture);
}
```

`setBand()` は配列を再利用し、色と UV も毎回初期化します。色の設定や UV の変換はその後に行います。
両縁が交差すると、その区間は既定の自動分割と 4 分割のどちらでも描画されません。

全区間が凸なら `BandSplit::Fixed` で判定を省けます。さらに点数や色が変わらず、両縁を毎フレーム計算するなら、横 1 分割の `Mesh2D::Grid`
を一度作ります。`Size{ 1, n }` なら縦に n 区間、頂点は 2 列 × (n + 1) 行です。
各行の `vertices[2 * i].pos` と `vertices[2 * i + 1].pos` に両縁の座標を入れます。
この方法なら三角形の接続や色を作り直さずに波を動かせます。

閉じるときは最終行の座標を先頭行からコピーします。UV は先頭の v = 0、末尾の v = 1 を保てます。
点数が可変の場合は分割数と頂点数の上限を確認し、空のメッシュの頂点には書き込まないでください。
両縁が入れ替わると三角形が重なるため、[断面を表示](../../Test/Manual/CoastalRoute.md)して確認します。

## 配色と模様の位置を決める

穴や切り込みのある `Polygon` の塗りや枠にも、二色の
[`Pattern::LinearGradient`](../../Siv3D/include/Siv3D/Pattern/LinearGradient.hpp) と
[`Pattern::RadialGradient`](../../Siv3D/include/Siv3D/Pattern/RadialGradient.hpp) を使えます。
例えば左下から右上に色を変え、その上にカーソルを追う柔らかい光を重ねます。

```cpp
// 準備。同じ軸と配色を使い続けるので一度だけ変換する
const Brush2D sky = Pattern::LinearGradient{
    { 56, 98 }, { 244, 12 }, Palette::Skyblue, Palette::Orange
};

// 描画。光の外側は透明にして下の色を残す
polygon.draw(sky);
polygon.draw(Pattern::RadialGradient{ Cursor::PosF(), 100, ColorF{ 1, 0.8 }, ColorF{ 0, 0 } });
```

位置は図形と共通の描画座標で指定します。`polygon.draw(offset, sky)` では図形だけが動き、
[`Transformer2D`](../../Siv3D/include/Siv3D/Transformer2D.hpp) で移動すると色も一緒に動きます。
上の例でマウスを追う光も使う場合は、変換時に `TransformCursor::Yes` を指定します。

[`Brush2D`](../../Siv3D/include/Siv3D/Brush2D.hpp) は模様やグラデーションを保存して、
塗り・枠・線で共有できます。例えば `polygon.draw(sky)` と `circle.drawFrame(4, sky)`
には同じ位置で同じ色が現れます。一度だけ使う模様は上の光のように直接渡せます。
単色ならこれまでどおり `polygon.draw(Palette::Skyblue)` と書けます。

中間色の位置を決めたいときは [`GradientRamp`](../../Siv3D/include/Siv3D/GradientRamp.hpp) に
位置と色を昇順で指定します。例えば中央の緑を 0.6 から 0.8 に変えると、葉では先端寄りに、
入場券では穴から遠い側に緑が移ります。

```cpp
// 準備。配色は葉と入場券で共有する
const ColorGradient::Stop stops[]{
    { 0.0, ColorF{ U"#6350DF" } },
    { 0.6, ColorF{ U"#26E1C1" } },
    { 1.0, ColorF{ U"#FFD253" } },
};
const GradientRamp ink{ stops, ColorInterpolation::OKLab };

// 毎フレーム。葉の根元と先端、入場券の穴の中心は描画座標で指定する
leaf.draw(ink.linear(root, tip));
ticket.draw(ink.radial(holeCenter, 180));
```

明るさが滑らかに変わるようにしたいときは、上のように sRGB の色を渡して OKLab を選びます。
例えば不透明な赤と緑（`Palette::Red` と `Palette::Lime`）の中点は、OKLab では明るい黄橙色（約 `#D0A800`）、
既定の `GradientRamp ink{ stops };` では暗いオリーブ色（約 `#808000`）です。2 色だけでも指定できます。

軸や中心が動く場合は配色の `ink` を使い回し、配置も固定なら `const Brush2D light = ink.radial(holeCenter, 180);`
まで準備できます。同じ配色の図形を続けて描くと、配色の転送をまとめられます。
軸長や半径が 0 なら最後の色で塗ります。透明な色を含む場合も、二色の Pattern と同じく
アルファを乗算してから補間します。画像の生成に使う [`ColorGradient`](../../Siv3D/include/Siv3D/ColorGradient.hpp)
は RGBA をそのまま補間するため、透明な端の RGB が途中の色にも混ざります。

## 変形するメッシュの塗り方

| 表現 | 描画 | 何を基準にするか |
|---|---|---|
| 揺れる葉の上を光が横切る | `mesh.draw(brush)` | 移動量を含む描画座標。ローカル・カメラ変換は葉と光の両方にかかる |
| 葉のしなりに沿って色や模様が変わる | `mesh.draw(brush, map)` | 変形前の UV をブラシの座標に写す。配色や光の中心は毎フレーム変えられる |
| 印刷した文字と絵を一緒に曲げる | `mesh.draw(layer.getTexture())` | 同じ UV で[記録済みの画像](#文字や飾りをまとめて曲げる)を貼る。図柄が変わったときだけ再記録する |

ブラシは頂点色を使いません。テクスチャには頂点色が掛かります。
図形全体に画像を収めるなら `polygon.toMesh2D(polygon.boundingRect())`、
複数の図形にまたがる一枚の絵なら全てに同じ描画座標の `RectF` を渡します。
その長方形をブラシの `map` にも使うと、UV の (0, 0) が左上、(1, 1) が右下に対応します。

[葉と入場券の作例](../../Test/Manual/GradientMapping.md)では、G キーで葉脈の画像を表示し、D キーを押している間は水玉の画像に切り替えます。
B キーでは、無風時の葉を収めた範囲に放射グラデーションを直接描きます。

```cpp
const Brush2D light = ink.radial({ 0, -60 }, 45);
mesh.draw(light, RectF{ -48, -100, 96, 100 });
```

**柄が滑るとき**は、無風時の位置から `tex` を一度決め、同じ頂点の `pos` だけを動かします。
毎回の外接矩形や適応分割後の添字では、変形前と同じ場所を指すとは限りません。
作例では左右の曲線を根元から先端に向けてそろえ、同じ `t` で同じ高さになる点を結びます。
制御点が風と反りに比例して動くので、あらかじめ求めた頂点の変位を合成すれば、
毎フレームの輪郭の分割・検証・三角形分割を省けます。
左右の縁に合わせて柄も細くする場合は、幅がゼロの先端で重なる頂点の UV をそろえます。
格子の細かさは、曲がり方や柄の歪みを見て決めます。色数に合わせて頂点を増やす必要はありません。

**重ねて描くとき**は、同じメッシュでも描くたびに頂点とインデックスを転送します。
例えばポスターを地色、動く網点、文字の順に描くとき、地色と文字を先に一枚にすると網点が文字の上に出ます。
順序を保てる固定部分だけをまとめ、網点も固定ならポスター全体を一度記録して使い回せます。

## 文字や飾りをまとめて曲げる

図柄を [`Layer2D`](../../Siv3D/include/Siv3D/Layer2D.hpp) に記録し、
[`Mesh2D::Grid()`](../../Siv3D/include/Siv3D/Mesh2D.hpp) に貼ります。
透明な部分はそのまま抜けるので、穴の縁や文字に合わせて格子を切る必要はありません。

```cpp
// 準備。左上を原点に図柄を描く
Layer2D layer{ Size{ 512, 264 } };
layer.render(paint);
auto mesh = Mesh2D::Grid(layer.size(), Size{ 64, 10 });

// 毎フレーム。格子の頂点の pos だけを更新してから描く
mesh.draw(layer.getTexture());
```

[入場券](../../Test/Manual/GradientMapping.md)の W キーでは半券を固定し、右側の紙だけを揺らします。
絵が変わったときだけ `render()` を呼びます。透明へのクリア、アルファの合成、MSAA の解決もここで済みます。
拡大すると文字や輪郭も拡大されるので、記録サイズは表示倍率に合わせます。

[旗](../../Test/Manual/Layer2D.md)の F キーでは取り付け側を固定し、上端と下端の波に位相差を付けます。
このように同じ画像を使い続けるなら、記録後に `const Texture fabric = layer.getTexture();` を一度だけ実行し、
毎フレーム `mesh.draw(pos, fabric);` と書けます。同じサイズで再記録すると `fabric` も更新されます。
サイズを変えた場合は、新しい絵を記録してからテクスチャを取得し直します。
