# include <Siv3D.hpp>
# include <algorithm>
# include <array>
# include <cmath>
# include <cstring>

// ECHO DIVE  |  音で探る深海
// python3 app-dev/run.py app-dev/samples/EchoDive/Main.cpp
//
// Enter で潜航。B で通常と警戒を切り替えても、海鳴りとソナーの周期は変わらない。
// Space 長押しで探信音を連射。P で海鳴りだけを一時停止・再開。M で探信音だけをミュート。
// S でフェードアウトして浮上。もう一度 S で即時停止。停止後は Enter で再び潜航できる。外部素材は不要。
//
// 42、44 コマ目で P を押し直すと、操作案内が RESUME から PAUSE に戻る。音声の再生位置は実時間で進む。
// python3 app-dev/run.py app-dev/samples/EchoDive/Main.cpp --seed 41 --fixed-fps 60 --input app-dev/samples/EchoDive/replay.json --capture 0,42,44,80,150,239,364,420,548,590
namespace
{
	constexpr uint32 Rate = Wave::DefaultSampleRate;
	constexpr uint32 Intro = Rate;
	constexpr uint32 Period = 3 * Rate;

	// 1 秒の導入と 3 秒のうねりを作る。波の強さが最大になる位置は 2 本で揃える。
	Blob MakeSea(const bool alert)
	{
		double current = 0;
		const Wave wave{ Intro + Period, Arg::generator = [&](const double t)
		{
			current += (Random(-1.0, 1.0) - current) * (alert ? 0.07 : 0.012);
			const double swell = (1 - std::cos(Math::TwoPi * (t - 1) / 3)) * 0.5;
			const double rumble = alert ? (0.1 * std::sin(Math::TwoPi * 62 * t)) : 0;
			const double edge = Min(1.0, 80 * Min(std::abs(t - 1), 4 - t));
			return (current + rumble) * (0.35 + swell) * edge;
		} };

		// 作例用の WAV に順方向ループを 1 つ記録する。smpl では終端フレームも区間に含む。
		Blob wav = wave.encodeWAV();
		if (not wav) { return {}; }
		const uint32 sampler[] = {
			60, 0, 0, 1'000'000'000 / Rate, 60, 0, 0, 0, 1, 0, // チャンク長とヘッダ
			0, 0, Intro, Intro + Period - 1, 0, 0                // ループ情報
		};
		wav.append("smpl", 4);
		wav.append(sampler, sizeof(sampler));
		const uint32 riffSize = static_cast<uint32>(wav.size() - 8);
		std::memcpy(wav.data() + 4, &riffSize, sizeof(riffSize));
		return wav;
	}

	AudioTrack LoadLayer(Blob wav)
	{
		// 読み取り中だけ参照し、その後で WAV の所有権をトラックに渡す。
		const auto loop = AudioDecoder::GetLoopInfo(MemoryViewReader{ wav.data(), wav.size() });
		auto track = AudioTrack::Stream(std::move(wav));
		if ((not loop) || (not track.setLoopFrames(loop->begin, loop->end)))
		{
			return {};
		}
		return track;
	}

	void DrawSea(const double t, const ColorF accent)
	{
		const ColorF water{ U"#071831" };
		Rect{ 1280, 720 }.draw(Arg::top = water.lerp(accent, 0.25), Arg::bottom = water);
		for (int32 i = 0; i < 6; ++i)
		{
			const double x = (218 * i + 12 * std::sin(t + i));
			const ColorF light{ accent, 0.08 };
			const ColorF clear{ accent, 0 };
			Quad{ x, 0, x + 66, 0, x - 42, 520, x - 264, 520 }.draw(light, light, clear, clear);
		}
		for (int32 i = 0; i < 96; ++i)
		{
			const double y = (610 - std::fmod(i * 79 + (8 + i % 12) * t, 620.0));
			Circle{ i * 177 % 1280, y, 1.0 + (i % 3) * 0.5 }.draw(ColorF{ accent, 0.32 });
		}
		// 小型潜水艇とヘッドライト
		const double y = (290 + 6 * std::sin(2 * t));
		const ColorF hull{ U"#FFBC54" }, ink{ U"#082441" };
		Triangle{ 391, y, 676, y - 80, 676, y + 80 }.draw(ColorF{ hull, 0.44 }, ColorF{ hull, 0 }, ColorF{ hull, 0 });
		Line{ 205, y, 88, y }.draw(4, accent, ColorF{ accent, 0 });
		RectF{ 185, y - 20, 72, 40 }.rounded(9).draw(ink);
		RectF{ 254, y - 52, 60, 28 }.rounded(8).draw(hull);
		Line{ 274, y - 50, 274, y - 72 }.draw(6, ink);
		Circle{ 274, y - 73, 5 }.draw(accent);
		RectF{ 213, y - 37, 183, 74 }.rounded(37).draw(hull);
		for (int32 x : { 259, 300, 341 })
		{
			Circle{ x, y, 15 }.draw(ink);
			Circle{ x - 3, y - 4, 6 }.draw(accent);
		}
		Circle{ 391, y, 10 }.draw();
	}

	void DrawSonar(const double position, const ColorF accent, const std::array<double, 4>& pulses)
	{
		constexpr Vec2 center{ 910, 312 };
		const Circle dial{ center, 232 };
		dial.draw(ColorF{ U"#0D3950" }, ColorF{ U"#04172B" });
		for (int32 i = 1; i <= 4; ++i)
		{
			Circle{ center, i * 58 }.drawFrame(1.5, ColorF{ accent, 0.32 });
		}
		for (int32 i = 0; i < 60; ++i)
		{
			const Vec2 dir = Vec2{ 0, -1 }.rotated(i * Math::TwoPi / 60);
			Line{ center + dir * 242, center + dir * ((i % 5) ? 248 : 260) }.draw(2, accent);
			if (i % 15 == 0)
			{
				Line{ center, center + dir * dial.r }.draw(ColorF{ accent, 0.32 });
			}
		}

		// シーン時刻ではなく原音の位置を使う。一時停止中は走査線も止まる。
		const double angle = (Math::TwoPi * position * Rate / Period + 0.86);
		for (int32 i = 1; i <= 36; ++i)
		{
			dial.drawPie(angle - i * 0.035, 0.035, ColorF{ accent, 0.012 * (37 - i) });
		}
		Line{ center, center + Vec2{ 0, -dial.r }.rotated(angle) }.draw(3, accent);
		for (const Vec2 p : { Vec2{ -130, -45 }, Vec2{ 70, -144 }, Vec2{ 38, 78 }, Vec2{ -98, 130 }, Vec2{ 160, 42 } })
		{
			Circle{ center + p, 20 }.draw(ColorF{ accent, 0.5 }, ColorF{ accent, 0 });
			Circle{ center + p, 5 }.draw(accent);
		}
		for (const double age : pulses)
		{
			if (age < 0.6)
			{
				Circle{ center, 8 + age * 370 }.drawFrame(3, ColorF{ 1, 1 - age / 0.6 });
			}
		}
		Circle{ center, 6 }.draw();
	}
}

void Main()
{
	Window::SetTitle(U"Echo Dive");
	Scene::Configure(SceneConfig::Fixed({ 1280, 720 }));
	Window::ResizeToFit(1280, 720);

	const auto calm = LoadLayer(MakeSea(false));
	const auto alert = LoadLayer(MakeSea(true));
	const AudioTrackGroup sea{ calm, alert };
	const SoundEffect ping{ Wave{ 600ms, Arg::generator = [](double t)
	{
		return 0.28 * std::sin(Math::TwoPi * 740 * t) * std::exp(-7 * t);
	} } };
	const SoundEffect click{ Wave{ 60ms, Arg::generator = [](double t)
	{
		return 0.16 * std::sin(Math::TwoPi * 1280 * t) * std::exp(-90 * t);
	} } };
	if (not sea)
	{
		throw Error{ U"Could not load the two looped tracks" };
	}
	AudioMixer::Master.setVolume(0.35);

	const Font font{ FontMethod::MSDF, 56, Typeface::Oxanium_ExtraBold };
	const ColorF blue{ U"#5CF2DF" }, coral{ U"#FF7861" };
	bool danger = false, stopping = false, retry = not sea.prepare();
	bool pauseRequested = false;
	std::array<double, 4> pulses{ 1, 1, 1, 1 };

	while (System::Update())
	{
		for (auto& age : pulses) { age += Scene::DeltaTime(); }

		// 出力機器が切断されてフェードが進まない場合も、S で停止を完了できる。
		if (stopping && KeyS.down()) { sea.stop(); }
		if ((not sea.isPlaying()) && (not sea.isPaused()))
		{
			stopping = false;
			danger = false;
			pauseRequested = false;
			if (KeyEnter.down()) { retry = not sea.play(calm, 400ms); }
		}
		else if (not stopping)
		{
			if (KeyS.down())
			{
				stopping = sea.stop(800ms);
				if (stopping) { pauseRequested = false; }
			}
			else if (KeyP.down())
			{
				// フェード中に押し直せるよう、最後に受理された操作を基準に切り替える。
				if (pauseRequested ? sea.play(120ms) : sea.pause(120ms))
				{
					pauseRequested = not pauseRequested;
					click.playOneShot(AudioMixer::UI);
				}
			}
			else if (KeyB.down() && sea.isPlaying()
				&& sea.crossfadeTo(danger ? calm : alert, 800ms, AudioFadeCurve::EqualPower))
			{
				danger = not danger;
			}
			if (KeyM.down())
			{
				AudioMixer::Effects.setMuted(not AudioMixer::Effects.isMuted());
				click.playOneShot(AudioMixer::UI);
			}
			if (KeySpace.down() || (KeySpace.pressed() && (0.16 <= pulses[0])))
			{
				ping.playOneShot();
				std::rotate(pulses.rbegin(), pulses.rbegin() + 1, pulses.rend());
				pulses[0] = 0;
			}
		}

		const bool muted = AudioMixer::Effects.isMuted();
		const double position = sea.position().count();
		const ColorF accent = danger ? coral : blue;
		DrawSea(Scene::Time(), accent);
		DrawSonar(position, accent, pulses);
		font(U"SONAR   /   01").drawBase(19, 78, 77, accent);
		font(U"ECHO DIVE").drawBase(81, 72, 165);
		StringView state = danger ? U"ALERT" : U"CRUISE";
		if (retry || (sea.state() == AudioTrack::State::Failed)) { state = U"RETRY AUDIO"; }
		else if (stopping) { state = U"SURFACING"; }
		else if (sea.isPaused()) { state = U"PAUSED"; }
		else if (not sea.isPlaying()) { state = U"STANDBY"; }
		font(state).drawBase(43, 76, 455, accent);
		font(U"SOURCE   ", ToFixed(position, 2), U" s      TOTAL   ", ToFixed(sea.elapsed().count(), 2), U" s").drawBase(19, 78, 505);
		font(U"PING   ", ping.activeVoiceCount(), muted ? U"   MUTED" : U"   ON").drawBase(19, 78, 545);

		Rect{ 0, 620, 1280, 100 }.draw(ColorF{ U"#031327" });
		const auto key = [&](int32 x, StringView code, StringView action, int32 width = 42)
		{
			Rect{ x, 652, width, 36 }.rounded(6).drawFrame(2, accent);
			font(code).drawAt(17, x + width / 2, 670, accent);
			font(action).draw(19, x + width + 12, 655);
		};
		key(64, U"ENTER", U"DIVE", 84);
		key(274, U"B", U"SWITCH");
		key(470, U"SPACE", U"PING", 82);
		key(684, U"P", pauseRequested ? U"RESUME" : U"PAUSE");
		key(878, U"M", muted ? U"UNMUTE" : U"MUTE");
		key(1084, U"S", stopping ? U"SKIP" : U"STOP");
	}
}
