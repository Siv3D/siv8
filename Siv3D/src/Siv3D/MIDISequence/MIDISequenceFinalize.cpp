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
# include "SMFValidation.hpp"
# include <Siv3D/UnicodeConverter.hpp>
# include <array>
# include <queue>
# include <unordered_map>

namespace s3d::detail
{
	namespace
	{
		using Kind = MIDIDiagnostic::Kind;

		// A forced key-up changes the score, but does not consume a physical
		// note-off. Keep its place in the FIFO independently of pedal state.
		struct Pending
		{
			uint32 slot;
			uint32 next = UINT32_MAX;
		};

		struct KeyQueue
		{
			uint32 first = UINT32_MAX;
			uint32 last = UINT32_MAX;
			uint32 down = 0;
			uint32 available = 0;
		};

		struct Channel
		{
			uint8 pendingMSB = 0, pendingLSB = 0;
			uint8 bankMSB = 0, bankLSB = 0, program = 0;
			bool sustain = false;
			bool sostenuto = false;
			uint32 captureLimit = 0;
			std::array<KeyQueue, 128> keys;
			std::vector<uint32> down, sustained, captured;
		};

		struct Finalizer
		{
			MIDISequenceData& data;
			std::vector<Pending> pending;
			std::unordered_map<uint16, Channel> channels;
			size_t deferred = 0;

			void report(const Kind kind, const uint64 tick, const MIDIEventID id, const uint64 count = 1)
			{
				auto& diagnostics = data.diagnostics;
				const auto it = std::ranges::find(diagnostics, kind, &MIDIDiagnostic::kind);
				if (it == diagnostics.end())
				{
					diagnostics.push_back({ kind, tick, count, id, id.track });
				}
				else
				{
					it->count += count;
				}
			}

			[[nodiscard]]
			String text(const MIDIEventID id, const uint64 tick, const std::span<const uint8> bytes)
			{
				String result;
				UTF8toUTF32_Converter converter;
				bool invalid = false;
				for (size_t i = 0; i < bytes.size();)
				{
					const auto part = converter.put(static_cast<char8>(bytes[i]));
					if (part.status != UnicodeDecodeStatus::NeedMore)
					{
						result.push_back(converter.get());
						invalid |= (part.status == UnicodeDecodeStatus::Invalid);
					}
					i += part.consumed;
				}
				if (converter.finish())
				{
					result.push_back(converter.get());
					invalid = true;
				}
				if (invalid)
				{
					report(Kind::TextDecoding, tick, id);
				}
				return result;
			}

			void meta(const MIDIEventID id, const smf::Event& event)
			{
				const auto bytes = data.song.bytes(event.payload);
				const uint64 tick = event.tick;
				switch (event.a)
				{
				case 0x03:
					data.tracks[id.track].name = text(id, tick, bytes);
					break;
				case 0x06:
					data.markers.push_back({ tick, text(id, tick, bytes), id });
					break;
				case 0x51:
					if (id.track != 0)
					{
						report(Kind::TempoOutsideConductor, tick, id);
						break;
					}
					{
						const uint32 tempo = ((uint32{ bytes[0] } << 16) | (uint32{ bytes[1] } << 8) | bytes[2]);
						if (not data.tempos.empty())
						{
							const auto& prev = data.tempos.back();
							if ((prev.tick == tick) && (prev.microsecondsPerQuarter != tempo))
							{
								report(Kind::ConflictingTempo, tick, id);
							}
							data.tempoTimes.push_back(data.tempoTimes.back() + uint128{ tick - prev.tick } * prev.microsecondsPerQuarter);
						}
						else
						{
							data.tempoTimes.push_back(uint128{ tick } * 500'000);
						}
						data.tempos.push_back({ tick, tempo, id });
					}
					break;
				case 0x58:
					if (id.track == 0)
					{
						data.signatures.push_back({ tick, bytes[0], bytes[1], id });
					}
					break;
				}
			}

			void attack(Channel& channel, const MIDIEventID id, const smf::Event& event, MIDISequenceData::EventInfo& info)
			{
				const uint32 i = static_cast<uint32>(data.notes.size());
				info.noteIndex = i;
				data.notes.push_back({ event.tick, data.endTick, data.endTick, id.track, info.port,
					static_cast<uint8>(event.status & 15), event.a, event.b, channel.bankMSB, channel.bankLSB,
					channel.program, none, MIDIKeyEnd::SongEnd, id, none });
				auto& key = channel.keys[event.a];
				if (key.first != UINT32_MAX)
				{
					report(Kind::OverlappingKey, event.tick, id);
					if ((not deferred) && (data.notes[key.first].keyEnd != MIDIKeyEnd::SongEnd))
					{
						deferred = data.order.size();
					}
					pending[key.last].next = i;
				}
				else
				{
					key.first = i;
				}
				key.last = i;
				++key.down;
				pending.push_back({ static_cast<uint32>(channel.down.size()) });
				channel.down.push_back(i);
			}

			void release(Channel& channel, const uint32 i, const uint64 tick, const MIDIKeyEnd reason)
			{
				auto& note = data.notes[i];
				note.keyEnd = reason;
				note.keyUpTick = tick;
				--channel.keys[note.key].down;

				auto& down = channel.down;
				const uint32 slot = pending[i].slot;
				down[slot] = down.back();
				pending[down.back()].slot = slot;
				down.pop_back();

				if (channel.sostenuto && (i < channel.captureLimit))
				{
					channel.captured.push_back(i);
				}
				else if (channel.sustain)
				{
					channel.sustained.push_back(i);
				}
				else
				{
					note.holdEndTick = tick;
				}
			}

			// After a forced release and a reattack, late note-offs and missing
			// note-offs are indistinguishable in isolation. Walk the suffix once,
			// reserving one release for each later attack where possible. Until
			// noteOff() assigns the real index, use its slot for the available count.
			void countReleases(const std::span<const MIDIEventID> suffix)
			{
				for (auto it = suffix.rbegin(); it != suffix.rend(); ++it)
				{
					const auto& event = data.song.tracks[it->track].events[it->index];
					const uint8 type = (event.status & 0xF0);
					if ((type != 0x80) && (type != 0x90))
					{
						continue;
					}
					auto& info = data.info[it->track][it->index];
					auto& channel = channels[static_cast<uint16>((info.port << 4) | (event.status & 15))];
					auto& available = channel.keys[event.a].available;
					if ((type == 0x90) && event.b)
					{
						if (available)
						{
							--available;
						}
					}
					else
					{
						info.noteIndex = ++available;
					}
				}
			}

			void noteOff(Channel& channel, const MIDIEventID id, const smf::Event& event, MIDISequenceData::EventInfo& info)
			{
				auto& key = channel.keys[event.a];
				if (key.first == UINT32_MAX)
				{
					info.noteIndex = UINT32_MAX;
					report(Kind::UnpairedOff, event.tick, id);
					return;
				}
				// Keep FIFO unless every remaining release is needed by a key
				// still down. Forced releases always precede those keys.
				if (info.noteIndex <= key.down)
				{
					while (data.notes[key.first].keyEnd != MIDIKeyEnd::SongEnd)
					{
						report(Kind::UnpairedAfterReset, event.tick, id);
						key.first = pending[key.first].next;
					}
				}
				const uint32 i = key.first;
				key.first = pending[i].next;
				info.noteIndex = i;
				auto& note = data.notes[i];
				note.offEvent = id;
				const bool explicitOff = ((event.status & 0xF0) == 0x80);
				if (explicitOff)
				{
					note.offVelocity = event.b;
				}
				if (note.keyEnd == MIDIKeyEnd::SongEnd)
				{
					release(channel, i, event.tick, (explicitOff ? MIDIKeyEnd::NoteOff : MIDIKeyEnd::ZeroVelocity));
				}
				else
				{
					report(Kind::UnpairedAfterReset, event.tick, id);
				}
			}

			void stopHolding(std::vector<uint32>& notes, const uint64 tick)
			{
				for (const uint32 i : notes)
				{
					data.notes[i].holdEndTick = tick;
				}
				notes.clear();
			}

			void control(Channel& channel, const MIDIEventID id, const smf::Event& event)
			{
				const bool on = (64 <= event.b);
				switch (event.a)
				{
				case 0:
					channel.pendingMSB = event.b;
					break;
				case 32:
					channel.pendingLSB = event.b;
					break;
				case 64:
					channel.sustain = on;
					if (not on)
					{
						stopHolding(channel.sustained, event.tick);
					}
					break;
				case 66:
					if (on == channel.sostenuto)
					{
						break;
					}
					channel.sostenuto = on;
					if (on)
					{
						// Of the keys still down at release, only earlier attacks were captured.
						channel.captureLimit = static_cast<uint32>(data.notes.size());
					}
					else if (channel.sustain)
					{
						channel.sustained.insert(channel.sustained.end(), channel.captured.begin(), channel.captured.end());
						channel.captured.clear();
					}
					else
					{
						stopHolding(channel.captured, event.tick);
					}
					break;
				case 121:
					channel.sustain = false;
					channel.sostenuto = false;
					stopHolding(channel.sustained, event.tick);
					stopHolding(channel.captured, event.tick);
					break;
				case 120:
				case 123:
					while (not channel.down.empty())
					{
						report(Kind::ForcedRelease, event.tick, id);
						release(channel, channel.down.back(), event.tick,
							(event.a == 120) ? MIDIKeyEnd::AllSoundOff : MIDIKeyEnd::AllNotesOff);
					}
					if (event.a == 120)
					{
						stopHolding(channel.sustained, event.tick);
						stopHolding(channel.captured, event.tick);
					}
					break;
				}
			}

			void process(const MIDIEventID id, const smf::Event& event)
			{
				auto& info = data.info[id.track][id.index];
				if (event.status == 0xFF)
				{
					meta(id, event);
					return;
				}
				const uint8 type = (event.status & 0xF0);
				if ((type != 0x80) && (type != 0x90) && (type != 0xB0) && (type != 0xC0))
				{
					return;
				}
				auto& channel = channels[static_cast<uint16>((info.port << 4) | (event.status & 15))];
				if (type == 0xC0)
				{
					channel.bankMSB = channel.pendingMSB;
					channel.bankLSB = channel.pendingLSB;
					channel.program = event.a;
				}
				else if (type == 0xB0)
				{
					control(channel, id, event);
				}
				else if ((type == 0x90) && event.b)
				{
					attack(channel, id, event, info);
				}
				else
				{
					noteOff(channel, id, event, info);
				}
			}

			void merge()
			{
				const auto& tracks = data.song.tracks;
				const auto later = [&tracks](const MIDIEventID a, const MIDIEventID b)
				{
					const uint64 ta = tracks[a.track].events[a.index].tick;
					const uint64 tb = tracks[b.track].events[b.index].tick;
					return ((ta != tb) ? (ta > tb) : (a.track > b.track));
				};
				std::priority_queue<MIDIEventID, std::vector<MIDIEventID>, decltype(later)> queue{ later };
				std::vector<uint8> ports(tracks.size());
				size_t count = 0;
				MIDIDiagnostic recovered{ Kind::RecoveredEnd };
				for (uint32 t = 0; t < tracks.size(); ++t)
				{
					const auto& track = tracks[t];
					if (not track.events.empty())
					{
						queue.push({ t, 0 });
					}
					count += track.events.size();
					if (UINT32_MAX < count)
					{
						throw std::length_error{ "MIDI event limit exceeded" };
					}
					data.tracks.push_back({ {}, track.endTick, static_cast<uint32>(track.events.size()) });
					data.info.emplace_back(track.events.size());
					data.endTick = std::max(data.endTick, track.endTick);
					if (track.repairedEnd)
					{
						if ((not recovered.count) || (track.endTick < recovered.firstTick))
						{
							recovered.firstTick = track.endTick;
							recovered.track = t;
						}
						++recovered.count;
					}
				}
				if (recovered.count)
				{
					data.diagnostics.push_back(recovered);
				}
				data.order.reserve(count);
				while (not queue.empty())
				{
					auto id = queue.top();
					queue.pop();
					const auto& events = tracks[id.track].events;
					const auto& event = events[id.index];
					data.order.push_back(id);
					auto& port = ports[id.track];
					data.info[id.track][id.index].port = port;
					if ((event.status == 0xFF) && (event.a == 0x21))
					{
						port = data.song.bytes(event.payload)[0];
					}
					if (not deferred)
					{
						process(id, event);
					}
					if (++id.index < events.size())
					{
						queue.push(id);
					}
				}
				if (deferred)
				{
					const auto suffix = std::span{ data.order }.subspan(deferred);
					countReleases(suffix);
					for (const auto id : suffix)
					{
						process(id, tracks[id.track].events[id.index]);
					}
				}
				uint32 firstOpen = UINT32_MAX;
				uint64 openCount = 0;
				for (const auto& [route, channel] : channels)
				{
					for (const auto* group : { &channel.down, &channel.sustained, &channel.captured })
					{
						if (not group->empty())
						{
							openCount += group->size();
							firstOpen = std::min(firstOpen, *std::ranges::min_element(*group));
						}
					}
				}
				if (openCount)
				{
					report(Kind::ClosedAtEnd, data.endTick, data.notes[firstOpen].onEvent, openCount);
				}
				data.index.build(data.notes);
			}
		};
	}

	Result<MIDISequence, MIDIError> MIDISequenceAccess::Build(smf::Song&& song, const bool edited)
	{
		if (const auto status = smf::Validate(song); not status)
		{
			return Err{ status.error() };
		}
		return smf::Position{}.checked([&]() -> Result<MIDISequence, MIDIError>
		{
			auto data = std::make_shared<MIDISequenceData>();
			data->song = std::move(song);
			if (edited && (not data->song.extras.empty()))
			{
				data->diagnostics.push_back({ Kind::OpaqueChunkAfterEdit, 0, data->song.extras.size() });
			}
			Finalizer{ *data, {}, {} }.merge();
			return MIDISequence{ std::move(data) };
		});
	}

	Optional<uint32> MIDISequenceAccess::NoteIndex(const MIDISequence& sequence, const MIDIEventID id) noexcept
	{
		const auto& info = sequence.m_data->info;
		if ((id.track >= info.size()) || (id.index >= info[id.track].size()))
		{
			return none;
		}
		const uint32 index = info[id.track][id.index].noteIndex;
		return (index == UINT32_MAX) ? none : Optional<uint32>{ index };
	}
}
