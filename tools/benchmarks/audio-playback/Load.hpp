//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# pragma once

namespace
{
	// One reader per stream. Inspect timings only after the player joins both threads.
	struct TimedReader final : BinaryFileReader
	{
		using BinaryFileReader::BinaryFileReader;
		using BinaryFileReader::read;

		std::atomic<bool> playing{ false };
		std::atomic<uint32> delayMs{ 0 };
		double waitedMs = 0;
		Clock::time_point lastEnd{};
		Clock::duration longestRead{}, longestGap{};
		uint64 reads = 0;

		int64 read(void* dst, int64 size) override
		{
			if (not playing.load(std::memory_order_relaxed))
			{
				return BinaryFileReader::read(dst, size);
			}
			auto start = Clock::now();
			if (reads++)
			{
				longestGap = std::max(longestGap, (start - lastEnd));
			}
			if (const auto delay = delayMs.exchange(0, std::memory_order_relaxed))
			{
				std::this_thread::sleep_for(std::chrono::milliseconds{ delay });
				const auto end = Clock::now();
				waitedMs = Seconds(end - start) * 1e3;
				start = end;
			}
			const int64 result = BinaryFileReader::read(dst, size);
			lastEnd = Clock::now();
			longestRead = std::max(longestRead, (lastEnd - start));
			return result;
		}
	};

	struct EffectBursts
	{
		const std::shared_ptr<const Wave> effect = std::make_shared<const Wave>(Signal(Rate, 600, Rate / 10));
		uint64 next = 0;
		uint32 accepted = 0, rejected = 0;

		void update(Player& player, const uint64 pos)
		{
			if (pos < next)
			{
				return;
			}
			// Count reservations directly. A public Voice may have ended by the time it is queried.
			for (uint32 i = 0; i < 32; ++i)
			{
				if (player.playOneShot(effect, { .volume = 0.01f, .bus = AudioMixer::Effects.index() }))
				{
					++accepted;
				}
				else
				{
					++rejected;
				}
			}
			next = pos + Rate / 20;
		}
	};

	void RunLoad(uint32 seconds, uint32 streams, uint32 speed, uint32 stallMs, uint32 capacity, bool serial)
	{
		const Inputs inputs;
		const FilePath wav{ inputs.wav.u32string() };
		const FilePath ogg{ inputs.ogg.u32string() };
		Require(Signal(Rate, 330, Rate * 2).saveWAV(wav, WAVSaveFormat::Float32Stereo), "Write WAV");
		Require(Signal(44'100, 440, 44'100 * 2).saveOggVorbis(ogg), "Write Ogg Vorbis");
		EffectBursts bursts;
		Array<std::shared_ptr<Stream>> sources(streams);
		Array<TimedReader*> readers(streams);
		for (uint32 i = 0; i < streams; ++i)
		{
			auto reader = std::make_unique<TimedReader>((i % 2) ? ogg : wav);
			readers[i] = reader.get(); // Owned by the corresponding stream through reporting.
			sources[i] = Stream::Open(std::move(reader), ((i % 2) ? AudioFormat::OggVorbis : AudioFormat::WAV), capacity, Loop{});
			Require(!!sources[i], "Open stream");
			measuredStreams[i] = sources[i].get();
		}

		uint32 reconnectErrors = 0;
		uint64 applyRejected = 0;
		Array<uint64> tailPositions(streams);
		{
			Player::Config config;
			if (serial)
			{
				config.decodeMode = s3d::detail::AudioStreamWorker::Mode::Serial;
			}
			Player player{ config };
			InitPlayer(player);
			Array<AudioTrack> tracks(streams);
			for (uint32 i = 0; i < streams; ++i)
			{
				auto& track = tracks[i];
				track = player.makeTrack(sources[i]);
				Require(track.setOptions({ .volume = 0.1, .speed = static_cast<double>(speed) })
					&& track.prepare(), "Prepare looping track");
			}
			const auto deadline = Clock::now() + 5s;
			for (const auto& source : sources)
			{
				while (source->bufferedFrames() < source->capacity())
				{
					Require(source->status() == s3d::detail::AudioReadStatus::Data, "Decode during prefetch");
					Require(Clock::now() < deadline, "Prefetch timed out");
					std::this_thread::sleep_for(1ms);
				}
			}

			for (auto* reader : readers)
			{
				reader->playing.store(true, std::memory_order_relaxed);
			}
			// Independent cursors distinguish worker starvation from synchronized group holds.
			for (const auto& track : tracks)
			{
				Require(track.play(), "Start track");
			}
			const auto start = Clock::now();
			const double cpu = ProcessCPU();
			const uint64 target = uint64{ seconds } * Rate;
			bool armed = false, sampledTail = false;
			while (player.positionFrames() < target)
			{
				reconnectErrors += (player.update() != MA_SUCCESS);
				Require(Seconds(Clock::now() - start) < seconds + 20, "Playback progress timed out");
				const uint64 pos = player.positionFrames();
				if (stallMs && (not armed) && (Rate <= pos))
				{
					readers.front()->delayMs.store(stallMs, std::memory_order_relaxed);
					armed = true;
				}
				if ((not sampledTail) && (target <= pos + Rate))
				{
					for (uint32 i = 0; i < streams; ++i)
					{
						tailPositions[i] = sources[i]->positionFrames();
					}
					sampledTail = true;
				}
				if (pos + Rate / 4 < target)
				{
					bursts.update(player, pos);
				}
				std::this_thread::sleep_for(2ms);
			}
			Require(sampledTail, "Missed the final second of playback");
			const double elapsed = Seconds(Clock::now() - start);
			applyRejected = player.rejectedCommands();
			std::printf("streams=%u speed=%u ring_frames=%u decoding=%s wall_s=%.3f process_cpu_pct=%.3f shots=%u request_rejected=%u apply_rejected=%llu"
				" stopped=%u rerouted=%u reconnect_errors=%u\n", streams, speed, capacity, (serial ? "serial" : "default"), elapsed, 100 * (ProcessCPU() - cpu) / elapsed,
				bursts.accepted, bursts.rejected, static_cast<unsigned long long>(applyRejected), stops.load(), routes.load(), reconnectErrors);
		}

		uint32 decodeErrors = 0, starved = 0;
		bool advanced = true;
		for (uint32 i = 0; i < streams; ++i)
		{
			const auto& source = *sources[i];
			decodeErrors += (source.status() == s3d::detail::AudioReadStatus::Error);
			starved += (source.underrunFrames() != 0);
			const uint64 tail = source.positionFrames() - tailPositions[i];
			advanced &= (tail != 0);
			const auto& reader = *readers[i];
			const auto& times = decodeTimes[i];
			Require(times.fillBatches != 0, "Missing worker measurements");
			std::printf("stream=%u format=%s consumed=%llu missing=%llu tail_consumed=%llu reads=%llu max_read_ms=%.3f max_gap_ms=%.3f"
				" max_fill_ms=%.3f max_batch_gap_ms=%.3f\n",
				i, ((i % 2) ? "vorbis" : "wav"),
				static_cast<unsigned long long>(source.positionFrames()), static_cast<unsigned long long>(source.underrunFrames()),
				static_cast<unsigned long long>(tail), static_cast<unsigned long long>(reader.reads),
				Seconds(reader.longestRead) * 1e3, Seconds(reader.longestGap) * 1e3,
				Seconds(times.longestFill) * 1e3, Seconds(times.longestGap) * 1e3);
		}
		const double waited = readers.front()->waitedMs;
		std::printf("stall_ms=%u waited_ms=%.3f starved_streams=%u decode_errors=%u\n", stallMs, waited, starved, decodeErrors);
		Require((not stallMs) || (0 < waited), "Read delay was not exercised");
		Require(advanced && bursts.accepted && !bursts.rejected && !applyRejected && !decodeErrors && (stallMs || !starved), "Load counters");
	}

	uint64 PeakResidentBytes()
	{
	# if SIV3D_PLATFORM(WINDOWS)
		PROCESS_MEMORY_COUNTERS counters{};
		Require(GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)), "GetProcessMemoryInfo");
		return counters.PeakWorkingSetSize;
	# else
		rusage usage{};
		Require(getrusage(RUSAGE_SELF, &usage) == 0, "getrusage");
		return static_cast<uint64>(usage.ru_maxrss); // Bytes on macOS.
	# endif
	}

	AudioFormat SeekFormat(std::string_view name)
	{
		if (name == "opus") { return AudioFormat::Opus; }
		if (name == "mp3") { return AudioFormat::MP3; }
		if (name == "wav") { return AudioFormat::WAV; }
		if (name == "vorbis") { return AudioFormat::OggVorbis; }
		if (name == "flac") { return AudioFormat::FLAC; }
		if (name == "aiff") { return AudioFormat::AIFF; }
		throw std::runtime_error{ "Expected opus, mp3, wav, vorbis, flac or aiff" };
	}

	void RunSeek(const char* name, const std::filesystem::path& file, uint32 speed)
	{
		const auto format = SeekFormat(name);
		Require(file.is_absolute(), "Use an absolute path for the seek input");
		const auto source = Stream::Open(std::make_unique<BinaryFileReader>(FilePath{ file.u32string() }), format);
		Require(!!source, "Open seek input");
		const uint64 rate = source->sourceSampleRate();
		const uint64 length = source->sourceFrameCount();
		Require(30 * rate <= length, "Seek input must be at least 30 seconds long");
		const uint64 begin = length / 6 * 5;
		const uint64 end = begin + 5 * rate;
		std::printf("format=%s speed=%u source_hz=%llu source_frames=%llu loop_begin=%llu loop_end=%llu\n", name, speed,
			static_cast<unsigned long long>(rate), static_cast<unsigned long long>(length),
			static_cast<unsigned long long>(begin), static_cast<unsigned long long>(end));

		const Inputs inputs;
		const FilePath wav{ inputs.wav.u32string() };
		Require(Signal(Rate, 330, Rate * 2).saveWAV(wav, WAVSaveFormat::Float32Stereo), "Write WAV");
		const auto bgm = Stream::Open(std::make_unique<BinaryFileReader>(wav), AudioFormat::WAV, Stream::DefaultCapacity, Loop{});
		EffectBursts bursts;
		measuredStreams[0] = source.get();
		Player player;
		InitPlayer(player);
		const auto background = player.makeTrack(bgm);
		const auto track = player.makeTrack(source);
		Require(track.setOptions({ .volume = 0.1, .speed = static_cast<double>(speed) }), "Set track options");
		Require(bgm && background.prepare(), "Prepare background WAV");
		WaitFor(player, [&] { return bgm->bufferedFrames() == bgm->capacity(); });
		Require(background.play(), "Start background WAV");
		const auto wait = [&](const auto& done)
		{
			WaitFor(player, [&]
			{
				Require((source->status() != s3d::detail::AudioReadStatus::Error)
					&& (bgm->status() == s3d::detail::AudioReadStatus::Data), "Decode during seek probe");
				bursts.update(player, player.positionFrames());
				return done();
			}, 60s);
		};

		wait([&] { return Rate / 4 <= bgm->positionFrames(); });
		const auto start = Clock::now();
		const double cpu = ProcessCPU();
		bool passed = true;
		const auto measure = [&](const char* phase, const uint64 frame, const bool loop)
		{
			const uint64 bgmBefore = bgm->positionFrames(), missedBefore = bgm->underrunFrames();
			const auto seek = Clock::now();
			Require(track.seekFrame(frame) && track.prepare(), "Seek and prepare");
			wait([&] { return track.isReady(); });
			const auto ready = Clock::now();
			const uint32 buffered = source->bufferedFrames();
			Require(!source->positionFrames() && (source->sourcePositionFrames() == frame), "Incorrect seek position");
			pendingStream.store(source.get(), std::memory_order_release);
			const auto play = Clock::now();
			Require(track.play(), "Play seek target");
			wait([&] { return !pendingStream.load(std::memory_order_acquire); });
			const uint64 until = player.positionFrames() + Rate * 2 / 5;
			wait([&] { return until <= player.positionFrames(); });
			Require(track.isPlaying() && track.stop(), "Stop seek target");
			wait([&] { return player.readiness(*source) == Player::Readiness::Unregistered; });

			// Read the complete counters after detachment, before the next seek clears them.
			const auto consumed = source->positionFrames(), missing = source->underrunFrames();
			const auto position = source->sourcePositionFrames();
			const uint64 linear = frame + consumed * rate / Rate;
			const uint64 expected = (loop ? begin + (linear - begin) % (end - begin) : linear);
			const auto bgmConsumed = bgm->positionFrames() - bgmBefore;
			const auto times = std::exchange(decodeTimes[0], {});
			std::printf("phase=%s seek_frame=%llu ready_ms=%.3f buffered=%u play_to_consumed_ms=%.3f consumed=%llu"
				" position=%llu missing=%llu bgm_consumed=%llu bgm_missing=%llu"
				" seek_batches=%llu max_seek_ms=%.3f max_fill_ms=%.3f max_batch_gap_ms=%.3f\n", phase, static_cast<unsigned long long>(frame),
				Seconds(ready - seek) * 1e3, buffered, Seconds(firstConsumption - play) * 1e3, static_cast<unsigned long long>(consumed),
				static_cast<unsigned long long>(position), static_cast<unsigned long long>(missing),
				static_cast<unsigned long long>(bgmConsumed), static_cast<unsigned long long>(bgm->underrunFrames() - missedBefore),
				static_cast<unsigned long long>(times.seekBatches), Seconds(times.longestSeek) * 1e3,
				Seconds(times.longestFill) * 1e3, Seconds(times.longestGap) * 1e3);
			passed &= (times.seekBatches && bgmConsumed && !missing && (position == expected) && (!loop || (end <= linear)));
		};
		measure("first", begin + 2 * rate, false);
		measure("repeat", begin + 2 * rate, false);
		for (const char* phase : { "loop", "loop_repeat" })
		{
			Require(track.setLoopFrames(begin, end), "Set loop after stop");
			measure(phase, end - rate / 8, true);
		}

		const double elapsed = Seconds(Clock::now() - start);
		const double cpuPercent = 100 * (ProcessCPU() - cpu) / elapsed;
		Require(background.isPlaying() && background.stop(), "Stop background WAV");
		WaitFor(player, [&] { return player.readiness(*bgm) == Player::Readiness::Unregistered; });
		std::printf("wall_s=%.3f process_cpu_pct=%.3f peak_resident_bytes=%llu shots=%u request_rejected=%u apply_rejected=%llu"
			" bgm_missing_total=%llu stopped=%u rerouted=%u\n", elapsed, cpuPercent, static_cast<unsigned long long>(PeakResidentBytes()),
			bursts.accepted, bursts.rejected, static_cast<unsigned long long>(player.rejectedCommands()),
			static_cast<unsigned long long>(bgm->underrunFrames()), stops.load(), routes.load());
		Require(passed && bursts.accepted && !bursts.rejected && !player.rejectedCommands()
			&& !bgm->underrunFrames() && (bgm->status() == s3d::detail::AudioReadStatus::Data), "Seek counters");
	}
}
