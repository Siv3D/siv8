# D3D11 と Metal の入力遅延と表示間隔

Windows と macOS は [FramePacing](../../Siv3D/include/Siv3D/EngineOption.hpp) の既定値を `Smooth` とする。
最初から CPU と GPU の処理を重ねる余地を確保し、突発的な負荷や上限の切替による表示・更新間隔の乱れを抑えるためである。
入力の反映は遅くなることがある。[起動設定と比較例](../../app-dev/guides/time.md#入力の反応と表示間隔)を参照。

| 設定 | Windows の実効上限（VSync 有効時） | macOS の表示待ち上限（VSync 有効時） |
| --- | --- | --- |
| `Smooth`（既定） | 2 枚 | 3 枚 |
| `LowLatency` | 追加の待機枠を確保できれば通常 1 枚、負荷時は 2 枚 | 通常 2 枚、負荷時は 3 枚 |

Windows は DXGI の待機枠、macOS は表示待ちの drawable を基準にする。
表の枚数は内部の調整値で、追加遅延やフレームレートを保証しない。

`LowLatency` では、負荷を検出するまでに表示が遅れることがある。
両 OS で共通の [FramePacingPolicy](../../Siv3D/src/Siv3D/Renderer/FramePacingPolicy.hpp) は表示の遅れと処理負荷を別々に数える。
先行枚数を増やして表示が安定しても、元の負荷が残っていると上限を戻した直後にまた遅れるためである。
軽負荷が続くと元の上限に戻し、復帰直後に再び負荷がかかると次の復帰までの時間を延ばす。
[緩和と復帰のテスト](../../Test/Test_FramePacingPolicy.cpp)は両 OS で同じ観測列を使う。

両レンダラーは `Main()` を呼ぶ前に[起動設定](../../Siv3D/src/Siv3D/EngineOption/SivEngineOption.cpp)を読み取る。
設定の既定値には `constinit` を使い、別の翻訳単位の `SIV3D_SET` より先に初期化する。
同じ項目を複数の翻訳単位で指定した場合、どの値が残るかは保証されない。

## Windows の初回待機と表示キュー

[System::Update()](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/System/CSystem.cpp) は初回から
`Present` を呼び、その後で次の入力取得に備えて待つ。このため、最初の描画に必要な待機は
[スワップチェーンの初期化時](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/SwapChain/D3D11SwapChain.cpp)
に行う。省くと初回のシグナルが残り、上限 1 でも余分に先行できる場合がある。

両設定ともバックバッファは 3 枚で、[DXGI のキュー上限](https://learn.microsoft.com/en-us/windows/uwp/gaming/reduce-latency-with-dxgi-1-3-swap-chains)
は初期化時に 2 に固定する。実行中に 2 から 1 へ下げると、設定の読み戻しが 1 でも先行分が残り、
再び 2 に上げるたびに遅延が増える環境がある。

`LowLatency` は初回に次の 1 枚分も待機できた場合、その枠を取っておく。負荷が続いたら
確保済みの枠を使って CPU と GPU の処理を重ねる。復帰時はもう一度余分に待つため、
その更新間隔は一時的に長くなりうる。[待機オブジェクト](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_3/nf-dxgi1_3-idxgiswapchain2-getframelatencywaitableobject)
の型は仮定せず、追加の待機に成功しなければ通常の 1 回ずつの待機を続ける。

VSync 無効時やウィンドウの最小化・移動・サイズ変更中も、DXGI の通常の待機は続ける。
この間は負荷判定と待機枠の自動調整を休止する。VSync の切替だけでは確保済みの枠を解放しない。

VSync 有効時に、待機を含む更新間隔と待機を除いた処理時間から負荷を判断する。
GPU 時間を直接測らないため、処理の重なりで隠れる負荷は復帰後に初めて検出することがある。
周期は起動時の画面情報から求め、表示先の変更に備えて DXGI の同期時刻とリフレッシュ回数の差で補正する。
アプリの FPS を基準にすると、2 周期に 1 回しか更新できない状態を軽負荷と誤認しうる。

[待機枠と提示のテスト](../../Test/Test_D3D11SwapChain.cpp)とは別に、実機では同じスワップチェーンで
軽負荷と高負荷を往復させる。突発的な遅れに加え、CPU と GPU の処理が個々には 1 周期に収まり
合計では超える条件を含める。負荷を除いた後に遅延が元に戻ることを繰り返し確認する。
VSync 有効時に `System::Update()` が返った時刻と、そのフレームを次の更新で提示した後の `GetLastPresentCount()` を記録し、
[表示統計](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model)の `PresentCount` と照合する。
連続する ID 間の `PresentRefreshCount` の差で表示間隔を調べる。`SyncRefreshCount` と `PresentRefreshCount` が
同じ標本では、更新直後から `SyncQPCTime` までの時間を表示遅延の目安にできる。物理入力やパネルの応答時間は含まれない。
複数画面では実際の同期周期も確認し、統計の欠測を表示落ちと区別する。

## macOS の入力と GPU 資源の寿命

macOS 版は VSync 有効時、次の入力を取得する前に表示待ちの枚数を制限する。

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
最小化や遮蔽によって画面が見えない間は、表示通知を待たない。GPU 資源の再利用に必要な待機は続ける。
VSync の切替、可視性や表示先の変化、固定周期の変更をまたぐ通知は次の判定から除く。
停止や終了のあとで届く通知がレンダラーに触れないようにする。

### 負荷の判定

- [表示時刻](https://developer.apple.com/documentation/metal/mtldrawable/presentedtime)が 0 の未提示と
  その次の表示までの長い間隔を重複して数えない。逆順や欠落した通知をまたぐ間隔は使わない。
  [最短周期](https://developer.apple.com/documentation/appkit/nsscreen/minimumrefreshinterval)と
  [最長周期](https://developer.apple.com/documentation/appkit/nsscreen/maximumrefreshinterval)が
  異なる画面で、最高 120 Hz に対する安定した 60 Hz 表示を毎回の遅れとみなさない。
- [負荷判定に使う処理時間](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/MetalPresentationTracker.mm)には
  drawable 取得待ちを除いた CPU 側の経過時間と、同じフレームで完了が確認できた GPU 時間を組み合わせる。
  途中送信・同期読み戻しを含むフレームの最終バッファだけでは全体の負荷を推定できない。
  [未計測時の扱い](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/MetalFramePacingPolicy.cpp)は表示周期によって変わる。
  固定周期なら表示実績を使える。可変周期では遅れがなければ復帰までの残り時間を据え置く。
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
