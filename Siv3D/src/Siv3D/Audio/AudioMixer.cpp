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

# include "AudioMixer.hpp"
# include "AudioStream.hpp"
# include <algorithm>

namespace s3d::detail
{
	static_assert(std::atomic<uint8>::is_always_lock_free);

	void AudioMixer::Progress::publish(const Snapshot value) noexcept
	{
		// 交換後に所有する面だけを書き換える。未読の値は次の発行で置き換えてよい。
		m_values[m_back] = value;
		m_back = (m_middle.exchange((m_back | Updated), std::memory_order_acq_rel) & ~Updated);
	}

	AudioMixer::Snapshot AudioMixer::Progress::read() const noexcept
	{
		if (m_middle.load(std::memory_order_acquire) & Updated)
		{
			m_front = (m_middle.exchange(m_front, std::memory_order_acq_rel) & ~Updated);
		}
		return m_values[m_front];
	}

	AudioMixer::AudioMixer(const size_t maxVoices, const uint64 firstFrame)
		: m_maxVoices{ maxVoices }
		, m_position{ firstFrame }
	{
		m_voices.reserve(maxVoices);
	}

	bool AudioMixer::contains(const VoiceID id) const noexcept
	{
		return (std::ranges::find(m_voices, id, &Voice::id) != m_voices.end());
	}

	bool AudioMixer::ValidWave(const WaveView source, const Optional<AudioLoop>& loop) noexcept
	{
		return ((not source.empty()) && (source.sampleRate() == SampleRate) && ((not loop) || loop->isValid(source.size())));
	}

	AudioMixer::VoiceID AudioMixer::play(const WaveView source, const Playback playback, Progress* const progress) noexcept
	{
		if (not ValidWave(source, playback.loop))
		{
			return VoiceID::Invalid;
		}
		return addVoice(source, nullptr, playback, progress, 0);
	}

	AudioMixer::VoiceID AudioMixer::addVoice(const WaveView source, AudioStream* const stream, const Playback playback,
		Progress* const progress, const uint64 syncGroup) noexcept
	{
		if ((playback.startFrame < m_position) || (m_voices.size() == m_maxVoices))
		{
			return VoiceID::Invalid;
		}
		const auto id = static_cast<VoiceID>(++m_lastID);
		Voice voice{ id, source, playback.startFrame, { playback.gain, playback.gain }, progress, stream, syncGroup };
		if (playback.loop)
		{
			voice.loop = *playback.loop;
			voice.setCursor(0);
		}
		m_voices.push_back(voice);
		return id;
	}

	bool AudioMixer::stop(const VoiceID id, const uint64 frame) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (frame < m_position))
		{
			return false;
		}

		stopVoice(it, frame);
		return true;
	}

	void AudioMixer::stopVoice(const Array<Voice>::iterator it, const uint64 frame) noexcept
	{
		if ((frame == m_position) || (frame <= it->start))
		{
			it->publish(VoiceState::Stopped);
			m_voices.erase(it);
		}
		else
		{
			it->stop = Min(it->stop, frame);
		}
	}

	bool AudioMixer::pause(const VoiceID id, const uint64 frame) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (frame < m_position) || (it->stop <= frame))
		{
			return false;
		}
		if (it->pauseAt != Voice::Never)
		{
			return ((it->pauseAt <= frame) && (frame < it->resumeAt));
		}
		it->pauseAt = frame;
		return true;
	}

	bool AudioMixer::resume(const VoiceID id, const uint64 frame) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (frame < m_position) || (it->stop <= frame))
		{
			return false;
		}
		if (it->pauseAt == Voice::Never)
		{
			return true;
		}
		// 現在位置までの一時停止時間は合成済み。以降の予約を同じバッチで受け付ける。
		if ((frame == m_position) || (frame <= it->pauseAt))
		{
			it->pauseAt = it->resumeAt = Voice::Never;
		}
		else
		{
			it->resumeAt = frame;
		}
		return true;
	}

	bool AudioMixer::mute(const VoiceID id, const bool muted) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if (it == m_voices.end())
		{
			return false;
		}
		it->muted = muted;
		return true;
	}

	bool AudioMixer::seek(const VoiceID id, const uint64 sourceFrame, const bool restart) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if (it == m_voices.end())
		{
			return false;
		}
		if (it->stream)
		{
			if (not it->stream->canSeek(sourceFrame))
			{
				return false;
			}
			// 同じバッチ内の再移動・ループ解除を反映してから、最後の要求だけを復号側へ渡す。
			it->submitSeek = true;
			it->exitAfterSeek = false;
			it->seekTarget = sourceFrame;
		}
		else
		{
			if (it->source.size() < sourceFrame)
			{
				return false;
			}
			it->setCursor(static_cast<size_t>(sourceFrame));
		}
		it->detached = true;
		if (restart)
		{
			it->elapsed = 0;
			it->pauseAt = it->resumeAt = Voice::Never;
		}
		return true;
	}

	bool AudioMixer::exitLoop(const VoiceID id) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if (it == m_voices.end())
		{
			return false;
		}

		if (it->submitSeek)
		{
			it->exitAfterSeek = true;
		}
		else if (it->stream)
		{
			it->stream->requestLoopExit();
		}
		else if (it->cursor == it->source.size())
		{
			it->repeats = 0;
			it->publish(VoiceState::Ended);
			m_voices.erase(it);
		}
		else
		{
			it->boundary = it->source.size();
			it->repeats = 0;
		}
		return true;
	}

	float AudioMixer::Gain::at(const uint64 frame) const noexcept
	{
		if (frame < begin)
		{
			return from;
		}
		if (end <= frame)
		{
			return to;
		}
		return interpolate(frame);
	}

	void AudioMixer::Gain::hold(const uint64 beginFrame, const uint64 endFrame) noexcept
	{
		const uint64 first = Max(beginFrame, begin);
		if ((first < end) && (first < endFrame))
		{
			const uint64 duration = (endFrame - first);
			begin += duration;
			end += duration;
		}
	}

	Optional<AudioMixer::Gain> AudioMixer::Voice::planGain(const float target, const uint64 now, const uint64 begin, const uint64 end) const noexcept
	{
		if ((begin < now) || (begin < start) || (stop <= begin) || (end < begin)
			|| ((now < gain.end) && (begin != now)))
		{
			return none;
		}

		if ((not stream) && (repeats == 0))
		{
			const uint64 first = Max(start, now);
			if ((boundary - cursor) <= (begin - first - pausedBetween(first, begin)))
			{
				return none;
			}
		}

		const float from = gain.at(now);
		const double step = ((begin == end) ? 0.0 : ((static_cast<double>(target) - from) / static_cast<double>(end - begin)));
		return Gain{ from, target, begin, end, step };
	}

	bool AudioMixer::setGain(const VoiceID id, const float target, const uint64 begin, const uint64 end) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if (it != m_voices.end())
		{
			if (const auto gain = it->planGain(target, m_position, begin, end))
			{
				it->gain = *gain;
				return true;
			}
		}
		return false;
	}

	bool AudioMixer::crossfade(const VoiceID outgoing, const VoiceID incoming, const uint64 begin, const uint64 end,
		const float targetGain, const FadeOutAction action) noexcept
	{
		const auto out = std::ranges::find(m_voices, outgoing, &Voice::id);
		const auto in = std::ranges::find(m_voices, incoming, &Voice::id);
		if ((out == in) || (out == m_voices.end()) || (in == m_voices.end()))
		{
			return false;
		}

		// 既存の予約と片側だけが競合しても、もう一方のゲインや停止時刻を変更しない。
		const auto fadeOut = out->planGain(0.0f, m_position, begin, end);
		const auto fadeIn = in->planGain(targetGain, m_position, begin, end);
		if ((not fadeOut) || (not fadeIn) || (not out->canTransition(m_position, begin, end))
			|| (not in->canTransition(m_position, begin, end)))
		{
			return false;
		}

		out->gain = *fadeOut;
		in->gain = *fadeIn;
		if (action == FadeOutAction::Stop)
		{
			stopVoice(out, end);
		}
		return true;
	}

	bool AudioMixer::Voice::canTransition(const uint64 now, const uint64 begin, const uint64 end) const noexcept
	{
		// 即時切り替えでも切り替え先の最初の 1 フレームが必要。
		const uint64 until = (end + (begin == end));
		if ((stop < until) || (seekTarget != Never) || ((pauseAt < until) && (begin < resumeAt)))
		{
			return false;
		}

		// 既知の終端を越える切り替えを避ける。反復回数との積は取らない。
		const uint64 first = Max(now, start);
		const uint64 required = (until - first - pausedBetween(first, until));
		if (stream)
		{
			const auto status = stream->status();
			return ((status == AudioReadStatus::Data)
				|| ((status == AudioReadStatus::End) && (required <= stream->bufferedFrames())));
		}
		const uint64 remaining = (source.size() - cursor);
		if ((required <= remaining) || (not repeats))
		{
			return true;
		}
		return (*repeats && (((required - remaining - 1) / (boundary - loop.begin)) < *repeats));
	}

	void AudioMixer::Voice::setCursor(const size_t frame) noexcept
	{
		cursor = frame;
		const auto loopEnd = static_cast<size_t>(loop.end.value_or(source.size()));
		repeats = ((frame < loopEnd) ? loop.repeats : Optional<uint64>{ 0 });
		boundary = ((repeats == 0) ? source.size() : loopEnd);
	}

	uint64 AudioMixer::Voice::pausedBetween(const uint64 begin, const uint64 end) const noexcept
	{
		const uint64 from = Max(begin, pauseAt);
		const uint64 to = Min(end, resumeAt);
		return ((from < to) ? (to - from) : 0);
	}

	AudioMixer::VoiceState AudioMixer::Voice::mix(float* output, uint64 begin, const uint64 end) noexcept
	{
		const uint64 first = begin;
		// 常駐音源のループ、リングの折り返しのどちらでも、連続する入力区間を同じ時計で加算する。
		const auto mixFrames = [&](const std::span<const StereoSampleFloat32> input) noexcept
		{
			const uint64 limit = (begin + input.size());
			if (muted)
			{
				begin = limit;
				return;
			}
			const auto* src = input.data();
			const auto mixUntil = [&](const uint64 until, const auto weight)
			{
				const size_t count = static_cast<size_t>(until - begin);
				for (size_t i = 0; i < count; ++i)
				{
					const float g = weight(begin + i);
					output[2 * i] += (src[i].left * g);
					output[2 * i + 1] += (src[i].right * g);
				}
				output += (2 * count);
				src += count;
				begin = until;
			};

			if (begin < gain.begin)
			{
				mixUntil(Min(limit, gain.begin), [g = gain.from](uint64) { return g; });
			}
			if (begin < gain.end)
			{
				mixUntil(Min(limit, gain.end), [this](const uint64 frame) { return gain.interpolate(frame); });
			}
			mixUntil(limit, [g = gain.to](uint64) { return g; });
		};

		if (stream)
		{
			const bool done = stream->consume(static_cast<size_t>(end - begin), mixFrames);
			elapsed += (begin - first);
			if (done)
			{
				return ((stream->status() == AudioReadStatus::Error) ? VoiceState::Failed : VoiceState::Ended);
			}
			return ((begin == end) ? VoiceState::Playing : VoiceState::Starved);
		}

		while (begin < end)
		{
			// ブロック終端で折り返す場合は次回の合成までループ解除を受け付ける。
			if (cursor == boundary)
			{
				cursor = static_cast<size_t>(loop.begin);
				if (repeats && (--*repeats == 0))
				{
					boundary = source.size();
				}
			}
			const size_t count = Min((boundary - cursor), static_cast<size_t>(end - begin));
			mixFrames({ source.data() + cursor, count });
			cursor += count;
			if ((cursor == boundary) && (repeats == 0))
			{
				elapsed += (begin - first);
				return VoiceState::Ended;
			}
		}
		elapsed += (begin - first);
		return VoiceState::Playing;
	}

	AudioMixer::VoiceState AudioMixer::Voice::render(float* const output, const uint64 begin, const uint64 end) noexcept
	{
		// [pauseAt, resumeAt) を挟む場合も、前後の区間を同じ再生位置から連続して合成する。
		const auto mixRange = [&](const uint64 from, const uint64 to)
		{
			return mix((output + 2 * (from - begin)), from, to);
		};

		const uint64 first = Max(begin, start);
		if (resumeAt <= first)
		{
			pauseAt = resumeAt = Never;
		}
		if (seekTarget != Never)
		{
			if (submitSeek)
			{
				stream->requestSeek(seekTarget, exitAfterSeek);
				submitSeek = false;
			}
			// 復号側が新しい位置の PCM を公開するまで、古いリングには触れない。
			if (stream->seekPending())
			{
				gain.hold(first, end);
				if (resumeAt <= end)
				{
					pauseAt = resumeAt = Never;
				}
				return VoiceState::Seeking;
			}
			const auto status = stream->status();
			if ((status != AudioReadStatus::Data) && (stream->bufferedFrames() == 0))
			{
				if (status == AudioReadStatus::Error)
				{
					return VoiceState::Failed;
				}
				seekTarget = Never;
				return VoiceState::Ended;
			}
			seekTarget = Never;
		}
		if ((not stream) && (cursor == source.size()) && (repeats == 0))
		{
			return VoiceState::Ended;
		}
		if (end <= start)
		{
			return VoiceState::Scheduled;
		}
		if (end < pauseAt)
		{
			return mixRange(first, end);
		}

		if (first < pauseAt)
		{
			const auto state = mixRange(first, pauseAt);
			if ((state == VoiceState::Ended) || (state == VoiceState::Failed))
			{
				return state;
			}
		}
		// 開始予約までの待ち時間は進め、進行中のフェードだけを一時停止分だけ後ろにずらす。
		gain.hold(Max(first, pauseAt), Min(end, resumeAt));
		if (end < resumeAt)
		{
			return VoiceState::Paused;
		}
		const auto resume = resumeAt;
		pauseAt = resumeAt = Never;
		return ((resume == end) ? VoiceState::Playing : mixRange(resume, end));
	}

	void AudioMixer::Voice::publish(const VoiceState state) const noexcept
	{
		if (progress)
		{
			const uint64 position = (stream ? ((seekTarget == Never) ? stream->sourcePositionFrames() : seekTarget)
				: (((cursor == boundary) && (repeats != 0)) ? loop.begin : cursor));
			progress->publish({ state, muted, (stream ? stream->sourceSampleRate() : SampleRate), elapsed, position });
			if ((state == VoiceState::Ended) || (state == VoiceState::Stopped) || (state == VoiceState::Failed))
			{
				progress->finished.store(true, std::memory_order_release);
			}
		}
	}

	bool AudioMixer::Voice::renderUntil(float* const output, const uint64 begin, const uint64 end, const uint64 limit) noexcept
	{
		auto state = render(output, begin, Min(limit, stop));
		if ((state == VoiceState::Ended) || (state == VoiceState::Failed))
		{
			stop = end;
		}
		else if (stop <= end)
		{
			state = VoiceState::Stopped;
		}
		else if (limit < end)
		{
			state = VoiceState::Starved;
		}
		publish(state);
		return (stop <= end);
	}

	bool AudioMixer::renderGroup(const std::span<Voice> voices, float* const output, const uint64 end) noexcept
	{
		bool finished = false;
		uint64 begin = m_position;
		while (begin < end)
		{
			// 先読み不足の音がブロック途中で停止・離脱する場合は、その時点で共通区間を求め直す。
			const uint64 start = Max(begin, voices.front().start);
			uint64 until = end;
			for (auto& voice : voices)
			{
				if (voice.detached || (voice.stop <= begin))
				{
					continue;
				}
				if ((start < end) && (voice.pauseAt <= start) && (start < voice.resumeAt))
				{
					voice.detached = true;
					continue;
				}
				if (start < voice.pauseAt)
				{
					until = Min(until, voice.pauseAt);
				}
				if (voice.stream)
				{
					until = Min(until, voice.stop);
				}
			}

			uint64 limit = until;
			if (start < until)
			{
				const auto requested = static_cast<uint32>(until - start);
				for (const auto& voice : voices)
				{
					if ((begin < voice.stop) && voice.stream && (not voice.detached))
					{
						limit = Min(limit, (start + voice.stream->limitSynchronizedFrames(requested)));
					}
				}
			}

			for (auto& voice : voices)
			{
				if (begin < voice.stop)
				{
					finished |= voice.renderUntil(output + 2 * (begin - m_position), begin, until, (voice.detached ? until : limit));
				}
			}
			begin = until;
		}
		return finished;
	}

	void AudioMixer::render(float* const output, const uint32 frames) noexcept
	{
		if (frames == 0)
		{
			return;
		}

		std::fill_n(output, (size_t{ 2 } * frames), 0.0f);
		const uint64 end = (m_position + frames);
		bool finished = false;
		for (size_t i = 0; i < m_voices.size();)
		{
			auto& voice = m_voices[i];
			if (not voice.syncGroup)
			{
				finished |= voice.renderUntil(output, m_position, end, end);
				++i;
				continue;
			}

			// 同じ一括予約の音源は連続し、終了時の詰め替えでも順序を維持する。
			const size_t first = i++;
			while ((i < m_voices.size()) && (m_voices[i].syncGroup == voice.syncGroup))
			{
				++i;
			}
			finished |= renderGroup({ m_voices.data() + first, (i - first) }, output, end);
		}

		if (finished)
		{
			// 分割位置によって残る音の加算順が変わらないように詰める。
			m_voices.erase_all_if([end](const Voice& voice)
			{
				return (voice.stop <= end);
			});
		}
		m_position = end;
	}
}
