# 外部からの撮影と自動終了

[実行ツールの使い方](../../app-dev/README.md#指定したコマを撮影して終了する)と、[アプリ内で条件を判定する撮影](../../app-dev/guides/time.md#描画速度に左右されずに収録する)は同じフレーム境界を使う。
実行ツールは macOS（Apple Silicon、Metal）と Windows x64（D3D11）で固定刻み、自動終了、単発・連番 PNG、無音の H.264 MP4 に対応する。

## 起動指定の受け渡し

[run.py](../../app-dev/run.py) はコマ数、撮影番号、収録区間のいずれかを指定したときだけ、起動前に
[EnableAppAutomation()](../../Siv3D/src/Siv3D/AppAutomation/IAppAutomation.hpp) を呼ぶオブジェクトをリンクする。
通常のアプリは設定ファイルを探索しない。アプリの引数や環境変数には撮影設定を混ぜない。

[実行計画](../../Siv3D/src/Siv3D/AppAutomation/CAppAutomation.cpp)はアプリと同じフォルダの `siv8-capture/plan.json` で 1 回だけ渡す。
例えば次の計画では 77 コマ目の描画確定後に終了する。

```json
{ "version": 5, "frames": 77, "fixedFPS": 60, "capture": [0, 60, 76] }
```

- `frames` と任意の `fixedFPS` は正の int32。`capture` は 0 以上 `frames` 未満の重複のない昇順配列で、撮影しないときは空。
- [CAppAutomation](../../Siv3D/src/Siv3D/AppAutomation/CAppAutomation.hpp) は他のモジュールの初期化後、`Main()` の前に計画を読み取り、ファイルを削除する。
  出力先はこの時点の絶対パスに固定する。設定が残った場合は起動側で片付ける。再起動で計画がなければ通常どおり続行する。
- 計画に不備があるときはログに残して最初の更新で停止する。起動例外のダイアログは無人での実行を妨げる。

`record`、`input`、`seed` の組み合わせにかかわらず、計画と結果には共通の `version` を使う。
エンジンは版の異なる計画を拒否し、実行ツールは版の異なる結果を受け付けない。
計画・結果の互換性を破る変更や起動時に必要なシンボルの変更では、`run.py` の `AUTOMATION_VERSION` と
[`CAppAutomation::Version`](../../Siv3D/src/Siv3D/AppAutomation/CAppAutomation.hpp) を一緒に更新する。
`--reuse-engine` も `engine.ready` で同じ版を照合する。

## 乱数シードの適用

[`--seed`](../../app-dev/README.md#乱数シードを固定する) で指定した値は、計画から結果まで符号なし 64 ビット整数で扱う。
JSON の `isUint()` で型を確かめ、浮動小数点数を経由せずに `get<uint64>()` で読み取る。0 も有効なシードなので、指定の有無は値と区別する。

計画全体の検証と設定に成功したときだけ、`Main()` と同じスレッドで [Reseed()](../../Siv3D/src/Siv3D/Random/SivRandom.cpp) を 1 回呼ぶ。
以後の乱数の消費順やアプリによる再設定には介入しない。結果の `seed` は起動時に指定した値を示す。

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
  ポーズと倍率はシーンの時計にだけ効く。固定刻みだけでは実時間や乱数による差は残る。

## 固定刻みでの入力再生

[操作ファイル](../../app-dev/README.md#キーとマウスの操作を再生する)を渡すと、`run.py` がキー名とボタン名を Siv3D の入力コードに変換し、計画の `input` に変更のあるコマだけを入れる。
起動時に全体を検査し、先頭から順に適用する。長い待機区間のためにコマ数分の領域を確保する必要はない。

完了数が N の境界では N−1 番を保存した後、続行時にだけ N 番の入力を用意する。`--start-frame` は収録区間にだけ効く。
入力元はデバイス更新時に選び、キー照会側では通常と同じ状態を参照する。押下から解放までの長さはアプリの固定刻みで計算する。
[カーソル](../../Siv3D/src/Siv3D/Cursor/CursorState.hpp)は前回と今回のシーン座標を保持し、両方に現在のローカル・カメラ変換の逆を適用する。
生座標とデスクトップ座標だけを整数に丸め、縮小表示でもシーン上の判定位置を保つ。

実際のウィンドウ状態は変更しない。非アクティブなコマがあれば結果の `firstUnfocusedFrame` を確認する。
入力列を再生しても、アプリがフォーカス喪失時にドラッグを取り消す場合などは結果が変わる。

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
[D3D11](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/ScreenCapture/D3D11ScreenCapture.cpp) はアプリと収録の取得先を切り替えるため、転送用テクスチャのサイズを各画像と独立に管理する。
[読み出し](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/ScreenCapture/D3D11ScreenCapture.hpp)に失敗した場合は、解像度変更後でも取得先の寸法と画素を保つ。アプリの初回取得が失敗した場合は空のままになる。

## 連続収録

[動画または連番 PNG を収録する](../../app-dev/README.md#動画または連番-png-を収録する)場合は、固定刻みと収録区間を指定する。
区間を `capture` に展開せず、実行計画と結果の大きさが収録時間に比例しないようにする。

```json
{ "version": 5, "frames": 150, "fixedFPS": 60, "capture": [60, 76],
  "record": { "format": "mp4", "start": 60, "count": 90 } }
```

- `start` は最初に収録するアプリ側の番号。準備区間も実行する。動画のコマ `j` はアプリの `start + j` 番に対応し、表示時刻は `j / fixedFPS` 秒、長さは各 1 刻み。シーンのポーズ・倍率や収録の実時間に依存しない。
- 区間内は最初の画像の寸法を保つ。単発の撮影と収録が重なるときは同じ読み出し結果を使う。`png` の連番は単発と同じ絶対番号で保存し、重複する PNG も連番の設定で 1 回だけ書く。MP4 と同時に撮影した静止画には、単発撮影と同じ [PNG の圧縮設定](../image/README.md#png-の圧縮設定)を使う。
- 実行ツールの PNG は画素比較のため、読み戻した RGBA を変換せず記録する。照合には `Image{ path, PremultiplyAlpha::No }` を使う。

`result.json` の `record` には指定区間、形式、fps、寸法と、収録区間の実測値 `timing` を記録する。
`elapsedSeconds` は収録開始直前の境界から最終コマの出力・検証までで、描画やフレーム待ちを含む。
`readbackSeconds` はツール側の読み出しと描画完了待ちの合計で、GPU 単体の実行時間は分離できない。
アプリ側の取得を共有したコマは `sharedFrames` に数える。`pngSeconds` は区間中の PNG 保存、`videoSeconds` は動画出力の準備・待機・転送、`finalizeSeconds` は動画の確定と照合に要した時間。エンコードは並行して進むため、各値から純粋な圧縮時間は求められない。

### MP4 の出力と照合

`mp4` の指定時だけ [macOS の AVFoundation](../../app-dev/record_macos.mm) または [Windows の Media Foundation](../../app-dev/record_windows.cpp) を使うライターをリンクする。
入力画像は次のコマで再利用するため、ライターは RGBA のポインタを保持せず、別のバッファに変換結果を書き込む。エンコーダーが追いつかないときは空きを待ち、コマを飛ばさない。
収録区間の終端で一時ファイルを閉じ、H.264 の圧縮サンプルの寸法、表示時刻、長さと総数を照合する。

- 小さい動画でも色変換が変わらないよう、BT.709 の原色・行列と sRGB の伝達特性を指定する。Windows では限定レンジの NV12 をソフトウェアで圧縮する。H.264 の SPS に色指定がない場合もあるため、MP4 の `nclx`（1/13/1、`full_range=0`）と復号した画素で色を確認する。
- Windows では [アプリの COM MTA](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Siv3DMain.cpp) を使い、[CMediaTranscoder](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/MediaTranscoder/CMediaTranscoder.cpp) とは独立にライターの `MFStartup` と `MFShutdown` を対応させる。
- Media Foundation に渡す各境界 `j / fps` 秒を 100 ns 単位で切り上げ、隣り合う境界の差をコマの長さとする。四捨五入では 60 fps・17 コマでサンプル長の和が 17,000/60,000 秒でも、MP4 ヘッダの総尺が 16,999/60,000 秒になり得る。
  読み戻し時は 100 ns 単位の丸めを許容するため、[回帰テスト](../../app-dev/test_run.py)ではサンプル長の和とヘッダの総尺をファイル内の時間単位で検査する。

## 失敗時の扱いと検証

[PNGEncoder](../../Siv3D/include/Siv3D/ImageFormat/PNGEncoder.hpp) と [JSON](../../Siv3D/include/Siv3D/JSON.hpp) で一時ファイルを書き、クローズに成功したら最終名に変更する。
収録区間の後に指定された静止画も含め、全撮影が成功してから `recording.tmp.mp4` を `recording.mp4` に変更する。既存ファイルは上書きしない。
途中終了時は保存済みの PNG が残る場合がある。最後の `result.json` 保存だけが失敗した場合は確定済みの MP4 も残る。
完了の目印は `result.json` の確定。出力ファイルの存在やアプリの終了コード 0 だけでは成功と判断できない。
起動側は版、シードの有無と値、完了数、撮影一覧、時刻、収録区間、出力の名前と寸法、PNG の先頭と終端、MP4 の先頭を照合する。画素の検証にはデコードを伴うテストを使う。

エンジン側は [AppAutomation](../../Test/Test_AppAutomation.cpp)、[ScreenCapture](../../Test/Test_ScreenCapture.cpp)、[MetalScreenCapture](../../Test/Test_MetalScreenCapture.cpp) を参照。
[終了を伴うテスト](../development/README.md#test-authoring)は個別のプロセスで実行する。
起動から出力の照合までは[実行ツールの統合テスト](../development/README.md#running-application-samples)を使う。
