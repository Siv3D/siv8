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

	void RunLoad(uint32 seconds, uint32 streams, uint32 speed, uint32 stallMs, uint32 capacity, bool serial)
	{
		const Inputs inputs;
		const FilePath wav{ inputs.wav.u32string() };
		const FilePath ogg{ inputs.ogg.u32string() };
		Require(Signal(Rate, 330, Rate * 2).saveWAV(wav, WAVSaveFormat::Float32Stereo), "Write WAV");
		Require(Signal(44'100, 440, 44'100 * 2).saveOggVorbis(ogg), "Write Ogg Vorbis");
		const auto effect = std::make_shared<const Wave>(Signal(Rate, 600, Rate / 10));
		Array<std::shared_ptr<Stream>> sources(streams);
		Array<TimedReader*> readers(streams);
		for (uint32 i = 0; i < streams; ++i)
		{
			auto reader = std::make_unique<TimedReader>((i % 2) ? ogg : wav);
			readers[i] = reader.get(); // Owned by the corresponding stream through reporting.
			sources[i] = Stream::Open(std::move(reader), ((i % 2) ? AudioFormat::OggVorbis : AudioFormat::WAV), capacity, Loop{});
			Require(!!sources[i], "Open stream");
		}

		uint32 accepted = 0, rejected = 0, reconnectErrors = 0;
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
			uint64 nextBurst = 0;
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
				if ((nextBurst <= pos) && (pos + Rate / 4 < target))
				{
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
					nextBurst = pos + Rate / 20;
				}
				std::this_thread::sleep_for(2ms);
			}
			Require(sampledTail, "Missed the final second of playback");
			const double elapsed = Seconds(Clock::now() - start);
			applyRejected = player.rejectedCommands();
			std::printf("streams=%u speed=%u ring_frames=%u decoding=%s wall_s=%.3f process_cpu_pct=%.3f shots=%u request_rejected=%u apply_rejected=%llu"
				" stopped=%u rerouted=%u reconnect_errors=%u\n", streams, speed, capacity, (serial ? "serial" : "default"), elapsed, 100 * (ProcessCPU() - cpu) / elapsed,
				accepted, rejected, static_cast<unsigned long long>(applyRejected), stops.load(), routes.load(), reconnectErrors);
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
			std::printf("stream=%u format=%s consumed=%llu missing=%llu tail_consumed=%llu reads=%llu max_read_ms=%.3f max_gap_ms=%.3f\n",
				i, ((i % 2) ? "vorbis" : "wav"),
				static_cast<unsigned long long>(source.positionFrames()), static_cast<unsigned long long>(source.underrunFrames()),
				static_cast<unsigned long long>(tail), static_cast<unsigned long long>(reader.reads),
				Seconds(reader.longestRead) * 1e3, Seconds(reader.longestGap) * 1e3);
		}
		const double waited = readers.front()->waitedMs;
		std::printf("stall_ms=%u waited_ms=%.3f starved_streams=%u decode_errors=%u\n", stallMs, waited, starved, decodeErrors);
		Require((not stallMs) || (0 < waited), "Read delay was not exercised");
		Require(advanced && accepted && !rejected && !applyRejected && !decodeErrors && (stallMs || !starved), "Load counters");
	}
}
