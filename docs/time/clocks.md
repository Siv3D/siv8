# Stopwatch と Timer の時間源と移行

[時計の選び方とヒットストップの作例](../../app-dev/guides/time.md#時計の選び方)はアプリ開発向け。
ここでは [Stopwatch](../../Siv3D/include/Siv3D/Stopwatch.hpp) と [Timer](../../Siv3D/include/Siv3D/Timer.hpp) の実装上の境界を扱う。

## 型と時間源

時間源を型に固定すると、ポーズ中に進む時計がメンバ宣言や関数引数から分かる。
公開継承で基底型の参照を通じて別の時計を代入できる経路を避けるため、各型は同じクラステンプレートの異なる特殊化にした。
計測値だけを使う関数は `Duration`、時計を操作する汎用関数は `BasicStopwatch<Source>&` などで受ける。

- [CScene](../../Siv3D/src/Siv3D/Scene/CScene.cpp) はシーンとアプリの累計秒をフレーム開始時に公開する。
  どちらも初回更新前は 0、更新が終われば最後の値を保持する。エンジンの生存期間に関係なく読み取れる。
  それぞれの値を独立に読み取るため、2 時計の同時取得や同じ個体の並行変更は保証しない。
- [組み込みの時計](../../Siv3D/include/Siv3D/detail/ClockSource.hpp) は個体別の登録や更新を必要としない。
  現在の時刻と開始時刻の差を使うため、複数フレーム読み出さなくても経過時間が保たれる。
- シーンとアプリは区間の差を取ってからナノ秒に丸める。60 Hz で 1/60 秒から 2/60 秒までの両端を別々に丸めると
  差が 16,666,666 ns になり、1 周期を指定したタイマーが 1 ns 残って次のフレームまで満了しない。
  一律に 1 ns の誤差を許すと実際に 1 ns 残るタイマーまで満了する。
- 実時間と自作時計は整数のナノ秒で差を取る。等速の計測では浮動小数点への変換を避け、長い区間でも下位ビットを維持する。
  時計の個別倍率はこの区間差に掛ける。変速時は一度読んだ時刻で旧倍率の区間を閉じ、新しい区間を始める。
  読み出すたびに区間を区切ると、端数の切り捨てで計測結果が読み出し回数に依存する。
- [回帰テスト](../../Test/Test_Stopwatch.cpp)のうち、起動時からフレームを進めるケースは[単独で実行する](../development/README.md#test-authoring)。

## 移行時の注意

| 旧コード | 移行先と注意点 |
|---|---|
| ゲーム内の `Stopwatch` / `Timer` | 同じ名前でシーン時間になる。通常起動でもフレーム間隔の上限が効く |
| ポーズ中に進む演出 | `AppStopwatch` / `AppTimer`。収録時の固定刻みにも従う |
| 処理時間や実時間の期限 | `RealtimeStopwatch` / `RealtimeTimer`。シーンとアプリの時計で同じフレーム内の時刻待ちをするとループが終了しない |
| `VariableSpeedStopwatch` | 専用ヘッダを `Stopwatch.hpp` に変更。実時間基準なら `RealtimeStopwatch sw; sw.setSpeed(0.5); sw.start();` |
| 末尾の `ISteadyClock*` | 下記のように先頭に参照を渡す。旧コードの明示的な `nullptr` は省き、実時間が必要なら Realtime 系に変更 |
| 型の前方宣言や旧ライブラリとのリンク | 別名への変更に合わせてヘッダを include し、エンジンとアプリを一緒に再ビルドする |

設定値、計測区間、倍率適用後の経過時間は符号付き 64 ビットのナノ秒で表せる範囲（約 ±292 年）で扱う。
`us()` のような整数の取得結果が 0 でも、タイマーの残り時間が 1 ns 以上なら未満了。判定には `reachedZero()` を使う。

自作の [ISteadyClock](../../Siv3D/include/Siv3D/ISteadyClock.hpp) だけ、コピー後も同じ時計を非所有で参照する。
既存の `getMicrosec()` 実装も利用できる。

```cpp
// manual は利用者が所有する ISteadyClock の実装
BasicStopwatch<ISteadyClock> sw{ manual, StartImmediately::Yes };
BasicStopwatch<ISteadyClock> offset{ manual, 1s, StartImmediately::Yes };
BasicTimer<ISteadyClock> timer{ manual, 3s, StartImmediately::Yes };
```

[押下時間](../../Siv3D/include/Siv3D/InputState.hpp)は[複合入力の順序](../../Siv3D/src/Siv3D/InputCombination/SivInputCombination.cpp)にも使う。
ポーズ中も入力順序を区別するために、[入力のテスト](../../Test/Test_Keyboard.cpp)を含めて実時間を維持する。
macOS の[移動・リサイズ完了判定](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Window/CWindow.hpp)と
[ペンタブレットの近接タイムアウト](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Pentablet/CPentablet.hpp)も同様に実時間を使う。
