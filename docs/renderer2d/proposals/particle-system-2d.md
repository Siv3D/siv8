# ParticleSystem2D の API 設計案

**未採用・対象リリース未定。** 以下は実装前の C++ 呼び出し案と宣言の抜粋。制作者による操作性の評価はまだ行っていない。

発生時に決める値は `ParticleEmitter2D`、寿命に沿った変化は `ParticleStyle2D` にまとめる。`ParticleSystem2D` は粒子をまとめて動かし、描画ごとにスタイルを受け取る。帯は [Trail](../../../Siv3D/include/Siv3D/Trail.hpp)、発光は GlowLayer2D と組み合わせる。

## 最初に試す 3 つの表現

### 衝突で飛び散る火花

単発は `sparks.emit(24, pos)` で放射状に 24 個出す。発生条件と描画設定は別々に保存できる。
以下は衝撃通知を有効にしたワールドとその時計、発光用の [GlowLayer2D](../render-texture-ops.md#glowlayer2d) を使う例。

```cpp
ParticleSystem2D sparks;
const ParticleEmitter2D hitSpark{
    .speed = { 120, 480 }, .lifeTime = { 150ms, 360ms },
    .acceleration = { 0, 470 }, .size = { 2, 4 } };
const ParticleStyle2D neon{
    .scaleY = { 6, 1 }, .alpha = { 1, 0, EaseOutQuad },
    .tint = { { 0, Palette::White }, { 0.1, Palette::Orange } },
    .alignToVelocity = true };

// フレームごと。物理は 120 Hz
for (auto _ : clock.advance())
{
    sparks.update((120_Hz).period());
    for (const auto& hit : world.step().hits())
    {
        sparks.emit(24, hit.point, hitSpark);
    }
}
glow.render([&] { sparks.draw(neon); }).draw();
```

速度と寿命は 1 粒ごとに抽選する。粒子は既定の白で発生し、最初の 10% で白から橙へ変わる。
幅を保ったまま長さを 6 倍から等倍へ縮める。停止中も別の `tint` や `scaleX` を指定して同じ位置に描ける。
同じグループで衝突ごとに色を変えたい場合は発生時に色を付け、描画時の色倍率は白にする。色曲線や画像も衝突ごとに変える場合はスタイルごとにグループを分ける。

### 移動するボールからの連続放出

```cpp
ParticleSystem2D dust;
dust.setEmitter(120_Hz, { .speed = { 5, 30 }, .lifeTime = 400ms,
                          .source = Circle{ 6 } });

// 毎フレーム。移動区間を補間して発生
dust.update(ball.getPos(), dt).draw(texture);
```

ワープ時は `dust.setEmitterPos(destination)` で移動の起点を置き直す。
`dust.stopEmission()` 後も `dust.update(dt)` で残りの粒子は動く。全体を停止するには更新を休む。

### 回転する星の独自描画

ジャックポットの星は最初から全て中央にあり、11 群が 19 ms 間隔で**動き始める**。
移動を終えた星は終点に残り、全体が 1.3 秒で消える。発生自体を遅らせると、冒頭の星の重なりが変わる。
以下は中心 `center`、白色 `White`、3 色の `lamps` を使う。

```cpp
ParticleSystem2D stars;
const Shape2D star = Shape2D::Star(1);

// ジャックポット発生時に 1 回
for (uint32 j = 0; j < 174; ++j)
{
    stars.add({ .pos = center, .lifeTime = 1300ms, .size = 4.0 + (j % 10),
                .color = (j % 4 == 3) ? White : lamps[j % 3], .tag = j });
}

// 毎フレーム。発生した瞬間の描画では dt を 0 にする
for (const auto& p : stars.update(dt).particles())
{
    const auto j = p.tag;
    const double u = Math::Saturate((p.age.count() - (j % 11) * 0.019) * 1.13);
    const double r = EaseOutQuad(u) * (185 + 29 * (j % 21));
    const Vec2 pos = p.pos + Vec2{ r, 0 }.rotated(j * 2.39996) + Vec2{ 0, 265 * u * u };
    const Transformer2D tr{ Mat3x2::Scale(p.size).rotated(u * 7 + j).translated(pos) };
    star.draw(p.color);
}
```

`tag` は他の粒子が消えても変わらない。特殊な分布や連動する属性はこのように C++ で指定する。
全ての星が同時に生まれて消えるこの例だけなら、[Effect](../../time/README.md#effect-の時間と描画) 1 件と既存の描画ループのほうが短い。
粒子 API には遅延用タイムラインや星専用の描画型を増やさない。
衝撃波、点数表示、画面揺れが共有する衝突記録も残せる。

## 発生時に決める値

```cpp
// 公開する型と操作の抜粋。内部フィールド、実装、属性は省略
template <class T>
struct ParticleRange
{
    T min, max;
    ParticleRange(T value);
    ParticleRange(T min, T max);

    // 400ms から直接構築するため、寿命用に限り chrono 型を直接受ける
    template <class Rep, class Period>
    ParticleRange(std::chrono::duration<Rep, Period>) requires std::same_as<T, Duration>;
    ParticleRange(double seconds) requires std::same_as<T, Duration>;
    ParticleRange(double minSec, double maxSec) requires std::same_as<T, Duration>;
};

struct ParticleEmitter2D
{
    ParticleRange<double> speed = 100.0;
    ParticleRange<double> direction = { 0_deg, 360_deg };
    ParticleRange<Duration> lifeTime = 1s;
    Vec2 acceleration{ 0, 0 };
    ParticleRange<double> size = 8.0;
    ColorF color = Palette::White;
    ParticleRange<double> rotation = 0.0;
    ParticleRange<double> angularVelocity = 0.0;
    std::variant<Vec2, Line, Circle, RectF> source = Vec2{ 0, 0 };
};

struct Particle2D
{
    Vec2 pos{ 0, 0 }, velocity{ 0, 0 }, acceleration{ 0, 0 };
    Duration lifeTime{ 1s };
    double size = 8.0;
    ColorF color = Palette::White;
    double rotation = 0.0, angularVelocity = 0.0;
    uint32 tag = 0;
    Duration age{ 0s };
    double progress() const noexcept;
};
```

- `ParticleRange` は数値と寿命用。単値はそのまま、2 値は下限から上限まで一様に抽選する。順序は `min <= max`。同値は抽選しない。寿命は秒同士または時間型同士で指定できる。単値の `400ms` は `Duration` 経由でユーザー定義変換が 2 回必要になるため、時間型を直接受け付ける。
- 位置は描画座標、時間は秒、速度は px/s、加速度は px/s²、角速度は rad/s。角度はラジアンで真上を 0 として時計回り。上向きの扇は `direction = { -30_deg, 30_deg }`。0 をまたぐ範囲もこの順でそのまま抽選する。
- `source` は基準点からの相対位置。点は固定、線分は長さ、円内・矩形内は面積に対して一様とする。[RandomVec2](../../../Siv3D/include/Siv3D/RandomVec2.hpp) を利用する。方向は位置から独立。円周から外向き、等分配置、黄金角のように位置と速度に関係がある場合は `add()` で指定する。
- `Particle2D` は単粒子の入力と観察に共用する。`pos`、`velocity`、`rotation` は現在値で、`size` と `color` は描画倍率を掛ける前の値。`age` 指定時は既にその時刻の状態を渡す。この型の `age` と `lifeTime` は `Duration` で指定する。`tag` は利用者が決める番号で、自動放出と `emit()` は 0 を付ける。
- 運動は等加速度で `Δp = v·dt + a·dt²/2`、速度は `v + a·dt`、回転角は `rotation + angularVelocity * dt`。例えば寿命 T 秒で方向 d に距離 R だけ減速して飛ぶ火花は、初速 `v = d * (2 * R / T)`、加速度 `Vec2{ 0, 470 } - v / T` で元のピンボールの軌道を表せる。冒頭のランダム放出は簡易版。元の線の両端の色や一部の先端だけの光まで揃える場合は `particles()` を使う。

## 寿命に沿って変える値

```cpp
template <class T>
class ParticleCurve
{
public:
    struct Key { double time; T value; };
    using EasingFunction = double (*)(double);

    ParticleCurve(T value);
    ParticleCurve(Color value) requires std::same_as<T, ColorF>;
    ParticleCurve(T from, T to, EasingFunction easing = EaseInLinear);
    ParticleCurve(std::initializer_list<Key> keys);
    T operator ()(double progress) const;
};

struct ParticleStyle2D
{
    ParticleCurve<double> scale = 1.0;
    ParticleCurve<double> scaleX = 1.0;
    ParticleCurve<double> scaleY = 1.0;
    ParticleCurve<double> alpha = { 1.0, 0.0 };
    ParticleCurve<ColorF> tint = Palette::White;
    bool alignToVelocity = false;
};
```

- `ParticleCurve` は初版では `double` と `ColorF` のみ。`p.progress()` と曲線の時刻はともに誕生 0 → 寿命 1 の向き。`progress()` は `age / lifeTime` を 0～1 に制限する。曲線は `neon.alpha(p.progress())` のように独自描画でも使える。
- 単値は一定、2 値は始点と終点。入力時刻を 0～1 に制限し、既定では線形に補間する。第 3 引数の関数で補間率を変える。`alpha = { 1, 0, EaseOutQuad }` は `(1-u)²` になり、[TrailStyle](../../../Siv3D/include/Siv3D/Trail.hpp) で残り時間に `EaseInQuad` を掛ける場合と一致する。時間の向きが曖昧な `alpha = EaseInQuad` は受けない。
- キー列は例えば `alpha = { { 0, 0 }, { 0.08, 1 }, { 0.6, 0.7 }, { 1, 0 } }`。時刻は 0～1 の昇順で重複不可。キー間は線形補間、両端の外は端の値を保持する。色は `ColorF::lerp`。初版は 1～4 個のキーを設定内に所有し、リストや関数参照を借用しない。空の列、上限超過、時刻違反、ヌルの補間関数は構築時に `Error`。
- 無地は一辺 `size` の正方形。画像は幅を `size` として元の縦横比を保つ。中心は `pos`。全体に `scale`、横と縦にそれぞれ `scaleX`、`scaleY` を掛ける。負の倍率は個別に 0 に制限し、どちらかが 0 なら描画を省く。速度追従時は上辺側を進行方向として `rotation` を加算する。速度 0 では `rotation` のみ。
- 色は `p.color * tint(u)` の RGBA に、さらにアルファだけ `alpha(u)` を掛ける。最終アルファは 0～1、RGB は発光用に 1 超も許す。橙に白を乗算しても白にはならない。色を演出全体で差し替える例では初期色を白にする。合成は呼び出し側の描画状態に従う。

## 粒子群の操作

```cpp
class ParticleSystem2D
{
public:
    explicit ParticleSystem2D(size_t maxParticles = 4096);
    ParticleSystem2D(const ParticleSystem2D&) = delete;
    ParticleSystem2D& operator =(const ParticleSystem2D&) = delete;
    ParticleSystem2D(ParticleSystem2D&&) noexcept;
    ParticleSystem2D& operator =(ParticleSystem2D&&) noexcept;

    size_t emit(size_t count, Vec2 pos, const ParticleEmitter2D& emitter = {});
    bool add(const Particle2D& particle);

    ParticleSystem2D& setEmitter(Hertz rate, const ParticleEmitter2D& emitter = {});
    ParticleSystem2D& setEmitterPos(Vec2 pos);
    ParticleSystem2D& stopEmission();

    ParticleSystem2D& update(double deltaSec = Scene::DeltaTime());
    ParticleSystem2D& update(const Duration& deltaTime);
    ParticleSystem2D& update(Vec2 pos, double deltaSec = Scene::DeltaTime());
    ParticleSystem2D& update(Vec2 pos, const Duration& deltaTime);

    const ParticleSystem2D& draw(const ParticleStyle2D& style = {}) const;
    const ParticleSystem2D& draw(const Texture& texture, const ParticleStyle2D& style = {}) const;
    const ParticleSystem2D& draw(const TextureRegion& region, const ParticleStyle2D& style = {}) const;

    std::span<const Particle2D> particles() const& noexcept;
    std::span<const Particle2D> particles() const&& = delete;
    size_t size() const noexcept;
    bool isEmpty() const noexcept;
    size_t maxParticles() const noexcept;
    ParticleSystem2D& reserve(size_t count);
    ParticleSystem2D& clear() noexcept;
    ParticleSystem2D& restart();
    ParticleSystem2D& restart(uint64 seed);
};
```

発生条件と描画設定はコピーできる値型にする。実行中のグループは粒子列と乱数の状態を所有し、意図しない共有や全粒子の複製を避けるためムーブだけを許す。
構築直後は空で、連続放出は停止している。

| 操作 | 提案する挙動 |
|---|---|
| `emit(n, pos, emitter)` | その場で年齢 0 の粒子を追加し、実際の追加数を返す。連続放出の設定・位置・周期は変えない。第 3 引数の省略時は常に既定の発生条件を使う |
| `add(p)` | 指定した現在値をそのままコピーする。抽選なし。上限到達時や寿命が尽きている場合は追加せず `false` |
| `setEmitter(rate, emitter)` | 連続放出用に設定を 1 組コピーする。設定変更は以後の発生に効く。放出中の変更では 1 周期のうち進んだ割合を保つ。毎フレーム強度を変えても放出が途切れない |
| `stopEmission()` または `setEmitter(0_Hz)` | 連続放出を止めて周期の端数を捨てる。粒子と発生位置は保つ。再開時は改めて 1 周期後から放出する |
| `update(dt)` | 前回の発生位置に留まって時間を進める。位置が未設定なら原点。省略時は [Scene::DeltaTime()](../../../Siv3D/include/Siv3D/Scene.hpp) を使う |
| `update(pos, dt)` | 前回の位置から今回の位置まで直線移動しながら時間を進める。起点が未設定なら両端を `pos` とする。発生済みの粒子は発生源に追従しない |
| `setEmitterPos(pos)` または `update(pos, 0s)` | 時間や周期を進めず、次の移動の起点を設定する。停止中にも使える |
| `draw(...)` | 生存粒子を追加順に描く。時間・個数・乱数を変えない。テクスチャやスタイルを替えて芯と光を重ねられる |
| `particles()` | 追加順の読み取り専用ビュー。グループの次の変更・移動・破棄まで有効。反復中に追加しない。一時オブジェクトから借りない |
| `clear()` | 生存粒子だけを消す。放出設定・周期の端数・位置・乱数・確保領域は保持する |
| `restart()` | 粒子を消し、周期の端数と位置履歴をリセットし、乱数を初期シードに戻す。放出設定と停止状態、確保領域は保持する。`restart(seed)` は初期シードを指定し直して同じ操作を行う |

### 時間と再演

- 時間を進める操作は `update` に集約する。既存粒子を更新し、`age >= lifeTime` で取り除く。連続放出は [TrailMotion](../../../Siv3D/include/Siv3D/TrailMotion.hpp) と同じく開始から 1 周期後が最初。区間の終端ちょうどを含め、次の区間で二重に放出しない。発生位置を補間し、誕生から区間の終端までの時間だけ各粒子を進める。
- 例えば `100_Hz` で x が 0 から 35 へ 35 ms で動けば、誕生時の x は 10・20・30、更新後の年齢は 25・15・5 ms。続く 5 ms で x が 40 になれば年齢 0 の 1 個が x = 40 で生まれる。`update(0s)` では増減なし。
- グループごとに初期シードを保存し、専用の [DefaultRNG](../../../Siv3D/include/Siv3D/Random.hpp) を図形の抽選にも渡す。同じビルド・初期シード・設定・操作列で再現する。描画回数や色曲線を変えても配置は同じ。発生側の抽選項目や時間の刻みを変えた場合の一致は保証しない。予熱や巻き戻しは固定刻みで必要な時点まで更新する。
- 範囲の逆転、負の時間・放出率・速さ・サイズ、発生条件の寿命が 0 以下の場合は `Error`。直接追加する粒子の寿命 0 は期限切れとして扱い、`progress()` は 1。数値は有限で演算可能な範囲を前提とする。

### 上限と処理量

- `maxParticles` は生存数の上限。0 も許す。`reserve(n)` は上限までの事前確保で、上限の変更や縮小はしない。既存粒子の寿命と半透明の重なり順を優先し、満杯なら新規分を捨てる。新しい衝突が見えなくなるのを避けたい場合は、常時出る煙と衝突の火花を別のグループにする。
- `emit` の抽選は空き数まで。連続放出では更新終了時に生き残る既存粒子を優先する。区間内の発生予定が `maxParticles` 回を超えた場合は直近の `maxParticles` 回に絞り、その中で古い順に試す。更新終了時までに寿命を迎えた候補は残さない。空きがなくなれば打ち切る。長い停止後も発生予定数に比例したループを避ける。
- 試した候補は寿命切れでも乱数を消費する。試さなかった分は抽選せず、次回に繰り越さない。周期の端数と発生位置は区間全体を反映する。上限制御は更新単位なので、長い 1 回の更新と複数回の短い更新で結果が異なり得る。

## v0.6.16 でできたことと見直す点

[公開 API](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/ParticleSystem2D.hpp)・[設定](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/ParticleSystem2DParameters.hpp)・[実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/ParticleSystem2D/ParticleSystem2DDetail.cpp)と、公式の[調整用サンプル](https://siv3d.github.io/ja-jp/samples/2d/#13-パーティクルシステム)・[ボール追従の作例](https://siv3d.github.io/ja-jp/samples/2d/#14-ゲームへのパーティクルシステム組み込み)を基準にする。

| 観点 | v0.6.16 | siv8 で試すこと |
|---|---|---|
| 発生 | 円・扇形・矩形・ポリゴンと独自の `IEmitter2D`。毎秒の個数で放出、予熱とデバッグ描画あり | 衝突直後の個数指定と連続放出を同じ粒子で扱う。発生位置の形状と飛ぶ方向を別に選べるか試す |
| 時間 | `update(dt)` と `draw()` は独立。フレーム内の誕生後の時間を補正するが、発生点は全て現在位置。周期にちょうど達した発生は次回に回る | 時刻補正を継承。発生位置も補間し、周期の境界を含める。ワープで線を引かない |
| 個体差 | 角度・角速度に乱数幅。寿命・開始サイズ・開始色は設定ごとに単値。独自発生器は位置・速度を返す | 固定値と範囲を同じ項目で受け付ける。規則配置や複数属性を連動させる初期化も比較する |
| 見た目 | 残り寿命を使うサイズ・色関数、既定は線形縮小・色一定。回転正方形と共通テクスチャの一括描画、既定は加算合成 | 短い指定で色・不透明度・縦横比を独立調整。星や独自の光線には粒子の読み取り手段を用意。合成は通常の描画スコープに合わせる案を比較 |
| 再演・上限 | 公開 API に個別シードや再開操作がない。全発生後に上限超過分を古い順に消す | 同じ入力を繰り返せる再生操作。生存数と 1 回の生成作業を別々に制限する |

旧版の設定をそのまま移す場合、角度の度数指定、暗黙の加算合成、コピーで内部状態を共有する点に注意する。新案では角度はラジアンと `_deg` を使う。旧版の既定の縮小には `.scale = { 1, 0 }, .alpha = 1` と加算の描画スコープを組み合わせる。グループを共有する箇所では明示的に参照を渡す。

## 他の制作環境から何を取り入れるか

| 検討した資料 | 観察と siv8 への応用 |
|---|---|
| Unity [Emission](https://docs.unity3d.com/6000.0/Documentation/Manual/PartSysEmissionModule.html)・[時間変化](https://docs.unity.com/en-us/engine/6000.0/manual/visual-effects/particle-systems/varying-particle-system-properties-over-time)・[プレビュー](https://docs.unity3d.com/6000.0/Documentation/Manual/PartSysUsage.html) | 時間・距離・単発の発生と、定数・範囲・曲線を組み合わせ、再生位置を変えて確認できる。まず単発と時間ベースを採り、距離ベースは速度が変わっても密度を保ちたい例で判断 |
| Godot [GPUParticles2D](https://docs.godotengine.org/en/stable/classes/class_gpuparticles2d.html)・[ParticleProcessMaterial](https://docs.godotengine.org/en/stable/classes/class_particleprocessmaterial.html) | 固定シード、初期色の分布と寿命中の色変化、軸別スケール。乱数を引く時点と、経過に沿って評価する値を分ける |
| Unreal Engine [Niagara](https://dev.epicgames.com/documentation/unreal-engine/overview-of-niagara-effects-for-unreal-engine?lang=en-US) | 発生、粒子更新、表示の役割が分かれ、一群に複数の描画を適用できる。siv8 は同じ粒子を何度でも描けるようにし、組み合わせには C++ の関数を使う |
| Effekseer [ヒット演出](https://effekseer.github.io/Help_Tool/ja/ToolTutorial/05.html)・[規則配置](https://effekseer.github.io/Help_Tool/ja/ToolTutorial/08.html)・[固定シード](https://effekseer.github.io/Help_Tool/ja/ToolReference/global.html) | 短い区間を繰り返し、線・衝撃・発光を重ねる。円周の均等配置や放出順も意匠になる。層を個別に表示し、長さだけ伸ばして幅を絞れるかを試す |
| LÖVE [emit](https://www.love2d.org/wiki/ParticleSystem%3Aemit)・[moveTo](https://love2d.org/wiki/ParticleSystem%3AmoveTo) | 指定数の即時放出と、移動中の滑らかな放出を短い操作で扱う。連続移動と位置の再設定を区別する |
| libGDX [2D Particle Editor](https://libgdx.com/wiki/tools/2d-particle-editor) | 放出期間と粒子寿命、色と透明度を別々に編集できる。試作画面には現在・最大粒子数も表示し、見た目と負荷を一緒に調整する |

## 制作者が触る範囲

最初の試作では、同じ 0.5 秒の演出について次の操作を評価する。専用ツールを前提にせず、サンプル上の操作と C++ の設定値が対応するようにする。

| 修正依頼 | 変更する値 | 比較中に固定するもの |
|---|---|---|
| 火花の最初の一瞬だけ白くしたい | `tint` のキーを進捗 0 と 0.1 に置く | 放出数、方向、速度、透明度 |
| 細く長く飛ばし、あとから短くしたい | `alignToVelocity` と `scaleY`、`scaleX` | 軌道、寿命、色 |
| 光を弱めても当たりは強く感じさせたい | 発光だけを弱めて芯と波紋を個別に確認 | 衝突時刻、カメラ、粒子の配置 |
| 調整した配色を別のバンパーにも使いたい | `ParticleStyle2D` を再利用する | 各バンパーの発生条件 |

定数・範囲・色キー・補間方法は値として扱い、試作では調整結果を `Main.cpp` に戻せるかも確認する。黄金角配置や任意の図形描画は C++ 側に残す。制作者が単独で再編集する必要があれば、値の部分だけを保存・読込する案と、C++ の初期化コードを書き出す案を比較する。任意の関数の直列化は対象外。

## 試作と採否の順序

1. **単発と独自配置。** `emit`、`add`、`update`、`particles`、再演を先に試す。ピンボールの火花の軌道と回転星の動き出しを手書き版と照合する。寿命到達、0 個、上限到達、同じシードでの再演を確認する。
2. **描画と調整。** 無地・画像・画像領域を同じ倍率と色で描く。既存の描画経路に合わせてアルファの乗算が重複しないこと、半透明の順序、縦長の画像、速度 0、キーの境界を確認する。作例に反復再生、停止・コマ送り、層ごとの表示切替、粒子数表示を用意し、上の修正に必要な編集箇所、再ビルド、粒子ループの書き換えを記録する。
3. **連続放出。** 旧作例のボール追従、煙、急停止とワープを試す。一定の更新列で描画頻度を下げたときの密度、周期の終端、放出率の変更、長時間経過時の処理量を確認する。
4. **実画面と負荷。** [視認性と演出の優先順位](https://www.leagueoflegends.com/en-us/news/dev/clarity-in-league/)も評価し、多球時にボールと得点を見失わないかを見る。Release で 1,000・10,000 粒子の CPU 更新、描画準備、GPU 時間、定常時の確保を分けて測る。粒子ごとのヒープ確保や関数の保持を避ける。画像描画が重ければ [Mesh2D](../../../Siv3D/include/Siv3D/Mesh2D.hpp) の再利用と比較し、四角形 16,383 / 16,384 枚の分割境界も確認する。専用シェーダや描画基盤の変更は計測後に判断する。

### 試作で判断が変わり得る点

- **入力の短さ。** `ParticleRange` と `ParticleCurve` は同じ 2 値でも抽選と時間変化で意味が異なる。調整時に取り違える場合は範囲を明示する書き方を比較する。4 キーの上限、既定の 4,096 個、新規分を捨てる方針も作例で検証する。
- **旧版の発生器。** 円周や外向き、均等配置はまず `add` を使い、作例をまたいで繰り返す処理を確認する。ポリゴンは面積比の前計算を再利用できる段階で検討する。独自発生器の継承、デバッグ描画、専用の予熱操作は初版に含めない。
- **追従の種類。** 親と一緒に動き続ける場合はローカル座標と `Transformer2D` を試す。発生源の速度を一度だけ継承する操作、移動距離に基づく放出は別々に必要性を判断する。
- **拡張の範囲。** 専用エディタ、ノードグラフ、物理衝突、子粒子の連鎖、GPU シミュレーションは初版の対象外。短い手書きで済む演出も比較対象に残す。
