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

# include <Siv3D/MIDISequenceBuilder.hpp>
# include <Siv3D/MIDISequence/MIDISequenceDetail.hpp>
# include <Siv3D/MIDISequence/SMFValidation.hpp>
# include <Siv3D/Unicode.hpp>
# include <algorithm>
# include <bit>
# include <cmath>
# include <set>
# include <tuple>

namespace s3d
{
	namespace
	{
		namespace smf = detail::smf;

		using Event = smf::Event;

		[[nodiscard]]
		constexpr bool IsDataByte(const int32 value) noexcept
		{
			return ((0 <= value) && (value <= 127));
		}

		[[nodiscard]]
		constexpr bool IsChannel(const int32 channel) noexcept
		{
			return ((0 <= channel) && (channel <= 15));
		}

		[[nodiscard]]
		constexpr bool IsConductorEvent(const Event& e) noexcept
		{
			return ((e.status == 0xFF) && ((e.a == 0x51) || (e.a == 0x58)));
		}

		// Channel events have no payload. The builder uses that field for the
		// nonzero ID of an addNote() pair. Strip all IDs before finalization.
		[[nodiscard]]
		constexpr bool IsGenerated(const Event& e) noexcept
		{
			return ((0x80 <= e.status) && (e.status <= 0x9F) && e.payload);
		}

		struct TrackEdits
		{
			uint32 originalCount = 0;
			Optional<uint64> endOperation;
			std::vector<uint64> noteOperations;
		};

		struct ExpectedOff
		{
			uint32 index = 0; // A positive-length note's Note Off can never be at index 0.
			uint32 note = 0;
		};

		// A control, port change or any other explicit event is a barrier. Only
		// permute slots of the same key, leaving all other events in place.
		void OrderEndpoints(const smf::Song& song, const uint32 track, const TrackEdits& edits,
			std::vector<Event>& events, std::vector<uint32>& onSlots)
		{
			struct Slot
			{
				uint32 index, key, block;
			};

			struct Endpoint
			{
				Event event;
				uint32 block, rank;
			};

			// All releases have a preceding attack. Attacks keep their relative
			// order even when a release moves before a simultaneous reattack.
			const auto rank = [&](const Event& e) { return (e.status < 0x90) ? onSlots[e.payload - 1] : UINT32_MAX; };
			std::vector<Slot> slots;
			std::vector<Endpoint> ordered;
			uint8 port = 0;
			for (uint32 i = 0; i < events.size();)
			{
				const uint64 tick = events[i].tick;
				slots.clear();
				uint32 block = 0, previous = 0;
				bool needsOrder = false;
				do
				{
					const auto& e = events[i];
					if (IsGenerated(e))
					{
						const uint32 key = ((port << 11) | ((e.status & 15) << 7) | e.a);
						slots.push_back({ i, key, block });
						if (0x90 <= e.status)
						{
							onSlots[e.payload - 1] = i;
						}
						const uint32 current = rank(e);
						needsOrder |= (current < previous);
						previous = current;
					}
					else
					{
						++block;
						if ((e.status == 0xFF) && (e.a == 0x21))
						{
							port = song.bytes(e.payload).front();
						}
					}
					++i;
				}
				while ((i < events.size()) && (events[i].tick == tick));

				if (not needsOrder)
				{
					continue;
				}

				std::ranges::stable_sort(slots, {}, &Slot::key);
				for (size_t first = 0; first < slots.size();)
				{
					size_t last = first;
					ordered.clear();
					do
					{
						const auto& slot = slots[last++];
						const auto& e = events[slot.index];
						ordered.push_back({ e, slot.block, rank(e) });
					}
					while ((last < slots.size()) && (slots[last].key == slots[first].key));

					std::ranges::stable_sort(ordered, {}, &Endpoint::rank);
					for (size_t j = first; j < last; ++j)
					{
						const auto& endpoint = ordered[j - first];
						if (endpoint.block != slots[j].block)
						{
							throw MIDIError{ MIDIErrorCode::OrderConflict, U"Cannot move a MIDI Note Off across an explicit event",
								none, tick, track, none, edits.noteOperations[endpoint.event.payload - 1] };
						}
						events[slots[j].index] = endpoint.event;
					}
					first = last;
				}
			}
		}

		void PrepareTrack(smf::Song& song, const uint32 track, const TrackEdits& edits, std::vector<ExpectedOff>& expected)
		{
			auto& source = song.tracks[track];
			auto& events = source.events;
			std::erase_if(events, [](const Event& e) { return (e.status == 0); });
			if (not std::ranges::is_sorted(events, {}, &Event::tick))
			{
				std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return (a.tick < b.tick); });
			}
			if ((not events.empty()) && (source.endTick < events.back().tick))
			{
				if (edits.endOperation)
				{
					throw MIDIError{ MIDIErrorCode::InvalidEnd, U"MIDI track ends before its last event",
						none, source.endTick, track, none, edits.endOperation };
				}
				source.endTick = events.back().tick;
			}

			if (edits.noteOperations.empty())
			{
				return;
			}

			std::vector<uint32> onSlots(edits.noteOperations.size());
			OrderEndpoints(song, track, edits, events, onSlots);
			expected.resize(events.size());
			for (uint32 i = 0; i < events.size(); ++i)
			{
				auto& e = events[i];
				if (IsGenerated(e))
				{
					const uint32 id = (e.payload - 1);
					e.payload = 0;
					if (0x90 <= e.status)
					{
						onSlots[id] = i;
					}
					else
					{
						expected[onSlots[id]] = { i, id };
					}
				}
			}
		}

		// Do not carry discarded payloads forward through repeated toBuilder() edits.
		void CompactPayloads(smf::Song& song)
		{
			smf::Song packed;
			auto copy = [&](uint32& id)
			{
				if (id)
				{
					id = packed.store(song.bytes(id));
				}
			};

			copy(song.headerExtra);
			for (auto& extra : song.extras)
			{
				copy(extra.payload);
			}
			for (auto& track : song.tracks)
			{
				copy(track.endExtra);
				for (auto& e : track.events)
				{
					copy(e.payload);
				}
			}
			song.pool = std::move(packed.pool);
			song.slices = std::move(packed.slices);
		}
	}

	struct MIDISequenceBuilder::Data
	{
		smf::Song song;
		std::vector<TrackEdits> tracks;
		Optional<MIDIError> error;
		uint64 operationCount = 0;
		bool edited = false;
		bool discardedPayload = false;

		// Created on the first setter. Index every duplicate so removing the last
		// one exposes its predecessor without rescanning track 0.
		using ConductorKey = std::tuple<uint64, uint8, uint32>; // tick, meta type, event slot
		Optional<std::set<ConductorKey>> conductor;

		Data(const uint32 ppq, const MIDIFileFormat format)
			: tracks(1)
		{
			song.ppq = ppq;
			song.format = format;
			song.tracks.emplace_back();
			if ((format != MIDIFileFormat::Format0) && (format != MIDIFileFormat::Format1))
			{
				fail(MIDIErrorCode::UnsupportedFormat, U"Only MIDI formats 0 and 1 are supported");
			}
			else if ((ppq == 0) || (0x7FFF < ppq))
			{
				fail(MIDIErrorCode::InvalidDivision, U"MIDI division must be 1 to 32767 PPQ");
			}
		}

		explicit Data(const smf::Song& source)
			: song{ source }
			, tracks(source.tracks.size())
		{
			for (size_t i = 0; i < tracks.size(); ++i)
			{
				tracks[i].originalCount = static_cast<uint32>(song.tracks[i].events.size());
			}
		}

		[[nodiscard]]
		bool beginOperation() noexcept
		{
			++operationCount;
			return (not error);
		}

		void fail(const MIDIErrorCode code, const char32_t* message, const Optional<uint32> track = none,
			const Optional<uint64> tick = none, const Optional<uint32> originalIndex = none)
		{
			error = MIDIError{ code, message, none, tick, track };
			if (operationCount)
			{
				error->operation = (operationCount - 1);
			}
			if (originalIndex)
			{
				error->originalEvent = MIDIEventID{ *track, *originalIndex };
			}
		}

		[[nodiscard]]
		bool canAppend(const uint32 track, const uint64 tick, const uint32 count = 1)
		{
			if (tracks.size() <= track)
			{
				fail(MIDIErrorCode::InvalidTrack, U"Unknown MIDI track", track, tick);
			}
			else if ((UINT32_MAX - count) < song.tracks[track].events.size())
			{
				fail(MIDIErrorCode::LimitExceeded, U"Too many MIDI events", track, tick);
			}
			return (not error);
		}

		[[nodiscard]]
		Event* original(const MIDIEventID id)
		{
			if ((id.track >= tracks.size()) || (id.index >= tracks[id.track].originalCount)
				|| (song.tracks[id.track].events[id.index].status == 0))
			{
				fail(MIDIErrorCode::InvalidEvent, U"Missing or removed original MIDI event", id.track, none, id.index);
				return nullptr;
			}
			return &song.tracks[id.track].events[id.index];
		}

		void discard(const MIDIEventID id)
		{
			const auto& e = song.tracks[id.track].events[id.index];
			if (conductor && (id.track == 0) && IsConductorEvent(e))
			{
				conductor->erase({ e.tick, e.a, id.index });
			}
			discardedPayload |= (e.payload != 0);
			edited = true;
		}

		void write(const uint32 track, const MIDIEvent& event, const Optional<uint32> index = none)
		{
			const auto [tick, status, a, b, payload] = event;
			const bool channel = ((0x80 <= status) && (status <= 0xEF));
			const bool meta = (status == 0xFF);
			if ((not channel) && (not meta) && (status != 0xF0) && (status != 0xF7))
			{
				fail(MIDIErrorCode::InvalidStatus, U"Invalid MIDI status", track, tick, index);
				return;
			}
			const uint8 s = static_cast<uint8>(status);
			if ((not IsDataByte(a)) || (not IsDataByte(b)) || ((not channel || smf::oneByte(s)) && b)
				|| ((not channel) && (not meta) && a) || (channel && (not payload.empty())))
			{
				fail(MIDIErrorCode::InvalidData, U"Invalid data for MIDI status", track, tick, index);
				return;
			}
			if (meta && (a == 0x2F))
			{
				fail(MIDIErrorCode::InvalidEnd, U"Use setEndTick() for End of Track", track, tick, index);
				return;
			}
			if ((payload.size() > smf::MaxDelta) || (payload.size() > (UINT32_MAX - song.pool.size())))
			{
				fail(MIDIErrorCode::LimitExceeded, U"MIDI payload too large", track, tick, index);
				return;
			}
			const std::span bytes{ reinterpret_cast<const uint8*>(payload.data()), payload.size() };
			if (meta)
			{
				if (const auto code = smf::ValidateMeta(static_cast<uint8>(a), bytes))
				{
					fail(*code, U"Invalid MIDI meta event", track, tick, index);
					return;
				}
			}
			const Event e{ tick, song.store(bytes), s, static_cast<uint8>(a), static_cast<uint8>(b) };
			auto& events = song.tracks[track].events;
			if (index)
			{
				discard({ track, *index });
				events[*index] = e;
			}
			else
			{
				events.push_back(e);
			}
			if (conductor && (track == 0) && IsConductorEvent(e))
			{
				conductor->emplace(e.tick, e.a, index.value_or(static_cast<uint32>(events.size() - 1)));
			}
			edited = true;
		}

		void append(const uint32 track, const MIDIEvent& event)
		{
			if (canAppend(track, event.tick))
			{
				write(track, event);
			}
		}

		void setMeta(const uint64 tick, const uint8 type, const std::span<const uint8> bytes, const size_t replaceCount)
		{
			if (not canAppend(0, tick))
			{
				return;
			}
			auto& events = song.tracks[0].events;
			if (not conductor)
			{
				conductor.emplace();
				for (uint32 i = 0; i < events.size(); ++i)
				{
					const auto& e = events[i];
					if (IsConductorEvent(e))
					{
						conductor->emplace(e.tick, e.a, i);
					}
				}
			}
			const auto pos = conductor->lower_bound({ tick, type, UINT32_MAX });
			if (pos != conductor->begin())
			{
				const auto [lastTick, lastType, index] = *std::prev(pos);
				if ((tick == lastTick) && (type == lastType))
				{
					// Retain any extension bytes and custom clock settings in this event's slice.
					const auto offset = song.slices[events[index].payload].offset;
					std::copy_n(bytes.data(), replaceCount, (song.pool.data() + offset));
					edited = true;
					return;
				}
			}
			if (bytes.size() > (UINT32_MAX - song.pool.size()))
			{
				fail(MIDIErrorCode::LimitExceeded, U"MIDI payload too large", 0, tick);
				return;
			}
			conductor->emplace_hint(pos, tick, type, static_cast<uint32>(events.size()));
			events.push_back(song.meta(tick, type, bytes));
			edited = true;
		}

		[[nodiscard]]
		Result<MIDISequence, MIDIError> finish(smf::Song&& result) const
		{
			std::vector<std::vector<ExpectedOff>> expected(tracks.size());
			bool hasNotes = false;
			for (uint32 i = 0; i < tracks.size(); ++i)
			{
				PrepareTrack(result, i, tracks[i], expected[i]);
				hasNotes |= (not expected[i].empty());
			}
			if (discardedPayload)
			{
				CompactPayloads(result);
			}

			auto sequence = detail::MIDISequenceAccess::Build(std::move(result), edited);
			if ((not sequence) && (sequence.error().code == MIDIErrorCode::DeltaTooLong)
				&& sequence.error().track && (not sequence.error().event))
			{
				sequence.error().operation = tracks[*sequence.error().track].endOperation;
			}
			if (sequence && hasNotes)
			{
				for (const auto& note : sequence->notes())
				{
					const auto [track, index] = note.onEvent;
					if (expected[track].empty())
					{
						continue;
					}
					const auto off = expected[track][index];
					if (off.index && (note.offEvent != MIDIEventID{ track, off.index }))
					{
						return Err{ MIDIError{ MIDIErrorCode::NotePairMismatch, U"MIDI note cannot retain its Note Off",
							none, note.startTick, track, index, tracks[track].noteOperations[off.note] } };
					}
				}
			}
			return sequence;
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	MIDISequenceBuilder::MIDISequenceBuilder(const uint32 ticksPerQuarterNote, const MIDIFileFormat format)
		: m_data{ std::make_unique<Data>(ticksPerQuarterNote, format) } {}

	MIDISequenceBuilder::MIDISequenceBuilder(const MIDISequence& source)
		: m_data{ std::make_unique<Data>(detail::MIDISequenceAccess::Source(source)) } {}

	MIDISequenceBuilder::MIDISequenceBuilder(MIDISequenceBuilder&&) noexcept = default;

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	MIDISequenceBuilder::~MIDISequenceBuilder() = default;

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	MIDISequenceBuilder& MIDISequenceBuilder::operator =(MIDISequenceBuilder&&) noexcept = default;

	////////////////////////////////////////////////////////////////
	//
	//	trackCount
	//
	////////////////////////////////////////////////////////////////

	uint32 MIDISequenceBuilder::trackCount() const noexcept
	{
		return (m_data ? static_cast<uint32>(m_data->tracks.size()) : 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	inputError
	//
	////////////////////////////////////////////////////////////////

	Optional<MIDIError> MIDISequenceBuilder::inputError() const
	{
		return m_data->error;
	}

	////////////////////////////////////////////////////////////////
	//
	//	clearInputError
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::clearInputError() noexcept
	{
		if (m_data->error && m_data->error->operation)
		{
			m_data->error.reset();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	addTrack
	//
	////////////////////////////////////////////////////////////////

	uint32 MIDISequenceBuilder::addTrack(const StringView name)
	{
		if (not m_data->beginOperation())
		{
			return UINT32_MAX;
		}
		const uint32 track = trackCount();
		if ((m_data->song.format == MIDIFileFormat::Format0) || (UINT16_MAX <= track))
		{
			m_data->fail(MIDIErrorCode::InvalidTrack, U"Cannot add another MIDI track", track);
			return UINT32_MAX;
		}
		m_data->song.tracks.emplace_back();
		m_data->tracks.emplace_back();
		if (not name.isEmpty())
		{
			const auto text = Unicode::ToUTF8(name);
			m_data->write(track, { 0, 0xFF, 0x03, 0, std::as_bytes(std::span{ text }) });
			if (m_data->error)
			{
				m_data->tracks.pop_back();
				m_data->song.tracks.pop_back();
				return UINT32_MAX;
			}
		}
		m_data->edited = true;
		return track;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTempo
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::setTempo(const uint64 tick, const double bpm)
	{
		if (not m_data->beginOperation())
		{
			return;
		}
		const double us = ((0.0 < bpm) ? std::round(60'000'000.0 / bpm) : 0.0);
		if (not ((1 <= us) && (us <= 0xFF'FFFF)))
		{
			m_data->fail(MIDIErrorCode::InvalidTempo, U"MIDI tempo is out of range", 0, tick);
			return;
		}
		const uint32 value = static_cast<uint32>(us);
		const uint8 bytes[]{ static_cast<uint8>(value >> 16), static_cast<uint8>(value >> 8), static_cast<uint8>(value) };
		m_data->setMeta(tick, 0x51, bytes, 3);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTimeSignature
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::setTimeSignature(const uint64 tick, const int32 numerator, const int32 denominator)
	{
		if (not m_data->beginOperation())
		{
			return;
		}
		if ((numerator < 1) || (255 < numerator) || (denominator < 1) || (not std::has_single_bit(static_cast<uint32>(denominator))))
		{
			m_data->fail(MIDIErrorCode::InvalidTimeSignature, U"Invalid MIDI time signature", 0, tick);
			return;
		}
		const auto power = std::countr_zero(static_cast<uint32>(denominator));
		const uint8 bytes[]{ static_cast<uint8>(numerator), static_cast<uint8>(power), 24, 8 };
		m_data->setMeta(tick, 0x58, bytes, 2);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setEndTick
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::setEndTick(const uint32 track, const uint64 tick)
	{
		if (not m_data->beginOperation())
		{
			return;
		}
		if (trackCount() <= track)
		{
			m_data->fail(MIDIErrorCode::InvalidTrack, U"Unknown MIDI track", track, tick);
			return;
		}
		m_data->song.tracks[track].endTick = tick;
		m_data->tracks[track].endOperation = (m_data->operationCount - 1);
		m_data->edited = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	addMarker
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addMarker(const uint32 track, const uint64 tick, const StringView text)
	{
		const auto utf8 = Unicode::ToUTF8(text);
		addEvent(track, { tick, 0xFF, 0x06, 0, std::as_bytes(std::span{ utf8 }) });
	}

	////////////////////////////////////////////////////////////////
	//
	//	addNote
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addNote(const uint32 track, const MIDINoteInput& note)
	{
		const auto [tick, length, key, velocity, channel, offVelocity] = note;
		if ((not m_data->beginOperation()) || (not m_data->canAppend(track, tick, 2)))
		{
			return;
		}
		if ((not length) || (not IsChannel(channel)) || (not IsDataByte(key))
			|| (velocity == 0) || (not IsDataByte(velocity)) || (not IsDataByte(offVelocity)))
		{
			m_data->fail(MIDIErrorCode::InvalidNote, U"Invalid MIDI note", track, tick);
			return;
		}
		if ((UINT64_MAX - tick) < length)
		{
			m_data->fail(MIDIErrorCode::TimeOverflow, U"MIDI note end tick overflows", track, tick);
			return;
		}

		auto& operations = m_data->tracks[track].noteOperations;
		operations.push_back(m_data->operationCount - 1);
		const uint32 id = static_cast<uint32>(operations.size());
		auto& events = m_data->song.tracks[track].events;
		events.push_back({ tick, id, static_cast<uint8>(0x90 | channel), static_cast<uint8>(key), static_cast<uint8>(velocity) });
		events.push_back({ (tick + length), id, static_cast<uint8>(0x80 | channel), static_cast<uint8>(key), static_cast<uint8>(offVelocity) });
		m_data->edited = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	addControlChange
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addControlChange(const uint32 track, const MIDIControlChange& cc)
	{
		if (not m_data->beginOperation())
		{
			return;
		}
		if (not IsChannel(cc.channel))
		{
			m_data->fail(MIDIErrorCode::InvalidData, U"Invalid MIDI channel", track, cc.tick);
			return;
		}
		m_data->append(track, { cc.tick, (0xB0 | cc.channel), cc.controller, cc.value });
	}

	////////////////////////////////////////////////////////////////
	//
	//	addProgramChange
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addProgramChange(const uint32 track, const MIDIProgramChange& program)
	{
		if (not m_data->beginOperation())
		{
			return;
		}
		if (not IsChannel(program.channel))
		{
			m_data->fail(MIDIErrorCode::InvalidData, U"Invalid MIDI channel", track, program.tick);
			return;
		}
		m_data->append(track, { program.tick, (0xC0 | program.channel), program.program });
	}

	////////////////////////////////////////////////////////////////
	//
	//	addPitchBend
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addPitchBend(const uint32 track, const MIDIPitchBend& bend)
	{
		if (not m_data->beginOperation())
		{
			return;
		}
		if ((not IsChannel(bend.channel)) || (bend.value < -8192) || (8191 < bend.value))
		{
			m_data->fail(MIDIErrorCode::InvalidData, U"Invalid MIDI pitch bend", track, bend.tick);
			return;
		}
		const int32 value = (bend.value + 8192);
		m_data->append(track, { bend.tick, (0xE0 | bend.channel), (value & 0x7F), (value >> 7) });
	}

	////////////////////////////////////////////////////////////////
	//
	//	addEvent
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addEvent(const uint32 track, const MIDIEvent& event)
	{
		if (m_data->beginOperation())
		{
			m_data->append(track, event);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	replaceEvent
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::replaceEvent(const MIDIEventID original, const MIDIEvent& event)
	{
		if (m_data->beginOperation() && m_data->original(original))
		{
			m_data->write(original.track, event, original.index);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	removeEvent
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::removeEvent(const MIDIEventID original)
	{
		if (not m_data->beginOperation())
		{
			return;
		}
		if (auto* e = m_data->original(original))
		{
			m_data->discard(original);
			e->status = 0; // Keep every other original ID valid until build().
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	build
	//
	////////////////////////////////////////////////////////////////

	Result<MIDISequence, MIDIError> MIDISequenceBuilder::build() const&
	{
		if (m_data->error)
		{
			return Err{ *m_data->error };
		}
		return smf::Position{}.checked([&] { return m_data->finish(smf::Song{ m_data->song }); });
	}

	Result<MIDISequence, MIDIError> MIDISequenceBuilder::build() &&
	{
		auto data = std::move(m_data);
		if (data->error)
		{
			return Err{ std::move(*data->error) };
		}
		return smf::Position{}.checked([&] { return data->finish(std::move(data->song)); });
	}

	////////////////////////////////////////////////////////////////
	//
	//	toBuilder
	//
	////////////////////////////////////////////////////////////////

	MIDISequenceBuilder MIDISequence::toBuilder() const
	{
		return MIDISequenceBuilder{ *this };
	}
}
