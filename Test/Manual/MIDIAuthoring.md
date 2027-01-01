# MIDI authoring and WAV export

Build a one-note timing test, save a Standard MIDI File and render the file
read back from disk. The MIDI file contains one pass. The WAV contains three.

## Execution

1. Run `python3 app-dev/run.py Test/Manual/MIDIAuthoring.md` on macOS.
   On Windows, use `python` in a VS x64 developer shell. The bundled GMGSx
   SoundFont provides the piano.
2. To try an external SF2 or run without the bundled bank, append
   `-- "/path/to/band.sf2"`. The program selects the first melodic preset
   that supports key 60 at velocity 85.
3. Read the displayed ticks and frame counts, then close the window. Open
   `authored.mid` in a MIDI editor and `authored.wav` in an audio editor.
   Both files are in the runner's `Output` directory. Remove them after review.

## Expected results

- The MIDI file has a conductor track and a track named Keys. The key lifts
  at tick 480, the sustain pedal releases at 720 and the track ends at 960.
  At 480 ticks per quarter note, the tempo change from 120 to 150 BPM at
  tick 480 places those boundaries at 0.5, 0.7 and 0.9 seconds.
- The WAV has attacks at 0, 0.9 and 1.8 seconds. The score spans 129,600
  frames at 48 kHz. One 250 ms tail brings the total to 141,600 frames.
  The audible decay depends on the preset.
- The preset override applies only during rendering. The MIDI file still
  requests program 0. With a matching piano bank you can use it in the
  [piano roll](MIDIPianoRoll.md).

## Complete program

```cpp
# include <Siv3D.hpp>
# include <algorithm>

Result<MIDISequence, MIDIError> MakeSequence()
{
	MIDISequenceBuilder builder{ 480 };
	const uint32 keys = builder.addTrack(U"Keys");
	builder.setTimeSignature(0, 4, 4);
	builder.setTempo(0, 120.0);
	builder.setTempo(480, 150.0);
	builder.addProgramChange(keys, { .tick = 0, .program = 0 });
	builder.addNote(keys, { .startTick = 0, .durationTicks = 480, .key = 60, .velocity = 85 });
	builder.addControlChange(keys, { .tick = 240, .controller = 64, .value = 127 });
	builder.addControlChange(keys, { .tick = 720, .controller = 64, .value = 0 });
	builder.setEndTick(keys, 960);
	return std::move(builder).build();
}

void Main()
{
	if (FileSystem::Exists(U"authored.mid") || FileSystem::Exists(U"authored.wav"))
	{
		Logger << U"Use a new output directory";
		return;
	}

	const auto source = MakeSequence();
	if (not source) { Logger << source.error().message; return; }
	if (const auto saved = source->save(U"authored.mid"); not saved)
	{
		Logger << saved.error().message;
		return;
	}

	const auto song = MIDISequence::Load(U"authored.mid");
	if (not song) { Logger << song.error().message; return; }
	if (song->notes().size() != 1) { Logger << U"Expected one note"; return; }
	const auto& note = song->notes().front();

	const auto& args = System::GetCommandLineArgs();
	const bool external = (1 < args.size()) && !args[1].starts_with(U'-');
	const auto font = external ? SoundFont::Load(args[1]) : SoundFont::LoadDefault();
	if (not font) { Logger << font.error().message; return; }

	const auto presets = font->presets();
	const auto match = std::ranges::find_if(presets, [&](const SoundFontPresetInfo& info)
	{
		return (info.preset.bank != 128)
			&& font->hasMatchingRegion(info.preset, note.key, note.velocity);
	});
	if (match == presets.end()) { Logger << U"No matching instrument"; return; }

	const auto rendered = font->renderMIDI(*song, {
		.channels = { { .channel = 0, .preset = match->preset } },
		.loop = MIDILoop::Expand({ 0, song->endTick() }, 2),
		.tail = SoundFontTail::Fixed(250ms),
		.sampleRate = 48'000
	});
	if (not rendered) { Logger << rendered.error().message; return; }
	if (not rendered->wave.saveWAV(U"authored.wav")) { Logger << U"WAV export failed"; return; }

	Print << U"Key up / pedal release / end (ticks)";
	Print << note.keyUpTick << U" / " << note.holdEndTick << U" / " << song->endTick();
	Print << U"Instrument  " << match->name;
	Print << U"Score / total (frames)";
	Print << rendered->scoreEndFrame << U" / " << rendered->wave.size();
	while (System::Update()) {}
}
```
