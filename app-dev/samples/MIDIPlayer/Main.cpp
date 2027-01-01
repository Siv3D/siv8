# include <Siv3D.hpp>

// Cadence  |  MIDI プレイヤー
// python3 app-dev/run.py app-dev/samples/MIDIPlayer/Main.cpp
//
// 標準音源 GMGSx でデモ曲「Glass Harbor」を演奏し、4 秒先までの音符を表示する。
// Space で一時停止・再開、波形をドラッグしてシーク。Start (A) と End (B) で現在位置をループの始点・終点に設定。
// L で反復のオン・オフ、Reset (R) で全曲反復に戻す。Tempo で速さ、Transpose で移調、パート名のクリックで音色を変更。
// Mute でそのパートを消音。Solo を有効にすると、Solo を選んだパートだけを演奏する。
// O で MIDI、F で SF2 を開き、E で WAV 保存。MIDI と SF2 はドロップでも開ける。標準音源がない場合は起動時に SF2 を選ぶ。
//
// 自分の曲と音源を指定する（音源は省略可）。
// python3 app-dev/run.py app-dev/samples/MIDIPlayer/Main.cpp -- "/path/to/song.mid" "/path/to/bank.sf2"
//
// デモ曲を再生せずに 60 fps で描画し、出力フォルダに preview.mid と preview.wav も保存する。
// python3 app-dev/run.py app-dev/samples/MIDIPlayer/Main.cpp --fixed-fps 60 --capture 0,67 -- --preview

namespace player
{
	using namespace s3d;

	// ── デモ曲「Glass Harbor」の組み立て

	// 1 行を 1 小節として、音域の異なる 4 パートを記述する。
	Result<MIDISequence, MIDIError> MakeDemoSong()
	{
		struct Bar
		{
			int32 bass, alternate;
			int32 arpeggio[4];
			int32 strings[2];
			int32 melody[8]; // 8 分音符単位。0 は直前の音を伸ばす。
		};

		constexpr Bar Score[] = {
			{ 38, 45, { 50, 52, 54, 57 }, { 62, 66 }, { 74,  0, 81, 78, 76,  0, 73, 74 } },
			{ 47, 42, { 50, 54, 57, 59 }, { 62, 69 }, { 78,  0,  0, 76, 74, 71,  0, 73 } },
			{ 43, 38, { 50, 54, 55, 59 }, { 62, 67 }, { 74, 78, 79,  0, 83,  0, 81, 78 } },
			{ 45, 40, { 49, 52, 57, 59 }, { 61, 64 }, { 76,  0,  0,  0, 73, 76,  0, 81 } },

			{ 42, 45, { 50, 52, 54, 57 }, { 62, 69 }, { 78,  0, 81, 76, 74,  0, 73, 71 } },
			{ 40, 47, { 50, 52, 55, 59 }, { 62, 67 }, { 76,  0,  0, 74, 71, 74, 76,  0 } },
			{ 43, 38, { 50, 52, 55, 59 }, { 64, 67 }, { 79,  0, 83, 81, 79,  0, 76, 74 } },
			{ 45, 40, { 49, 52, 55, 57 }, { 61, 67 }, { 73,  0,  0, 76, 81,  0, 79, 76 } },

			{ 47, 42, { 50, 54, 57, 59 }, { 62, 69 }, { 83,  0,  0, 81, 78, 74,  0, 78 } },
			{ 42, 45, { 49, 52, 54, 57 }, { 61, 69 }, { 81,  0, 76,  0, 73,  0, 76, 78 } },
			{ 43, 38, { 50, 54, 55, 59 }, { 62, 67 }, { 79,  0, 78, 74, 71,  0, 74, 79 } },
			{ 38, 45, { 50, 52, 54, 57 }, { 62, 66 }, { 78,  0,  0, 76, 74,  0,  0,  0 } },

			{ 40, 47, { 50, 52, 55, 59 }, { 62, 67 }, { 71,  0, 76, 79, 83,  0, 81, 79 } },
			{ 42, 37, { 49, 52, 54, 57 }, { 61, 69 }, { 78,  0,  0, 73, 76, 78,  0, 81 } },
			{ 43, 38, { 50, 54, 55, 59 }, { 62, 67 }, { 83,  0, 81, 79, 78,  0, 76, 74 } },
			{ 45, 40, { 49, 52, 55, 57 }, { 61, 67 }, { 76,  0, 79, 76, 73,  0,  0,  0 } },
		};

		constexpr uint64 Eighth = 240;
		constexpr uint64 Measure = 8 * Eighth;
		MIDISequenceBuilder song{ 480 };
		song.setTempo(0, 112);
		song.setTimeSignature(0, 4, 4);
		song.addMarker(0, 0, U"Glass Harbor");

		const uint32 tracks[] = { song.addTrack(U"Piano"), song.addTrack(U"Electric Piano"),
			song.addTrack(U"Strings"), song.addTrack(U"Acoustic Bass") };
		constexpr int32 Programs[] = { 0, 4, 48, 32 };
		constexpr int32 Pan[] = { 68, 47, 78, 64 };
		for (int32 ch = 0; ch < 4; ++ch)
		{
			song.addProgramChange(tracks[ch], { 0, Programs[ch], ch });
			song.addControlChange(tracks[ch], { 0, 10, Pan[ch], ch });
			song.setEndTick(tracks[ch], std::size(Score) * Measure);
		}

		for (size_t i = 0; i < std::size(Score); ++i)
		{
			const auto& bar = Score[i];
			const uint64 start = i * Measure;
			const bool last = (i + 1 == std::size(Score));
			const auto play = [&](int32 ch, uint64 step, uint64 ticks, int32 key, int32 velocity)
			{
				song.addNote(tracks[ch], { start + step * Eighth, ticks, key, velocity, ch });
			};

			// 鍵盤を離した後の響きが見えるよう、短くペダルを踏む。
			for (uint64 half = 0; half < (last ? 4u : 8u); half += 4)
			{
				const uint64 beat = start + half * Eighth;
				song.addControlChange(tracks[0], { beat, 64, 100 });
				song.addControlChange(tracks[0], { beat + 900, 64, 0 });
			}
			for (uint64 step = 0; step < 8;)
			{
				uint64 next = step + 1;
				while ((next < 8) && !bar.melody[next]) { ++next; }
				const uint64 gate = (next - step) * Eighth - 42;
				play(0, step, ((last && (next == 8)) ? 480 : gate), bar.melody[step], (step % 2 ? 79 : 94));
				step = next;
			}

			constexpr int32 Pattern[2][8] = { { 0, 2, 3, 1, 2, 0, 1, 3 }, { 3, 1, 0, 2, 1, 3, 2, 0 } };
			constexpr int32 Touch[8] = { 76, 61, 67, 55, 72, 56, 65, 58 };
			for (uint64 step = 0; step < (last ? 6u : 8u); ++step)
			{
				play(1, step, 183, bar.arpeggio[Pattern[i % 2][step]], Touch[step]);
			}

			for (const int32 key : bar.strings)
			{
				play(2, 0, (last ? 1320 : 1760), key, 54);
			}
			play(3, 0, 640, bar.bass, 78);
			play(3, 3, 186, bar.alternate, 62);
			play(3, 4, (last ? 388 : 596), bar.bass, 73);
			if (!last && (i % 2)) { play(3, 7, 162, bar.alternate, 58); }
		}
		return std::move(song).build();
	}

	// ── チャンネルと演奏設定

	struct Part
	{
		int32 port, channel;
		SoundFontPreset first;
		bool mute = false;
		bool solo = false;
		Optional<SoundFontPreset> instrument;
		String name;
	};

	// 読み込みや合成が失敗しても演奏を続けられるよう、設定のコピーを編集する。
	struct Session
	{
		MIDISequence song;
		SoundFont font;
		String title, bank;
		Array<Part> parts;
		std::array<int32, 4096> routes{};
		int32 speed = 100, transpose = 0;
		int32 low = 36, high = 84;
		bool looping = true;
		MIDITickRange region{};

		Session(MIDISequence sequence, SoundFont soundFont, String name, String file)
			: song{ std::move(sequence) }, font{ std::move(soundFont) }, title{ std::move(name) }, bank{ std::move(file) }
		{
			region = { 0, song.endTick() };
			routes.fill(-1);
			for (const auto& note : song.notes())
			{
				auto& route = routes[note.port * 16 + note.channel];
				if (route >= 0) { continue; }
				route = static_cast<int32>(parts.size());
				parts.push_back({ note.port, note.channel,
					{ (note.channel == 9 ? 128 : note.bankMSB), note.program } });
			}
			std::ranges::sort(parts, {}, [](const Part& p) { return p.port * 16 + p.channel; });
			for (size_t i = 0; i < parts.size(); ++i)
			{
				const auto& p = parts[i];
				routes[p.port * 16 + p.channel] = static_cast<int32>(i);
			}
			resetInstruments();
		}

		void resetInstruments()
		{
			const auto list = font.presets();
			const bool useFirst = (list.size() == 1) || std::ranges::none_of(parts, [&](const Part& part)
			{
				return font.hasPreset(part.first) || font.hasPreset({ (part.channel == 9 ? 128 : 0), part.first.program });
			});
			for (auto& p : parts)
			{
				p.instrument.reset();
				// 単楽器音源ではバンク番号やプログラム番号が GM と異なる場合がある。
				if (useFirst)
				{
					p.instrument = list.front().preset;
				}
				updateName(p);
			}
		}

		int32 index(const MIDINote& n) const
		{
			return routes[n.port * 16 + n.channel];
		}

		double bpm(const uint64 tick) const
		{
			const auto map = song.tempoChanges();
			const auto it = std::ranges::upper_bound(map, tick, {}, &MIDITempoChange::tick);
			const auto us = (it == map.begin() ? 500000u : (it - 1)->microsecondsPerQuarter);
			return 600000.0 * speed / us;
		}

		void fitKeys()
		{
			low = 36;
			high = 84;
			for (const auto& n : song.notes())
			{
				const int32 key = Clamp(n.key + (n.channel == 9 ? 0 : transpose), 0, 127);
				low = Min(low, (key / 12) * 12);
				high = Max(high, Min(127, ((key + 11) / 12) * 12));
			}
		}

		void updateName(Part& part) const
		{
			const auto list = font.presets();
			auto preset = part.instrument.value_or(part.first);
			if (!part.instrument && !font.hasPreset(preset)) { preset.bank = part.channel == 9 ? 128 : 0; }
			const auto it = std::ranges::find(list, preset, &SoundFontPresetInfo::preset);
			part.name = it != list.end() ? it->name : Format(U"Program ", preset.program);
		}

		auto render() const
		{
			const bool anySolo = std::ranges::any_of(parts, &Part::solo);
			MIDIRenderOptions options;
			options.tempoScale = speed / 100.0;
			options.transpose = transpose;
			options.tail = SoundFontTail::Fixed(650ms);
			options.gain = 1.0;
			if (looping) { options.loop = MIDILoop::ForPlayback(region); }
			for (const auto& p : parts)
			{
				options.channels.push_back({ .port = p.port, .channel = p.channel,
					.preset = p.instrument, .mute = p.mute || (anySolo && !p.solo) });
			}
			auto audio = font.renderMIDI(song, options);
			if (audio)
			{
				float peak = 0;
				for (const auto& sample : audio->wave)
				{
					peak = Max(peak, Max(std::abs(sample.left), std::abs(sample.right)));
				}
				if (peak > 0.94f)
				{
					const float trim = 0.94f / peak;
					for (auto& sample : audio->wave)
					{
						sample.left *= trim;
						sample.right *= trim;
					}
				}
			}
			return audio;
		}
	};

	// ── 音声と波形表示の準備

	constexpr double LookAhead = 4.0; // ピアノロールに表示する秒数
	using Overview = std::array<float, 278>;

	struct Request
	{
		Session next;
		FilePath midi, bank;
		bool resume = false;

		bool loading() const { return !midi.empty() || !bank.empty(); }
	};

	struct Prepared
	{
		Session session;
		MIDIRenderResult audio;
		MIDITimeline display;
		Overview peaks{};
	};

	using Preparation = Result<Prepared, String>;

	// 合成にはリクエスト内のデータだけを使う。AudioTrack と UI はメインスレッドで扱う。
	Preparation Prepare(Request request)
	{
		auto& next = request.next;
		if (!request.bank.empty())
		{
			auto font = SoundFont::Load(request.bank);
			if (!font) { return Err{ font.error().message }; }
			next.font = std::move(*font);
			next.bank = FileSystem::FileName(request.bank);
			next.resetInstruments();
		}
		if (!request.midi.empty())
		{
			auto song = MIDISequence::Load(request.midi);
			if (!song) { return Err{ song.error().message }; }
			next = Session{ std::move(*song), next.font, FileSystem::BaseName(request.midi), next.bank };
		}
		if (next.parts.empty()) { return Err{ String{ U"No note events in this MIDI file" } }; }
		auto result = next.render();
		if (!result) { return Err{ result.error().message }; }
		if (!result->scoreEndFrame) { return Err{ String{ U"Score is shorter than one frame" } }; }

		auto view = result->timeline;
		if (const auto range = result->loopInfo)
		{
			const uint64 count = 1 + static_cast<uint64>(LookAhead * view.sampleRate()) / (range->end - range->begin);
			const auto preview = view.withLoop({ range->begin, range->end }, count);
			if (!preview) { return Err{ preview.error().message }; }
			view = *preview;
		}
		Overview peaks{};
		for (uint64 i = 0; i < result->scoreEndFrame; ++i)
		{
			const auto& sample = result->wave[i];
			auto& bin = peaks[i * peaks.size() / result->scoreEndFrame];
			bin = Max(bin, Max(std::abs(sample.left), std::abs(sample.right)));
		}
		next.fitKeys();
		return Prepared{ std::move(next), std::move(*result), std::move(view), peaks };
	}

	// ── 非同期レンダリングと再生の切り替え

	struct Player
	{
		Session session;
		AudioTrack track;
		MIDITimeline source, display;
		Optional<AudioLoopInfo> loop;
		double volume = 0.72;
		String notice;
		double remaining = 0;
		bool offline = false;
		uint64 videoFrame = 0;
		uint64 length = 0;
		Overview peaks{};
		static constexpr uint64 Rate = 48000;
		static constexpr double Horizon = LookAhead;

		explicit Player(Session initial) : session{ std::move(initial) } {}

		bool message(String text)
		{
			Logger << text;
			notice = std::move(text);
			remaining = 3.0;
			return false;
		}

		uint64 position() const
		{
			return offline ? videoFrame * (Rate / 60) : track.positionFrames();
		}

		uint64 tick(const uint64 frame) const
		{
			return session.song.tickAtTime(Duration{ (frame / double(Rate)) * (session.speed / 100.0) });
		}

		bool playing() const
		{
			return offline || track.isPlaying();
		}

		// 実行中の AsyncTask を上書きすると完了待ちが発生する。再生用の合成は同時に 1 件だけ進め、
		// 操作中の最新設定を表示と次の合成に使う。
		Optional<Request> pending;
		AsyncTask<Preparation> worker;
		AsyncTask<String> exporting;
		bool queued = false;
		std::chrono::steady_clock::time_point startAfter{};

		bool loading() const { return pending && pending->loading(); }

		const Session& settings() const
		{
			return (pending && !loading()) ? pending->next : session;
		}

		void edit(Session next)
		{
			// 最初のクリックはすぐに反映し、続く連打はまとめて処理する。
			startAfter = std::chrono::steady_clock::now() + (pending ? 65ms : 0ms);
			pending.emplace(Request{ std::move(next) });
			queued = true;
		}

		bool install(Preparation prepared, bool restart, bool resume)
		{
			if (!prepared) { return message(prepared.error()); }
			auto& next = prepared->session;
			auto& audio = prepared->audio;
			const auto range = audio.loopInfo;
			if (offline)
			{
				if (FileSystem::Exists(U"preview.wav") || FileSystem::Exists(U"preview.mid")
					|| !audio.wave.saveWAV(U"preview.wav") || !next.song.save(U"preview.mid"))
				{
					return message(U"Use a new output directory for capture");
				}
			}
			const uint64 newLength = audio.wave.size();
			AudioTrack replacement{ std::move(audio.wave) };
			if (!replacement || !replacement.setVolume(volume)
				|| (range && !replacement.setLoopFrames(range->begin, range->end)))
			{
				return message(U"Could not prepare the audio track");
			}

			// 合成中の一時停止やシークも引き継ぐため、切り替え直前の状態を使う。
			const bool active = track.isPlaying();
			const uint64 current = position();
			const uint64 end = source.scoreEndFrame();
			uint64 frame = 0;
			if (!restart && current < length)
			{
				// テンポに合わせて伸縮するのは譜面の部分だけ。曲末の余韻は実時間で扱う。
				frame = current < end ? (current * session.speed + next.speed / 2) / next.speed
					: audio.scoreEndFrame + (current - end);
				frame = Min(frame, newLength);
			}
			if (range && frame >= range->end) { frame = range->begin; }
			if (frame && !replacement.seekFrame(frame)) { return message(U"Could not seek"); }
			const bool fading = active && track.crossfadeTo(replacement, 12ms);
			if (!offline && !fading && (restart || active || resume) && !replacement.play())
			{
				return message(U"Could not start playback");
			}
			if (track && !fading) { track.stop(); }
			session = std::move(next);
			source = std::move(audio.timeline);
			display = std::move(prepared->display);
			loop = range;
			track = std::move(replacement);
			length = newLength;
			peaks = prepared->peaks;
			if (audio.scheduledNoteCount < audio.requestedNoteCount)
			{
				message(Format(audio.requestedNoteCount - audio.scheduledNoteCount, U" unmatched notes skipped"));
			}
			return true;
		}

		void resumePrevious(bool wasPlaying)
		{
			if (wasPlaying && !track.play()) { message(U"Could not resume playback"); }
		}

		void update(bool scrubbing)
		{
			if (exporting.isReady())
			{
				try { message(exporting.get()); }
				catch (const std::exception&) { message(U"Could not export WAV"); }
			}
			// 波形をドラッグしている間は再生用トラックの差し替えを待つ。
			if (scrubbing || (worker.isValid() && !worker.isReady())) { return; }
			if (!pending || queued)
			{
				// 完了後なら、取り消した結果や古い設定の結果を待たずに破棄できる。
				if (worker.isValid()) { worker = {}; }
				if (!pending || std::chrono::steady_clock::now() < startAfter) { return; }
			}
			const bool resume = pending->resume;
			try
			{
				if (queued)
				{
					worker = Async(Prepare, *pending);
					queued = false;
					return;
				}
				const bool restart = !pending->midi.empty();
				pending.reset();
				if (!install(worker.get(), restart, resume)) { resumePrevious(resume); }
			}
			catch (const std::exception&)
			{
				pending.reset();
				queued = false;
				message(U"Could not prepare playback");
				resumePrevious(resume);
			}
		}

		void seek(uint64 frame) const
		{
			if (loop) { frame = Min(frame, loop->end - 1); }
			track.seekFrame(Min(frame, length));
		}

		void toggle()
		{
			if (playing()) { track.pause(); }
			else if (!track.play()) { message(U"Playback unavailable"); }
		}

		void open(FilePath midi, FilePath sf2, bool resume)
		{
			// 新しい演奏の準備ができるまで、元の曲と設定を残しておく。
			Request request{ settings(), std::move(midi), std::move(sf2), resume };
			pending.emplace(std::move(request));
			queued = true;
			startAfter = {};
		}

		void cancelLoad()
		{
			if (!loading()) { return; }
			const bool resume = pending->resume;
			pending.reset();
			queued = false;
			resumePrevious(resume);
		}

		template <class Choose>
		bool chooseFile(bool midi, Choose choose)
		{
			const bool resume = track.isPlaying();
			if (resume && !track.pause()) { return message(U"Could not pause playback"); }
			const auto path = choose();
			if (!path)
			{
				resumePrevious(resume);
				return false;
			}
			open(midi ? *path : FilePath{}, midi ? FilePath{} : *path, resume);
			return true;
		}

		void exportWave()
		{
			if (exporting.isValid()) { return; }
			if (const auto path = Dialog::SaveFile({ .filters = { FileDialogFilter::WAV() },
				.defaultFileName = session.title + U".wav" }))
			{
				// 書き出し開始時の設定を使い、その後の再生操作とは独立させる。
				try
				{
					exporting = Async([](const Session& song, const FilePath& file) -> String
					{
						const auto audio = song.render();
						if (!audio) { return audio.error().message; }
						return audio->wave.saveWAV(file) ? U"Exported one pass with release tail" : U"Could not write WAV";
					}, settings(), *path);
				}
				catch (const std::exception&) { message(U"Could not start WAV export"); }
			}
		}
	};

	// ── 再生位置に同期するピアノロールと鍵盤

	constexpr double Width = 1536, Height = 864;
	constexpr double Split = 1184, Header = 80, KeysY = 606, DeckY = 726;
	constexpr ColorF Paper{ U"#F2F3FC" }, Dim{ U"#979EB9" }, Hairline{ U"#2B2E42" };
	constexpr ColorF Panel{ U"#171A29" }, Accent{ U"#AB99FF" }, Violet{ U"#886BF9" };
	constexpr ColorF Tones[] = {
		ColorF{ U"#51E7CE" }, ColorF{ U"#F795B7" }, ColorF{ U"#AB91FF" }, ColorF{ U"#FFBA72" },
		ColorF{ U"#5FB6FF" }, ColorF{ U"#C6EF8E" }, ColorF{ U"#F77784" }, ColorF{ U"#70D6FF" }
	};

	ColorF Tint(int32 index)
	{
		return Tones[index % std::size(Tones)];
	}

	struct Art
	{
		Font body{ FontMethod::MSDF, 38, Typeface::Medium };
		Font bold{ FontMethod::MSDF, 40, Typeface::Bold };
		Font digits{ FontMethod::MSDF, 40, Typeface::Oxanium_ExtraBold };
		Texture glow{ ProceduralImage::v1::SoftDot(128) };
		Texture sparkle{ ProceduralImage::v1::Sparkle(64, { .color = Palette::White, .rayWidthScale = 2.4 }) };
		Texture mute{ 0xF0581_icon, 22 }; // volume-off
		Texture solo{ 0xF02CB_icon, 22 }; // headphones
		Texture loopStart{ 0xF0798_icon, 22 }; // arrow-expand-right

		void left(StringView s, double size, double x, double y, ColorF c = Paper) const
		{
			body(s).draw(size, Anchor::MiddleLeft, x, y, c);
		}

		void label(StringView s, double size, double x, double y, ColorF c = Paper) const
		{
			bold(s).draw(size, Anchor::MiddleLeft, x, y, c);
		}

		void halo(double x, double y, double w, double h, ColorF color) const
		{
			glow.resized(w, h).drawAt(x, y, color);
		}
	};

	bool Black(int32 key) { return ((0x54A >> (key % 12)) & 1) != 0; }

	struct Key
	{
		double x = 0;
		ColorF color{ 0 };
		double pressed = 0;
	};

	// 音符と鍵盤には同じ白鍵・黒鍵の配置を使う。
	struct Roll
	{
		std::array<Key, 128> keys{};
		std::array<double, 4096> activity{};
		double white = 0;

		void layout(const Session& s)
		{
			int32 count = 0;
			for (int32 k = s.low; k <= s.high; ++k) { count += !Black(k); }
			white = Split / count;
			double x = 0;
			for (int32 k = s.low; k <= s.high; ++k)
			{
				keys[k] = { x + (Black(k) ? 0.0 : white / 2) };
				if (!Black(k)) { x += white; }
			}
			activity.fill(0);
		}

		void backdrop(const Art& art, const Player& p, uint64 frame) const
		{
			const auto& s = p.session;
			RectF{ 0, Header, Split, KeysY - Header }.draw(Arg::top = ColorF{ U"#0E101D" }, Arg::bottom = ColorF{ U"#1C2037" });
			art.halo(560, 430, 1380, 820, Violet.withAlpha(0.09));
			for (int32 k = s.low; k <= s.high; ++k)
			{
				const double x = keys[k].x;
				if (Black(k))
				{
					RectF{ x - white * 0.31, Header, white * 0.62, KeysY - Header }.draw(ColorF{ 0, 0.12 });
				}
				else if (k % 12 == 0)
				{
					RectF{ x - white / 2, Header, 1, KeysY - Header }.draw(ColorF{ 0.78, 0.82, 1, 0.11 });
				}
			}

			// 拍の補助線も音符と同じ位置でループさせる。
			const uint64 ppq = s.song.ticksPerQuarterNote();
			const uint64 future = static_cast<uint64>(p.Horizon * p.Rate);
			size_t budget = 160;
			double lastY = KeysY + 10;
			for (const auto segment : p.display.segments({ frame, frame + future }))
			{
				const auto span = segment.originalFrames;
				const uint64 start = p.tick(span.begin) / ppq;
				for (uint64 beat = start; budget && beat * ppq <= s.song.endTick(); ++beat)
				{
					const uint64 at = p.source.frameAtTick(beat * ppq);
					if (at >= span.end) { break; }
					--budget;
					if (at < span.begin) { continue; }
					const uint64 offset = segment.outputBegin - frame + at - span.begin;
					const double y = KeysY - (KeysY - Header) * offset / future;
					if (lastY - y < 8) { continue; }
					lastY = y;
					const bool strong = ((beat % 4) == 0);
					RectF{ 0, y, Split, 1 }.draw(ColorF{ 0.77, 0.82, 1, strong ? 0.16 : 0.057 });
					if (strong && (Header + 25 < y))
					{
						art.body(beat + 1).drawAt(13, 20, y - 12, Dim);
					}
				}
				if (!budget || (span.end - span.begin < 128)) { break; }
			}
		}

		void notes(const Art& art, const Player& p, uint64 frame)
		{
			const auto& s = p.session;
			const bool ended = p.track.state() == AudioTrack::State::Ended;
			const auto y = [](Duration dt) { return KeysY - dt.count() * (KeysY - Header) / Player::Horizon; };
			for (const auto n : p.display.notesAround(frame, 0s, Duration{ p.Horizon }))
			{
				const int32 i = s.index(n.note);
				const ColorF c = Tint(i);
				auto& key = keys[n.key];
				const double x = key.x;
				const double w = white * (Black(n.key) ? 0.53 : 0.74);
				const double start = Min(KeysY, y(n.startOffset));
				const double up = Max(Header, y(n.keyUpOffset));
				const double held = Max(Header, y(n.holdEndOffset));
				const bool down = n.isKeyDown();
				const bool sustain = n.isPedalHeld();
				if (!ended && (down || sustain))
				{
					const double weight = down ? 1.0 : 0.36;
					if (weight > key.pressed)
					{
						key.color = c;
						key.pressed = weight;
					}
					activity[i] = Max(activity[i], weight * n.note.velocity / 110.0);
				}

				if (held < Min(up, KeysY))
				{
					RectF{ x - w * 0.15, held, w * 0.30, Min(up, KeysY) - held }.rounded(3).draw(c.withAlpha(0.40));
				}
				if (up >= start) { continue; }
				const double h = Max(2.0, start - up - (down ? 0.0 : 2.5));
				const double r = Min(6.0, w * 0.24);
				const auto bar = RectF{ x - w * 0.5, up, w, h }.rounded(r);
				const auto light = c.lerp(Paper, down ? 0.48 : 0.19);
				const auto dark = c.lerp(ColorF{ U"#302340" }, down ? 0.02 : (0.42 - n.note.velocity * 0.0024));
				if (down) { art.halo(x, start - h * 0.45, 3.4 * w, h + 90, c.withAlpha(0.46)); }
				bar.draw(Arg::top = dark, Arg::bottom = light);
				bar.drawFrame(1, c.lerp(Paper, 0.6).withAlpha(0.72));
				if (h > 10 && w > 10)
				{
					RectF{ x - w / 2 + 3, up + 4, 1.5, h - 8 }.rounded(0.75).draw(ColorF{ 1, 0.31 });
				}
			}
			// 同じ tick で発音と消音が起きても打鍵が見えるようにする。
			for (const auto hit : p.display.attacksIn({ frame, frame + static_cast<uint64>(p.Horizon * p.Rate) }))
			{
				const double yy = y(Duration{ (hit.frame - frame) / double(p.Rate) });
				const double w = white * (Black(hit.key) ? 0.41 : 0.58);
				RectF{ keys[hit.key].x - w / 2, yy - 3.8, w, 1.7 }.rounded(0.8).draw(Tint(s.index(hit.note)).lerp(Paper, 0.72));
			}
		}

		void piano(const Art& art, const Player& p) const
		{
			const auto& s = p.session;
			constexpr double H = DeckY - KeysY;
			RectF{ 0, KeysY, Split, H }.draw(ColorF{ U"#090B13" });
			for (const bool black : { false, true })
			{
				const double w = black ? white * 0.60 : white - 1.5;
				const double h = black ? H * 0.61 : H - 5;
				for (int32 k = s.low; k <= s.high; ++k)
				{
					if (Black(k) != black) { continue; }
					const auto [x, c, v] = keys[k];
					const auto key = RectF{ x - w / 2, KeysY - 4, w, h + 4 }.rounded(Min(5.0, w / 4));
					if (black) { key.drawShadow({ 0, 3 }, 5, 1.5, ColorF{ 0, 0.48 }); }
					const ColorF a = black ? ColorF{ U"#10121F" } : ColorF{ U"#B2BACF" };
					const ColorF b = black ? ColorF{ U"#303347" } : ColorF{ U"#FAFBFF" };
					key.draw(Arg::top = a.lerp(c, 0.9 * v), Arg::bottom = b.lerp(c, 0.83 * v));
					key.drawFrame(1.0, black ? ColorF{ 0.04, 0.92 } : ColorF{ 1.0, 0.32 });
					if (black)
					{
						RectF{ x - w / 2 + 2, KeysY + h - 8, w - 4, 5 }.rounded(2).draw(ColorF{ 0.02, 0.64 });
						RectF{ x - w / 2 + 2, KeysY + 4, 1.5, h - 16 }.draw(ColorF{ 1.0, 0.15 });
					}
					else
					{
						RectF{ x - w / 2, KeysY + h - 6, w, 6 }.rounded(3).draw(ColorF{ 0.08, 0.11, 0.18, 0.25 });
						if (k % 12 == 0)
						{
							art.bold(U"C", (k / 12 - 1)).drawAt(Min(14.0, white * 0.50), x, KeysY + h - 21, ColorF{ U"#555C76" });
						}
					}
				}
			}
		}

		static constexpr double MaxDelay = 0.09, MaxLifetime = 0.56; // 秒

		void drawStars(const Art& art, const MIDIAttack& hit, double age, ColorF color) const
		{
			const double strength = hit.note.velocity / 127.0;
			const double energy = 0.72 + 0.50 * strength;
			const double radius = Min(10.0, white * (Black(hit.key) ? 0.18 : 0.26));
			const int32 count = 6 + static_cast<int32>(7 * strength);

			// 打鍵ごとに散り方を変え、シークや一時停止では同じ星を再現する。
			const auto id = hit.note.onEvent;
			PRNG::SplitMix64 seeds{ (uint64{ id.track } << 32) | id.index };
			for (int32 i = 0; i < count; ++i)
			{
				// 先に消えた粒を飛ばしても、後続の粒の乱数がずれないようにする。
				PRNG::SplitMix64 rng{ seeds() };
				const bool star = (i % 3 == 0);
				const double x = keys[hit.key].x + Random(-radius, radius, rng);
				const double y = KeysY - 5 - Random(3.0, rng);
				const double t = age - Random(MaxDelay, rng);
				const double u = t / Random(0.25, star ? MaxLifetime : 0.43, rng);
				if (u < 0 || 1 <= u) { continue; }

				const double spread = 1 - std::exp(-Random(7.0, 12.0, rng) * t);
				const double direction = (i % 2 ? 1.0 : -1.0);
				const double px = x + direction * Random(10.0, 50.0, rng) * spread;
				const double py = y - energy * (Random(12.0, 66.0, rng) * spread + t * 23);

				// 星と小さな光点がそれぞれ異なる時刻に瞬く。
				const double peak = Random(0.24, 0.52, rng);
				const double v = (u - peak) / Random(0.105, 0.205, rng);
				const double pulse = std::exp(-v * v);
				const double alpha = (1 - u * u) * (0.54 + 0.46 * pulse);
				if (star)
				{
					const double size = (11 + 22 * pulse) * Random(0.65, 1.18, rng);
					art.halo(px, py, size, size, color.withAlpha(0.87 * alpha));
					art.sparkle.resized(size, size * 1.15).rotated(Random(-0.32, 0.32, rng)).drawAt(px, py, ColorF{ 1, alpha });
				}
				const double dot = Random(5.0, 9.0, rng) * (1 - u * 0.54);
				art.halo(px, py, dot, dot, ColorF{ 1, alpha });
			}
		}

		void light(const Art& art, const Player& p, uint64 frame) const
		{
			RectF{ 0, KeysY - 4, Split, 6 }.draw(ColorF{ U"#090C16" });
			RectF{ 0, KeysY - 3, Split, 1.5 }.draw(Accent.withAlpha(0.9));
			for (int32 k = p.session.low; k <= p.session.high; ++k)
			{
				const auto& [x, c, v] = keys[k];
				if (v <= 0) { continue; }
				art.halo(x, KeysY - 4, 176, 100, c.withAlpha(v * 0.74));
				art.halo(x, KeysY - 2, 125, 16, ColorF{ 1, v });
				art.sparkle.resized(51, 45).drawAt(x, KeysY - 3, ColorF{ 1, v });
			}
			constexpr uint64 window = static_cast<uint64>((MaxDelay + MaxLifetime) * Player::Rate);
			for (const auto hit : p.display.attacksIn({ frame - Min(frame, window), frame + 1 }))
			{
				const double age = (frame - hit.frame) / double(p.Rate);
				drawStars(art, hit, age, Tint(p.session.index(hit.note)));
			}
		}

		void draw(const Art& art, const Player& p, uint64 frame)
		{
			layout(p.session);
			backdrop(art, p, frame);
			notes(art, p, frame);
			RectF{ 0, Header, Split, 48 }.draw(Arg::top = ColorF{ U"#0D0F1E", 0.83 }, Arg::bottom = ColorF{ 0, 0 });
			piano(art, p);
			light(art, p, frame);
		}
	};

	// ── ファイル選択、ミキサー、再生操作

	constexpr RectF OpenButton{ 1186, 19, 146, 42 }, ExportButton{ 1346, 19, 162, 42 };
	constexpr RectF BankButton{ 1212, 525, 296, 49 };
	constexpr RectF Progress{ 36, 734, 1112, 48 };
	constexpr RectF Volume{ 1258, 785, 185, 32 };
	constexpr double PlayY = 816;
	constexpr double RowY(int32 i) { return 192 + 82 * i; }
	constexpr double SettingY(int32 i) { return 622 + 64 * i; }

	constexpr RectF Box(double x, double y, double w = 34, double h = 34)
	{
		return { x - w / 2, y - h / 2, w, h };
	}

	constexpr RectF Instrument(int32 row) { return Box(1307, RowY(row), 194, 58); }
	constexpr RectF Mute(int32 row) { return Box(1435, RowY(row), 44, 50); }
	constexpr RectF Solo(int32 row) { return Box(1486, RowY(row), 44, 50); }
	constexpr RectF Step(int32 row, int32 sign) { return Box(1428 + 62 * sign, SettingY(row)); }
	constexpr RectF LoopButtons[] = {
		Box(453, PlayY, 44, 40), Box(922, PlayY, 92, 38), Box(1023, PlayY, 90, 38), Box(1113, PlayY, 70, 38)
	};

	Optional<FilePath> ChooseBank()
	{
		return Dialog::OpenFile({ .filters = { { U"SoundFont", { U"sf2" } } }, .title = U"Open SoundFont" });
	}

	String Clip(const Art& art, String name, double size, double width)
	{
		if (art.bold(name).region(size).w <= width) { return name; }
		while (name.size() && (art.bold(name).region(size).w > width - size)) { name.pop_back(); }
		return name + U"…";
	}

	struct Controls
	{
		int32 page = 0;
		int32 selected = -1;
		int32 instrumentPage = 0;
		bool sliding = false;
		bool scrubbing = false;
		uint64 scrubFrame = 0;

		// 連続した変更が一度に反映されるまで、押したボタンをページごとに覚えておく。
		struct PendingButton
		{
			RectF box;
			int32 page;
		};
		Array<PendingButton> waiting;

		void edit(Player& p, Session&& next, RectF box, int32 onPage = -1)
		{
			if (!p.pending) { waiting.clear(); }
			if (std::ranges::none_of(waiting, [&](const PendingButton& b) { return b.page == onPage && b.box == box; }))
			{
				waiting.push_back({ box, onPage });
			}
			p.edit(std::move(next));
		}

		bool hot(RectF rect) const
		{
			if (selected >= 0 || !rect.mouseOver()) { return false; }
			Cursor::RequestStyle(CursorStyle::Hand);
			return true;
		}

		void changeLoop(Player& p, int32 which)
		{
			auto next = p.settings();
			auto& r = next.region;
			const auto at = p.tick(p.position());
			if (which == 0) { next.looping = !next.looping; }
			else
			{
				next.looping = true;
				if (which == 1) { r.begin = at; }
				if (which == 2) { r.end = at; }
				if (which == 3) { r = { 0, next.song.endTick() }; }
			}
			if (r.begin >= r.end) { p.message(U"Set the loop start before the end"); return; }
			const auto& current = p.settings();
			if (next.looping == current.looping && r.begin == current.region.begin && r.end == current.region.end) { return; }
			edit(p, std::move(next), LoopButtons[which]);
		}

		void selectInstrument(Player& p)
		{
			const int32 last = static_cast<int32>(p.session.font.presets().size()) / 10;
			if (const auto dy = Mouse::Wheel())
			{
				instrumentPage = Clamp(instrumentPage + (dy > 0 ? 1 : -1), 0, last);
			}
			if (!MouseL.down()) { return; }
			if (Box(886, 189).mouseOver()) { instrumentPage = Max(0, instrumentPage - 1); return; }
			if (Box(934, 189).mouseOver()) { instrumentPage = Min(last, instrumentPage + 1); return; }
			for (int32 row = 0; row < 10; ++row)
			{
				const int32 i = 10 * instrumentPage + row - 1;
				if (i >= static_cast<int32>(p.session.font.presets().size())) { break; }
				if (!Box(768, 247 + 47 * row, 440, 45).mouseOver()) { continue; }
				auto next = p.settings();
				auto& part = next.parts[selected];
				if (i < 0) { part.instrument.reset(); }
				else { part.instrument = next.font.presets()[i].preset; }
				if (part.instrument == p.settings().parts[selected].instrument) { break; }
				next.updateName(part);
				edit(p, std::move(next), Instrument(selected % 4), page);
				break;
			}
			selected = -1;
		}

		void input(Player& p)
		{
			p.remaining -= Scene::DeltaTime();
			if (p.offline) { return; }
			if (p.loading())
			{
				if (Box(1142, 40).leftClicked()) { p.cancelLoad(); }
				return;
			}
			if (selected >= 0) { selectInstrument(p); return; }
			if (DragDrop::HasDroppedFilePaths())
			{
				FilePath midi, bank;
				for (const auto& file : DragDrop::ExtractDroppedFilePaths())
				{
					const auto ext = FileSystem::Extension(file.path);
					if (ext == U"mid" || ext == U"midi") { midi = file.path; }
					if (ext == U"sf2") { bank = file.path; }
				}
				if (midi.empty() && bank.empty()) { p.message(U"Drop a .mid, .midi or .sf2 file"); }
				else
				{
					const bool resume = p.track.isPlaying() && p.track.pause();
					p.open(std::move(midi), std::move(bank), resume);
					page = 0;
				}
				scrubbing = false;
				return;
			}
			if (OpenButton.leftClicked() || KeyO.down())
			{
				scrubbing = false;
				if (p.chooseFile(true, [] { return Dialog::OpenFile({ .filters = { FileDialogFilter::MIDI() } }); })) { page = 0; }
				return;
			}
			if (BankButton.leftClicked() || KeyF.down())
			{
				scrubbing = false;
				p.chooseFile(false, ChooseBank);
				return;
			}
			if (ExportButton.leftClicked() || KeyE.down()) { p.exportWave(); return; }

			if (KeySpace.down() || Circle{ 592, PlayY, 29 }.leftClicked()) { p.toggle(); }
			if (KeyHome.down()) { p.seek(0); }
			if (KeyLeft.down() || Box(523, PlayY, 42, 42).leftClicked())
			{
				const uint64 at = p.position();
				p.seek(at - Min(at, 5 * p.Rate));
			}
			if (KeyRight.down() || Box(661, PlayY, 42, 42).leftClicked()) { p.seek(p.position() + 5 * p.Rate); }
			if (KeyL.down() || LoopButtons[0].leftClicked()) { changeLoop(p, 0); }
			if (Box(728, PlayY, 40, 40).leftClicked()) { p.seek(p.loop ? p.loop->begin : 0); }
			if (KeyA.down() || LoopButtons[1].leftClicked()) { changeLoop(p, 1); }
			if (KeyB.down() || LoopButtons[2].leftClicked()) { changeLoop(p, 2); }
			if (KeyR.down() || LoopButtons[3].leftClicked()) { changeLoop(p, 3); }

			if (Progress.leftClicked()) { scrubbing = true; }
			if (scrubbing)
			{
				const double t = Clamp((Cursor::PosF().x - Progress.x) / Progress.w, 0.0, 1.0);
				scrubFrame = static_cast<uint64>(p.source.scoreEndFrame() * t);
				if (p.loop) { scrubFrame = Min(scrubFrame, p.loop->end - 1); }
				if (!MouseL.pressed()) { p.seek(scrubFrame); scrubbing = false; }
				return;
			}
			if (Volume.leftClicked()) { sliding = true; }
			if (sliding)
			{
				p.volume = Clamp((Cursor::PosF().x - Volume.x) / Volume.w, 0.0, 1.0);
				p.track.setVolume(p.volume);
				if (!MouseL.pressed()) { sliding = false; }
				return;
			}

			const int32 last = (static_cast<int32>(p.session.parts.size()) - 1) / 4;
			if (last && Box(1451, 118).leftClicked()) { page = Max(0, page - 1); }
			if (last && Box(1493, 118).leftClicked()) { page = Min(last, page + 1); }
			for (int32 row = 0; row < 4; ++row)
			{
				const int32 i = page * 4 + row;
				if (i >= static_cast<int32>(p.session.parts.size())) { break; }
				const bool mute = Mute(row).leftClicked();
				const bool solo = Solo(row).leftClicked();
				if (mute || solo)
				{
					auto next = p.settings();
					auto& part = next.parts[i];
					if (mute) { part.mute = !part.mute; if (part.mute) { part.solo = false; } }
					if (solo) { part.solo = !part.solo; if (part.solo) { part.mute = false; } }
					edit(p, std::move(next), mute ? Mute(row) : Solo(row), page);
					return;
				}
				if (Instrument(row).leftClicked())
				{
					selected = i;
					instrumentPage = 0;
					return;
				}
			}
			for (int32 row = 0; row < 2; ++row)
			{
				const int32 step = Step(row, 1).leftClicked() - Step(row, -1).leftClicked();
				if (!step) { continue; }
				auto next = p.settings();
				if (!row) { next.speed = Clamp(next.speed + step * 5, 50, 200); }
				else { next.transpose = Clamp(next.transpose + step, -12, 12); }
				if (next.speed == p.settings().speed && next.transpose == p.settings().transpose) { return; }
				edit(p, std::move(next), Step(row, step));
			}
		}

		void button(RectF box, bool active = false) const
		{
			const bool hover = hot(box);
			box.rounded(8).draw(active ? (hover ? Accent : Violet) : ColorF{ 1.0, hover ? 0.13 : 0.045 })
				.drawFrame(1, active ? Accent : ColorF{ 1, 0.095 });
		}

		void chevron(double x, double y, int32 dir) const
		{
			button(Box(x, y));
			for (int32 sign : { -1, 1 }) { Line{ x - 3 * dir, y + sign * 5, x + 2 * dir, y }.draw(2, Paper); }
		}

		void header(const Art& a, const Player& p) const
		{
			RectF{ 0, 0, Width, Header }.draw(Panel);
			RectF{ 0, Header - 1, Width, 1 }.draw(Hairline);
			for (int32 j = 0; j < 4; ++j)
			{
				const double h = std::array{ 16., 31., 23., 12. }[j];
				const double x = 34.0 + j * 9;
				RectF{ x, 40 - h / 2, 6, h }.rounded(3).draw(Arg::top = Tones[0].lerp(Accent, j / 3.0), Arg::bottom = Accent);
			}
			a.bold(U"Cadence").draw(27, Anchor::MiddleLeft, 80, 39, Paper);
			RectF{ 227, 23, 1, 34 }.draw(Hairline);

			// デモ曲のジャケットに夕暮れの海を描く。
			RectF{ 256, 17, 46, 46 }.rounded(8).draw(Arg::top = ColorF{ U"#5658D9" }, Arg::bottom = ColorF{ U"#FF9B93" });
			Circle{ 285, 36, 7 }.draw(ColorF{ U"#FFE3A8" });
			Triangle{ 256, 48, 268, 33, 290, 48 }.draw(ColorF{ U"#292D65" });
			Triangle{ 274, 48, 302, 38, 302, 48 }.draw(ColorF{ U"#434087" });
			RectF{ 256, 46, 46, 17 }.rounded(5).draw(Arg::top = ColorF{ U"#536EB9" }, Arg::bottom = ColorF{ U"#222047" });
			for (int32 j = 0; j < 4; ++j) { RectF{ 281.0 - j % 2, 47.0 + 3 * j, 10.0 - j * 2, 1 }.draw(Tones[3]); }
			a.label(Clip(a, p.session.title, 20, 570), 20, 318, 28);
			a.left(Format(p.session.song.notes().size(), U" notes   ·   ", p.session.parts.size(), U" channels"), 14, 318, 53, Dim);
			if (p.pending)
			{
				const double angle = Scene::Time() * 5;
				Circle{ 1012, 40, 8 }.drawArc(angle, 4.5, 1.2, 1.2, Accent);
				a.left(p.loading() ? U"Loading…" : U"Rendering…", 16, 1034, 40, Accent);
				if (p.loading())
				{
					button(Box(1142, 40));
					a.bold(U"×").drawAt(19, 1142, 40, Paper);
				}
			}
			button(OpenButton);
			button(ExportButton, true);
			RectF{ 1206, 35, 19, 13 }.rounded(2).drawFrame(1.7, Paper);
			Line{ 1207, 35, 1207, 31 }.draw(1.6);
			Line{ 1206, 31, 1214, 31 }.draw(1.6);
			Line{ 1214, 31, 1218, 35 }.draw(1.6);
			a.label(U"Open MIDI", 16, 1237, 40);
			Line{ 1373, 29, 1373, 42 }.draw(2.0);
			for (int32 d : { -1, 1 }) { Line{ 1373, 42, 1373.0 + d * 5, 37 }.draw(2); }
			Line{ 1364, 47, 1382, 47 }.draw(2);
			a.label(p.exporting.isValid() ? U"Exporting…" : U"Export WAV", 16, 1394, 40);
		}

		void mixer(const Art& a, const Player& p, const Roll& roll, uint64 frame) const
		{
			const auto& s = p.settings();
			RectF{ Split, Header, Width - Split, Height - Header }.draw(Panel);
			RectF{ Split, Header, 1, Height - Header }.draw(Hairline);
			a.label(U"Channels", 22, 1212, 118);
			if (s.parts.size() > 4)
			{
				a.left(Format(page + 1, U" / ", (s.parts.size() + 3) / 4), 14, 1368, 118, Dim);
				chevron(1451, 118, -1);
				chevron(1493, 118, 1);
			}
			else
			{
				// ミキサーのフェーダーを描く。
				for (int32 j = 0; j < 3; ++j)
				{
					const double y = 111 + j * 7;
					Line{ 1484, y, 1506, y }.draw(1.7, Dim);
					Circle{ 1489.0 + (j % 2) * 11, y, 2.9 }.draw(Paper);
				}
			}
			const bool anySolo = std::ranges::any_of(s.parts, &Part::solo);
			for (int32 row = 0; row < 4; ++row)
			{
				const int32 i = 4 * page + row;
				if (i >= static_cast<int32>(s.parts.size())) { break; }
				const auto& part = s.parts[i];
				const double y = RowY(row);
				const auto color = Tint(i);
				const bool quiet = part.mute || (anySolo && !part.solo);
				const bool hover = hot(Instrument(row));
				RectF{ 1212, y - 41, 296, 1 }.draw(Hairline);
				Box(1232, y, 40, 44).rounded(10).draw(color.withAlpha(hover ? 0.25 : 0.13));
				a.digits(part.channel < 9 ? U"0" : U"", part.channel + 1).drawAt(18, 1232, y, color);
				a.label(Clip(a, part.name, 16, 117), 16, 1264, y - 11, quiet ? Dim : (hover ? color : Paper));
				Line{ 1386, y - 13, 1391, y - 8 }.draw(1.6, Dim);
				Line{ 1391, y - 8, 1396, y - 13 }.draw(1.6, Dim);
				for (int32 j = 0; j < 19; ++j)
				{
					const bool on = !quiet && (j < roll.activity[i] * 19);
					RectF{ 1264.0 + 7 * j, y + 10, 5, 7 }.rounded(1.5).draw(color.withAlpha(on ? 0.94 : 0.14));
				}
				const auto toggle = [&](RectF box, const Texture& icon, StringView label, bool on, ColorF fill)
				{
					const bool hover = hot(box);
					const ColorF ink = on ? Panel : Paper;
					box.rounded(9).draw(on ? fill : ColorF{ 1.0, hover ? 0.14 : 0.055 })
						.drawFrame(1, ColorF{ 1.0, 0.08 });
					icon.drawAt(box.center().x, y - 8, ink);
					a.bold(label).drawAt(13, box.center().x, y + 11, ink);
				};
				toggle(Mute(row), a.mute, U"Mute", part.mute, Tones[1]);
				toggle(Solo(row), a.solo, U"Solo", part.solo, Tones[3]);
			}

			RectF{ Split, 480, Width - Split, 1 }.draw(Hairline);
			a.label(U"SoundFont", 16, 1212, 506, Dim);
			button(BankButton);
			for (int32 j = 0; j < 3; ++j)
			{
				RectF{ 1230, 541.0 + j * 6, 19, 3 }.rounded(1.5).draw(Accent);
			}
			a.label(Clip(a, s.bank, 16, 206), 16, 1262, 549);
			Line{ 1482, 544, 1488, 550 }.draw(2, Dim);
			Line{ 1488, 550, 1482, 556 }.draw(2, Dim);

			for (int32 row = 0; row < 2; ++row)
			{
				const double y = SettingY(row);
				a.label(row ? U"Transpose" : U"Tempo", 16, 1212, y);
				Box(1428, y, 160, 41).rounded(9).draw(ColorF{ 0, 0.18 }).drawFrame(1, Hairline);
				for (int32 sign : { -1, 1 })
				{
					const auto box = Step(row, sign);
					const double x = box.center().x;
					const auto c = hot(box) ? Paper : Dim;
					Line{ x - 5, y, x + 5, y }.draw(2, c);
					if (sign > 0) { Line{ x, y - 5, x, y + 5 }.draw(2, c); }
				}
				const auto value = row ? Format((s.transpose > 0 ? U"+" : U""), s.transpose, U" st")
					: Format(Math::Round(s.bpm(p.tick(frame))), U" bpm");
				a.bold(value).drawAt(16, 1428, y, Paper);
			}
			RectF{ Split, DeckY, Width - Split, 1 }.draw(Hairline);
			a.label(U"Master volume", 16, 1212, 761, Dim);
			RectF{ 1214, 797, 7, 9 }.draw(Paper);
			Triangle{ 1214, 801, 1228, 791, 1228, 812 }.draw(Paper);
			Circle{ 1226, 801, 11 }.drawArc(0.87, 1.4, 0.9, 0.9, Paper);
			Circle{ 1226, 801, 16 }.drawArc(0.87, 1.4, 0.9, 0.9, Paper);
			Box(1350.5, 801, 185, 5).rounded(2.5).draw(Hairline);
			RectF{ Volume.x, 798.5, Volume.w * p.volume, 5 }.rounded(2.5).draw(Accent);
			Circle{ Volume.x + Volume.w * p.volume, 801, hot(Volume) ? 9.0 : 7.0 }.draw(Paper);
			a.bold(Math::Round(p.volume * 100), U"%").draw(16, Anchor::MiddleRight, 1508, 801, Paper);
		}

		void deck(const Art& a, const Player& p, uint64 frame) const
		{
			RectF{ 0, DeckY, Split, Height - DeckY }.draw(Panel);
			const double end = double(p.source.scoreEndFrame());
			const auto xAt = [&](uint64 f) { return Progress.x + Progress.w * Min(1.0, f / end); };
			const double x = xAt(frame);
			const double y = Progress.center().y;
			for (size_t j = 0; j < p.peaks.size(); ++j)
			{
				const double xx = Progress.x + 2 + 4 * j;
				const double h = 3 + 33 * std::sqrt(p.peaks[j]);
				Box(xx, y, 2.6, h).rounded(1.3).draw(xx < x ? Accent : ColorF{ U"#494D68" });
			}
			const auto& s = p.settings();
			const bool hasStart = s.region.begin != 0;
			const bool hasEnd = s.region.end != s.song.endTick();
			if (s.looping && (hasStart || hasEnd))
			{
				// 設定直後の区間を、現在表示している波形の時間軸に重ねる。
				const double start = xAt(p.source.frameAtTick(s.region.begin));
				const double stop = xAt(p.source.frameAtTick(s.region.end));
				RectF{ start, y - 20, stop - start, 40 }.draw(Accent.withAlpha(0.14));
				for (const double edge : { start, stop }) { Box(edge, y, 2, 40).draw(Accent); }
				Triangle{ start, y - 20, start + 9, y - 20, start, y - 11 }.draw(Accent);
				Triangle{ stop, y - 20, stop - 9, y - 20, stop, y - 11 }.draw(Accent);
			}
			Line{ x, y - 18, x, y + 18 }.draw(2.0, Paper);
			Circle{ x, y, hot(Progress) ? 7.0 : 5.0 }.draw(Paper);
			const auto time = [](uint64 f) { return FormatTime(Duration{ f / double(Player::Rate) }, U"mm:ss"); };
			a.digits(time(frame)).draw(25, Anchor::MiddleLeft, 36, PlayY, Paper);
			a.left(U"/", 20, 124, PlayY, Dim);
			a.digits(time(p.source.scoreEndFrame())).draw(19, Anchor::MiddleLeft, 145, PlayY, Dim);

			const ColorF repeat = s.looping ? Accent : Dim;
			if (hot(LoopButtons[0]) || s.looping) { LoopButtons[0].rounded(10).draw(Accent.withAlpha(0.12)); }
			for (int32 d : { -1, 1 })
			{
				const double yy = PlayY - d * 7, xx = 453 + d * 10;
				Line{ 453.0 - d * 10, yy, xx, yy }.draw(2, repeat);
				Line{ 453.0 - d * 10, yy, 453.0 - d * 10, yy + d * 8 }.draw(2, repeat);
				Triangle{ xx + d * 3, yy, xx - d * 3, yy - 5, xx - d * 3, yy + 5 }.draw(repeat);
				const double cx = 592 + d * 69;
				const auto c = hot(Box(cx, PlayY, 42, 42)) ? Accent : Paper;
				Triangle{ cx + d * 6, PlayY, cx - d * 7, PlayY - 9, cx - d * 7, PlayY + 9 }.draw(c);
				Box(cx + d * 9, PlayY, 3, 18).rounded(1).draw(c);
			}
			Circle{ 592, PlayY, 29 }.draw(Arg::top = hot(Box(592, PlayY, 57, 57)) ? Paper : Accent, Arg::bottom = Violet);
			if (p.playing())
			{
				for (int32 d : { -1, 1 }) { Box(592 + d * 5, PlayY, 5.5, 20).rounded(1.6).draw(); }
			}
			else { Triangle{ 586, PlayY - 11, 586, PlayY + 11, 604, PlayY }.draw(); }
			const auto home = hot(Box(728, PlayY, 40, 40)) ? Accent : Dim;
			Circle{ 728, PlayY, 10 }.drawArc(0, 5.15, 1, 1, home);
			Triangle{ 724, PlayY - 10, 731, PlayY - 15, 731, PlayY - 5 }.draw(home);
			a.left(U"Loop", 15, 823, PlayY, Dim);
			for (int32 j = 1; j <= 2; ++j)
			{
				const auto box = LoopButtons[j];
				const bool active = s.looping && (j == 1 ? hasStart : hasEnd);
				button(box, active);
				a.loopStart.mirrored(j == 2).drawAt(box.center().x - 21, PlayY, Paper);
				a.bold(j == 1 ? U"Start" : U"End").drawAt(15, box.center().x + 13, PlayY, Paper);
			}
			button(LoopButtons[3]);
			a.bold(U"Reset").drawAt(15, LoopButtons[3].center(), Paper);
		}

		void overlay(const Art& a, const Player& p) const
		{
			// ボタンの内容を隠さず、合成や読み込みが終わるまで右上に印を出す。
			const auto busy = [](RectF box)
			{
				box.rounded(8).drawFrame(1.5, Accent);
				const Vec2 center{ box.x + box.w - 3, box.y + 3 };
				Circle{ center, 10 }.draw(Panel);
				Circle{ center, 6 }.drawFrame(2, Hairline);
				Circle{ center, 6 }.drawArc(LineCap::Round, Scene::Time() * 6, 4.3, 1.2, 1.2, Tones[0]);
			};
			if (p.pending)
			{
				if (!p.pending->midi.empty()) { busy(OpenButton); }
				if (!p.pending->bank.empty()) { busy(BankButton); }
				if (!p.loading())
				{
					for (const auto& b : waiting) { if (b.page < 0 || b.page == page) { busy(b.box); } }
				}
			}
			if (p.exporting.isValid()) { busy(ExportButton); }
			if (selected >= 0)
			{
				RectF{ 0, 0, Width, Height }.draw(ColorF{ 0.02, 0.03, 0.07, 0.72 });
				RectF{ 526, 152, 484, 550 }.rounded(18).draw(Panel).drawFrame(1.5, Hairline);
				a.label(U"Choose instrument", 21, 555, 188);
				chevron(886, 189, -1);
				chevron(934, 189, 1);
				a.bold(U"×").drawAt(23, 979, 188, Dim);
				const auto list = p.session.font.presets();
				for (int32 row = 0; row < 10; ++row)
				{
					const int32 i = instrumentPage * 10 + row - 1;
					if (i >= static_cast<int32>(list.size())) { break; }
					const double y = 247 + 47 * row;
					const auto area = Box(768, y, 440, 45);
					if (area.mouseOver()) { area.rounded(8).draw(Accent.withAlpha(0.18)); }
					const auto name = i < 0 ? U"Use MIDI program changes" : list[i].name;
					a.left(Clip(a, name, 16, 295), 16, 561, y);
					if (i >= 0) { a.body(list[i].preset.bank, U"  /  ", list[i].preset.program).draw(15, Anchor::MiddleRight, 973, y, Dim); }
				}
			}
			if (p.remaining > 0)
			{
				const auto text = Clip(a, p.notice, 16, 880);
				Box(592, 123, a.bold(text).region(16).w + 44, 44).rounded(12).draw(Panel).drawFrame(1, Accent);
				a.bold(text).drawAt(16, 592, 123);
			}
		}
	};
}

void Main()
{
	using namespace player;

	Scene::Configure(SceneConfig::Fixed({ 1536, 864 }));
	Window::ResizeToFit(1536, 864);
	Window::SetTitle(U"Cadence  •  MIDI Player");
	Scene::SetBackground(Panel);
	DragDrop::AcceptFilePaths(true);

	FilePath bank, midi;
	bool preview = false;
	for (const auto& arg : System::GetCommandLineArgs())
	{
		const auto ext = FileSystem::Extension(arg);
		if (ext == U"sf2") { bank = arg; }
		if (ext == U"mid" || ext == U"midi") { midi = arg; }
		if (arg == U"--preview") { preview = true; }
	}
	auto font = bank.empty() ? SoundFont::LoadDefault() : SoundFont::Load(bank);
	if (not font && bank.empty())
	{
		const auto chosen = ChooseBank();
		if (not chosen) { return; }
		bank = *chosen;
		font = SoundFont::Load(bank);
	}

	auto song = midi.empty() ? MakeDemoSong() : MIDISequence::Load(midi);
	if (not font || not song)
	{
		Print << (not font ? font.error().message : song.error().message);
		while (System::Update()) {}
		return;
	}
	Player player{ Session{ std::move(*song), std::move(*font),
		midi.empty() ? U"Glass Harbor" : FileSystem::BaseName(midi),
		bank.empty() ? U"GMGSx.sf2" : FileSystem::FileName(bank) } };
	player.offline = preview;
	player.session.looping = !preview;
	if (!player.install(Prepare({ player.session }), true, false))
	{
		Print << player.notice;
		while (System::Update()) {}
		return;
	}

	const Art art;
	Controls ui;
	Roll roll;

	while (System::Update())
	{
		ui.input(player);
		player.update(ui.scrubbing);
		const uint64 frame = ui.scrubbing ? ui.scrubFrame : player.position();
		roll.draw(art, player, frame);
		ui.header(art, player);
		ui.mixer(art, player, roll, frame);
		ui.deck(art, player, frame);
		ui.overlay(art, player);
		if (preview) { ++player.videoFrame; }
	}
}
