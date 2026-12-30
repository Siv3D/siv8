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
# include <limits>

namespace s3d::detail
{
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

	AudioMixer::VoiceID AudioMixer::play(const WaveView source, const Playback playback, std::atomic<bool>* const finished) noexcept
	{
		if (source.empty() || (source.sampleRate() != SampleRate)
			|| (playback.loop && (not playback.loop->isValid(source.size())))
			|| (playback.startFrame < m_position) || (m_voices.size() == m_maxVoices))
		{
			return VoiceID::Invalid;
		}

		const auto id = static_cast<VoiceID>(++m_lastID);
		const uint64 start = playback.startFrame;
		Voice voice{ id, source, start, (start + source.size()), { playback.gain, playback.gain }, finished };
		if (playback.loop && (playback.loop->repeats != 0))
		{
			const auto& loop = *playback.loop;
			voice.loopBegin = static_cast<size_t>(loop.begin);
			voice.boundary = static_cast<size_t>(loop.end.value_or(source.size()));
			voice.repeats = loop.repeats;
			voice.stop = std::numeric_limits<uint64>::max();
		}
		m_voices.push_back(voice);
		return id;
	}

	AudioMixer::VoiceID AudioMixer::playStream(AudioStream& stream, const uint64 start, const float gain, std::atomic<bool>* const finished) noexcept
	{
		if ((start < m_position) || (m_voices.size() == m_maxVoices))
		{
			return VoiceID::Invalid;
		}

		const auto id = static_cast<VoiceID>(++m_lastID);
		m_voices.push_back(Voice{ id, {}, start, std::numeric_limits<uint64>::max(), { gain, gain }, finished, &stream });
		return id;
	}

	bool AudioMixer::stop(const VoiceID id, const uint64 frame) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (frame < m_position))
		{
			return false;
		}

		if ((frame == m_position) || (frame <= it->start))
		{
			it->finish();
			m_voices.erase(it);
		}
		else
		{
			it->stop = Min(it->stop, frame);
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

		if (it->stream)
		{
			it->stream->requestLoopExit();
		}
		else if (it->cursor == it->source.size())
		{
			it->finish();
			m_voices.erase(it);
		}
		else
		{
			it->playToEnd(Max(m_position, it->start));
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

	bool AudioMixer::setGain(const VoiceID id, const float target, const uint64 begin, const uint64 end) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (begin < m_position) || (begin < it->start)
			|| (it->stop <= begin) || (end < begin))
		{
			return false;
		}

		auto& gain = it->gain;
		if ((m_position < gain.end) && (begin != m_position))
		{
			return false;
		}

		const float from = gain.at(m_position);
		const double step = ((begin == end) ? 0.0 : ((static_cast<double>(target) - from) / static_cast<double>(end - begin)));
		gain = { from, target, begin, end, step };
		return true;
	}

	void AudioMixer::Voice::playToEnd(const uint64 frame) noexcept
	{
		boundary = source.size();
		stop = Min(stop, (frame + (boundary - cursor)));
	}

	void AudioMixer::Voice::mix(float* output, uint64 begin, uint64 end) noexcept
	{
		// 常駐音源のループ、リングの折り返しのどちらでも、連続する入力区間を同じ時計で加算する。
		const auto mixFrames = [&](const std::span<const StereoSampleFloat32> input) noexcept
		{
			const uint64 limit = (begin + input.size());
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
			if (stream->consume(static_cast<size_t>(end - begin), mixFrames))
			{
				stop = begin;
			}
			return;
		}

		while (begin < end)
		{
			// 境界でブロックが終わったときは、次のブロック先頭の解除指示を待ってから折り返す。
			if (cursor == boundary)
			{
				cursor = loopBegin;
				if (repeats && (--*repeats == 0))
				{
					// 最後の周回で自然終了を確定し、長い区間と周回数の積を求めずに済ませる。
					playToEnd(begin);
					end = Min(end, stop);
				}
			}
			const size_t count = Min((boundary - cursor), static_cast<size_t>(end - begin));
			mixFrames({ source.data() + cursor, count });
			cursor += count;
		}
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
		for (auto& voice : m_voices)
		{
			if (voice.start < end)
			{
				const uint64 begin = Max(m_position, voice.start);
				voice.mix((output + 2 * (begin - m_position)), begin, Min(end, voice.stop));
				if (voice.stop <= end)
				{
					voice.finish();
					finished = true;
				}
			}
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
