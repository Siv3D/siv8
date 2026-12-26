# Metal の入力遅延と表示間隔

macOS 版は VSync 有効時、次の入力を取得する前に表示待ちの枚数を制限する。
[起動設定](../../Siv3D/include/Siv3D/EngineOption.hpp)は `Main()` の外で選ぶ。通常の描画ループに変更は要らない。

| 用途 | 起動時の指定 | 表示待ちの上限 |
| --- | --- | --- |
| ポインタに追従する描画やアクションゲーム | 省略、または `SIV3D_SET(EngineOption::FramePacing::LowLatency);` | 通常 2 枚。負荷時は 3 枚まで許容 |
| 突発的に重い処理があるアニメーション | `SIV3D_SET(EngineOption::FramePacing::Smooth);` | 最初から 3 枚 |

`Smooth` は入力の反映が遅くなる場合がある。低遅延設定で負荷を検出した時点では、
その原因になった最初の遅れを防げない。アプリがどちらを重視するかで選ぶ。
枚数は内部の調整値で、追加遅延の上限や一定のフレームレートを保証しない。
Windows の D3D11 ではこの設定を使用しない。
`EngineOptions` のレイアウト変更を含むため、配布時にはヘッダとライブラリを揃えてアプリを再ビルドする。

## 入力と GPU 資源の寿命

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

## 負荷の判定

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

## 評価方法

[実画面での比較手順](../../tools/benchmarks/metal-frame-pacing/README.md)に従い、軽負荷の遅延の中央値と p95、
負荷時の実表示間隔と未提示、負荷解消後の上限と更新間隔を併せて見る。入力取得前の待ちを含む
[FrameMetrics](../../Siv3D/include/Siv3D/FrameMetrics.hpp) の `gpuWaitTimeUs` や、
ループの更新回数だけでは画面への表示時刻は分からない。

[負荷判定と通知](../../Test/Test_MetalFramePacing.cpp)に加え、
[GPU 枠](../../Test/Test_MetalFrameSynchronization.cpp)、[エラー回収](../../Test/Test_MetalFrameErrors.cpp)、
[表示と遮蔽](../../Test/Test_MetalPresentation.cpp)、[キャプチャ](../../Test/Test_MetalScreenCapture.cpp)を確認する。
通常のテストとは別に [起動・終了の独立実行](../development/README.md#test-authoring)、
`[window-ui]` の最小化・全画面・復帰、[物理画面の切替](../../Test/Manual/SceneHighResolution.md)を行う。
