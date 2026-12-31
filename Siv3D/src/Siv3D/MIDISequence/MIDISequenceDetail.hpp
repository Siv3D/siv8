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
# include <algorithm>
# include <Siv3D/MIDISequence.hpp>
# include <Siv3D/Int128.hpp>
# include "MIDIData.hpp"

namespace s3d::detail
{
	// Keep the notes in attack order. The prefix maximum finds the first possible
	// block, and a local maximum skips gaps even when an old note is still held.
	template <class Note, uint64 Note::*Start, uint64 Note::*End>
	struct MIDIIntervalIndex
	{
		static constexpr size_t BlockSize = 128;

		struct Block
		{
			uint64 maximum;
			uint64 prefix;
		};

		std::vector<Block> blocks;

		void build(const std::vector<Note>& notes)
		{
			blocks.reserve((notes.size() + BlockSize - 1) / BlockSize);
			uint64 prefix = 0;
			for (size_t i = 0; i < notes.size();)
			{
				uint64 high = 0;
				const size_t last = std::min((i + BlockSize), notes.size());
				for (; i < last; ++i)
				{
					high = std::max(high, (notes[i].*End));
				}
				prefix = std::max(prefix, high);
				blocks.push_back({ high, prefix });
			}
		}

		[[nodiscard]]
		size_t lower(const std::vector<Note>& notes, const uint64 t) const
		{
			return static_cast<size_t>(std::ranges::lower_bound(notes, t, {}, Start) - notes.begin());
		}

		[[nodiscard]]
		size_t next(const std::vector<Note>& notes, const uint64 left, size_t i, const size_t last) const
		{
			while (i < last)
			{
				const size_t block = (i / BlockSize);
				const size_t end = std::min(last, ((block + 1) * BlockSize));
				if (left < blocks[block].maximum)
				{
					for (; i < end; ++i)
					{
						const auto& n = notes[i];
						if ((left < (n.*End)) && ((n.*Start) < (n.*End)))
						{
							return i;
						}
					}
				}
				i = end;
			}
			return last;
		}

		void find(const std::vector<Note>& notes, const uint64 left, const uint64 right, size_t& i, size_t& last) const
		{
			last = lower(notes, right);
			const auto first = std::ranges::upper_bound(blocks, left, {}, &Block::prefix);
			i = next(notes, left, (static_cast<size_t>(first - blocks.begin()) * BlockSize), last);
		}
	};

	struct MIDISequenceData
	{
		struct EventInfo
		{
			uint32 noteIndex = UINT32_MAX;
			uint8 port = 0;
		};

		smf::Song song;
		uint64 endTick = 0;
		std::vector<MIDITrackInfo> tracks;
		std::vector<MIDIEventID> order;
		std::vector<std::vector<EventInfo>> info;
		std::vector<MIDITempoChange> tempos;
		std::vector<uint128> tempoTimes;
		std::vector<MIDITimeSignature> signatures;
		std::vector<MIDIMarker> markers;
		std::vector<MIDIDiagnostic> diagnostics;
		std::vector<MIDINote> notes;
		MIDIIntervalIndex<MIDINote, &MIDINote::startTick, &MIDINote::holdEndTick> index;

		[[nodiscard]]
		uint128 weightedTicks(uint64 tick) const;

		[[nodiscard]]
		uint64 denominator() const noexcept
		{
			return (song.ppq * 1'000'000ull);
		}

		[[nodiscard]]
		MIDIEventView view(const MIDIEventID id) const
		{
			const auto& e = song.tracks[id.track].events[id.index];
			return { id, info[id.track][id.index].port, { e.tick, e.status, e.a, e.b, std::as_bytes(song.bytes(e.payload)) } };
		}
	};

	struct MIDISequenceAccess
	{
		[[nodiscard]]
		static Result<MIDISequence, MIDIError> Build(smf::Song&& song, bool edited = false);

		[[nodiscard]]
		static const smf::Song& Source(const MIDISequence& sequence)
		{
			return sequence.m_data->song;
		}

		[[nodiscard]]
		static Optional<uint32> NoteIndex(const MIDISequence& sequence, MIDIEventID id) noexcept;

		[[nodiscard]]
		static Result<MIDITimeline, MIDIError> CreateTimeline(const MIDISequence& sequence, uint32 sampleRate,
			double tempoScale, std::span<const int16> keys, Optional<WaveRange> loop = none, uint64 repeats = 0);

		[[nodiscard]]
		static uint64 SourceFrameAtTick(const MIDITimeline& timeline, uint64 tick);

		[[nodiscard]]
		static Result<void, MIDIError> Expand(MIDITimeline& timeline, WaveRange loop, uint64 repeats);
	};
}
