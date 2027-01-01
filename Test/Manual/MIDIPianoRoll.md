# Piano roll synchronized with MIDI playback

Check how key presses and pedal holds line up with a rendered track. A single
source-frame position drives both the scrolling notes and the keyboard.

## Execution

1. Choose a short Format 0 or 1 MIDI file with PPQ timing. A tempo change
   and notes held by the sustain pedal make good checkpoints. For a single
   test note, use the MIDI file from [MIDI authoring](MIDIAuthoring.md).
2. Run `python3 app-dev/run.py Test/Manual/MIDIPianoRoll.md -- "/path/to/stage.mid"`
   on macOS. On Windows, use `python` in a VS x64 developer shell. The program
   uses the bundled GMGSx SoundFont. To use an external SF2 instead, append
   its path after the MIDI file.
3. Press P during a note. Press P again to resume, wait for the track to wrap,
   then press Space to exit the loop.

## Expected results

- The orange line marks the current position. Wide bars show key presses,
  with brighter bars for higher velocities. Thin cyan extensions continue
  until the pedal releases. A key turns orange while pressed and cyan when
  only the pedal holds it.
- A white mark shows each attack, even when a note lasts less than one
  sample. The next pass is already visible before the score wraps. Pressing
  Space removes the future repeats and lets the current pass finish.
- Pausing freezes the frame counter, keys and bars together. At each wrap
  the frame counter returns to the beginning of the score. The 250 ms tail
  plays only on the final pass, then the window closes.
- With the single test note, the key changes from orange to cyan at 0.5 s
  and returns to its resting color at 0.7 s. The score wraps at 0.9 s.

## Complete program

```cpp
# include <Siv3D.hpp>
# include <array>

void DrawRoll(const MIDITimeline& timeline, const uint64 frame, const bool showKeys)
{
	// One second behind the playhead and four seconds ahead, at 240 pixels per second.
	const auto x = [](const Duration offset)
	{
		return Clamp(304.0 + 240.0 * offset.count(), 64.0, 1264.0);
	};
	const ColorF cursor{ 1.0, 0.64, 0.25 };
	const ColorF pedal{ 0.25, 0.90, 0.82 };
	std::array<bool, 128> down{}, held{};

	for (int32 i = 0; i <= 5; ++i)
	{
		RectF{ 64.0 + 240 * i, 40, 1, 640 }.draw(ColorF{ 1.0, 0.10 });
	}

	for (const auto& n : timeline.notesAround(frame, 1s, 4s))
	{
		const double y = (40.0 + (127 - n.key) * 5);
		const double a = x(n.startOffset);
		const double b = x(n.keyUpOffset);
		const double c = x(n.holdEndOffset);
		if (a < b)
		{
			const double width = Min(1264.0 - a, Max(1.0, b - a));
			const double alpha = (0.4 + 0.6 * n.note.velocity / 127.0);
			RectF{ a, y, width, 4 }.draw(ColorF{ 0.40, 0.65, 1.0, alpha });
		}
		if (b < c)
		{
			RectF{ b, y + 1, c - b, 2 }.draw(pedal);
		}
		if (n.isKeyDown()) { down[n.key] = true; }
		if (n.isPedalHeld()) { held[n.key] = true; }
	}

	const uint64 rate = timeline.sampleRate();
	const WaveRange visible{ frame - Min(frame, rate), frame + 4 * rate };
	for (const auto hit : timeline.attacksIn(visible))
	{
		const double t = (static_cast<double>(hit.frame) - frame) / rate;
		RectF{ x(Duration{ t }), 40.0 + (127 - hit.key) * 5, 2, 4 }.draw();
	}

	for (int32 key = 0; key < 128; ++key)
	{
		const bool black = ((0x54A >> (key % 12)) & 1);
		ColorF color = (black ? ColorF{ 0.24 } : ColorF{ 0.86 });
		if (showKeys && held[key]) { color = pedal; }
		if (showKeys && down[key]) { color = cursor; }
		RectF{ 8, 40.0 + (127 - key) * 5, black ? 34.0 : 52.0, 4.5 }.draw(color);
	}
	RectF{ 303, 40, 2, 640 }.draw(cursor);
}

void Main()
{
	Scene::Configure(SceneConfig::Fixed({ 1280, 720 }));
	Window::ResizeToFit(1280, 720);
	Scene::SetBackground(ColorF{ 0.07, 0.10, 0.15 });

	const auto& args = System::GetCommandLineArgs();
	const auto song = MIDISequence::Load((1 < args.size()) ? args[1] : U"stage.mid");
	if (not song) { Logger << song.error().message; return; }

	const bool external = (2 < args.size()) && !args[2].starts_with(U'-');
	const auto font = external ? SoundFont::Load(args[2]) : SoundFont::LoadDefault();
	if (not font) { Logger << font.error().message; return; }

	auto music = font->renderMIDI(*song, {
		.missingPreset = MIDIMissingPreset::Fail,
		.loop = MIDILoop::ForPlayback({ 0, song->endTick() }),
		.gain = 0.3,
		.tail = SoundFontTail::Fixed(250ms)
	});
	if (not music) { Logger << music.error().message; return; }

	const AudioTrack track{ std::move(music->wave) };
	if ((not track) || (not music->loopInfo)
		|| (track.sampleRate() != music->timeline.sampleRate())
		|| (not track.setLoopFrames(music->loopInfo->begin, music->loopInfo->end)))
	{
		Logger << U"Cannot set up the loop";
		return;
	}

	// Share the timeline's index. Keep just enough passes for the visible window.
	const WaveRange loop{ music->loopInfo->begin, music->loopInfo->end };
	const uint64 length = (loop.end - loop.begin);
	const uint64 rate = track.sampleRate();
	const uint64 past = (rate + length - 1) / length;
	const uint64 future = (4 * rate + length - 1) / length;
	auto display = music->timeline.withLoop(loop, past + future);
	if (not display) { Logger << display.error().message; return; }
	uint64 previous = 0, pass = 0;

	using State = AudioTrack::State;
	bool retry = (not track.play());
	while (System::Update())
	{
		if (KeyP.down())
		{
			if (track.isPlaying()) { track.pause(); }
			else { retry = (not track.play()); }
		}
		const auto state = track.state();
		if (state == State::Failed) { Logger << U"Playback failed"; break; }
		if (state == State::Ended) { break; }

		const uint64 frame = track.positionFrames();
		// This player never seeks. A backward jump means the source wrapped.
		if (frame < previous) { pass = Min(pass + 1, past); }
		previous = frame;
		if (KeySpace.down())
		{
			if (track.exitLoop())
			{
				display = music->timeline.withLoop(loop, pass);
				if (not display) { Logger << display.error().message; return; }
			}
			else { Logger << U"Cannot exit the loop"; }
		}
		DrawRoll(*display, frame + pass * length, ((state == State::Playing) || (state == State::Paused)));
		ClearPrint();
		if (retry) { Print << U"Press P to retry playback"; }
		else { Print << U"Frame " << frame << U"    [P] Pause / Resume    [Space] Exit loop"; }
	}
}
```
