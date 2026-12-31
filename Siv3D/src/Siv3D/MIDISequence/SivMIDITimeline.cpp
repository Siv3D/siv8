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

# include "MIDISequenceDetail.hpp"
# include <Siv3D/detail/WaveTime.hpp>
# include <cmath>

namespace s3d
{
	namespace detail
	{
		struct MIDITimelineData
		{
			struct Note
			{
				uint64 start, keyUp, end;
				uint32 index;
				uint8 key;
			};

			std::shared_ptr<const MIDISequenceData> score;
			uint32 rate = 0;
			double scale = 1.0;
			uint64 frames = 0;
			std::vector<Note> notes;
			MIDIIntervalIndex<Note, &Note::start, &Note::end> index;

			[[nodiscard]]
			uint128 position(const uint64 tick) const
			{
				const uint128 numerator = (score->weightedTicks(tick) * rate);
				const uint64 denominator = score->denominator();
				if (scale == 1.0)
				{
					return ((numerator + (denominator / 2)) / denominator);
				}
				const double frame = (static_cast<double>(numerator) / denominator / scale);
				if (not (frame < static_cast<double>(SIZE_MAX)))
				{
					return (uint128{ SIZE_MAX } + 1);
				}
				return RoundWaveFrames(frame);
			}

			[[nodiscard]]
			uint64 frameAt(const uint64 tick) const
			{
				return (tick < score->endTick) ? static_cast<uint64>(position(tick)) : frames;
			}
		};

		Result<MIDITimeline, MIDIError> MIDISequenceAccess::CreateTimeline(const MIDISequence& sequence,
			const uint32 sampleRate, const double tempoScale, const std::span<const int16> keys,
			const Optional<WaveRange> loop, const uint64 repeats)
		{
			if ((sampleRate < Wave::MinSampleRate) || (Wave::MaxSampleRate < sampleRate))
			{
				return Err{ MIDIError{ MIDIErrorCode::InvalidSampleRate, U"Invalid MIDI sample rate" } };
			}
			if ((tempoScale <= 0.0) || (not std::isfinite(tempoScale)))
			{
				return Err{ MIDIError{ MIDIErrorCode::InvalidTempo, U"Invalid MIDI tempo scale" } };
			}
			const auto notes = sequence.notes();
			if ((not keys.empty()) && (keys.size() != notes.size()))
			{
				return Err{ MIDIError{ MIDIErrorCode::InvalidNote, U"MIDI key count mismatch" } };
			}
			MIDITimeline timeline;
			try
			{
				auto data = std::make_shared<MIDITimelineData>();
				data->score = sequence.m_data;
				data->rate = sampleRate;
				data->scale = tempoScale;
				const uint128 end = data->position(sequence.endTick());
				if (SIZE_MAX < end)
				{
					return Err{ MIDIError{ MIDIErrorCode::TimeOverflow, U"MIDI timeline is too long" } };
				}
				data->frames = static_cast<uint64>(end);
				data->notes.reserve(notes.size());
				for (uint32 i = 0; i < notes.size(); ++i)
				{
					const auto& n = notes[i];
					const int16 key = (keys.empty() ? n.key : keys[i]);
					if (key < 0)
					{
						continue;
					}
					const uint64 start = data->frameAt(n.startTick);
					const uint64 up = data->frameAt(n.keyUpTick);
					const uint64 held = (n.holdEndTick == n.keyUpTick) ? up : data->frameAt(n.holdEndTick);
					// An attack may survive even when both endpoints round to the same frame.
					data->notes.push_back({ start, up, held, i, static_cast<uint8>(key) });
				}
				data->index.build(data->notes);
				timeline.m_data = std::move(data);
			}
			catch (const std::bad_alloc&)
			{
				return Err{ MIDIError{ MIDIErrorCode::LimitExceeded, U"Out of memory" } };
			}
			if (loop)
			{
				if (const auto result = Expand(timeline, *loop, repeats); not result)
				{
					return Err{ result.error() };
				}
			}
			return timeline;
		}

		uint64 MIDISequenceAccess::SourceFrameAtTick(const MIDITimeline& timeline, const uint64 tick)
		{
			return timeline.m_data ? timeline.m_data->frameAt(tick) : 0;
		}

		Result<void, MIDIError> MIDISequenceAccess::Expand(MIDITimeline& timeline, const WaveRange loop, const uint64 repeats)
		{
			if (timeline.m_repeats)
			{
				return Err{ MIDIError{ MIDIErrorCode::ExpandedTimeline, U"MIDI loop is already expanded" } };
			}
			const uint64 end = timeline.scoreEndFrame();
			if ((loop.end <= loop.begin) || (end < loop.end))
			{
				return Err{ MIDIError{ MIDIErrorCode::InvalidRange, U"Invalid MIDI loop" } };
			}
			if (((SIZE_MAX - end) / (loop.end - loop.begin)) < repeats)
			{
				return Err{ MIDIError{ MIDIErrorCode::TimeOverflow, U"Expanded MIDI loop is too long" } };
			}
			timeline.m_loop = loop;
			timeline.m_repeats = repeats;
			return {};
		}
	}

	uint32 MIDITimeline::sampleRate() const noexcept
	{
		return m_data ? m_data->rate : 0;
	}

	uint64 MIDITimeline::scoreEndFrame() const noexcept
	{
		return m_data ? (m_data->frames + (m_loop.end - m_loop.begin) * m_repeats) : 0;
	}

	uint64 MIDITimeline::frameAtTick(const uint64 tick) const
	{
		const uint64 source = detail::MIDISequenceAccess::SourceFrameAtTick(*this, tick);
		return ((source < m_loop.end) ? source : (source + (m_loop.end - m_loop.begin) * m_repeats));
	}

	Result<WaveRange, MIDIError> MIDITimeline::frameRange(const MIDITickRange ticks) const
	{
		if (m_repeats)
		{
			return Err{ MIDIError{ MIDIErrorCode::ExpandedTimeline, U"MIDI loop is already expanded" } };
		}
		if ((not m_data) || (ticks.end <= ticks.begin) || (m_data->score->endTick < ticks.end))
		{
			return Err{ MIDIError{ MIDIErrorCode::InvalidRange, U"Invalid MIDI tick range" } };
		}
		const WaveRange frames{ frameAtTick(ticks.begin), frameAtTick(ticks.end) };
		if (frames.begin == frames.end)
		{
			return Err{ MIDIError{ MIDIErrorCode::InvalidRange, U"MIDI range is shorter than a frame" } };
		}
		return frames;
	}

	Result<MIDITimeline, MIDIError> MIDITimeline::withLoop(const WaveRange loop, const uint64 repeats) const
	{
		MIDITimeline result = *this;
		if (const auto status = detail::MIDISequenceAccess::Expand(result, loop, repeats); not status)
		{
			return Err{ status.error() };
		}
		return result;
	}

	MIDIAttackRange MIDITimeline::attacksIn(const WaveRange outputFrames) const&
	{
		// Unlike a held interval, a point event can be scheduled at the exact score end.
		const size_t end = scoreEndFrame();
		const size_t limit = (m_data && (end < SIZE_MAX)) ? (end + 1) : end;
		return { m_data.get(), { { outputFrames.begin, std::min(outputFrames.end, limit) }, m_loop, m_repeats } };
	}

	MIDISegmentRange MIDITimeline::segments(const WaveRange outputFrames) const&
	{
		return { { outputFrames.begin, std::min<size_t>(outputFrames.end, scoreEndFrame()) }, m_loop, m_repeats };
	}

	MIDIRelativeNoteRange MIDITimeline::notesAround(const uint64 frame, const Duration before, const Duration after) const&
	{
		const size_t left = detail::WaveSampleIndex(before, sampleRate(), frame);
		const size_t right = detail::WaveSampleIndex(after, sampleRate(), (SIZE_MAX - frame));
		return { m_data.get(), frame, segments({ (frame - left), (frame + right) }) };
	}

	MIDISegmentRange::MIDISegmentRange(const WaveRange frames, const WaveRange loop, const uint64 repeats) noexcept
		: m_frames{ frames }
		, m_loop{ loop }
		, m_repeats{ repeats } {}

	MIDISegmentRange MIDISegmentRange::begin() const noexcept
	{
		return *this;
	}

	std::default_sentinel_t MIDISegmentRange::end() const noexcept
	{
		return {};
	}

	bool MIDISegmentRange::operator ==(std::default_sentinel_t) const noexcept
	{
		return (m_frames.end <= m_frames.begin);
	}

	void MIDISegmentRange::operator ++(int)
	{
		++(*this);
	}

	MIDITimelineSegment MIDISegmentRange::operator *() const
	{
		const size_t p = m_frames.begin;
		const size_t end = m_frames.end;
		if (not m_repeats)
		{
			return { m_frames, p, none };
		}
		if (p < m_loop.begin)
		{
			return { { p, std::min(end, m_loop.begin) }, p, none };
		}
		const size_t length = (m_loop.end - m_loop.begin);
		const size_t pass = ((p - m_loop.begin) / length);
		if (pass <= m_repeats)
		{
			const size_t first = (p - pass * length);
			return { { first, std::min(m_loop.end, (end - pass * length)) }, p, pass };
		}
		const size_t shift = (m_repeats * length);
		return { { p - shift, end - shift }, p, none };
	}

	MIDISegmentRange& MIDISegmentRange::operator ++()
	{
		const auto part = (**this).originalFrames;
		m_frames.begin += (part.end - part.begin);
		return *this;
	}

	void MIDISegmentRange::skipEmpty(const MIDITimelineSegment& current)
	{
		if (current.pass && (current.originalFrames == m_loop))
		{
			// A complete empty pass also rules out every following copy.
			m_frames.begin = (m_loop.end + (m_loop.end - m_loop.begin) * m_repeats);
		}
		else
		{
			++(*this);
		}
	}

	MIDIAttackRange::MIDIAttackRange(const detail::MIDITimelineData* data, MIDISegmentRange segments)
		: m_data{ data }
		, m_segments{ segments }
	{
		findSegment();
	}

	void MIDIAttackRange::findSegment()
	{
		while (m_segments != m_segments.end())
		{
			m_current = *m_segments;
			const auto range = m_current.originalFrames;
			m_index = m_data->index.lower(m_data->notes, range.begin);
			m_end = m_data->index.lower(m_data->notes, range.end);
			if (m_index != m_end)
			{
				break;
			}
			m_segments.skipEmpty(m_current);
		}
	}

	MIDIAttackRange MIDIAttackRange::begin() const noexcept
	{
		return *this;
	}

	std::default_sentinel_t MIDIAttackRange::end() const noexcept
	{
		return {};
	}

	bool MIDIAttackRange::operator ==(std::default_sentinel_t) const noexcept
	{
		return (m_index == m_end);
	}

	MIDIAttack MIDIAttackRange::operator *() const
	{
		const auto& n = m_data->notes[m_index];
		const uint64 shift = (m_current.outputBegin - m_current.originalFrames.begin);
		return { m_data->score->notes[n.index], n.key, (n.start + shift), m_current.pass };
	}

	MIDIAttackRange& MIDIAttackRange::operator ++()
	{
		if (++m_index == m_end)
		{
			++m_segments;
			findSegment();
		}
		return *this;
	}

	void MIDIAttackRange::operator ++(int)
	{
		++(*this);
	}

	MIDIRelativeNoteRange::MIDIRelativeNoteRange(const detail::MIDITimelineData* data, const uint64 frame, MIDISegmentRange segments)
		: m_data{ data }
		, m_frame{ frame }
		, m_segments{ segments }
	{
		findSegment();
	}

	void MIDIRelativeNoteRange::findSegment()
	{
		while (m_segments != m_segments.end())
		{
			m_current = *m_segments;
			const WaveRange range = m_current.originalFrames;
			m_data->index.find(m_data->notes, range.begin, range.end, m_index, m_end);
			if (m_index != m_end)
			{
				break;
			}
			m_segments.skipEmpty(m_current);
		}
	}

	MIDIRelativeNoteRange MIDIRelativeNoteRange::begin() const noexcept
	{
		return *this;
	}

	std::default_sentinel_t MIDIRelativeNoteRange::end() const noexcept
	{
		return {};
	}

	bool MIDIRelativeNoteRange::operator ==(std::default_sentinel_t) const noexcept
	{
		return (m_index == m_end);
	}

	void MIDIRelativeNoteRange::operator ++(int)
	{
		++(*this);
	}

	MIDIRelativeNote MIDIRelativeNoteRange::operator *() const
	{
		const auto& n = m_data->notes[m_index];
		const auto& source = m_data->score->notes[n.index];
		const auto loop = m_segments.m_loop;
		const auto range = m_current.originalFrames;
		const uint64 shift = (m_current.outputBegin - range.begin);
		// Clip at splice points only, never at the edges of the visible window.
		uint64 first = 0, last = m_data->frames;
		if (m_current.pass)
		{
			first = loop.begin;
			last = loop.end;
		}
		else if (m_segments.m_repeats)
		{
			if (range.begin < loop.begin)
			{
				last = loop.begin;
			}
			else
			{
				first = loop.end;
			}
		}
		const auto offset = [&](const uint64 t)
		{
			const uint64 pos = (t + shift);
			const double diff = (pos < m_frame) ? -static_cast<double>(m_frame - pos) : static_cast<double>(pos - m_frame);
			return Duration{ diff / m_data->rate };
		};
		const bool actualOff = ((source.keyEnd == MIDIKeyEnd::NoteOff) || (source.keyEnd == MIDIKeyEnd::ZeroVelocity));
		const bool lastPass = (m_current.pass == m_segments.m_repeats);
		const bool atExit = ((n.keyUp == last) && ((n.end == last) || (last == m_data->frames)));
		const bool release = (actualOff && (first <= n.keyUp)
			&& ((n.keyUp < last) || (atExit && ((not m_current.pass) || lastPass))));
		return { source, n.key, m_current.pass, offset(std::max(first, n.start)),
			offset(std::clamp(n.keyUp, first, last)), offset(std::min(n.end, last)), (first <= n.start), release };
	}

	MIDIRelativeNoteRange& MIDIRelativeNoteRange::operator ++()
	{
		m_index = m_data->index.next(m_data->notes, m_current.originalFrames.begin, (m_index + 1), m_end);
		if (m_index == m_end)
		{
			++m_segments;
			findSegment();
		}
		return *this;
	}

	MIDIRelativeNote::MIDIRelativeNote(const MIDINote& source, const uint8 playedKey, const Optional<uint64> iteration,
		const Duration start, const Duration up, const Duration end, const bool attack, const bool release) noexcept
		: note{ source }
		, key{ playedKey }
		, pass{ iteration }
		, startOffset{ start }
		, keyUpOffset{ up }
		, holdEndOffset{ end }
		, m_attack{ attack }
		, m_release{ release } {}

	bool MIDIRelativeNote::hasAttack() const noexcept
	{
		return m_attack;
	}

	bool MIDIRelativeNote::hasKeyUp() const noexcept
	{
		return m_release;
	}

	bool MIDIRelativeNote::isKeyDown() const noexcept
	{
		return ((startOffset <= Duration::zero()) && (Duration::zero() < keyUpOffset));
	}

	bool MIDIRelativeNote::isPedalHeld() const noexcept
	{
		return ((keyUpOffset <= Duration::zero()) && (Duration::zero() < holdEndOffset));
	}
}
