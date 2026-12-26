# Stereo wave editor

Generate two stereo tones, arrange them on a timeline, and inspect a level
meter driven by the resulting samples. The cursor is a visual clock. No
playback or microphone is needed.

## Run

1. Run the program with the standard engine assets. Press **Space** to pause,
   then drag in the graph to inspect a point on the timeline.
2. Press **T** to trim or restore the edges. Press **R** to switch between
   44.1 and 48 kHz. Repeat with the cursor paused over a tone.
3. Press **S** and choose a new WAV path. Open the saved file in an audio editor.

## Expected results

- Three attacks appear with alternating channel balance. Both channels taper
  to zero. The moving marker and the meter follow the same 10 ms intervals.
- Trimming removes the silent margins except for 20 ms of padding on each
  side. The gaps between attacks remain.
- Resampling changes the frame count and preserves the timing of the attacks
  to within one output frame. The export has the displayed length, rate and
  channel order. Cancelling the save dialog leaves the waveform unchanged.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>
# include <cmath>

void Main()
{
	Window::Resize(1060, 620);
	Scene::Configure(SceneConfig::Fixed({ 1060, 620 }));
	Scene::SetBackground(ColorF{ U"#10151F" });
	const Font title{ 36, Typeface::Bold }, text{ 22, Typeface::Medium };
	const ColorF teal{ U"#58E1CD" }, blue{ U"#94ACFF" }, gold{ U"#FFD580" }, muted{ U"#98A8C0" };
	const RectF plot{ 50, 126, 960, 272 };

	const auto tone = [](Hertz hz, float pan)
	{
		return Wave::Generate(520ms, [=](double t)
		{
			const float v = static_cast<float>(Periodic::Sine1_1(hz, t) * std::exp(-5 * t));
			return StereoSampleFloat32{ v * (1 - pan), v * pan };
		}, Arg::sampleRate = 44'100).fadeIn(8ms).fadeOut(80ms);
	};
	const Wave a = tone(330_Hz, 0.25f), b = tone(495_Hz, 0.75f);
	Wave mix{ 2400ms, Arg::sampleRate = 44'100 };
	WaveProcessing::Mix(a, mix, 200ms);
	WaveProcessing::Mix(b, mix, 850ms);
	WaveProcessing::Mix(a, mix, 1500ms, 0.75);
	WaveProcessing::NormalizePeak(mix, 0.95);

	Wave output;
	Array<WavePeak> peaks;
	Array<WaveLevels> levels;
	bool trim = false, resample = false, paused = false;
	double t = 0.0;
	String status;
	const auto prepare = [&]
	{
		WaveView region = mix;
		if (trim)
		{
			if (const auto r = WaveProcessing::NonSilentRange(mix, 0.001, 20ms))
			{
				region = mix.subview(r->begin, r->end - r->begin);
			}
		}
		WaveProcessing::Resample(region, output, resample ? 48'000 : 44'100);
		WaveProcessing::ComputePeaks(output, peaks, 960);
		WaveProcessing::ComputeEnvelope(output, levels, 10ms);
		status.clear();
	};
	prepare();

	while (System::Update())
	{
		if (KeySpace.down()) { paused = !paused; }
		if (KeyT.down()) { trim = !trim; t = 0; prepare(); }
		if (KeyR.down()) { resample = !resample; prepare(); }
		if (KeyS.down())
		{
			if (const auto path = Dialog::SaveWave({ .filters = { FileDialogFilter::WAV() } }))
			{
				status = output.saveWAV(*path) ? U"Saved WAV" : U"Save failed";
			}
		}

		const double duration = output.duration().count();
		if (MouseL.pressed() && plot.mouseOver())
		{
			paused = true;
			t = duration * Math::Saturate((Cursor::PosF().x - plot.x) / plot.w);
		}
		if (!paused) { t = std::fmod(t + Scene::DeltaTime(), duration); }
		const auto& level = levels[Min(size_t(t * 100), levels.size() - 1)];

		title(U"Stereo mix").draw(32, 48, 22);
		text(trim ? U"Trimmed" : U"Full length", U"     /     ", output.sampleRate(), U" Hz     /     ",
			output.size(), U" frames").draw(18, Anchor::MiddleRight, 1010, 46, muted);
		text(U"Left").draw(18, 50, 84, teal);
		text(U"Right").draw(18, 122, 84, blue);
		text(U"{:.3f} s   /   {:.3f} s"_fmt(t, duration)).draw(18, Anchor::MiddleRight, 1010, 96, gold);

		RoundRect{ plot, 12 }.draw(ColorF{ U"#1A2433" });
		for (double x = 0.1; x < duration; x += 0.1)
		{
			RectF{ plot.x + plot.w * x / duration, plot.y, 1, plot.h }.draw(ColorF{ 1, 0.055 });
		}
		for (int32 x : step(960))
		{
			const auto& p = peaks[x];
			RectF{ 50 + x, 194 - p.max.left * 62, 1, 1 + (p.max.left - p.min.left) * 62 }.draw(teal);
			RectF{ 50 + x, 330 - p.max.right * 62, 1, 1 + (p.max.right - p.min.right) * 62 }.draw(blue);
		}
		const double marker = plot.x + plot.w * t / duration;
		RectF{ marker - 1, plot.y, 2, plot.h }.draw(gold);
		Circle{ marker, plot.y, 5 }.draw(gold);

		const auto meter = [&](StringView label, double value, double y)
		{
			text(label).draw(17, Anchor::MiddleLeft, 50, y, muted);
			RectF{ 145, y - 4, 785, 8 }.draw(ColorF{ 1, 0.1 });
			RectF{ 145, y - 4, 785 * value, 8 }.draw(gold);
			text(U"{:.3f}"_fmt(value)).draw(17, Anchor::MiddleRight, 1010, y);
		};
		meter(U"Peak", level.peak, 448);
		meter(U"RMS", level.rms, 486);
		text(U"Space   Pause / resume      T   Trim      R   Resample      S   Save WAV").draw(18, 50, 552, muted);
		text(status).draw(18, Anchor::MiddleRight, 1010, 565, teal);
	}
}
```
