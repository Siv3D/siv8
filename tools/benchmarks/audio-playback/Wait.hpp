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
	constexpr uint32 SeekTarget = 12 * Rate;
	constexpr uint32 SilentLead = 1024;
	constexpr uint32 StartupFrames = Player::Config{}.startupFrames;

	// One writer per field until teardown. The worker serializes each stream's
	// batches. The request, decode and mix counters have independent phase indices.
	struct FillTrace
	{
		Clock::time_point firstBatch{}, ready{}, stallBegin{}, stallEnd{};
		uint32 written = 0, depth = 0;
	};

	struct MixTrace
	{
		Clock::time_point first{}, lastStart{};
		uint64 wait = 0, mixed = 0, missing = 0, gap = 0, maxGap = 0, tail = 0;
		uint32 partialBlocks = 0;
		bool advanced = false;
	};

	struct WaitTrace
	{
		double prefillMs = 0;
		std::array<Clock::time_point, 2> requested{};
		std::array<FillTrace, 2> fill{};
		std::array<MixTrace, 2> mix{};
	};

	std::array<WaitTrace, measuredStreams.size()> traces{};
	uint32 waitSpeed = 0;
	bool invalidMix = false, tracking = false;
	double leftSum = 0;

	void RecordWaitBatch(const size_t index, const bool seeking, const uint32 written,
		const Clock::time_point start, const Clock::time_point end) noexcept
	{
		// Exactly one direct WAV seek per reader. Include the seek batch itself.
		auto& fill = traces[index].fill[seeking || decodeTimes[index].seekBatches];
		if (fill.firstBatch == Clock::time_point{})
		{
			fill.firstBatch = start;
		}
		if (fill.written < StartupFrames)
		{
			fill.written += written;
			if (StartupFrames <= fill.written)
			{
				fill.ready = end;
			}
		}
	}

	void RecordMix(const Stream& stream, const uint64 seek, const Mixer::VoiceState state,
		const uint64 begin, const uint64 end, const uint64 elapsed) noexcept
	{
		if (not measureWait)
		{
			return;
		}
		using State = Mixer::VoiceState;
		const auto it = std::ranges::find(measuredStreams, &stream);
		if ((it == measuredStreams.end()) || (1 < seek))
		{
			invalidMix = true;
			return;
		}
		tracking = true;
		auto& phases = traces[it - measuredStreams.begin()].mix;
		auto& phase = phases[seek];
		// elapsed spans a live seek. The stream's underrun counter resets on the worker.
		const uint64 mixed = elapsed - phases[0].mixed - phases[1].mixed;
		const uint64 frames = end - begin;
		if (state == (seek ? State::Seeking : State::Pending))
		{
			invalidMix |= (mixed != 0) || (phase.mixed != 0);
			phase.wait += frames;
			return;
		}
		invalidMix |= (frames < mixed) || (state != ((mixed < frames) ? State::Starved : State::Playing));
		if (mixed)
		{
			phase.advanced = true;
			phase.gap = 0;
		}
		phase.mixed += mixed;
		phase.partialBlocks += (mixed && (mixed < frames));
		phase.tail = ((mixed < frames) ? 0 : (phase.tail + frames));
		phase.missing += (frames - mixed);
		phase.gap += (frames - mixed);
		phase.maxGap = std::max(phase.maxGap, phase.gap);
		invalidMix |= (stream.underrunFrames() != phase.missing) || (stream.positionFrames() != phase.mixed * waitSpeed);
	}

	void FinishWaitBlock(const Clock::time_point start, const Clock::time_point end, const float* pcm, const uint32 count) noexcept
	{
		if (not tracking)
		{
			return;
		}
		tracking = false;
		for (auto& trace : traces)
		{
			for (auto& phase : trace.mix)
			{
				if (phase.advanced)
				{
					if (phase.first == Clock::time_point{})
					{
						phase.first = end;
					}
					phase.lastStart = start;
					phase.advanced = false;
				}
			}
		}
		for (size_t i = 0; i < count; ++i)
		{
			leftSum += pcm[2 * i];
			invalidMix |= (pcm[2 * i + 1] != 0.125f); // Independent resident effect.
		}
	}

	// Delay a real read at a known offset in our float32 stereo WAV. A live
	// seek decodes from scratch, so record actual depth as well as the offset.
	struct WaitReader final : BinaryFileReader
	{
		using BinaryFileReader::BinaryFileReader;
		using BinaryFileReader::read;

		const Stream* stream = nullptr;
		WaitTrace* trace = nullptr;
		uint32 delay = 0, phase = 0;
		int64 nextRead = 0;

		int64 read(void* dst, int64 size) override
		{
			// 4095 can be prefilled exactly. On seek, hold the whole batch
			// containing that frame, before it can cross the startup threshold.
			if (delay && (phase < 2) && (getPos() <= nextRead) && (nextRead < getPos() + size))
			{
				auto& fill = trace->fill[phase++];
				nextRead += 8 * SeekTarget;
				fill.depth = stream->bufferedFrames();
				fill.stallBegin = Clock::now();
				std::this_thread::sleep_for(std::chrono::milliseconds{ delay });
				fill.stallEnd = Clock::now();
			}
			return BinaryFileReader::read(dst, size);
		}
	};

	void ReportWait(const uint32 blocked, const uint32 prefill)
	{
		double expected = 0;
		bool valid = true;
		for (size_t phase = 0; phase < 2; ++phase)
		{
			const char* name = (phase ? "seek" : "start");
			const auto& a = traces[0].fill[phase];
			const auto& b = traces[1].fill[phase];
			const auto overlap = ((blocked == 2) ? std::min(a.stallEnd, b.stallEnd) - std::max(a.stallBegin, b.stallBegin)
				: Clock::duration{});
			const auto released = std::max(a.stallEnd, b.stallEnd);
			uint32 starved = 0, others = 0, progressed = 0, recovered = 0;
			for (size_t i = 0; i < traces.size(); ++i)
			{
				const auto& trace = traces[i];
				const auto& mix = trace.mix[phase];
				const auto& fill = trace.fill[phase];
				const auto request = trace.requested[phase];
				const auto ms = [&](Clock::time_point t) { return Seconds(t - request) * 1e3; };
				std::printf("phase=%s stream=%zu prefill_ms=%.3f batch_ms=%.3f ready_ms=%.3f first_ms=%.3f wait_frames=%llu mixed=%llu"
					" missing=%llu max_gap_frames=%llu partial_blocks=%u tail_frames=%llu stall_ms=%.3f depth=%u\n",
					name, i, (phase ? 0.0 : trace.prefillMs), ms(fill.firstBatch), ms(fill.ready), ms(mix.first),
					static_cast<unsigned long long>(mix.wait), static_cast<unsigned long long>(mix.mixed),
					static_cast<unsigned long long>(mix.missing), static_cast<unsigned long long>(mix.maxGap),
					mix.partialBlocks, static_cast<unsigned long long>(mix.tail),
					Seconds(fill.stallEnd - fill.stallBegin) * 1e3, fill.depth);
				starved += (mix.missing != 0);
				others += ((blocked <= i) && mix.missing);
				const bool advancing = ((released <= mix.lastStart) && mix.tail);
				progressed += advancing;
				recovered += (advancing && mix.missing);
				valid &= ((i < blocked) == (fill.stallBegin < fill.stallEnd)) && (decodeTimes[i].seekBatches == 1)
					&& ((StartupFrames <= prefill) || (fill.stallEnd <= mix.first))
					&& (request <= fill.firstBatch) && (request <= fill.ready) && (request <= mix.first)
					&& (SilentLead / waitSpeed < mix.mixed);
				expected += (static_cast<double>(mix.mixed) - SilentLead / waitSpeed) * (phase ? 0.03125 : 0.0625);
			}
			std::printf("phase=%s overlap_ms=%.3f starved_streams=%u other_starved=%u progressed=%u recovered=%u\n",
				name, Seconds(overlap) * 1e3, starved, others, progressed, recovered);
			valid &= ((blocked != 2) || (Clock::duration{} < overlap)) && (progressed == traces.size()) && (blocked || !starved);
		}
		Require(valid, "Incomplete measurement, recovery or baseline underrun");
		Require(!invalidMix && (leftSum == expected), "Unexpected mix counters or PCM");
	}

	void RunWait(const uint32 speed, const uint32 prefill, const uint32 blocked, const uint32 stallMs)
	{
		waitSpeed = speed;
		const Inputs inputs;
		const FilePath wav{ inputs.wav.u32string() };
		// Both markers start with silence, so nonzero samples cannot identify first consumption.
		auto wave = Constant(2 * SeekTarget, 0.0625f, 0);
		std::fill_n(wave.begin(), SilentLead, StereoSampleFloat32{ 0, 0 });
		std::fill_n(wave.begin() + SeekTarget, SilentLead, StereoSampleFloat32{ 0, 0 });
		std::fill(wave.begin() + SeekTarget + SilentLead, wave.end(), StereoSampleFloat32{ 0.03125f, 0 });
		Require(wave.saveWAV(wav, WAVSaveFormat::Float32Stereo), "Write WAV");
		std::array<std::shared_ptr<Stream>, traces.size()> sources;
		for (size_t i = 0; i < sources.size(); ++i)
		{
			auto input = std::make_unique<WaitReader>(wav);
			auto* reader = input.get();
			auto& source = sources[i];
			source = Stream::Open(std::move(input), AudioFormat::WAV);
			const auto begin = Clock::now();
			Require(source && (source->prefetch(prefill) == prefill), "Prefill WAV");
			traces[i].prefillMs = Seconds(Clock::now() - begin) * 1e3;
			measuredStreams[i] = source.get();
			traces[i].fill[0].written = prefill;
			reader->stream = source.get();
			reader->trace = &traces[i];
			reader->nextRead = reader->size() - 8 * (2 * SeekTarget - prefill);
			reader->delay = ((i < blocked) ? stallMs : 0);
		}

		std::printf("streams=%zu speed=%u prefill=%u startup=%u ring_frames=%u delayed=%u stall_ms=%u\n",
			sources.size(), speed, prefill, StartupFrames, Stream::DefaultCapacity, blocked, stallMs);
		{
			std::array<AudioTrack, traces.size()> tracks;
			Player player;
			InitPlayer(player);
			for (size_t i = 0; i < sources.size(); ++i)
			{
				tracks[i] = player.makeTrack(sources[i]);
				Require(tracks[i].setSpeed(speed), "Set speed");
			}
			const auto effect = std::make_shared<const Wave>(Constant(Rate * 8, 0, 0.125f));
			Require(!!player.playOneShot(effect), "Start resident effect");
			WaitFor(player, [&] { return player.positionFrames() != 0; });
			for (size_t phase = 0; phase < 2; ++phase)
			{
				for (size_t i = 0; i < tracks.size(); ++i)
				{
					const auto now = Clock::now();
					traces[i].requested[phase] = now;
					if (!phase && (StartupFrames <= prefill))
					{
						traces[i].fill[0].ready = now;
					}
					Require((phase ? tracks[i].seekFrame(SeekTarget) : tracks[i].play()), "Start or seek track");
				}
				const uint64 until = player.positionFrames() + (stallMs + 400) * Rate / 1000;
				WaitFor(player, [&] { return until <= player.positionFrames(); });
				Require(!player.rejectedCommands(), "Rejected playback command");
				for (const auto& track : tracks)
				{
					Require(track.isPlaying(), "Track did not resume");
				}
			}
		}
		ReportWait(blocked, prefill);
	}
}
