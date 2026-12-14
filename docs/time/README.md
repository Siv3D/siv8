# 時間・周期・周波数

## 経過時間から進捗とフェードを求める

[Timing](../../Siv3D/include/Siv3D/Timing.hpp) は同じ経過時間から複数の値を繰り返し取得するための関数群。
[Time](../../Siv3D/include/Siv3D/Time.hpp) による時刻の取得や [Transition](../../Siv3D/include/Siv3D/Transition.hpp) のような状態の更新を含めない。
名前空間を `Animation` にすると、標準の `Siv3D.hpp` で利用者が定義した同名の型との間で名前解決が曖昧になる。
始点・終点による逆写像と外挿は [Math::InvLerp](../../Siv3D/include/Siv3D/Interpolation.hpp) に残す。
遅延した演出は長さを保ったまま局所時刻をずらせる。逆再生はその時刻を戻す。進捗を制限してからイージングを適用し、振り越しを残す。

- 整数の時間同士を直接割ると `250ms / 500ms` が 0 になる。長さを [Duration](../../Siv3D/include/Siv3D/Duration.hpp) で受けてから秒の浮動小数で計算する。
  この経路では `Effect` などが渡す浮動小数の秒も受ける。整数のフレーム番号を秒と誤認しないよう、`Progress(250, 500ms)` は受けない。
  符号なしの tick や `100ms - size_t{2} * 150ms` は引き算の段階で折り返し得るため、差を取る前に符号付きの値や `Duration` にする。
- フェードは全長を進捗や終了判定と共有する。出現・保持・消去を別々に秒へ変換して足すと、例えば `Duration{100ms} + Duration{200ms}` は
  `Duration{300ms}` をわずかに超え、瞬時の消去が遅れ得る。短い区間でも指定した両端の傾きを保つ。
  [作例](../../Test/Manual/Timing.md)で、一定時間表示する通知と、出現・消去が重なる短い字幕を比較できる。
- フェードの区間内では経過時間も残り時間も非負。両側で公開版の `Progress` を呼ぶと、Apple Clang の最適化後にも残り時間の符号判定が残った。
  計測では開始前から終了後まで入力を変化させ、正のフェード長を固定した場合の `Min` と `Saturate` による手書き式と比較する。
- 進捗 0 には開始前と開始時があり、不透明度 0 も終了を意味しない。発生・終了の判定は呼び出し側で行う。
  値を任意の時刻で再現できても物理・粒子・軌跡の履歴は復元されない。[多段の変化と途中反転](proposals/animation.md)は検討中。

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
