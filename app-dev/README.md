# siv8 でアプリを作る

[ゲーム・アプリの作例一覧](samples/README.md)から、動かして改造できる作品を選べます。
個別の技法を調べるには[目的から選ぶ](#目的から選ぶ)を参照してください。

## AI とゲームを作る

[開発環境](../README.md#system-requirements)、Python 3.9 以降、[Boost のヘッダ](../README.md#set-up-boost)を用意します。
AI コーディングエージェントでリポジトリのルートを開き、例えば次のように依頼します。

> Siv3D でブロック崩しを作ってください。

遊んでみて気になるところがあれば、「ボールをもっと見やすくして」などと伝えます。[同じコマを撮影](#指定したコマを撮影して終了する)すると、変更前後を見比べられます。
自分で試すときは、作品の `Main.cpp` を指定して[構文を検査](#maincpp-の構文検査)し、[ビルドして実行](#単独作例をビルドして実行)します。

個人作品は `MyGame/` など好きなフォルダに置けます。`app-dev/samples/` はリポジトリで共有・保守する作例用です。

ゲームが完成したら、[プレイ映像](#動画または連番-png-を収録する)を使った短い PV を AI に作ってもらうのもおすすめです。

> このゲームの PV も作ってください。

## API の探し方

- **型名や関数名が分かるとき**は、該当する[公開ヘッダ](../Siv3D/include/Siv3D/)を直接開くか、宣言を検索します。
  例えば [DefaultRNG](../Siv3D/include/Siv3D/Random.hpp) は `PRNG::PCG64` の別名です。コンストラクタは [PCG64.hpp](../Siv3D/include/Siv3D/PCG64.hpp) で確認します。
- **用途から探すとき**は、[目的別の作例](#目的から選ぶ)や [Siv3D.hpp](../Siv3D/include/Siv3D.hpp) の日本語の説明が手がかりになります。
  例えば `rg -n '発光' Siv3D/include/Siv3D.hpp` で、図形をまとめて光らせる `GlowLayer2D` と文字を光らせる `TextStyle` が見つかります。
- **名前がうろ覚えのときや改名されたとき**は、名前の一部や特徴的なメンバ名で公開ヘッダを検索します。
  例えば `rg -n -g '*.hpp' 'enum class P2Event' Siv3D/include/Siv3D` で、[P2ShapeDef.hpp](../Siv3D/include/Siv3D/Physics2D/P2ShapeDef.hpp) の `P2EventMask` が見つかります。

`P2EventMask` のように別のヘッダを経由して使える型は、`Siv3D.hpp` に名前が出てこないことがあります。コメントアウトされた `# include` は将来の候補です。
利用可否が不明なときは、対象 OS の条件と宣言を確認し、小さな作例で[構文検査](#maincpp-の構文検査)を試します。
v0.6 からの移植時は、同名の API でも単位、引数の順序、戻り値を確認します。

## Main.cpp の構文検査

[check.py](check.py) はこのチェックアウトの公開ヘッダで C++ の構文・型・オーバーロードを確認します。
Python 3.9 以降とホストの C++ 開発環境を使います。リポジトリのルートからの実行例です。

```sh
python3 app-dev/check.py path/to/Main.cpp
python3 app-dev/check.py Test/Manual/ParticleSystem2D.md
python3 app-dev/check.py --all-samples --all-guides
```

- **macOS** では Xcode の Apple Clang を使います。
- **Windows** では Visual Studio 2026 の x64 Native Tools Command Prompt または x64 Developer PowerShell から `python app-dev/check.py ...` を使います。MSVC の `/Zs` で検査します。
- **複数の作例** はファイル名を並べて指定できます。Markdown の `cpp` / `c++` コードブロックのうち `void Main()` を持つものを個別に検査し、エラーは元のファイルの行番号で報告します。並列数の上限は `-j 2` などで指定できます。

ファイル名の代わりに次のオプションを単独または組み合わせて指定できます。

| 一括検査 | 対象 |
|---|---|
| `--all-samples` | [ゲーム・アプリの作例](samples/README.md)の `samples/*/Main.cpp` |
| `--all-guides` | `guides/` 以下の Markdown 内の `void Main()` を持つプログラム。説明だけの文書やコード断片は除く |
| `--all-manual` | [手動テスト](../Test/Manual/)の全プログラム。各文書と各 C++ コードブロックに実行可能なプログラムが必要 |

どちらの OS でも、先頭が `# include <Siv3D.hpp>` の作例は初回にプリコンパイル済みヘッダ（PCH）を生成し、以後の検査で再利用します。
マクロ定義や別のヘッダが先にある場合は通常の構文検査になります。
`-v` で各作例の検査時間と PCH の状態・保存先を確認できます。
`--cache-dir PATH` でキャッシュの親フォルダを指定でき、`--no-pch` で生成と再利用を無効にできます。

終了コードは成功が `0`、コンパイラによる検査失敗が `1`、入力や環境の不備が `2` です。
リンク・起動は行いません。素材の読み込み、操作や描画結果はアプリで確認します。
キャッシュの扱いと作例の記法は[開発ガイド](../docs/development/README.md#checking-application-samples)にあります。

## 単独作例をビルドして実行

[run.py](run.py) は単独の C++ ファイルか、Markdown の作例を 1 本選び、標準素材付きで起動します。
Python 3.9 以降、[Boost のヘッダ](../README.md#set-up-boost)、アプリのウィンドウを開ける環境が必要です。
プラットフォームの `Main.cpp` は変更しません。通常のアプリとして動くので、信頼できるコードだけを実行してください。

- **Windows x64** では Visual Studio 2026 の x64 Native Tools Command Prompt または x64 Developer PowerShell で `python` を使います。C++ ビルドツールと Windows SDK が必要です。
- **macOS（Apple Silicon）** では Xcode と Metal Toolchain が必要です。以下の `python` を `python3` に読み替えてください。

```sh
python app-dev/run.py path/to/Main.cpp
python app-dev/run.py Test/Manual/ParticleSystem2D.md --program 2 --build-only
python app-dev/run.py path/to/Main.cpp --reuse-engine --timeout 15 -- "青い 星"
```

- 作例が複数あるときは掲載順に `--program 1`、`--program 2` で選びます。省略すると候補と開始行を表示して終了します。`--build-only` ならリンクまで確認でき、起動しません。
- 初回はエンジンをビルドし、以後は差分を確認します。アプリだけを修正している間は `--reuse-engine` でこの確認を省けます。エンジン本体や公開ヘッダ、開発環境を変更したら一度このオプションを外してください。
- 既定ではアプリが終了するまで待ちます。`--timeout 15` を付けると、起動から 15 秒経っても動作中のアプリを終了し、終了コード `124` を返します。`--` 以降はアプリへの引数です。
- `Output` に表示されるフォルダに Windows では `Siv3D-Sample.exe` と `engine/`、macOS では `Siv3D-Sample.app` が残ります。両方に `example/`、`build.log`、起動時の `run.log` があります。既定では毎回新しい一時フォルダを使います。`--output PATH` でプラットフォームの `App/` 外に新規または空のフォルダを指定できます。

アプリの作業ディレクトリもこの出力先です。独自素材は自動でコピーされません。必要なら絶対パスで指定します。
キャッシュの場所と検証方法は[開発ガイド](../docs/development/README.md#running-application-samples)にあります。

### 指定したコマを撮影して終了する

作例のソースを変えずに、[Twin Pulsars](../Test/Manual/ParticleSystem2D.md#twin-pulsars) の開始時、1 秒後の衝突、その直後を PNG で確認できます。

```sh
python app-dev/run.py Test/Manual/ParticleSystem2D.md --program 2 --fixed-fps 60 --capture 0,60,76
```

この例では 77 コマを順に実行し、3 枚だけ保存して終了します。`Output` の下の `siv8-capture/` に
`frame-000000.png`、`frame-000060.png`、`frame-000076.png` と `result.json` が残ります。
結果には完了数と、各画像の番号、アプリ時刻・シーン時刻（秒）、解像度、ファイル名を記録します。

| 指定 | 動作 |
|---|---|
| `--capture 0,60,76` | 最初の描画が 0 番です。重複を除いて昇順で撮影し、既定では撮影・録画の両方が終わったところで終了します。 |
| `--frames 120` | 撮影の有無を問わず 120 コマで終了します。この場合、指定できる撮影番号は 0〜119 です。 |
| `--fixed-fps 60` | 最初は 0 秒、以後はアプリの時刻を 1/60 秒ずつ進めます。ポーズやスローはシーンの時刻に効きます。実際の描画速度や VSync は変えません。 |

- コマ数と Hz は正の整数です。`--fixed-fps` は `--frames`、`--capture`、`--record` のいずれかと併用します。省略時は録画なら 60 Hz、それ以外はアプリの時間設定に従います。実時間での制限には `--timeout` を併用できます。
- `--` 以降の `--capture` などはアプリ自身の引数です。実行ツールへの撮影指定は `--` より前に置きます。
- 指定の刻みをアプリが解除・変更した場合や `Scene::GetMaxDeltaTime()` の上限に収まらない場合は、そのコマを始める前に停止します。同じ周期の再指定は可能です。
- 早期終了や保存失敗で結果が揃わなければ、ツールは終了コード `1` を返します。保存済みの画像と標準出力・標準エラーの `run.log` を確認してください。Windows のエンジンログはデバッガの出力に送られます。アプリの非ゼロ終了コード、タイムアウト、中断は優先されます。

ゲーム中のイベントを条件に撮影する場合は、[アプリから画面取得と終了を予約する方法](guides/time.md#描画速度に左右されずに収録する)を使います。

### 乱数シードを固定する

サイコロの出目やカードの配り方を再現したいときは、同じ `--seed` を指定して起動します。

```sh
python app-dev/run.py path/to/Main.cpp --seed 42 --frames 120
python app-dev/run.py path/to/Main.cpp --seed 42 --fixed-fps 60 --input input.json --capture 0,60,120
```

- シードは 0〜18446744073709551615 の符号なし 10 進整数です。`--frames`、`--capture`、`--record` のいずれかと併用します。指定した値は `siv8-capture/result.json` の `seed` に残ります。
- `Main()` を実行するスレッドの `GetDefaultRNG()` を、`Main()` に入る前に 1 回だけ初期化します。同じ環境で `Random()` などを同じ順に呼べば、同じ乱数列を得られます。アプリが `Reseed()` を呼ぶと、以降はその設定が有効です。
- 起動前の静的初期化、別スレッドの乱数、独自の乱数生成器、実時間、セーブデータは対象外です。2 番目の例では、時刻の進み方と[キーやマウスの操作](#キーとマウスの操作を再生する)も揃えています。

### キーとマウスの操作を再生する

[Trail の作例](../Test/Manual/Trail.md)で、星を止めたまま左ドラッグで山形の線を描きます。次の内容を UTF-8 の `input.json` に保存します。

```json
[
  { "frame": 0, "keys": ["Space"], "cursor": [350, 380], "buttons": ["Left"] },
  { "frame": 1, "cursor": [500, 180] },
  { "frame": 2, "cursor": [650, 380] },
  { "frame": 3, "buttons": [], "keys": [] }
]
```

```sh
python app-dev/run.py Test/Manual/Trail.md --fixed-fps 60 --input input.json --capture 0,2,3
```

- `frame` は撮影と同じ 0 始まりで、変更のあるコマだけを昇順に書きます。1 コマ分の変更は 1 項目にまとめます。`--frames`、`--capture`、`--record` のいずれかで最後の入力を含む長さを指定します。`--fixed-fps` は録画時のみ省略できます。
- `keys` は [Key 定数](../Siv3D/include/Siv3D/Keyboard.hpp)から先頭の `Key` を除いた名前、`buttons` は `Left`、`Right`、`Middle` です。各リストにはその時点で押しているものをすべて書きます。省略すれば保持し、`[]` で離します。押下時間はコマ数と FPS で決まります。
- `cursor` はカメラやローカル変換を適用する前のシーン座標 `[x, y]` です。初期位置は `[0, 0]`、最初の移動量はゼロです。次の指定まで補間せずに位置を保ちます。`"wheel": -2` はそのコマだけ `Mouse::Wheel()` に反映されます。座標とホイールは −32767〜32767 の小数も指定できます。

再生中、キー・ボタン・カーソル・ホイールの通常の照会には指定した入力だけを使います。OS のポインターは動かさず、`Cursor::SetPos()` と `Cursor::ClipToWindow()` は無効で、`Cursor::GetBuffer()` は空です。
文字入力や IME、OS のダイアログ、ウィンドウのフォーカスや閉じる操作は実環境に従います。フォーカスが外れた場合、完了時に最初の該当コマを表示します。Esc などによる終了条件はアプリの設定どおりです。

### 動画または連番 PNG を収録する

`--record 15s` で 15 秒分のデモを 60 fps の無音 MP4（H.264）に収録できます。
Windows x64、macOS ともに既定は `--format mp4` で、出力先は `siv8-capture/recording.mp4` です。
アプリのソースには収録処理を書かず、通常どおり `while (System::Update())` で描画します。

```sh
python app-dev/run.py path/to/Main.cpp --record 15s
python app-dev/run.py Test/Manual/ParticleSystem2D.md --program 2 --fixed-fps 60 --record 17f --start-frame 60 --capture 60,76
python app-dev/run.py Test/Manual/ParticleSystem2D.md --program 2 --fixed-fps 60 --record 17f --start-frame 60 --capture 60,76 --format png
```

- 2 番目の例は 0〜59 番を実行した後、60〜76 番の 17 コマを収録します。動画の先頭は再生時刻 0 秒です。60・76 番の PNG も保存します。
- `--format png` では指定区間の全コマをアプリ側の番号で保存します。3 番目の例は `frame-000060.png` から `frame-000076.png` までです。`--capture` と重複する画像は 1 回だけ保存します。
- 秒数は `1.5s` のように小数も指定でき、端数は 1 コマ単位で切り上げます。正確なコマ数には `900f` のように整数と `f` を使います。`--frames` を併用する場合は、準備と撮影・録画の全区間を含む総コマ数を指定します。
- 録画には収録開始時の [Scene::RenderResolution()](../Siv3D/include/Siv3D/Scene.hpp) を使います。区間内で解像度を変えると停止します。MP4 では幅と高さを偶数にしてください。アルファを残すには PNG を使います。
- Windows の MP4 出力には Media Foundation の H.264 エンコーダーが必要です。利用できない場合は `run.log` に診断を残して失敗します。連番 PNG に切り替えるには `--format png` を指定します。
- 収録が実時間より遅くても、各コマを順番に書き出します。ポーズ中も動画の時刻は進みます。入力を揃えるには `--input`、乱数を揃えるには [`--seed`](#乱数シードを固定する) を併用します。
  `--timeout` は書き出しと検証を含む実時間に対する制限です。動画の長さより十分に長く設定してください。

完了後は `siv8-capture/result.json` の `record` で開始番号・コマ数・fps・解像度を確認できます。
[処理時間と失敗時の扱い](../docs/time/frame-capture.md#連続収録)も参照してください。

## 目的から選ぶ

| やりたいこと | 最初に見るところ | 動かして確かめる |
|---|---|---|
| 起動時にウィンドウを画面内に収める | [`Window::ResizeToFit(size)`](../Siv3D/include/Siv3D/Window.hpp) は外枠も含めて作業領域に収まるように、必要なときだけ縮小して中央に配置する | ゲームの解像度を保つには [`Scene::Configure(SceneConfig::Fixed(size))`](../Siv3D/include/Siv3D/SceneConfig.hpp) を先に呼ぶ |
| ウィンドウのクライアントサイズを指定する | [`Window::Resize(size)` は DPI 倍率を除いた仮想サイズ、`Window::ResizePixels(size)` は実ピクセル数](../Siv3D/include/Siv3D/Window.hpp)で指定する | [画面倍率の異なる環境で比較する作例](../Test/Manual/SceneHighResolution.md)で 7 と 9 を押し、`virtualSize` と `frameBufferSize` を見比べる |
| 同じ操作を繰り返して結果を撮影する | [キーとマウスの操作を再生する](#キーとマウスの操作を再生する) | [Trail](../Test/Manual/Trail.md) でドラッグを再現する・[SORA AIR](samples/SoraAir/Main.cpp) をクリアまで再生する |
| 設定やセーブデータを読み書きする | [JSON の読み取りと編集](guides/json.md)・[ファイルを保存するとき](#ファイルを保存するとき) | [省略可能なキーと配列](guides/json.md#配列から必要な値を取り出す)・[座標の保存と読み込み](guides/json.md#座標の配列を保存して読み込む) |
| HTTP で JSON を送受信する、ファイルをダウンロードする | [SimpleHTTP と v0.6 からの移行](guides/http.md) | [フレームを止めずに JSON を読む](guides/http.md#フレームを止めずに-json-を読む) |
| WebSocket で対戦部屋と通信する | [WebSocket クライアント](guides/websocket.md) | [フレームごとにメッセージを受け取る](guides/websocket.md#フレームごとにメッセージを受け取る) |
| 日本地図や世界地図を描く | [GeoJSON の読み込みと変換](guides/json.md#geojson-の地図を描く) | [地図の切り替え・ズーム・選択](../Test/Manual/GeoJSON.md) |
| ステージを検証して問題の箇所を直す | [JSON Schema](guides/json.md#json-schema-でステージを検証する) | [JSON Pointer による編集](guides/json.md#json-pointer-で位置を指定する) |
| XML の要素や属性から値を取り出す | [XML の読み取りと再読み込み](guides/xml.md) | [同名の要素を順番に読む](guides/xml.md#同名の要素を順番に読む)・[設定を再読み込みする](guides/xml.md#設定を再読み込みする) |
| ボールを弾く、接触に反応する | [Physics2D の物体・衝突・検索](guides/physics2d.md) | [移動床と振り子](../Test/Manual/Physics2D.md) |
| 入力を画面に早く反映する、表示間隔の安定を優先する | [EngineOption::FramePacing](../Siv3D/include/Siv3D/EngineOption.hpp) | [カーソルに追従する円で比べる](guides/time.md#入力の反応と表示間隔) |
| 描画と独立した固定刻みで更新し、滑らかに描く | [FixedStepClock と補間](guides/time.md#固定刻みで更新する) | [船を減速して補間を確認する](../Test/Manual/CoastalRoute.md) |
| カメラを追従させる、向きを最短方向に回す | [一定速と減衰の使い分け](guides/time.md#入力で目標が変わるとき)・[角度差と旋回](guides/paths.md#向きを合わせる) | [旋回速度を制限した船](../Test/Manual/CoastalRoute.md) |
| 曲線に沿って移動する、コース上の進行距離を調べる | [距離から位置と接線を求める](guides/paths.md)・[点を経路に射影する](guides/paths.md#点から経路上の進行距離を求める) | [経路の編集と等速移動](../Test/Manual/Spline2D.md) |
| 直線とベジェ曲線でアイコンを描く、輪郭の一部を動かす | [閉じた輪郭を塗りつぶす](guides/paths.md#閉じた輪郭を塗りつぶす) | [風にしなる葉と切り込みのあるチケット](../Test/Manual/Spline2DBuilder.md) |
| 輪郭から多角形を作る、波打ち際やリボンを描く | [輪郭が消えるとき](guides/paths.md#輪郭が消えるとき)・[帯の両縁を動かす](guides/paths.md#帯の両縁を動かす) | [帯の分割と模様の比較](../Test/Manual/Mesh2DBand.md)・[海岸線と断面の表示](../Test/Manual/CoastalRoute.md) |
| 筆圧を反映する、線を先細りにする | [中心線に沿って幅を変える](guides/paths.md#中心線に沿って幅を変える) | [折れ線とベジェ曲線の描き分け](../Test/Manual/VariableStroke.md) |
| 処理時間を測る、タイムアウトを設ける、ポーズ中もメニューを動かす | [Stopwatch と Timer の選び方](guides/time.md#時計の選び方) | [ソートの所要時間](guides/time.md#処理時間を測る)・[ヒットストップ](guides/time.md#ヒットストップを自動で解除する) |
| 演出の時刻を合わせる、操作で途中反転する | [時間とアニメーション](guides/time.md) | [キーフレーム](../Test/Manual/KeyframeTrack.md)・[ドアとホバー](../Test/Manual/TransitionAndSmooth.md) |
| WAV・AIFF・FLAC・Ogg Vorbis・Ogg Opus・AAC-LC（ADTS・M4A）の読み書き、AIFF-C の非圧縮 PCM と MP3 の読み込み、Windows での MP3 保存 | [Wave](../Siv3D/include/Siv3D/Wave.hpp)・[音声情報の取得](../Siv3D/include/Siv3D/AudioDecoder.hpp)・[M4A と ADTS の選択](#開発版で迷いやすい点) | [編集した音を WAV で保存](../Test/Manual/Wave.md#run) |
| 効果音を重ねて鳴らす、BGM をループ再生する | [SoundEffect](../Siv3D/include/Siv3D/SoundEffect.hpp)・[AudioTrack](../Siv3D/include/Siv3D/AudioTrack.hpp) | [BGM を一時停止して効果音を鳴らす](guides/audio.md) |
| MIDI の作成・保存、サウンドフォントでの演奏、ピアノロール表示 | [MIDISequence](../Siv3D/include/Siv3D/MIDISequence.hpp)・[MIDISequenceBuilder](../Siv3D/include/Siv3D/MIDISequenceBuilder.hpp)・[SoundFont](../Siv3D/include/Siv3D/SoundFont.hpp) | [MIDI の演奏と表示](guides/audio.md#midi-の演奏と表示)・[Cadence](samples/MIDIPlayer/Main.cpp) |
| 素材に記録された区間を繰り返す、同期した曲を切り替える | [ループ情報の取得](guides/audio.md#素材のループ情報を使う)・[AudioTrackGroup](../Siv3D/include/Siv3D/AudioTrackGroup.hpp) | [ECHO DIVE](samples/EchoDive/Main.cpp) |
| 全体または用途別に音量を調整する | [AudioMixer](../Siv3D/include/Siv3D/AudioMixer.hpp) | [BGM と効果音の音量を分ける](guides/audio.md#bgm-と効果音の音量を分ける) |
| 音の合成・編集、波形や音量の表示 | [Wave](../Siv3D/include/Siv3D/Wave.hpp)・[WaveProcessing](../Siv3D/include/Siv3D/WaveProcessing.hpp) | [ステレオの波形と音量メーター](../Test/Manual/Wave.md) |
| 背景や図形に模様を付ける | [Pattern の作例](../Test/Manual/PatternCollection.md) | [模様の座標変換](../Test/Manual/PatternTransforms.md) |
| 穴のある図形をグラデーションで塗る、図形ごとに軸や中心を変える | [配色と模様の位置を決める](guides/paths.md#配色と模様の位置を決める) | [葉と入場券の配色](../Test/Manual/GradientMapping.md) |
| 変形に模様を追従させる、文字とブラシで UV を共有する | [変形するメッシュの塗り方](guides/paths.md#変形するメッシュの塗り方) | [風にしなる葉と動く光](../Test/Manual/GradientMapping.md) |
| 文字や穴を含む図柄を変形する | [文字や飾りをまとめて曲げる](guides/paths.md#文字や飾りをまとめて曲げる) | [半券を固定した入場券](../Test/Manual/GradientMapping.md)・[風になびく旗](../Test/Manual/Layer2D.md) |
| 回転した四角形の角に市松模様のマス目を合わせる | [Pattern::Checker](../Siv3D/include/Siv3D/Pattern/Checker.hpp) の `angle` を四角形の回転角にそろえ、`offset = quad.p0.rotated(-angle) / scale` で角の位置を模様の軸とマス単位に変換する | [図形の移動と描画変換の違い](../Test/Manual/PatternTransforms.md) |
| 円・長方形・角丸長方形・線分に影を付ける | [`drawShadow()` の共通仕様](../Siv3D/include/Siv3D/RectF.hpp)・[線端の選び方](guides/shadow-and-glow.md#線分の影) | [影だけの描画と本体を重ねた結果](../Test/Manual/Renderer2DShadow.md) |
| 円・長方形・角丸長方形・線分を光らせる | [`drawGlow()` の共通仕様](../Siv3D/include/Siv3D/RectF.hpp)・[光の強さと広がり](guides/shadow-and-glow.md#図形の光彩)・[重なりと描画順](guides/shadow-and-glow.md#重なりと描画順) | [弾・レーザー・ボタンの光彩](../Test/Manual/Renderer2DShadow.md) |
| 図形・文字・テクスチャにまとめて影や光彩を付ける | [ShadowLayer2D と GlowLayer2D の使い分け](guides/shadow-and-glow.md)・[品質の選び方](guides/shadow-and-glow.md#品質の選び方) | [同じアイコンに影と光彩を付ける](guides/shadow-and-glow.md#同じアイコンに影と光彩を付ける) |
| 重なった図形や文字をまとめてフェードする | [Layer2D](../Siv3D/include/Siv3D/Layer2D.hpp) に `layer.render(paint);` で記録し、`layer.draw(pos, ColorF{ 1.0, opacity });` で合成する。図柄が変わったときだけ記録し直す | [個別に透過した円と、全体を透過した円を比べる](../Test/Manual/Layer2D.md) |
| 光る軌跡を描く | [Trail と TrailMotion](../Test/Manual/Trail.md) | [炎・稲妻・魔法陣・ローディング](../Test/Manual/TrailEffects.md) |
| 描画結果の一部をぼかす、同じ画像内でスクロールする | [RenderTextureOps の領域指定と Workspace](../Siv3D/include/Siv3D/RenderTextureOps.hpp) | [ぼかしの比較と CopyWithin で流す履歴](../Test/Manual/RenderTextureOps.md) |
| 透明な RenderTexture に図形のアルファも残す | [BlendState](../Siv3D/include/Siv3D/BlendState.hpp) の `Default2D` は描画先のアルファを保つ。描画中は `ScopedRenderStates2D blend{ BlendState::Default2D.sourceAlpha(BlendFactor::One).destinationAlpha(BlendFactor::OneMinusSourceAlpha) };` を使う | [煙を透明な描画先に記録する](../Test/Manual/ParticleSystem2D.md#particle-studies) |
| 独自シェーダーに描画ごとの値を渡す | [HLSL と MSL の対応例](../Test/Manual/ScopedCustomShader2D.md#shader-files)・[定数の共有と転送量の削減](../Test/Manual/ScopedCustomShader2D.md#sharing-constants-across-draws) | [頂点の移動と着色、頂点 ID からの三角形描画](../Test/Manual/ScopedCustomShader2D.md#complete-code) |
| 独自シェーダーで複数のテクスチャを使う | [ScopedPSTexture2D・ScopedVSTexture2D](../Siv3D/include/Siv3D/ScopedTexture2D.hpp) | [写真にマスクを適用する](../Test/Manual/ScopedCustomShader2D.md#using-a-second-texture) |
| 画像や連番素材をコードで作る | [画像の生成と加工](../docs/image/README.md#画像の生成と加工)・[色付けと合成](../Siv3D/include/Siv3D/ImageMask.hpp) | [星・煙・衝撃波・炎のスプライトシート](../Test/Manual/ImageProcessing.md) |
| Image に図形を描いてテクスチャに使う、PNG に保存する | [ImagePaintTarget](../Siv3D/include/Siv3D/ImagePaintTarget.hpp)・[アルファと色空間](../docs/image/README.md#アルファと色空間) | [paint と overwrite の比較](../Test/Manual/ImageWriting.md)・[矢印のテクスチャで軌跡を描く](../Test/Manual/Trail.md) |
| 素材の色数を減らす、複数のコマで配色を揃える | [減色と共通パレット](../docs/image/README.md#減色と共通パレット)・[PaletteMapper](../Siv3D/include/Siv3D/PaletteMapper.hpp) | [色数とディザを指定して GIF に保存](../docs/image/README.md#gif-静止画の読み込みと保存) |
| GIF・APNG・WebP を作る、別の形式に変換する | [アニメーション画像の保存と変換](guides/time.md#アニメーション画像の保存と変換) | [シートから GIF を作る](../docs/image/README.md#アニメーション-gif-の出力)・[GIF を APNG に変換する](../docs/image/README.md#apng-の出力) |
| ノイズで高さマップや流れを作る | [PerlinNoise](../Siv3D/include/Siv3D/PerlinNoise.hpp)・[格子の一括生成と座標変形](../docs/image/README.md#座標・境界と再利用) | [勾配で地形・流れ・水面を描く](../Test/Manual/PerlinNoise.md)・[煙と発光の濃度を共有する](../Test/Manual/ImageProcessing.md) |
| 等寸のコマを繰り返し、または寿命に沿って再生する | [スプライトシートの連番再生](guides/time.md#スプライトシートの連番再生)・[縮小と余白](../docs/image/README.md#スプライトシートの縮小と余白) | [12 コマの炎と小サイズの比較](../Test/Manual/ImageProcessing.md) |
| 粒子・アイテム・UI の絵柄を作る | [光点・光跡・星の質感・風・煙・炎](guides/procedural-image.md)・[複数の連番を生成](guides/procedural-image.md#複数の連番をまとめて作る) | [素材と粒子の比較ギャラリー](../Test/Manual/ProceduralImage.md) |
| 粒子ごとに絵柄を変える・連番を再生する | [タグ・年齢・寿命で選ぶ](guides/procedural-image.md#粒子ごとに絵柄を選ぶ) | [パーティクルの作例集](../Test/Manual/ParticleSystem2D.md#particle-studies)・[塗りと輪郭の星](../Test/Manual/ParticleSystem2D.md#twin-pulsars) |
| 風や引力で粒子の軌道を変える | [流れ場と粒子の速度](guides/procedural-image.md#流れ場と粒子の速度) | [水流・霧・火の粉・引力](../Test/Manual/ParticleSystem2D.md#particle-flow-fields) |
| ゲームにパーティクル演出を加える | [ドット絵の爆発・墨の斬撃・水しぶき・ダメージ表示](guides/procedural-image.md#作例をゲームに組み込む) | [花火・焚き火・花吹雪・クラゲ](guides/procedural-image.md#時間に合わせて動かす) |
| ダメージ・スコア・タイマー・英字タイトルの書体を選ぶ | [ゲームの英数字と書体見本](guides/game-fonts.md) | [書体を主役にした作例](guides/game-fonts.md#書体を主役にした作例)・[コンボとステージ番号](../Test/Manual/PatternCollection.md)・[残り HP](../Test/Manual/TransitionAndSmooth.md) |
| 世界観に合う日本語の題字・台詞・縦書き・技名を選ぶ | [ゲームの日本語書体を選ぶ](guides/japanese-game-fonts.md) | [書体を主役にした作例](guides/japanese-game-fonts.md#書体を主役にした作例)・[対応漢字と縦書きの比較](guides/japanese-game-fonts/coverage.md) |
| 英大文字や数字を見た目の中央に置く | [大文字の高さとベースライン](guides/game-fonts.md#大文字の高さで中央に置く) | [中央線を重ねる](../Test/Manual/CoastalRoute.md) |
| ゲーム UI の短いコードを探す | [ゲーム UI の作例メモ](guides/game-ui.md) | [見出しの番号を指定して実行](#単独作例をビルドして実行) |
| 会話文の途中で太字・サイズ・色を変え、キー画像を挿入する | [RichText](../Siv3D/include/Siv3D/RichText.hpp)・[DrawableRichText](../Siv3D/include/Siv3D/DrawableRichText.hpp)・[TextLine](../Siv3D/include/Siv3D/TextLine.hpp) | [1 行の会話文と合字の色分け](../Test/Manual/TextLine.md)・[相対サイズと px](../docs/renderer2d/text-line.md#区間のサイズを本文に合わせる)・[本文色と区間色](../docs/renderer2d/text-line.md#本文色と区間色) |
| 価格や強調語に背景色・下線・取り消し線を付ける | [TextSpanStyle と TextDecoration](../Siv3D/include/Siv3D/RichText.hpp)・[文字色の継承と描画範囲](../docs/renderer2d/text-line.md#背景色下線取り消し線) | [文具店のチラシで縦書きと文字送りを確認](../Test/Manual/RichTextDecoration.md) |
| 文章全体に輪郭を付け、一部の語だけ影に切り替える | [RichText 全体の TextStyle](../docs/renderer2d/text-line.md#richtext-全体の-textstyle)・[区間での継承・上書き・解除](../docs/renderer2d/text-line.md#区間別の-textstyle) | [文具店のチラシで全体と区間の効果を切り替え](../Test/Manual/RichTextDecoration.md) |
| 手紙を右上から縦書きにして、左の列へ折り返す | [矩形での計測・描画と書式付きの段落](../docs/renderer2d/text-line.md#縦書きの段落) | [Bitmap と MSDF で位置指定・改列・省略を比較](../Test/Manual/TextLayout.md) |
| 会話文を枠に合わせて折り返す、3 行まで表示して省略する | [`font(text).draw(area)`](../docs/renderer2d/text-line.md#ラベルの配置と再利用)・[配置を再利用する TextLayout](../Siv3D/include/Siv3D/TextLayout.hpp)・[禁則と文節の優先](../docs/renderer2d/text-line.md#禁則と省略の境界) | [可変幅の会話文で禁則と文節優先を比較](../Test/Manual/RichTextLayout.md) |
| ドラッグ選択とコピー、台詞の文字送り、文中のリンクを実装する | [`layout(origin)` で描画と入力の座標をそろえる](../docs/renderer2d/text-line.md#位置照会と文字送り)・[リンクと省略記号の判定](../docs/renderer2d/text-line.md#本文中の語にリンクを付ける) | [選択範囲を保った幅変更と文字送り](../Test/Manual/TextSelection.md) |
| GUI を使わず日本語のチャットを入力する | [TextInput](../Siv3D/include/Siv3D/TextInput.hpp) で入力区間を開始・停止し、確定した本文と変換中の文字列を分けて描く | [ゲーム操作との切り替え、確定と送信、変換候補の位置](../Test/Manual/TextInput.md) |
| アイコンを差し替える、太字の書体を選ぶ | [TextIcon](../Siv3D/include/Siv3D/TextIcon.hpp)・[アイコンと書体の選び方](../docs/renderer2d/text-icons.md) | [操作キーの切り替えと太字の比較](../Test/Manual/TextIcon.md) |
| 文字に輪郭や発光を付ける | [TextStyle](../Siv3D/include/Siv3D/TextStyle.hpp) | [フォントの基本サイズと描画サイズを変えて比較](../Test/Manual/TextStyle.md) |
| 文字に厚みを付けて立体にする | [字形と文字列の押し出し](guides/mesh3d.md#extruded-text)・[MeshGlyph](../Siv3D/include/Siv3D/MeshGlyph.hpp) | [5 形式の比較と回転表示](../Test/Manual/Glyph.md) |
| 描画結果を画像に残す | [ScreenCapture](../Siv3D/include/Siv3D/ScreenCapture.hpp)・[PNG の圧縮設定](../Siv3D/include/Siv3D/ImageFormat/PNGEncoder.hpp) | [保存先と権限の確認](../Test/Manual/ScreenCapture.md) |
| 立体を組み立てて OBJ を出力する | [Mesh3D のモデリング](guides/mesh3d.md)・[組み立てと出力](guides/mesh3d-assembly.md) | [組み立て例](../Test/Manual/Mesh3DAssemblyExamples.md)・[出力した OBJ の確認](../docs/mesh3d/preview.md) |
| 高さマップから地形を作り、境界の陰影をつなげる | [16 ビット TIFF の読み書き](../docs/image/README.md#tiff-画像の読み込みと保存)・[HeightField の高さと勾配](guides/mesh3d.md#height-fields) | [隣り合う地形の法線と陰影を比較する](../Test/Manual/Mesh3DHeightField.md) |

テキストを 1 行ずつ処理するには [TextFileReader::readLine(line)](../Siv3D/include/Siv3D/TextFileReader.hpp) に同じ `String` を繰り返し渡します。
残りの全行を配列で取得するには `readLines()` を使います。

図形に影を付けるときは、標準の 2D ブレンドで `card.drawShadow({ 0, 4 }, 24).draw(Palette::White);` のように影、本体の順で描きます。
本体が半透明のときや、影を大きくずらすときは、影の中央が欠けないように既定の `fill = true` を使います。

## ファイルを保存するとき

保存処理では戻り値で成功を確認します。通常は同名のファイルを上書きします。
静止画は保存先に直接書き込むため、失敗するとファイルが空になったり、途中までの内容が残ったりすることがあります。
前のデータも残したいときは、別の名前で保存します。

`Image{ path }` で読み込んだ画像や透明な黒に `paint()` で描いた画像は、そのまま `image.save(U"output/map.png")` で保存できます。
`PremultiplyAlpha::No` で読み込んだ画像は `image.save(U"output/map.png", IsAlphaPremultiplied::No)` とします。
[アルファ表現と形式別の扱い](../docs/image/README.md#静止画の読み書きと移行)も参照してください。

失敗時に既存のファイルを保持する保証がある場合は、API の説明に明記しています。
例えば [AnimatedGIFWriter](../Siv3D/include/Siv3D/AnimatedGIFWriter.hpp) は、最後の `close()` が成功したときだけ既存の GIF を置き換えます。

## 作例を試す

[ゲーム・アプリの作例一覧](samples/README.md)には、作品ごとに参考になる実装と操作例を掲載しています。
航空路線ゲーム [SORA AIR](samples/SoraAir/Main.cpp) では、冒頭のコマンドで [クリアまでの操作](samples/SoraAir/replay.json) を再生できます。

[手動テスト](../Test/Manual/)では、実行手順と期待する結果を先に確認します。
各プログラムは別々のアプリの `Main.cpp` として扱います。複数のプログラムがある場合は
目的の一つを選び、必要な素材や保存先も確認してください。
このリポジトリのプラットフォーム別 `Main.cpp` はエンジンのテストにも使います。

## 開発版で迷いやすい点

- 矩形に全文が収まるかは、描画前なら `if (label.fits(rect))` で調べられます。計測結果は [`measured.fits`](../Siv3D/include/Siv3D/TextLayoutResult.hpp)、描画結果は [`drawn.fits()`](../Siv3D/include/Siv3D/TextDrawResult.hpp) を使います。横書きで 1 行分の高さ、[縦書き](../docs/renderer2d/text-line.md#縦書きの段落)で 1 列分の幅が足りず何も表示されなくても、`drawn.succeeded()` は true になり得ます。[旧 API からの移行](../docs/renderer2d/text-layout.md#テキスト描画-api-の移行)も参照してください。
- v0.6 の `Stopwatch` と `Timer` を使ったコードは、そのままコンパイルできても siv8 ではシーン時間で動きます。同一フレーム内の計測には `RealtimeStopwatch` を使います。[時計の移行時の注意](../docs/time/clocks.md#移行時の注意)も確認してください。
- [ScreenCapture](../Siv3D/include/Siv3D/ScreenCapture.hpp) の取得要求は次の `System::Update()` で結果を受け取ります。最終コマを回収してから終了します。
- AAC-LC を M4A に保存するには `wave.save(U"sound.m4a")` または `wave.saveM4A(U"sound.m4a")` を使います。`Wave::saveAAC()` を使うか `AudioFormat::AAC` を明示すると、拡張子にかかわらず ADTS が書き出されます。
- 曲の終了を判定するには [`AudioTrack` の再生状態](guides/audio.md#再生の準備と状態の確認)を確認します。`isPlaying()` は一時停止中も `false` になります。
- 公開の `VideoWriter` は未実装です。音付きの動画にする場合は、[実行ツールで収録した動画](#動画または連番-png-を収録する)と [Wave::saveWAV()](../Siv3D/include/Siv3D/Wave.hpp) で保存する音声を同じ時刻基準で作り、外部ツールで合成できます。
- [Mesh3D](../Siv3D/include/Siv3D/Mesh3D.hpp) の用途は CPU 上での形状生成・編集・出力です。画面への 3D 描画は未実装です。

エンジン自体の変更は[開発資料](../docs/README.md)から始めます。
