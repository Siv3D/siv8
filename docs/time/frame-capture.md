# 外部からの撮影と自動終了

[実行ツールの使い方](../../app-dev/README.md#指定したコマを撮影して終了する)と、[アプリ内で条件を判定する撮影](../../app-dev/guides/time.md#描画速度に左右されずに収録する)は同じフレーム境界を使う。
実行ツールは Apple Silicon の macOS に対応する。エンジンの実行制御は Metal と D3D11 で共有する。

## 起動指定の受け渡し

[run.py](../../app-dev/run.py) はコマ数か撮影番号の指定があるときだけ、起動前に
[EnableAppAutomation()](../../Siv3D/src/Siv3D/AppAutomation/IAppAutomation.hpp) を呼ぶオブジェクトをリンクする。
通常のアプリは設定ファイルを探索しない。アプリの引数や環境変数には撮影設定を混ぜない。
既存のエンジンキャッシュに必要なシンボルがない場合に備え、起動側とエンジンの接続を変えたら `engine.ready` の版を更新する。

[実行計画](../../Siv3D/src/Siv3D/AppAutomation/CAppAutomation.cpp)はアプリと同じフォルダの `siv8-capture/plan.json` で 1 回だけ渡す。
例えば次の計画では 77 コマ目の描画確定後に終了する。

```json
{ "version": 1, "frames": 77, "fixedFPS": 60, "capture": [0, 60, 76] }
```

- `frames` と任意の `fixedFPS` は正の int32。`capture` は 0 以上 `frames` 未満の重複のない昇順配列で、撮影しないときは空。
- [CAppAutomation](../../Siv3D/src/Siv3D/AppAutomation/CAppAutomation.hpp) は他のモジュールの初期化後、`Main()` の前に計画を読み取り、ファイルを削除する。
  出力先はこの時点の絶対パスに固定する。設定が残った場合は起動側で片付ける。再起動で計画がなければ通常どおり続行する。
- 計画に不備があるときはログに残して最初の更新で停止する。起動例外のダイアログは無人での実行を妨げる。

## 完了するコマと次のコマ

[macOS](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/System/CSystem.cpp) と
[Windows](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/System/CSystem.cpp) の `CSystem` は、描画の送信とアプリの画面取得を終え、次のフレームを待つ前に `onFrameBoundary()` を呼ぶ。
この境界での `Scene::FrameCount()` が完了コマ数になる。初回更新前の描画は数えない。

| 60 Hz の例 | 完了コマ数 | 保存する番号 | アプリ時刻（秒） |
|---|---:|---:|---:|
| 準備描画 | 0 | 対象外 | 0 |
| 最初の描画 | 1 | 0 | 0 |
| 1 秒後 | 61 | 60 | 1 |
| 15 秒分の最後 | 900 | 899 | 899/60 |

- 指定数に達したら結果を確定し、次のシーン更新や入力更新に進まない。`System::Exit()` を代行するとユーザー操作の記録や終了コードが変わるため、モジュールから停止を要求する。
- アプリ自身の終了予約があっても、停止を判定する前に必ず境界を処理する。最終コマでの `System::Exit(code)` と撮影が両立する。
  閉じる操作による即時終了、初回更新前の終了予約、`break` や `return` による打ち切りでは、追加の更新や描画送信を強制しない。
- 固定刻みの指定は [SceneTime](../../Siv3D/src/Siv3D/Scene/SceneTime.cpp) に適用し、続行するときだけ次の刻みを検査する。
  最初の差分は 0 秒なので上限を確認するのは 2 コマ目から。上限を自動で上げると、上限 0 で止めたアプリの時間が進んでしまう。
  初回描画後に上限を広げると固定区間の開始が 2 コマ目になる。アプリが同じ周期を秒数で指定し直した場合も、固定区間の開始時に Hz 指定を復元し、[番号 i の時刻を i / F とする規則](README.md#シーンの時間と固定刻み)を維持する。
  ポーズと倍率はシーンの時計にだけ効く。入力、実時間、乱数による差は残る。

## 画面取得の共有

[CScreenCapture](../../Siv3D/src/Siv3D/ScreenCapture/CScreenCapture.cpp) はメモリへの取得の成否を伝える。
アプリ側のファイル保存の成否とは独立している。`HasNewFrame()` が false でも、[GetFrame()](../../Siv3D/src/Siv3D/ScreenCapture/SivScreenCapture.cpp) が前回の画像を保持する場合がある。

| 撮影対象のコマでのアプリ側の取得 | ツールの処理 |
|---|---|
| 要求なし | 専用の再利用可能な画像に読み出す。アプリの新着状態、前回画像、ショートカット判定を維持する |
| 成功 | アプリの画像をその場で共有し、GPU からの読み出しを 1 回に抑える |
| 失敗 | 取得を再試行せず、以前の画像も使わずに失敗を報告する |

撮影対象外のコマでツールによる読み出しは発生しない。
[Metal](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/CRenderer_Metal.mm) は提出済みの描画の完了を待ち、MSAA 解決後のシーンを読む。
[D3D11](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/ScreenCapture/D3D11ScreenCapture.cpp) は転送用テクスチャのサイズを読み出し先と独立に管理する。
画像の切り替え時には、転送用テクスチャだけが異なるサイズになっている場合がある。

## 失敗時の扱いと検証

[PNGEncoder](../../Siv3D/include/Siv3D/ImageFormat/PNGEncoder.hpp) と [JSON](../../Siv3D/include/Siv3D/JSON.hpp) で一時ファイルを書き、クローズに成功したら最終名に変更する。
`result.json` の確定を完了の目印にする。途中までの PNG やアプリの終了コード 0 だけでは成功と判断できない。
起動側は版、完了数、撮影一覧、時刻、画像の名前と寸法、PNG の先頭と終端を照合する。画素の検証には画像をデコードするテストを使う。

エンジン側は [AppAutomation](../../Test/Test_AppAutomation.cpp)、[ScreenCapture](../../Test/Test_ScreenCapture.cpp)、[MetalScreenCapture](../../Test/Test_MetalScreenCapture.cpp) を参照。
[終了を伴うテスト](../development/README.md#test-authoring)は個別のプロセスで実行する。
起動から出力の照合までは[実行ツールの統合テスト](../development/README.md#running-application-samples-on-macos)を使う。
