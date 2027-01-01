# ParticleSystem2D の設計と評価

[粒子群・発生条件](../../Siv3D/include/Siv3D/ParticleSystem2D.hpp)と[描画設定](../../Siv3D/include/Siv3D/ParticleStyle2D.hpp)が公開仕様を持つ。
[ギャラリー](../../Test/Manual/ParticleSystem2D.md)で単発の破片、連続する煙、光の重ね描きなどを比較できる。[Twin Pulsars](../../Test/Manual/ParticleSystem2D.md#twin-pulsars) は同じ時刻で単発の衝突、手で配置した星、画像の連続放出を個別に検証する。

[ProceduralImage](../../app-dev/guides/procedural-image.md) で素材を生成し、[同じ動きのまま絵柄を比較する](../../Test/Manual/ProceduralImage.md)。

## 演出を分ける単位

- 色や寸法を停止中にも調整できるよう、発生時の値と寿命に沿った描画倍率を分けた。各粒子にスタイルを複製せず、同じ粒子を異なるスタイルで重ね描きできる。白から橙にしたいときは基準色を白にして色曲線を使う。衝突ごとに色を変えるなら発生時に色を決め、描画時の倍率を白にする。絵柄だけ違う場合は 1 枚のシートにまとめ、色曲線やブレンド設定も違う場合はグループを分ける。
- 乱数の範囲と曲線の始点・終点はどちらも 2 値で書ける。範囲は発生時、曲線は描画時に評価する。曲線のキーとイージングはすべて誕生 0 → 寿命 1 の向き。[TrailStyle](../../Siv3D/include/Siv3D/Trail.hpp) の残り寿命に対する `EaseInQuad` と同じ減衰は `.alpha = { 1, 0, EaseOutQuad }` で得られる。初版はキー 4 個までを設定内で所有する。
- 規則配置や相関のある初期値は C++ で組み立てる。例えばピンボールの火花が T 秒で単位方向 d に距離 R だけ減速しながら飛び、鉛直に `235 * t²` 落ちる場合、初速 `v = d * (2 * R / T)`、加速度 `Vec2{ 0, 470 } - v / T` で表せる。線の両端の色や、一部の粒子だけの先端光には読み取り専用ビューを使う。消滅で詰め直される配列の添字を装飾の識別に使わず、必要なら `tag` を付ける。
- ジャックポットの 174 個の星は全て発生時から見えていて、11 群の運動開始だけが 19 ms ずつずれる。遅延放出に置き換えると冒頭の重なりが変わる。全体で時刻を共有する演出は [EffectGroup](../time/README.md#effectgroup-の時間と描画) に 1 件のエフェクトを登録し、その中で全ての星を描くと簡潔に書ける。帯は [Trail](../geometry2d/trail.md)、発光は [GlowLayer2D](render-texture-ops.md#glowlayer2d) に任せる。

## 時間・再演・上限

- 物理と同期するときは固定ステップごとに既存の粒子を進め、ステップ終了時の衝突で年齢 0 の粒子を追加する。途中で発生した連続粒子だけは区間の残り時間を進める。発生位置を更新する間隔が粗いと実軌道の曲がり角を直線で結ぶので、移動の更新頻度と画面の描画頻度を分ける。
- 周波数の変更をまたいで進行割合を保つと、強度を毎フレーム調整しても次の放出が先送りされない。停止・再開では周期を数え直す。移動の不連続には `setEmitterPos()` を使う。発生後も親に追従させるにはローカル座標で更新し、描画時に `Transformer2D` を掛けられる。
- 同じグループで新しい衝突と常時出る煙が上限を奪い合うと、衝突が見えなくなる。表示の優先度が違う演出は別の上限を持たせる。更新終了時まで生き残る既存粒子を優先し、連続放出は区間の終端側から候補数を制限する。試して寿命切れになった分は乱数を消費し、省略した候補は消費しない。
- 再演には初期設定も同じものを与える。`restart()` は現在の放出設定を保つので、設定変更を含む演出ではその操作列も再生する。描画やスタイル変更で抽選列は変わらない。更新の分割、抽選項目、ビルドを変えた場合の一致は保証しない。予熱や巻き戻しは固定刻みで必要な時点まで進める。

### 速度を指定する更新

[`updateWithVelocity()`](../../Siv3D/include/Siv3D/ParticleSystem2D.hpp) は [流れ場と引力](../../Test/Manual/ParticleSystem2D.md#particle-flow-fields) に共通する速度の決定だけを呼び出し側に委ねる。移動中の放出では各粒子で積分区間が異なる。通常更新の前に全粒子を走査すると新生粒子に風が効かず、後から補正すると初期状態の逆算が要る。放出と寿命の規則を共有し、通常の `update()` では粒子ごとの関数呼び出しや有無の判定を残さない。

更新中は生存粒子を追加順に詰め直すため、コールバックにグループ全体の一貫したビューは提供できない。例外による中断時も、処理済みの生存粒子と未処理の粒子を重複なく保つ。[更新のテスト](../../Test/Test_ParticleSystem2D.cpp)を参照。

## 描画経路と負荷の切り分け

標準描画は無地と画像で同じ四角形を組み立て、通常の Quad と TextureRegion に合わせて乗算前の色を Renderer2D に渡す。粒子ごとにテクスチャのハンドルを複製せず、速度追従では正規化した速度から直接 2 軸を求める。専用の GPU 経路を設けるかは次の条件で判断する。

- Release で 1,000 個と 10,000 個を事前確保し、1280×720 の RGBA8 単一サンプル描画先に分散させる。幅 2～4、長さ倍率 6 → 1、速度追従、2 色キー、2 次減衰の火花を無地と同一テクスチャで比較する。
- 十分長い寿命で生成と消滅を除いた更新、`draw()` 内の CPU 時間、クリアと Flush を含む CPU 時間、GPU の実行時間を分ける。シェーダやバッファを温めた後、描画順を交互に変えて複数回測り、中央値を使う。GPU 完了待ちは CPU 計測の外に置く。
- 描画登録が支配的なら、再利用可能な [Mesh2D](../../Siv3D/include/Siv3D/Mesh2D.hpp) と比較する。16,383 / 16,384 枚の境界、半透明の重なり、頂点色のアルファ乗算を検証する。大きな光の重なりや GlowLayer2D の合成負荷は別に切り分ける。

Apple M2 / Metal での初版の参考値。上の条件で画像付き 10,000 個を描いたとき、3 回の実行で各回の中央値は更新 0.024 ms、描画登録 0.33～0.37 ms、クリアを含む GPU 時間 0.44～0.76 ms。更新は 30 ステップ、描画は 6 パスずつを 11 組計測した。定常時の更新と描画登録で実行スレッドの通常の `operator new` 呼び出しは観測されなかった。小さな火花では既存の描画経路を使い、専用バッチは保留とした。

### 同じシートから粒子ごとに選ぶ

[粒子ごとの絵柄の選び方](../../app-dev/guides/procedural-image.md#粒子ごとに絵柄を選ぶ)を描画側に置くと、
同じ運動を保ったままシートや再生方法を交換できる。年齢と寿命はシミュレーションの時計に従い、
停止、途中の年齢での追加、再演に別の再生状態を持ち込まない。乱数を使うのは発生側で、タグの意味も発生側で決める。
固定画像で使っていた識別番号をそのまま維持したいときは、絵柄や開始コマをタグで選ばない再生方法を使える。

- [標準描画](../../Siv3D/src/Siv3D/ParticleSystem2D/SivParticleSystem2D.cpp) は無地、固定画像、シートで寸法・向き・色の計算を共有する。シートの再生方法は粒子の走査前に選び、寿命再生にはスタイルと同じ進行度を使う。単体の [SpriteSheet](../../Siv3D/include/Siv3D/detail/SpriteSheet.ipp) とコマ境界の計算を共有し、複数の連番でも粒子ごとの切り出しを省く。
- [描画順とコマの検証](../../Test/Test_ParticleSprite2D.cpp) では半透明の粒子を重ねている。絵柄で並べ替えず、同じテクスチャの UV だけを替える。無効な番号のゼロ UV は左上の画素を指すため、選択関数が範囲外を返したときは描画登録を省く。[素材の作例](../../Test/Manual/ImageProcessing.md) の最下段は静止画と 2 種類の炎の再生を同じ列に混ぜる。
- [原点・PMA・縮小](../image/README.md#スプライトシートの縮小と余白) の条件を共通にし、色倍率は乗算前の値で渡す。独自の座標変換で `particles()` をたどるときも、高さを `p.size * (double(cell.y) / cell.x)` とすると標準描画に合う。`TextureRegion::resized(s)` は長辺基準で、縦長の素材では幅が変わる。

### シートの描画登録を測る

[粒子の比較](../../Test/Test_ParticleSprite2DBenchmark.cpp) は
`CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=ParticleSprite2D.submission_benchmark'` で単独実行する。
上の火花と同じ寸法・速度追従・色曲線を使い、年齢 0～3 秒、連番は各 12 コマ、ループは 12 Hz とする。
描画回数は方式ごとに単独のフレームで確認する。時間の比較ではフレーム間の負荷の違いを抑えるため、
同一フレーム内で 6 方式の順をずらし、予熱後の各 30 回の中央値を取る。スタイルとコマ選択は計測に含め、生成・更新、クリア、Flush、GPU 実行は除く。

版間の比較では両方を事前にビルドし、同じ条件で起動順を入れ替えながら対にして測る。
各組の差と起動順別の傾向を確認し、単独実行と他のテストに続けた実行は別に集計する。
Metal では Flush 後もフレーム内の頂点書き込み位置が進む。1 万個を 6 方式で描くと合計 24 万頂点になり、
[16 ビットの頂点区間](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer2D/Metal/MetalVertexBufferManager2D.mm) をまたぐ。
差が出た場合は、方式ごとの単独描画に加え、同一フレーム内で何番目に描いたかでも比較する。

Apple M2 / Metal で単独実行 3 回の参考値。1 万個の CPU 描画登録は固定領域 0.60～0.62 ms、
タグで静止画を選ぶ場合 0.62～0.64 ms、寿命再生 0.66～0.69 ms、年齢ループ 0.73 ms 前後、
4 種類のループと開始コマをタグで選ぶ場合 0.73～0.74 ms、関数で年齢ループを選ぶ場合 0.72～0.73 ms。
各方式の単独描画では 1,000 個、10,000 個ともに 1 ドローだった。
絶対時間はフレーム内の仕事量や実行間隔でも変わるため、同じ計測内の固定領域と比べる。

[粒子のスタイルを含まない比較](../../Test/Test_SpriteSheetRendering.cpp) は
`CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=SpriteSheet.benchmark.submission'` で実行する。
16 px 四方の 1 万枚を同一テクスチャで描き、4 条件の順を毎フレームずらして 3 回の予熱後に 21 回の中央値を取る。
1 枚ごとの選択と描画登録を含み、粒子更新、スタイル、回転、クリア、Flush、GPU 実行は除く。
Apple M2 / Metal で 2 回実行したとき、1 万枚当たり固定領域が 0.20～0.21 ms、
`loopedAt()` が 0.71 ms、UV だけの差し替えはループが 0.31～0.32 ms、進行度が 0.27 ms。
Flush だけでは Metal のフレーム用バッファを使い切るため、4 条件ごとにフレームを進めて描画三角形数を照合する。

## v0.6.16 からの移行

[公開 API](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/ParticleSystem2D.hpp)・[設定](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/include/Siv3D/ParticleSystem2DParameters.hpp)・[実装](https://github.com/Siv3D/OpenSiv3D/blob/v0.6.16/Siv3D/src/Siv3D/ParticleSystem2D/ParticleSystem2DDetail.cpp)と、公式の[調整用サンプル](https://siv3d.github.io/ja-jp/samples/2d/#13-パーティクルシステム)・[ボール追従の作例](https://siv3d.github.io/ja-jp/samples/2d/#14-ゲームへのパーティクルシステム組み込み)を参照。

- 角度はラジアンまたは `_deg`。旧版の既定の線形縮小と色一定には `.scale = { 1, 0 }, .alpha = 1`、加算合成には描画スコープを使う。グループのコピーによる状態共有はなく、共有する箇所では参照を渡す。
- 旧版は周期の終端ちょうどの発生を次回に回し、発生点は全て現在位置だった。今回の終端を含む時刻・位置の補間と、上限超過で古い粒子を消していた処理の違いに注意する。
- 独自の `IEmitter2D`、円周・外向き・多角形からの放出は手動の `add()` に移せる。ポリゴンから繰り返し抽選するときは面積比の前計算を使い回す。専用の予熱や発生器のデバッグ描画は持たない。

## 作例から分かった調整上の注意

- **InkSlash** の筆跡では、毛筋を筆の座標に、紙目を出力先の正規化座標に固定する。描いた画素の数に応じて乱数を進めると、反りを少し変えただけで離れた場所の紙目も変わる。墨切れは筆幅を進行方向に積分した面積を目安にし、毛束ごとにずらす。縮小時は筋の本数を変えず、画素を覆う幅を積算すると、入りの濃さと払いの細い線を保てる。
- **InkSlash** の飛沫は、突起が伸びる方向に小滴を並べると、縮小して小滴が一部消えても勢いの偏りが残る。輪郭と滴の重なりを偶奇で塗ると穴が開くため、向きをそろえた輪郭の巻き数で内外を決める。色と動きを固定して [素材単体](../../Test/Manual/ProceduralImage.md) と [斬撃への合成](../../Test/Manual/ParticleSystem2D.md) で見比べる。
- **Gems / Sweet Comet** のように絵柄と再生位置を変えるときは、[連番の生成](../../app-dev/guides/procedural-image.md#複数の連番をまとめて作る)と再生に同じ本数を指定する。Gems の結晶片は同じシードで回転の一周期を等分し、Sweet Comet の光条の角度は最後のコマで目標に届く。こうした形の変化はコマ数に応じて段階的になる。花びらの揺れと裏返りは連続的に変えたいので、Petals では 1 枚の素材に粒子ごとの変形を掛けた。
- **Moon Jellies** のような細かな粒の群れは、同じ並びが目立ちやすい。複数の乱数シードで作った Dust を発生時に選び、群れごとに回転や速度を変える。形を固定したい触手には 1 本の WispSheet を共有し、再生の開始位置と縦横比を変える。
- **Hanabi** で使った `-k * 初速` の一定加速度は、時刻 `1 / k` を過ぎると初速方向の運動が反転する。消える直前まで外へ広げたいときは寿命を T として `k = 1 / T` とする。速度に比例する抵抗とは軌道が異なる。花火には方向や色に規則があり、減衰だけを発生器に追加しても手動配置は残る。
- **Ember** は一つの火元に [炎の連番](../../app-dev/guides/procedural-image.md#炎のループを作る)を使う。粒子ごとに明るい芯を描くと、火元がいくつも分かれて見える。コマごとの光量はアルファ乗算済みの RGB から求めるため、アルファは重ねて掛けない。炎と周囲の明かりに同じコマを使えば、描画の間に何回更新しても両者がずれない。煙と火の粉は独立して 120 Hz で更新する。
- **Pixel Burst** は煙と破片を一つの低解像度レイヤーで合成し、最後に整数倍・最近傍で拡大する。各粒子の位置だけを整数に丸めると、回転した火花の縁や粒子同士の重なりに異なる解像度が混在する。
- **Splash** のように消滅に合わせて別の粒子を出す場合、`update()` が寿命に達した粒子を取り除く前に、最後の区間で到達する位置を計算する。発生先を別グループにすると、走査中のビューを無効化せずに済む。
- **Ember / Petals** のように開始時から画面を満たす場合、発生源が静止し、候補数が上限に収まるなら、最長寿命の分だけ一度に進められる。揺れる炎では移動の履歴を反映させるため、通常の更新を開始前から繰り返す。予熱の入口は既存の `update()` で足りる。
- **Petals / Sigil** で花びらの揺れや渦の所属を大きさや回転角から求めると、見た目を変えるだけで動きまで変わる。こうした値は発生時に `tag` として抽選する。発生源を識別する火花には発生源ごとに固定の番号を付ける。いずれも既存の粒子に番号を保持でき、独自の乱数系列や更新時の処理は要らない。配色や揺れを同じ配置で比較するには、抽選の有無を変えず描画式を調整する。
- **Current** では読み取り専用ビューを使い、粒子の位置を描画時に波面へ写している。光条を重ねる点は `add()` で印を付けておけば、粒子が消えて配列内の位置が変わっても追跡できる。表示位置だけを変えるときは通常の `update()` で足りる。

## 設計時の比較資料

- Unity [Emission](https://docs.unity3d.com/6000.0/Documentation/Manual/PartSysEmissionModule.html)・[時間変化](https://docs.unity.com/en-us/engine/6000.0/manual/visual-effects/particle-systems/varying-particle-system-properties-over-time)・[プレビュー](https://docs.unity3d.com/6000.0/Documentation/Manual/PartSysUsage.html)。単発と周期放出、定数・範囲・曲線、再演中の比較。
- Godot [GPUParticles2D](https://docs.godotengine.org/en/stable/classes/class_gpuparticles2d.html)・[ParticleProcessMaterial](https://docs.godotengine.org/en/stable/classes/class_particleprocessmaterial.html)。固定シード、初期色と寿命中の色変化、軸ごとの倍率。
- Unreal Engine [Niagara](https://dev.epicgames.com/documentation/unreal-engine/overview-of-niagara-effects-for-unreal-engine?lang=en-US)。発生・更新・描画の分離と同じ粒子の重ね描き。
- Effekseer [ヒット演出](https://effekseer.github.io/Help_Tool/ja/ToolTutorial/05.html)・[規則配置](https://effekseer.github.io/Help_Tool/ja/ToolTutorial/08.html)・[固定シード](https://effekseer.github.io/Help_Tool/ja/ToolReference/global.html)。同一条件での反復調整と規則的な配置。
- LÖVE [emit](https://www.love2d.org/wiki/ParticleSystem%3Aemit)・[moveTo](https://love2d.org/wiki/ParticleSystem%3AmoveTo)。連続移動と瞬間移動の区別。
- libGDX [2D Particle Editor](https://libgdx.com/wiki/tools/2d-particle-editor)。個数の表示と、色と透明度の独立調整。
- Riot Games [視認性と演出の優先順位](https://www.leagueoflegends.com/en-us/news/dev/clarity-in-league/)。多球時の衝突と常時演出の区別。
