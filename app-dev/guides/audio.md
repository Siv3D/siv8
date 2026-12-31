# 効果音と BGM の再生

同じ音を重ねて鳴らすには [SoundEffect](../../Siv3D/include/Siv3D/SoundEffect.hpp) を一度作り、イベントごとに `playOneShot()` を呼ぶ。
鳴らした音を個別に止めたいときだけ、戻り値の `SoundEffect::Voice` を保存する。

曲やセリフの再生位置を管理するには [AudioTrack](../../Siv3D/include/Siv3D/AudioTrack.hpp) を使う。
`AudioTrack{ path }` は全体をメモリに読み込む。長い WAV・AIFF・Ogg Vorbis には、必要な部分を順に復号する `AudioTrack::Stream(path)` が使える。
コピーは同じ再生を操作し、最後のコピーを破棄すると止まる。シーンをまたいで曲を流すときは、シーンの外でトラックを保持する。

## BGM を一時停止して効果音を鳴らす

手元の BGM と効果音の絶対パスをこの順に渡す。[単独作例の実行方法](../README.md#単独作例をビルドして実行)も参照。

```sh
python app-dev/run.py app-dev/guides/audio.md -- "/path/to/stage.ogg" "/path/to/hit.wav"
```

スペースキーを押すたびに効果音が重なる。P キーで BGM だけを一時停止・再開し、R キーで先頭から再生する。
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
	if ((not music) || (not hit) || (not music.setLoop(true)) || (not music.play()))
	{
		return;
	}

	while (System::Update())
	{
		if (KeySpace.down())
		{
			hit.playOneShot(0.5);
		}

		if (KeyP.down())
		{
			if (music.isPaused()) { music.play(); }
			else { music.pause(); }
		}

		if (KeyR.down())
		{
			music.restart();
		}

		ClearPrint();
		Print << U"Position  " << music.position().count() << U" s";
		Print << U"Elapsed   " << music.elapsed().count() << U" s";
	}
}
```

イントロの後だけ繰り返すには、`setLoop(true)` を `setLoop(8s, 40s)` などに置き換える。
この例では先頭から 40 秒まで再生し、8 秒の位置に戻る。曲の長さは 40 秒以上必要になる。
素材の編集時にループ位置が決まっている場合は、`setLoopFrames(begin, end)` に原音のフレーム番号を渡す。
終端のフレームは区間に含まれない。ループ設定は `prepare()` や `play()` の前に済ませる。
