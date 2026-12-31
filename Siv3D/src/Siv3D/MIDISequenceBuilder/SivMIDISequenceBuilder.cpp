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
# include <map>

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

		// Channel events have no payload. Only during sorting, use that field for
		// the nonzero ID of an addNote() pair. Strip all IDs before finalization.
		[[nodiscard]]
		constexpr bool IsGenerated(const Event& e) noexcept
		{
			return ((0x80 <= e.status) && (e.status <= 0x9F) && e.payload);
		}

		struct TrackEdits
		{
			uint32 originalCount = 0;
			bool fixedEnd = false;
			std::vector<uint32> noteSlots;
		};

		struct ExpectedOff
		{
			uint32 index = 0; // A positive-length note's Note Off can never be at index 0.
			uint32 input = 0;
		};

		// A control, port change or any other explicit event is a barrier. Only
		// permute slots of the same key, leaving all other events in place.
		void OrderEndpoints(const smf::Song& song, const uint32 track, const TrackEdits& edits, std::vector<Event>& events)
		{
			struct Slot
			{
				uint32 index, key, block;
			};

			std::vector<Slot> slots;
			std::vector<Event> ordered;
			uint8 port = 0;
			for (uint32 i = 0; i < events.size();)
			{
				const uint64 tick = events[i].tick;
				slots.clear();
				uint32 block = 0;
				bool sawOn = false, needsOrder = false;
				do
				{
					const auto& e = events[i];
					if (IsGenerated(e))
					{
						const uint32 key = ((port << 11) | ((e.status & 15) << 7) | e.a);
						slots.push_back({ i, key, block });
						if (0x90 <= e.status)
						{
							sawOn = true;
						}
						else if (sawOn)
						{
							needsOrder = true;
						}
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

				std::stable_sort(slots.begin(), slots.end(), [](const Slot& a, const Slot& b) { return (a.key < b.key); });
				for (size_t first = 0; first < slots.size();)
				{
					size_t last = first;
					uint32 firstOnBlock = UINT32_MAX;
					ordered.clear();
					do
					{
						const auto& slot = slots[last++];
						const auto& e = events[slot.index];
						if (0x90 <= e.status)
						{
							firstOnBlock = std::min(firstOnBlock, slot.block);
						}
						else
						{
							if (firstOnBlock < slot.block)
							{
								smf::Position{ tick, track, edits.noteSlots[e.payload - 1] }.fail(
									MIDIErrorCode::OrderConflict, U"Cannot move a MIDI Note Off across an explicit event");
							}
							ordered.push_back(e);
						}
					}
					while ((last < slots.size()) && (slots[last].key == slots[first].key));

					if ((not ordered.empty()) && (firstOnBlock != UINT32_MAX))
					{
						for (size_t j = first; j < last; ++j)
						{
							const auto& e = events[slots[j].index];
							if (0x90 <= e.status)
							{
								ordered.push_back(e);
							}
						}
						for (size_t j = first; j < last; ++j)
						{
							events[slots[j].index] = ordered[j - first];
						}
					}
					first = last;
				}
			}
		}

		void PrepareTrack(smf::Song& song, const uint32 track, const TrackEdits& edits, std::vector<ExpectedOff>& expected)
		{
			auto& source = song.tracks[track];
			auto& events = source.events;
			for (uint32 id = 0; id < edits.noteSlots.size(); ++id)
			{
				const uint32 on = edits.noteSlots[id];
				events[on].payload = (id + 1);
				events[on + 1].payload = (id + 1);
			}

			std::erase_if(events, [](const Event& e) { return (e.status == 0); });
			if (not std::ranges::is_sorted(events, {}, &Event::tick))
			{
				std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return (a.tick < b.tick); });
			}
			if ((not events.empty()) && (source.endTick < events.back().tick))
			{
				if (edits.fixedEnd)
				{
					smf::Position{ source.endTick, track, none }.fail(
						MIDIErrorCode::InvalidEnd, U"MIDI track ends before its last event");
				}
				source.endTick = events.back().tick;
			}

			if (edits.noteSlots.empty())
			{
				return;
			}

			OrderEndpoints(song, track, edits, events);
			std::vector<uint32> onSlots(edits.noteSlots.size());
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
						expected[onSlots[id]] = { i, edits.noteSlots[id] };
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
		bool edited = false;
		bool discardedPayload = false;

		// Index only when a setter is used. Raw edits may reveal a previous event at the same tick.
		Optional<std::map<std::pair<uint64, uint8>, uint32>> conductor;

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

		void fail(const MIDIErrorCode code, const char32_t* message, const Optional<uint32> track = none,
			const Optional<uint64> tick = none, Optional<uint32> index = none)
		{
			if (not error)
			{
				if ((not index) && track && (*track < tracks.size()))
				{
					index = static_cast<uint32>(song.tracks[*track].events.size());
				}
				error = MIDIError{ code, message, none, tick, track, index };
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

		void discard(const uint32 track, const Event& e)
		{
			if ((track == 0) && IsConductorEvent(e))
			{
				conductor.reset();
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
				discard(track, events[*index]);
				events[*index] = e;
			}
			else
			{
				events.push_back(e);
			}
			if ((track == 0) && IsConductorEvent(e))
			{
				conductor.reset();
			}
			edited = true;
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
						(*conductor)[{ e.tick, e.a }] = i;
					}
				}
			}
			const auto [pos, inserted] = conductor->try_emplace(std::pair{ tick, type }, static_cast<uint32>(events.size()));
			if (inserted)
			{
				if (bytes.size() > (UINT32_MAX - song.pool.size()))
				{
					fail(MIDIErrorCode::LimitExceeded, U"MIDI payload too large", 0, tick);
					return;
				}
				events.push_back(song.meta(tick, type, bytes));
			}
			else
			{
				// Each meta event owns a distinct slice. Retain any extension bytes and custom clock settings.
				const auto offset = song.slices[events[pos->second].payload].offset;
				std::copy_n(bytes.data(), replaceCount, (song.pool.data() + offset));
			}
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
							none, note.startTick, track, off.input } };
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
	//	addTrack
	//
	////////////////////////////////////////////////////////////////

	uint32 MIDISequenceBuilder::addTrack(const StringView name)
	{
		const uint32 track = trackCount();
		if ((m_data->song.format == MIDIFileFormat::Format0) || (UINT16_MAX <= track))
		{
			m_data->fail(MIDIErrorCode::InvalidTrack, U"Cannot add another MIDI track", track);
			return UINT32_MAX;
		}
		m_data->song.tracks.emplace_back();
		m_data->tracks.emplace_back();
		m_data->edited = true;
		if (not name.isEmpty())
		{
			const auto text = Unicode::ToUTF8(name);
			addEvent(track, { 0, 0xFF, 0x03, 0, std::as_bytes(std::span{ text }) });
		}
		return track;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTempo
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::setTempo(const uint64 tick, const double bpm)
	{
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
		if (trackCount() <= track)
		{
			m_data->fail(MIDIErrorCode::InvalidTrack, U"Unknown MIDI track", track, tick);
			return;
		}
		m_data->song.tracks[track].endTick = tick;
		m_data->tracks[track].fixedEnd = true;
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
		if (not m_data->canAppend(track, tick, 2))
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

		auto& events = m_data->song.tracks[track].events;
		m_data->tracks[track].noteSlots.push_back(static_cast<uint32>(events.size()));
		events.push_back(Event::channel(tick, static_cast<uint8>(0x90 | channel), static_cast<uint8>(key), static_cast<uint8>(velocity)));
		events.push_back(Event::channel((tick + length), static_cast<uint8>(0x80 | channel), static_cast<uint8>(key), static_cast<uint8>(offVelocity)));
		m_data->edited = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	addControlChange
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addControlChange(const uint32 track, const MIDIControlChange& cc)
	{
		if (not IsChannel(cc.channel))
		{
			m_data->fail(MIDIErrorCode::InvalidData, U"Invalid MIDI channel", track, cc.tick);
			return;
		}
		addEvent(track, { cc.tick, (0xB0 | cc.channel), cc.controller, cc.value });
	}

	////////////////////////////////////////////////////////////////
	//
	//	addProgramChange
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addProgramChange(const uint32 track, const MIDIProgramChange& program)
	{
		if (not IsChannel(program.channel))
		{
			m_data->fail(MIDIErrorCode::InvalidData, U"Invalid MIDI channel", track, program.tick);
			return;
		}
		addEvent(track, { program.tick, (0xC0 | program.channel), program.program });
	}

	////////////////////////////////////////////////////////////////
	//
	//	addPitchBend
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addPitchBend(const uint32 track, const MIDIPitchBend& bend)
	{
		if ((not IsChannel(bend.channel)) || (bend.value < -8192) || (8191 < bend.value))
		{
			m_data->fail(MIDIErrorCode::InvalidData, U"Invalid MIDI pitch bend", track, bend.tick);
			return;
		}
		const int32 value = (bend.value + 8192);
		addEvent(track, { bend.tick, (0xE0 | bend.channel), (value & 0x7F), (value >> 7) });
	}

	////////////////////////////////////////////////////////////////
	//
	//	addEvent
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::addEvent(const uint32 track, const MIDIEvent& event)
	{
		if (m_data->canAppend(track, event.tick))
		{
			m_data->write(track, event);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	replaceEvent
	//
	////////////////////////////////////////////////////////////////

	void MIDISequenceBuilder::replaceEvent(const MIDIEventID original, const MIDIEvent& event)
	{
		if (m_data->original(original))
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
		if (auto* e = m_data->original(original))
		{
			m_data->discard(original.track, *e);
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
