# 時間・周期・周波数

[アニメーション記述支援の提案](proposals/animation.md)に、任意時刻での値の取得、既存 API との分担、採否を判断する作例をまとめる。

## 単位を保つ

[Hertz](../../Siv3D/include/Siv3D/Hertz.hpp) は 1 秒あたりの回数を表す。
`2_Hz` と `500ms` は同じ周期を指定できるが、Hz と秒の間の変換は明示する。
`(2_Hz).period()` は [Duration](../../Siv3D/include/Siv3D/Duration.hpp) を返す。
逆方向の `Hertz::FromPeriod(500ms)` は秒に揃えてから逆数を取る。`(500ms).count()` の単位はミリ秒のまま。

既存の `setSpring(3.5, 0.7)` や `.frequency = 90` を保つため、[`Concept::Number`](../../Siv3D/include/Siv3D/Concepts.hpp) を満たす数値から `Hertz` への変換を許す。
逆向きの暗黙変換を許すと `world.makeClock(90_Hz)` で更新回数の上限を設定できてしまう。
数値が必要な箇所では `frequency.count()` を使い、周波数を別の API に渡すときは型を保つ。
リテラル宣言は `operator ""_Hz` と書き、引用符と接尾辞の間を空けない。[C++ 規格草案の大文字を使う例](https://eel.is/c++draft/over.literal#8)

## 周期関数の折り返し

[Periodic](../../Siv3D/include/Siv3D/Periodic.hpp) の数値引数は従来どおり秒。`Sine0_1(2)` は 2 秒で 1 周、`Sine0_1(2_Hz)` は 1 秒で 2 周する。
[周波数指定の経路](../../Siv3D/include/Siv3D/detail/Periodic.ipp)は周期 1 と経過周期数 `t * frequency.count()` を既存の波形に渡す。
5 Hz の 1 秒地点では `fmod(1.0, 0.2) / 0.2` がほぼ 1 になり、矩形波の出力が反転する。`fmod(1.0 * 5.0, 1.0)` なら 0 に戻る。
秒指定と周波数指定の全境界でのビット一致は前提にしない。[境界の回帰テスト](../../Test/Test_Periodic.cpp)

`0_Hz` の周期は求められないが、周波数指定の波形は常に位相 0 の値を返す。
途中の位相で止めるなら呼び出し側で時刻を保持する。

## 物理演算での制約

ばねは小数 Hz を受け取り、Box2D との境界で単精度になる。取得値を入力の `double` と厳密比較すると丸めの影響を受ける。
一方、[固定更新](../physics2d/README.md#入力と固定更新を合わせる)ではワールドと時計を作るときに[整数 Hz へ変換](../../Siv3D/src/Siv3D/Physics2D/P2StepFrequency.hpp)する。
小数を切り捨てず、[整数での位相積算と丸め](../physics2d/box2d-behavior.md#固定更新の回数)を保つ。
Box2D の刻みは従来の `1.0f / 整数Hz` と同じ単精度で生成時に決め、移動目標と更新に同じ値を使う。
大きな整数では `double` の逆数を後で単精度に変換する経路と丸めが異なる。

## Effect の時間と描画

[Effect](../../Siv3D/include/Siv3D/Effect.hpp) は呼び出しごとに渡された時間を使う。
以前の siv8 のように `System::Update()` で実時間を積算しない。省略時は [Scene](../../Siv3D/include/Siv3D/Scene.hpp) の上限付きの経過時間になり、
呼ばなかったフレーム分は持ち越さない。同じフレームで `update()` を 2 回呼ぶと 2 回分進む。
停止や倍率の変更は次に時間を渡すときから効く。コピーしたハンドル間でもこの時間を共有する。

固定更新ではステップごとに `advance(dt)` を呼んでから衝突による演出を追加し、描画時は `update(0s)` を使う。
ステップ数が 0 でも自動で時間を補わない。描画直前に全ステップの時間をまとめて渡すと、途中で発生した演出の時刻が失われる。
[EffectData](../../Siv3D/src/Siv3D/Effect/EffectData.cpp) では全件走査を実行時にまとめるため、追加前の積算分を差し引く。
この補正は最大継続時間と初期経過時間を比較した後に行う。

`update(0s)` も [IEffect::update](../../Siv3D/include/Siv3D/IEffect.hpp) の副作用と終了判定を伴う。
同じ絵を発光と原画に使う場合は [GlowLayer2D](../../Siv3D/include/Siv3D/GlowLayer2D.hpp) で一度描いた結果を合成する。
