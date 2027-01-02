# 効果音と BGM の再生

同じ音を重ねて鳴らすには [SoundEffect](../../Siv3D/include/Siv3D/SoundEffect.hpp) を一度作り、イベントごとに `playOneShot()` を呼ぶ。
効果音やトラックはエンジンの初期化が済んだ `Main()` 以降で作る。
後からその 1 音だけ止めたり、音量・パン・速度・出力先を変えたりする場合は、戻り値の `SoundEffect::Voice` を保存する。
発音後に素材や `Voice` を破棄しても、その音は鳴り続ける。
出力機器の停止を検知してから復帰するまでの `playOneShot()` は無効なハンドルを返す。復帰時に古い操作音がまとめて鳴るのを防ぐため、その間の要求は持ち越さない。

曲やセリフの再生位置を管理するには [AudioTrack](../../Siv3D/include/Siv3D/AudioTrack.hpp) を使う。
`AudioTrack{ path }` は全体をメモリに読み込む。長い WAV・AIFF・FLAC・Ogg Vorbis・Ogg Opus・MP3 には、必要な部分を順に復号する `AudioTrack::Stream(path)` が使える。
`Stream()` は非対応形式や全長を確定できない入力で空のトラックを返す。AAC-LC や総フレーム数の記録がない FLAC には `AudioTrack{ path }` を使う。
MP3 は総フレーム数の記録がないと構築時にファイル全体を走査する。長い曲はロード画面で作成しておく。
Ogg Opus の再生位置やループ範囲をフレーム数で指定するときは、元の音声のサンプルレートにかかわらず 1 秒を 48,000 フレームとして数える。

トラックのコピーは同じ再生を操作する。通常は最後のコピーを破棄すると止まるので、シーンをまたいで曲を流すときはシーンの外でトラックを保持する。
シーンを抜けるときに `music.stop(2s)` が受理されれば、直後に最後のコピーを破棄してもフェードアウトは続く。

## 再生の準備と状態の確認

初めての操作音をすぐに鳴らしたいときは、ロード画面などで [`AudioMixer::PrepareOutput()`](../../Siv3D/include/Siv3D/AudioMixer.hpp) を呼び、出力機器を開く処理を先に済ませておく。
この呼び出しだけでは再生やフェードは始まらない。曲の先読みも済ませるには、ループを設定してから `music.prepare()` を呼ぶ。
長い Ogg Opus や MP3 を途中から再生するときは、以前に再生した位置でも、先読みの際に曲の先頭から復号し直すことがある。
同じ区間を繰り返す用途では、毎回シークする手間を省けるようにループを設定する。ループの始点を変えると、改めてその位置までの復号が必要になることがある。
切り替えの時刻が決まっている場合は早めに準備を始め、`music.isReady()` で確認する。

`music.play()` が `true` を返すと再生要求は受理済み。開始待ち、シーク待ち、先読みの補充待ちも `isPlaying()` に含まれる。
出力機器を開けずに `false` が返ったときは、機器の接続後にもう一度 `play()` を呼べる。復号エラーで読み取りが続けられない場合は音源を開き直す。
曲が自然に終わったら次へ進むには、`music.state()` が `AudioTrack::State::Ended` に変わったときに切り替える。
一時停止や手動停止、受理後の失敗（`Failed`）と区別できる。

曲に合わせて表示を動かすときは、原音上の位置には `position()`、ループをまたぐ経過時間には `elapsed()` を使う。
[固定 FPS での入力再生](../README.md#キーとマウスの操作を再生する)でも音声は実時間で進む。画面上の同じコマで曲の位置が毎回一致するとは限らない。
音声出力が途切れると、復帰まで曲の位置もフェードも進まない。シーンの切り替えを `isFading()` だけで待つと、機器が戻らない限り先に進めない。
画面側のタイマーで進行を決めるか、[EchoDive](../samples/EchoDive/Main.cpp) のように操作でフェードを打ち切れるようにする。

## 複数の音を同時に鳴らす

現在の既定値は、効果音とトラックで共有する **発音枠が 128**、トラック用の **先読み枠が 8**。
同じ効果音を 3 回重ねると発音枠を 3 つ使う。`AudioTrackGroup` では、聞こえない曲も含めて同期再生する曲の数だけ発音枠を使う。

| 音源 | 再生中の先読み枠 | 保持する音声 | 先読み用メモリ |
|---|---:|---|---:|
| `SoundEffect` | なし | 48 kHz に揃えた波形全体 | なし |
| 48 kHz の常駐 `AudioTrack` | なし | 原音の波形全体 | なし |
| 48 kHz 以外の常駐 `AudioTrack` | 1 | 原音の波形全体 | 約 256 KiB |
| `AudioTrack::Stream()` | 1 | 開いたファイルまたはメモリ上の音声ファイル | 約 256 KiB |

先読み用メモリはトラックを作るときに確保する。コピーは元のトラックと共有する。
先読み枠は `prepare()` や `play()` で使い始め、再生前の準備が済んだ曲はほかの曲に枠を譲ることがある。
枠が足りない場合は `prepare()` や `play()` が `false` を返す。効果音の発音枠が足りないときは `playOneShot()` が無効なハンドルを返す。

例えば 44.1 kHz の常駐トラックが 9 本あると、発音枠に余裕があっても全曲を同時に再生できない。
このうち 1 本を 48 kHz の常駐音源にすると、先読み枠は 8 つで足りる。
読み込み時に [`WaveProcessing::Resample(wave, Wave::DefaultSampleRate)`](../../Siv3D/include/Siv3D/WaveProcessing.hpp) で変換する場合は、
`setLoopFrames()` に渡すループ位置も変換後のフレーム数に合わせる。

## BGM を一時停止して効果音を鳴らす

手元の BGM と効果音の絶対パスをこの順に渡す。[単独作例の実行方法](../README.md#単独作例をビルドして実行)も参照。

```sh
python app-dev/run.py app-dev/guides/audio.md -- "/path/to/stage.ogg" "/path/to/hit.wav"
```

スペースキーを押すたびに効果音が重なる。P キーで BGM だけを一時停止・再開し、R キーで先頭から再生する。
最初に出力機器を開けなかった場合も画面を表示し、P キーで再試行できる。
曲が先頭に戻ると `position()` も戻り、`elapsed()` はループをまたいで増え続ける。

```cpp
# include <Siv3D.hpp>

void Main()
{
	const auto& args = System::GetCommandLineArgs();
	if (args.size() < 3)
	{
		return;
	}

	const auto music = AudioTrack::Stream(args[1]);
	const SoundEffect hit{ args[2] };
	if ((not music) || (not hit) || (not music.setLoop(true)))
	{
		return;
	}

	bool retry = not music.play();
	while (System::Update())
	{
		if (KeySpace.down())
		{
			hit.playOneShot(0.5);
		}

		if (KeyP.down())
		{
			if (music.isPlaying()) { music.pause(); }
			else { retry = not music.play(); }
		}

		if (KeyR.down())
		{
			retry = not music.restart();
		}

		ClearPrint();
		if (music.state() == AudioTrack::State::Failed) { Print << U"BGM playback failed"; }
		else if (retry) { Print << U"Press P to retry BGM"; }
		Print << U"Position  " << music.position().count() << U" s";
		Print << U"Elapsed   " << music.elapsed().count() << U" s";
	}
}
```

イントロの後だけ繰り返すには、`setLoop(true)` を `setLoop(8s, 40s)` などに置き換える。
この例では先頭から 40 秒まで再生し、8 秒の位置に戻る。曲の長さは 40 秒以上必要になる。
素材の編集時にループ位置が決まっている場合は、`setLoopFrames(begin, end)` に原音のフレーム番号を渡す。
終端のフレームは区間に含まれない。ループ設定は `prepare()` や `play()` の前に済ませる。
`setLoop(8s, 40s, 2)` なら、8～40 秒の区間を初回と追加の 2 回、計 3 回再生してから、40 秒以降のアウトロへ進む。
戦闘終了などに合わせて無限ループを抜けるには `exitLoop()` を使う。先読みで確定した折り返しは再生されるので、回数を決める用途では開始前に指定する。

会話中も BGM を進める場合は、開始時に `const double volume = music.getVolume();` で音量を保存し、
`music.setVolume(volume * 0.2, 500ms)` で小さくする。終了時に `music.setVolume(volume, 500ms)` で元に戻す。
メニューで曲を止める場合は、開いたときに `music.pause(300ms)`、閉じたときに `music.play(300ms)` を呼ぶ。
フェードアウト中はまだ一時停止していないので、開閉の判定にはメニュー自身の状態を使う。

## 素材のループ情報を使う

WAV の `smpl` や、Ogg Vorbis・Ogg Opus・FLAC のループタグから区間を読み取るには、
[`AudioDecoder::GetLoopInfo()`](../../Siv3D/include/Siv3D/AudioDecoder.hpp) を使う。読み取っただけでは反復しない。
次の例では、素材に使える区間があればそこを、取得できなければ全体を反復する。設定に失敗したときは空のトラックを返す。

```cpp
AudioTrack LoadBGM(FilePathView path)
{
    auto music = AudioTrack::Stream(path);
    const auto loop = AudioDecoder::GetLoopInfo(path);
    const bool configured = loop
        ? music.setLoopFrames(loop->begin, loop->end)
        : music.setLoop(true);
    return configured ? music : AudioTrack{};
}
```

終端はすでに区間に含めない値に変換されている。読み込んだトラックに設定する際はフレームを足し引きしない。
`music.getLoopFrames()` はそのトラックに設定した区間と反復回数を返す。

[ECHO DIVE](../samples/EchoDive/Main.cpp) は素材不要で試せる。Enter で潜航し、B で 2 本の環境音を切り替える。
画面の SOURCE は 4 秒で 1 秒に戻り、TOTAL は増え続ける。Space を押し続けて探信音を重ね、
P で海鳴りを一時停止し、音が消える前にもう一度押すと途中から音量が戻る。M で探信音を消しても操作音は聞こえる。
S でフェードアウトを開始し、途中でもう一度 S を押すとすぐに停止する。

## 楽器の単音を効果音に使う

[`Wave::Note()`](../../Siv3D/include/Siv3D/Wave.hpp) に楽器、音の高さ、押鍵時間を渡す。
[`MIDIKey`](../../Siv3D/include/Siv3D/MIDIKey.hpp) では中央のドが `C4`、その半音上が `CSharp4`（別名 `DFlat4`）になる。
オクターブ −1 の音は `CMinus1`、`CSharpMinus1` のように書く。
呼び出すたびに標準音源を読み込むので、ゲーム開始時に `SoundEffect` を作っておく。

```cpp
const SoundEffect coin{ Wave::Note(GMInstrument::Marimba, MIDIKey::C5, 100ms) };
if (not coin) { return; }

while (System::Update())
{
	if (KeySpace.down()) { coin.playOneShot(); }
}
```

打鍵の強さ（velocity）は既定で 100、余韻は最長 500 ms。第 4 引数が `80` なら打鍵の強さ、
`80ms` なら余韻の上限を指定する。両方指定するときは `Wave::Note(GMInstrument::Piano1, MIDIKey::C4, 200ms, 300ms, 80)` と書く。
余韻が上限まで続くときだけ離鍵からフェードアウトし、波形の前後の完全な無音を取り除く。
標準音源を同梱していない場合は空の波形が返る。多くの音を作るときは、次の例のように `SoundFont` を使い回せる。

## MIDI の演奏と表示

[Cadence](../samples/MIDIPlayer/Main.cpp) は標準音源ですぐに試せる MIDI プレイヤー。
波形をドラッグするとピアノロールも移動する。テンポや音色を変更すると、`Async()` で新しい音を合成し、
演奏位置を引き継いで音と表示を一緒に切り替える。

譜面だけが必要なときは `MIDISequence::Load(path)` で標準 MIDI ファイル（Format 0 / 1、PPQ）を開く。
`notes()` で全ノート、`notesAt(tick)` でその瞬間に押鍵中またはペダル保持中のノートを取得できる。
読み込んだ曲を編集するには `toBuilder()`、新規作成には `MIDISequenceBuilder` を使い、`build()` の結果を保存または演奏する。
`inputError()` は最初に失敗した入力を返す。`operation` は 0 始まりの呼び出し番号で、1 音の追加は 1 回と数える。
失敗した操作から `clearInputError()` までの入力は反映されない。編集画面では入力直後にエラーを調べ、解除してから再入力する。
[MIDI 作成と WAV 出力の作例](../../Test/Manual/MIDIAuthoring.md) は、テンポ変更とペダルを含む曲を作って再読込する。

標準音源 GMGSx は `SoundFont::LoadDefault()` で読み込む。最初に一度読み込み、単音の合成にも曲の演奏にも使い回せる。

```cpp
const auto font = SoundFont::LoadDefault();
if (not font) { Logger << font.error().message; return; }
const auto piano = font->renderNote(GMInstrument::Piano1, MIDIKey::C4, 350ms);
```

標準音源の同梱は任意。省くには、macOS ではアプリのリソースから `engine/soundfont/` を外す。
Windows では [Resource.rc](../../WindowsDesktop/App/Resource.rc) の SoundFont 欄の 2 行をコメントアウトする。
同梱しなくてもアプリは起動し、`LoadDefault()` を呼んだときに `SoundFontErrorCode::OpenFailed` が返る。
手元の SF2 は標準音源の有無にかかわらず `SoundFont::Load(path)` で開ける。

音色ごとの初期減衰量は既定で EMU 互換になる。SF2 に記録された減衰量をそのまま使う場合は
`SoundFont::LoadDefault(SoundFontAttenuation::SF2)` または `SoundFont::Load(path, SoundFontAttenuation::SF2)` と指定する。
単音は `renderNote(preset, key, 350ms)` で合成できる。独自の音源なら `presets()` の一覧から
バンクとプログラム番号の組を選び、`hasMatchingRegion(preset, key, velocity)` で鍵と強さを確認する。
曲の音色指定を上書きしたい場合は `MIDIRenderOptions::channels` に対象チャンネルと音色を指定する。

`notes()`、`presets()`、時系列の検索結果は元のデータを参照する。
読み込みや合成の戻り値を変数に保存してから、成功を確認して参照を取り出す。

```cpp
const auto song = MIDISequence::Load(U"stage.mid");
if (not song) { Logger << song.error().message; return; }
const auto notes = song->notes(); // notes を使い終えるまで song を保持する
```

一時的な戻り値を使った `auto notes = MIDISequence::Load(path)->notes();` は、
読み込みに成功しても文末で曲が破棄されるため避ける。

曲の合成はロード時に一度行い、`renderMIDI()` の結果から `wave` を `AudioTrack` に移して `timeline` を残す。
再生中は毎フレーム `track.positionFrames()` を一度取得し、`timeline.notesAround(frame, 1s, 4s)` のように表示範囲を絞る。
各ノートの `startOffset` から `keyUpOffset` までが押鍵、そこから `holdEndOffset` までがペダルで伸びる区間。
移調後の鍵は `key`、原譜の鍵は `note.key` で調べられる。
打鍵の発光などには `timeline.attacksIn({ first, last })` を使う。先頭以上、末尾未満の打鍵を列挙し、
フレームへの丸めで保持時間が 0 になった打鍵も拾える。移調やミュート、合成時に除外した音の扱いは `notesAround()` と共通。

ゲーム中にループを抜けるときは `MIDILoop::ForPlayback` で区間を指定し、合成結果の `loopInfo` を
`setLoopFrames()` に渡す。曲末の余韻を繰り返さずに済む。
次の周まで表示するには `timeline.withLoop({ begin, end }, repeats)` で表示に必要な追加周回数を指定する。
この操作は譜面と索引を共有し、波形を複製しない。表示位置は原音のフレーム位置に既に繰り返した分の長さを足す。
`exitLoop()` が成功したら、通過済みの周回分だけを残して先読みを終える。
決まった回数だけ繰り返して WAV に保存するときは `MIDILoop::Expand` に追加の周回数を指定する。
[ピアノロールの作例](../../Test/Manual/MIDIPianoRoll.md) では一時停止・再開とループ解除を試せる。

## BGM と効果音の音量を分ける

[AudioMixer](../../Siv3D/include/Siv3D/AudioMixer.hpp) のバスを使うと、曲を切り替えたり効果音を重ねたりしても用途ごとに音量を調整できる。
`AudioTrack` は既定で `Music`、`SoundEffect` は `Effects` に出力する。起動時に保存済みの音量を反映するなら、最初の再生前に設定する。

```cpp
AudioMixer::Master.setVolume(0.8);
AudioMixer::Music.setVolume(0.5);
AudioMixer::Effects.setVolume(0.7);

music.play();
hit.playOneShot(0.6);
```

各音の音量にバスの音量、最後に `Master` の音量が掛かる。上の効果音は原音の 0.336 倍になる。
曲の切り替え中に BGM 全体を小さくするには `AudioMixer::Music.setVolume(0.2, 500ms)` を一度呼ぶ。
フェード中も `getVolume()` は変更先の値を返す。毎フレーム設定し直すと、そこから再び指定時間をかけて変化する。

決定音を `UI` に分けておけば、効果音をミュートしてもボタンを押した音が聞こえる。
次の例は `System::Update()` のループ内で、用意した効果音 `click` を使う。

```cpp
bool muted = AudioMixer::Effects.isMuted();
if (SimpleGUI::CheckBox(muted, U"効果音をミュート", { 20, 20 }))
{
    AudioMixer::Effects.setMuted(muted);
    click.playOneShot(AudioMixer::UI, { .volume = 0.5 });
}
```

セリフのトラックは `line.setBus(AudioMixer::Dialogue)` で出力先を変えられる。環境音などには
`constexpr auto Ambient = AudioMixer::User0;` のように `User0` ～ `User3` に名前を付けて使える。
ミュート中も再生位置は進む。音量設定を変えずにすべての音を消す場合は `AudioMixer::Master.setMuted(true)` を使う。

## 曲を切り替える

タイトルからステージに移るときは、再生中の曲から停止中の曲へ `title.crossfadeTo(stage, 2s)` で切り替える。
ステージ曲の準備が整うと、2 秒かけてタイトル曲を止めながらステージ曲をフェードインする。
先読み中にタイトル曲が自然に終わった場合も、準備が整い次第ステージ曲がフェードインする。
曲間の無音を避けたいときは、タイトル画面で早めに `stage.prepare()` を呼んでおく。
再生枠が足りず `false` が返った場合は、枠が空いてから同じ呼び出しをやり直せる。
要求の受理後はタイトル曲の変数を破棄できる。ステージ曲は再生中も保持する。
次の曲の準備待ちや切り替え中に `title.play()` を呼んでも、`false` が返り、切り替えは続く。

同じ曲の通常版と戦闘版を行き来するには、[AudioTrackGroup](../../Siv3D/include/Siv3D/AudioTrackGroup.hpp) で両方を同期再生する。
各曲のトラックを個別に構築する。同じトラックとそのコピーを一緒に渡すと空のグループになる。
イントロとループ区間の長さを揃えた素材を使い、各曲にループを設定してから次のように操作する。

| タイミング | 操作 |
|---|---|
| ステージ開始 | `const AudioTrackGroup music{ field, battle };` を作り、`music.play(field)` で通常版を聴かせる |
| 戦闘開始 | `music.crossfadeTo(battle, 1s)` で同じ位置の戦闘版へ移る |
| 戦闘終了 | `music.crossfadeTo(field, 1s)` で通常版へ戻る |
| メニューの開閉 | 開くときに `music.pause(300ms)`、閉じるときに `music.play(300ms)` を呼ぶ |
| ステージ終了 | `music.stop(1s)` で全曲をフェードアウトして止める |

再生開始時に聞こえるのは指定した 1 曲で、省略すると先頭の曲が選ばれる。
同期中は無音の曲も再生と復号が進む。再生・シーク・速度変更はグループに対して行う。
切り替えの既定の曲線は `Linear`。音の重なりが少ない曲同士で中間の音量が下がって聞こえる場合は、
`music.crossfadeTo(battle, 1s, AudioFadeCurve::EqualPower)` を試す。
