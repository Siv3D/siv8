# D3D11 と Metal の入力遅延と表示間隔

[起動設定](../../Siv3D/include/Siv3D/EngineOption.hpp)は `Main()` の外で選ぶ。通常の描画ループに変更は要らない。

| 用途 | 起動時の指定 | Windows の DXGI キュー上限 | macOS の表示待ち上限（VSync 有効時） |
| --- | --- | --- | --- |
| ポインタに追従する描画やアクションゲーム | 省略、または `SIV3D_SET(EngineOption::FramePacing::LowLatency);` | 1 枚 | 通常 2 枚、負荷時は 3 枚 |
| 突発的に重い処理があるアニメーション | `SIV3D_SET(EngineOption::FramePacing::Smooth);` | 2 枚 | 最初から 3 枚 |

`Smooth` は入力の反映が遅くなる場合がある。各 API が数える対象は異なる。
枚数は内部の調整値で、追加遅延やフレームレートを保証しない。
`EngineOptions` のレイアウト変更を含むため、配布時にはヘッダとライブラリを揃えてアプリを再ビルドする。

## Windows の初回待機と表示キュー

[System::Update()](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/System/CSystem.cpp) は初回から
`Present` を呼び、その後で次の入力取得に備えて待つ。このため、最初の描画に必要な待機は
[スワップチェーンの初期化時](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/SwapChain/D3D11SwapChain.cpp)
に行う。省くと初回のシグナルが残り、上限 1 でも余分に先行できる場合がある。

[DXGI のキュー上限](https://learn.microsoft.com/en-us/windows/uwp/gaming/reduce-latency-with-dxgi-1-3-swap-chains)
を 2 にすると CPU と GPU の処理を重ねやすい。それぞれが 1 周期に収まり、合計では超える場合も `Smooth` が役立つ。
両設定ともバックバッファは 3 枚で、起動時に選んだ上限は VSync の切替や
[リサイズ](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/BackBuffer/D3D11BackBuffer.cpp)で変えない。

[設定と失敗時のテスト](../../Test/Test_D3D11SwapChain.cpp)とは別に、実機では軽負荷と、時々 1 周期を超える負荷を比較する。
VSync 有効時に `System::Update()` が返った時刻と、そのフレームを次の更新で提示した後の `GetLastPresentCount()` を記録し、
[表示統計](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model)の `PresentCount` と照合する。
連続する ID 間の `PresentRefreshCount` の差で表示間隔を調べる。`SyncRefreshCount` と `PresentRefreshCount` が
同じ標本では、更新直後から `SyncQPCTime` までの時間を表示遅延の目安にできる。物理入力やパネルの応答時間は含まれない。

## macOS の入力と GPU 資源の寿命

macOS 版は VSync 有効時、次の入力を取得する前に表示待ちの枚数を制限する。
`LowLatency` で負荷を検出した時点では、その原因になった最初の遅れを防げない。

[フレーム更新](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/System/CSystem.cpp)は、
前フレームの表示要求とキャプチャを済ませ、次のフレームを開始できてからイベント処理と入力取得に進む。
[レンダラー](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/CRenderer_Metal.mm)の
`waitForFrame()` で表示を待つと、入力取得後の `nextDrawable` の待ちを短縮できる。
GPU の実行完了後も画面への表示待ちは残る。
[MetalFrameContext](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/MetalFrameContext.mm)
の 3 枠は、途中送信を含むアップロード領域の再利用を守る。表示通知からこの枠を返してはいけない。

[表示通知の追跡](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/MetalPresentationTracker.mm)では
各 drawable に固有の番号と期限を持たせる。総数だけを管理すると、通知が 1 件欠けて後続が届き続けた場合に
有効な枚数が減ったままになる。通知がすべて途絶えたら、再び新しい通知が届くまで追加の待機を止める。
この期限は [nextDrawable 自体の待ち](https://developer.apple.com/documentation/quartzcore/cametallayer/allowsnextdrawabletimeout)
や GPU の資源待ちには適用できない。drawable を取得できなくてもシーンの送信とキャプチャは継続する。

[Graphics::SetVSyncEnabled(false)](../../Siv3D/include/Siv3D/Graphics.hpp) の間と、
最小化や遮蔽によって画面が見えない間は表示待ちを行わない。VSync の切替、可視性や表示先の変化、
固定周期の変更をまたぐ通知は次の判定から除く。停止や終了のあとで届く通知がレンダラーに触れないようにする。

### 負荷の判定

- [表示時刻](https://developer.apple.com/documentation/metal/mtldrawable/presentedtime)が 0 の未提示と
  その次の表示までの長い間隔を重複して数えない。逆順や欠落した通知をまたぐ間隔は使わない。
  [最短周期](https://developer.apple.com/documentation/appkit/nsscreen/minimumrefreshinterval)と
  [最長周期](https://developer.apple.com/documentation/appkit/nsscreen/maximumrefreshinterval)が
  異なる画面で、最高 120 Hz に対する安定した 60 Hz 表示を毎回の遅れとみなさない。
- 表示が安定していても、処理時間に余裕がないときに上限を戻すと、同じ負荷で切替を繰り返す。
  [自動切替](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/MetalFramePacingPolicy.cpp)では
  drawable 取得待ちを除いた CPU 側の経過時間と、同じフレームで完了が確認できた GPU 時間を組み合わせる。
  途中送信・同期読み戻しを含むフレームの最終バッファだけでは全体の負荷を推定できない。
  未計測時は固定周期なら表示実績を使える。可変周期では負荷の裏付けのない時間を復帰判定に足さない。
  そのため、可変周期で毎フレーム途中送信が続くと、緩和後の上限が 3 枚に留まることがある。
  `Smooth` ではこの負荷計測を省く。
- 上限を変えると、等間隔に表示できても入力取得間隔と `Scene::DeltaTime()` が一時的に変わる。
  固定周期では切替時の 1 周期分の差を隣り合う更新に分け、即座の連続更新や 2 周期分の待ちを抑える。
  ユーザーコードや GPU 自体の遅れは残る。

### 評価方法

[実画面での比較手順](../../tools/benchmarks/metal-frame-pacing/README.md)に従い、軽負荷の遅延の中央値と p95、
負荷時の実表示間隔と未提示、負荷解消後の上限と更新間隔を併せて見る。入力取得前の待ちを含む
[FrameMetrics](../../Siv3D/include/Siv3D/FrameMetrics.hpp) の `gpuWaitTimeUs` や、
ループの更新回数だけでは画面への表示時刻は分からない。

[負荷判定と通知](../../Test/Test_MetalFramePacing.cpp)に加え、
[GPU 枠](../../Test/Test_MetalFrameSynchronization.cpp)、[エラー回収](../../Test/Test_MetalFrameErrors.cpp)、
[表示と遮蔽](../../Test/Test_MetalPresentation.cpp)、[キャプチャ](../../Test/Test_MetalScreenCapture.cpp)を確認する。
通常のテストとは別に [起動・終了の独立実行](../development/README.md#test-authoring)、
`[window-ui]` の最小化・全画面・復帰、[物理画面の切替](../../Test/Manual/SceneHighResolution.md)を行う。
