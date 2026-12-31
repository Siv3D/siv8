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
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/FileSystem/AtomicFileWriter.hpp>

namespace s3d
{
	uint128 detail::MIDISequenceData::weightedTicks(const uint64 tick) const
	{
		const auto it = std::ranges::upper_bound(tempos, tick, {}, &MIDITempoChange::tick);
		if (it == tempos.begin())
		{
			return (uint128{ tick } * 500'000);
		}
		const auto i = static_cast<size_t>(it - tempos.begin() - 1);
		return (tempoTimes[i] + uint128{ tick - tempos[i].tick } * tempos[i].microsecondsPerQuarter);
	}

	MIDIEventRange::MIDIEventRange(const detail::MIDISequenceData* data, const uint32 track, const size_t count) noexcept
		: m_data{ data }
		, m_track{ track }
		, m_end{ count } {}

	MIDIEventRange MIDIEventRange::begin() const noexcept
	{
		return *this;
	}

	std::default_sentinel_t MIDIEventRange::end() const noexcept
	{
		return {};
	}

	bool MIDIEventRange::operator ==(std::default_sentinel_t) const noexcept
	{
		return (m_index == m_end);
	}

	void MIDIEventRange::operator ++(int)
	{
		++(*this);
	}

	MIDIEventView MIDIEventRange::operator *() const
	{
		return m_data->view((m_track == UINT32_MAX) ? m_data->order[m_index]
			: MIDIEventID{ m_track, static_cast<uint32>(m_index) });
	}

	MIDIEventRange& MIDIEventRange::operator ++()
	{
		++m_index;
		return *this;
	}

	MIDINoteRange::MIDINoteRange(const detail::MIDISequenceData* data, const MIDITickRange ticks)
		: m_data{ data }
		, m_beginTick{ ticks.begin }
	{
		if (ticks.begin < ticks.end)
		{
			data->index.find(data->notes, ticks.begin, ticks.end, m_index, m_end);
		}
	}

	MIDINoteRange MIDINoteRange::begin() const noexcept
	{
		return *this;
	}

	std::default_sentinel_t MIDINoteRange::end() const noexcept
	{
		return {};
	}

	bool MIDINoteRange::operator ==(std::default_sentinel_t) const noexcept
	{
		return (m_index == m_end);
	}

	void MIDINoteRange::operator ++(int)
	{
		++(*this);
	}

	const MIDINote& MIDINoteRange::operator *() const
	{
		return m_data->notes[m_index];
	}

	MIDINoteRange& MIDINoteRange::operator ++()
	{
		m_index = m_data->index.next(m_data->notes, m_beginTick, (m_index + 1), m_end);
		return *this;
	}

	MIDISequence::MIDISequence(std::shared_ptr<const detail::MIDISequenceData> data)
		: m_data{ std::move(data) } {}

	Result<MIDISequence, MIDIError> MIDISequence::Load(const FilePathView path, const MIDIReadOptions& options)
	{
		BinaryFileReader reader{ path };
		return Load(reader, options);
	}

	Result<MIDISequence, MIDIError> MIDISequence::Load(IReader& reader, const MIDIReadOptions& options)
	{
		if (not reader.isOpen())
		{
			return Err{ MIDIError{ MIDIErrorCode::OpenFailed, U"Cannot open MIDI input" } };
		}
		const int64 pos = reader.getPos();
		const int64 size = reader.size();
		if ((pos < 0) || (size < pos))
		{
			return Err{ MIDIError{ MIDIErrorCode::ReadFailed, U"Invalid MIDI reader position" } };
		}
		const int64 remaining = (size - pos);
		if ((options.maxInputBytes < static_cast<uint64>(remaining)) || (UINT32_MAX < remaining))
		{
			return Err{ MIDIError{ MIDIErrorCode::LimitExceeded, U"MIDI input exceeds size limit" } };
		}
		try
		{
			Blob bytes(static_cast<size_t>(remaining));
			if (not reader.readFully(bytes.data(), remaining))
			{
				return Err{ MIDIError{ MIDIErrorCode::ReadFailed, U"Cannot read MIDI input" } };
			}
			return Load(std::span<const Byte>{ bytes.data(), bytes.size() }, options);
		}
		catch (const std::bad_alloc&)
		{
			return Err{ MIDIError{ MIDIErrorCode::LimitExceeded, U"Out of memory" } };
		}
	}

	Result<MIDISequence, MIDIError> MIDISequence::Load(const std::span<const Byte> bytes, const MIDIReadOptions& options)
	{
		auto song = detail::smf::Decode({ reinterpret_cast<const uint8*>(bytes.data()), bytes.size() }, options);
		if (not song)
		{
			return Err{ std::move(song.error()) };
		}
		return detail::MIDISequenceAccess::Build(std::move(*song));
	}

	MIDIFileFormat MIDISequence::format() const noexcept
	{
		return m_data->song.format;
	}

	uint32 MIDISequence::ticksPerQuarterNote() const noexcept
	{
		return m_data->song.ppq;
	}

	uint64 MIDISequence::endTick() const noexcept
	{
		return m_data->endTick;
	}

	Duration MIDISequence::duration() const noexcept
	{
		return timeAtTick(endTick());
	}

	Duration MIDISequence::timeAtTick(const uint64 tick) const
	{
		return Duration{ static_cast<double>(m_data->weightedTicks(std::min(tick, endTick()))) / m_data->denominator() };
	}

	uint64 MIDISequence::tickAtTime(const Duration time) const
	{
		if (time <= Duration::zero())
		{
			return 0;
		}
		// Compare against the same conversion as timeAtTick, including at tempo changes.
		uint64 low = 0, high = endTick();
		while (low < high)
		{
			const uint64 mid = (high - (high - low) / 2);
			if (timeAtTick(mid) <= time)
			{
				low = mid;
			}
			else
			{
				high = (mid - 1);
			}
		}
		return low;
	}

	MIDIEventRange MIDISequence::events() const&
	{
		return { m_data.get(), UINT32_MAX, m_data->order.size() };
	}

	MIDIEventRange MIDISequence::events(const uint32 track) const&
	{
		return { m_data.get(), track, ((track < tracks().size()) ? tracks()[track].eventCount : 0) };
	}

	Optional<MIDIEventView> MIDISequence::event(const MIDIEventID id) const&
	{
		if ((tracks().size() <= id.track) || (tracks()[id.track].eventCount <= id.index))
		{
			return none;
		}
		return m_data->view(id);
	}

	std::span<const MIDITrackInfo> MIDISequence::tracks() const& noexcept
	{
		return m_data->tracks;
	}

	std::span<const MIDITempoChange> MIDISequence::tempoChanges() const& noexcept
	{
		return m_data->tempos;
	}

	std::span<const MIDITimeSignature> MIDISequence::timeSignatures() const& noexcept
	{
		return m_data->signatures;
	}

	std::span<const MIDIMarker> MIDISequence::markers() const& noexcept
	{
		return m_data->markers;
	}

	std::span<const MIDIDiagnostic> MIDISequence::diagnostics() const& noexcept
	{
		return m_data->diagnostics;
	}

	std::span<const MIDINote> MIDISequence::notes() const& noexcept
	{
		return m_data->notes;
	}

	std::span<const MIDINote> MIDISequence::notesStartingIn(const MIDITickRange ticks) const&
	{
		if (ticks.end <= ticks.begin)
		{
			return {};
		}
		const size_t first = m_data->index.lower(m_data->notes, ticks.begin);
		const size_t last = m_data->index.lower(m_data->notes, ticks.end);
		return notes().subspan(first, (last - first));
	}

	MIDINoteRange MIDISequence::notesOverlapping(const MIDITickRange ticks) const&
	{
		return { m_data.get(), ticks };
	}

	MIDINoteRange MIDISequence::notesAt(const uint64 tick) const&
	{
		return notesOverlapping({ tick, (tick + 1) });
	}

	Result<MIDITimeline, MIDIError> MIDISequence::createTimeline(const uint32 sampleRate) const
	{
		return detail::MIDISequenceAccess::CreateTimeline(*this, sampleRate, 1.0, {});
	}

	Result<Blob, MIDIError> MIDISequence::encode() const
	{
		return detail::smf::Encode(m_data->song);
	}

	namespace
	{
		Result<void, MIDIError> WriteMIDI(IWriter& writer, const Blob& blob)
		{
			const auto size = static_cast<int64>(blob.size());
			if ((not writer.isOpen()) || (writer.write(blob.data(), size) != size))
			{
				return Err{ MIDIError{ MIDIErrorCode::WriteFailed, U"Cannot write MIDI output" } };
			}
			return {};
		}
	}

	Result<void, MIDIError> MIDISequence::encode(IWriter& writer) const
	{
		const auto bytes = encode();
		if (not bytes)
		{
			return Err{ bytes.error() };
		}
		return WriteMIDI(writer, *bytes);
	}

	Result<void, MIDIError> MIDISequence::save(const FilePathView path) const
	{
		const auto bytes = encode();
		if (not bytes)
		{
			return Err{ bytes.error() };
		}
		detail::AtomicFileWriter writer;
		if (not writer.open(path, true))
		{
			return Err{ MIDIError{ MIDIErrorCode::OpenFailed, U"Cannot open MIDI output" } };
		}
		if (const auto written = WriteMIDI(writer, *bytes); not written)
		{
			return written;
		}
		if (not writer.commit())
		{
			return Err{ MIDIError{ MIDIErrorCode::CommitFailed, U"Cannot commit MIDI output" } };
		}
		return {};
	}
}
