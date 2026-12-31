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

# include "SoundFontDetail.hpp"
# include <Siv3D/MIDISequence/MIDISequenceDetail.hpp>
# include <algorithm>
# include <array>
# include <cmath>
# include <map>
# include <tuple>

namespace s3d
{
	namespace
	{
		using namespace detail::soundfont;
		using Access = detail::MIDISequenceAccess;
		using Kind = MIDIRenderDiagnostic::Kind;

		struct Diagnostics
		{
			using Key = std::tuple<Kind, int32, int32, int32, int32, int32, int32>;
			std::map<Key, size_t> indices;
			Array<MIDIRenderDiagnostic> entries;

			void add(const MIDIRenderDiagnostic& item)
			{
				const auto id = [](const Optional<SoundFontPreset>& preset)
				{
					return preset ? (preset->bank * 128 + preset->program) : -1;
				};
				const Key key{ item.kind, item.port.value_or(-1), item.channel.value_or(-1),
					item.status.value_or(-1), item.controller.value_or(-1), id(item.requested), id(item.selected) };
				const auto [it, inserted] = indices.try_emplace(key, entries.size());
				if (inserted)
				{
					entries.push_back(item);
				}
				else
				{
					++entries[it->second].count;
				}
			}

			void ignored(const MIDIEventView& view)
			{
				const auto& e = view.event;
				MIDIRenderDiagnostic item{ Kind::IgnoredEvent, e.tick, 1, view.port, none, none, e.status, none, none, none };
				if (e.status < 0xF0)
				{
					item.channel = (e.status & 0x0F);
					if ((e.status & 0xF0) == 0xB0)
					{
						item.controller = e.data1;
					}
				}
				add(item);
			}
		};

		// Each RPN retains both data bytes independently. Changing the selection alone
		// never changes pitch, and NRPN / null selections cannot reuse an old RPN.
		struct PitchParameters
		{
			int32 msb = 127, lsb = 127;
			std::array<int32, 3> values{ (2 << 7), 8192, (64 << 7) };

			void apply(tsf* const synth, const int32 channel, const int32 cc, const int32 data)
			{
				auto& value = values[lsb];
				value = (cc == 6) ? ((data << 7) | (value & 127)) : ((value & 0x3F80) | data);
				if (lsb == 0)
				{
					tsf_channel_set_pitchrange(synth, channel, ((value >> 7) + (value & 127) * 0.01f));
				}
				else
				{
					const float fine = ((values[1] - 8192) / 8192.0f);
					const float coarse = static_cast<float>((values[2] >> 7) - 64);
					tsf_channel_set_tuning(synth, channel, (coarse + fine));
				}
			}
		};

		struct Channel
		{
			const MIDIChannelOptions* options = nullptr;
			PitchParameters pitch;
			int32 synthIndex = -1;
		};

		int32 Bank(const MIDINote& note, const MIDIBankMode mode)
		{
			if (mode == MIDIBankMode::MSBAndLSB)
			{
				return (note.bankMSB * 128 + note.bankLSB);
			}
			return (mode == MIDIBankMode::MSB) ? note.bankMSB : note.bankLSB;
		}

		struct Performance
		{
			std::array<int16, 256 * 16> channelMap{};
			std::vector<Channel> channels;
			std::vector<int16> keys;
			std::vector<uint16> presets;
			Diagnostics diagnostics;
			int32 activeChannels = 0;
			uint64 requested = 0, scheduled = 0;

			Channel& getChannel(const int32 port, const int32 channel)
			{
				auto& entry = channelMap[port * 16 + channel];
				if (not entry)
				{
					channels.emplace_back();
					entry = static_cast<int16>(channels.size());
				}
				return channels[entry - 1];
			}

			Result<void, SoundFontError> prepare(const auto& font, const std::span<const MIDINote> notes,
				const MIDIRenderOptions& options)
			{
				for (const auto& part : options.channels)
				{
					if ((part.port < 0) || (255 < part.port) || (part.channel < 0) || (15 < part.channel)
						|| (not std::isfinite(part.gain)) || (part.gain < 0) || (std::numeric_limits<float>::max() < part.gain))
					{
						return Err{ MakeError(Code::InvalidArgument, U"Invalid MIDI port, channel or gain.") };
					}
					auto& channel = getChannel(part.port, part.channel);
					if (channel.options)
					{
						return Err{ MakeError(Code::InvalidArgument, U"Duplicate MIDI channel options.") };
					}
					if (part.preset && (font.presetIndex(*part.preset) < 0))
					{
						auto error = MakeError(Code::PresetNotFound, U"Specified MIDI channel preset was not found.", part.preset);
						error.port = part.port;
						error.channel = part.channel;
						return Err{ std::move(error) };
					}
					channel.options = &part;
				}

				keys.resize(notes.size(), -1);
				presets.resize(notes.size());
				const MIDIChannelOptions defaults;
				for (size_t i = 0; i < notes.size(); ++i)
				{
					const auto& note = notes[i];
					auto& channel = getChannel(note.port, note.channel);
					const auto& part = channel.options ? *channel.options : defaults;
					if (part.mute)
					{
						continue;
					}
					++requested;

					const bool drums = part.percussion.value_or(note.channel == 9);
					const int64 key = (static_cast<int64>(note.key) + part.transpose + (drums ? 0 : options.transpose));
					const SoundFontPreset request = part.preset.value_or(SoundFontPreset{
						(drums ? 128 : Bank(note, options.bankMode)), note.program });
					SoundFontPreset selected = request;
					// A 14-bit melodic bank must never resolve to a kit, even when its value is 128.
					int32 index = ((not part.preset) && (not drums) && (128 <= request.bank)) ? -1 : font.presetIndex(request);
					if ((index < 0) && (options.missingPreset == MIDIMissingPreset::Fallback))
					{
						selected = drums ? SoundFontPreset::DrumKit() : SoundFontPreset{ 0, note.program };
						index = font.presetIndex(selected);
					}

					MIDIRenderDiagnostic item{ Kind::SubstitutedPreset, note.startTick, 1, note.port, note.channel,
						none, none, none, request, none };
					if (std::in_range<int32>(key))
					{
						item.key = static_cast<int32>(key);
					}
					if (0 <= index)
					{
						item.selected = selected;
					}
					Code error{};
					if ((key < 0) || (127 < key))
					{
						item.kind = Kind::OutOfRangeKey;
						error = Code::KeyOutOfRange;
					}
					else if (index < 0)
					{
						item.kind = Kind::SkippedPreset;
						error = Code::PresetNotFound;
					}
					else if (not tsfb_matches(font.source.get(), index, static_cast<int32>(key), note.velocity))
					{
						item.kind = Kind::NoMatchingRegion;
						error = Code::NoMatchingRegion;
					}
					else
					{
						if (channel.synthIndex < 0)
						{
							channel.synthIndex = activeChannels++;
						}
						keys[i] = static_cast<int16>(key);
						presets[i] = static_cast<uint16>(index);
						++scheduled;
						if (request != selected)
						{
							diagnostics.add(item);
						}
						if (note.keyEnd == MIDIKeyEnd::SongEnd)
						{
							item.kind = Kind::OpenNoteAtEnd;
							diagnostics.add(item);
						}
						continue;
					}
					if (options.missingPreset == MIDIMissingPreset::Fail)
					{
						auto failure = MakeError(error, U"Cannot render this MIDI note.", request);
						failure.tick = note.startTick;
						failure.port = note.port;
						failure.channel = note.channel;
						failure.key = item.key;
						return Err{ std::move(failure) };
					}
					diagnostics.add(item);
				}
				if (requested && (not scheduled) && (options.missingPreset == MIDIMissingPreset::Fallback))
				{
					return Err{ MakeError(Code::NoRenderableNotes, U"No MIDI notes matched the SoundFont.") };
				}
				return {};
			}

			void checkLoop(const std::span<const MIDINote> notes, const MIDITimeline& timeline, const WaveRange loop)
			{
				for (size_t i = 0; i < notes.size(); ++i)
				{
					if (keys[i] < 0)
					{
						continue;
					}
					const auto& note = notes[i];
					const auto start = Access::SourceFrameAtTick(timeline, note.startTick);
					const auto end = Access::SourceFrameAtTick(timeline, note.holdEndTick);
					if (((start < loop.begin) && (loop.begin < end)) || ((start < loop.end) && (loop.end < end)))
					{
						diagnostics.add({ Kind::LoopCrossing, note.startTick, 1, note.port, note.channel, keys[i], none, none, none, none });
					}
				}
			}

			bool initialize(tsf* const synth) const
			{
				// Initialize every used channel with one allocation before processing controllers.
				if (activeChannels && (not tsf_channel_set_presetindex(synth, (activeChannels - 1), 0)))
				{
					return false;
				}
				for (const auto& part : channels)
				{
					if ((0 <= part.synthIndex) && part.options)
					{
						tsf_channel_set_volume(synth, part.synthIndex, static_cast<float>(part.options->gain));
					}
				}
				return true;
			}

			void control(const MIDIEventView& view, Channel& part, const auto& advance, tsf* const synth)
			{
				const int32 cc = view.event.data1, value = view.event.data2;
				const int32 channel = part.synthIndex;
				auto& pitch = part.pitch;
				switch (cc)
				{
				case 0:
				case 32:
					// Bank Select takes effect at Program Change, already captured by MIDINote.
					return;
				case 101:
					pitch.msb = value;
					return;
				case 100:
					pitch.lsb = value;
					return;
				case 98:
				case 99:
					pitch.msb = pitch.lsb = 127;
					diagnostics.ignored(view);
					return;
				case 6:
				case 38:
					if ((pitch.msb != 0) || (2 < pitch.lsb))
					{
						diagnostics.ignored(view);
					}
					else if (0 <= channel)
					{
						advance();
						pitch.apply(synth, channel, cc, value);
					}
					return;
				case 121:
					pitch.msb = pitch.lsb = 127;
					[[fallthrough]];
				case 1: case 7: case 39: case 10: case 42: case 11: case 43:
				case 64: case 66: case 120: case 123:
					break;
				default:
					diagnostics.ignored(view);
					return;
				}

				if (channel < 0)
				{
					return;
				}
				advance();
				tsf_channel_midi_control(synth, channel, cc, value);
				if (part.options && (part.options->gain != 1.0)
					&& ((cc == 7) || (cc == 39) || (cc == 11) || (cc == 43) || (cc == 121)))
				{
					// Each of these CCs has just recomputed the unscaled MIDI volume.
					const auto volume = tsf_channel_get_volume(synth, channel);
					tsf_channel_set_volume(synth, channel, static_cast<float>(volume * part.options->gain));
				}
			}

			bool play(const MIDISequence& sequence, const MIDITimeline& timeline, WaveRenderer& renderer)
			{
				tsf* const synth = renderer.synth;
				const auto notes = sequence.notes();
				for (const auto view : sequence.events())
				{
					const auto& e = view.event;
					const int32 type = (e.status & 0xF0);
					if ((e.status == 0xFF) || (type == 0xC0))
					{
						continue;
					}
					if (type == 0xF0)
					{
						diagnostics.ignored(view);
						continue;
					}
					auto& part = getChannel(view.port, (e.status & 15));
					if (part.options && part.options->mute)
					{
						continue;
					}
					const int32 channel = part.synthIndex;
					const auto advance = [&]() { renderer.renderTo(Access::SourceFrameAtTick(timeline, e.tick)); };
					if ((type == 0x80) || (type == 0x90))
					{
						const auto index = Access::NoteIndex(sequence, view.id);
						if ((not index) || (keys[*index] < 0))
						{
							continue;
						}
						const auto& note = notes[*index];
						const auto key = keys[*index];
						if (note.onEvent == view.id)
						{
							advance();
							tsf_channel_set_presetindex(synth, channel, presets[*index]);
							if (not tsf_channel_note_on_id(synth, channel, key, (note.velocity / 127.0f), *index))
							{
								return false;
							}
						}
						else if ((note.keyEnd == MIDIKeyEnd::NoteOff) || (note.keyEnd == MIDIKeyEnd::ZeroVelocity))
						{
							advance();
							tsf_channel_note_off_id(synth, channel, key, *index);
						}
					}
					else if (type == 0xB0)
					{
						control(view, part, advance, synth);
					}
					else if (type == 0xE0)
					{
						if (0 <= channel)
						{
							advance();
							tsf_channel_set_pitchwheel(synth, channel, (e.data1 | (e.data2 << 7)));
						}
					}
					else
					{
						diagnostics.ignored(view);
					}
				}

				renderer.renderTo(Access::SourceFrameAtTick(timeline, sequence.endTick()));
				for (int32 channel = 0; channel < activeChannels; ++channel)
				{
					tsf_channel_set_sustain(synth, channel, 0);
					tsf_channel_midi_control(synth, channel, 66, 0);
				}
				tsf_note_off_all(synth);
				return true;
			}
		};

		void RepeatFrames(Wave& wave, const WaveRange loop, const size_t extra)
		{
			const size_t size = wave.size();
			wave.resize(size + extra);
			auto* data = wave.data();
			std::copy_backward(data + loop.end, data + size, data + size + extra);
			// Double the copied span at each step, including when the loop is just one frame.
			size_t written = loop.end;
			while (written < (loop.end + extra))
			{
				const size_t count = std::min((written - loop.begin), (loop.end + extra - written));
				std::copy_n(data + loop.begin, count, data + written);
				written += count;
			}
		}
	}

	MIDILoop::MIDILoop(const MIDITickRange range, const Optional<uint64> repeats) noexcept
		: m_range{ range }
		, m_repeats{ repeats } {}

	MIDILoop MIDILoop::ForPlayback(const MIDITickRange range) noexcept
	{
		return { range, none };
	}

	MIDILoop MIDILoop::Expand(const MIDITickRange range, const uint64 repeats) noexcept
	{
		return { range, repeats };
	}

	Result<MIDIRenderResult, SoundFontError> SoundFont::renderMIDI(const MIDISequence& sequence, const MIDIRenderOptions& options) const
	{
		MIDIRenderResult result;
		if (auto status = renderMIDI(sequence, result, options); not status)
		{
			return Err{ std::move(status.error()) };
		}
		return result;
	}

	Result<void, SoundFontError> SoundFont::renderMIDI(const MIDISequence& sequence, MIDIRenderResult& dst, const MIDIRenderOptions& options) const
	{
		const auto limit = OutputLimit(options.sampleRate, options.gain, options.pan, options.tail.m_length, options.maxOutputBytes);
		if (not limit)
		{
			return Err{ limit.error() };
		}
		if ((not std::isfinite(options.tempoScale)) || (options.tempoScale <= 0)
			|| (options.bankMode > MIDIBankMode::MSBAndLSB) || (options.missingPreset > MIDIMissingPreset::Fail))
		{
			return Err{ MakeError(Code::InvalidArgument, U"Invalid MIDI render options.") };
		}

		bool writing = false;
		try
		{
			Performance performance;
			if (auto prepared = performance.prepare(*m_data, sequence.notes(), options); not prepared)
			{
				return prepared;
			}
			auto timeline = Access::CreateTimeline(sequence, options.sampleRate, options.tempoScale, performance.keys);
			if (not timeline || (*limit < timeline->scoreEndFrame()))
			{
				return Err{ MakeError(Code::OutputTooLarge, U"MIDI score exceeds the output size limit.") };
			}
			const auto scoreEnd = static_cast<size_t>(timeline->scoreEndFrame());
			const auto length = ((sequence.duration() / options.tempoScale) + options.tail.m_length);
			auto end = EndFrame(length, options.sampleRate, *limit);
			if (not end)
			{
				return Err{ end.error() };
			}
			*end = std::max(*end, scoreEnd);

			WaveRange loop{};
			size_t extra = 0;
			Optional<AudioLoopInfo> loopInfo;
			if (options.loop)
			{
				const auto range = timeline->frameRange(options.loop->m_range);
				if (not range)
				{
					return Err{ MakeError(Code::InvalidLoop, U"Expected a non-empty loop within the MIDI score.") };
				}
				loop = *range;
				if (const auto repeats = options.loop->m_repeats)
				{
					const auto width = (loop.end - loop.begin);
					if ((*repeats > ((*limit - *end) / width)) || (not Access::Expand(*timeline, loop, *repeats)))
					{
						return Err{ MakeError(Code::OutputTooLarge, U"Expanded MIDI loop exceeds the output size limit.") };
					}
					extra = (width * *repeats);
				}
				else
				{
					loopInfo = AudioLoopInfo{ loop.begin, loop.end };
				}
				if (extra || loopInfo)
				{
					performance.checkLoop(sequence.notes(), *timeline, loop);
				}
			}

			auto synth = m_data->makeSynth(options.sampleRate);
			if ((not synth) || (not performance.initialize(synth.get())))
			{
				return Err{ ResourceLimit() };
			}

			writing = true;
			const bool natural = (options.tail.m_mode == SoundFontTail::Mode::Natural);
			dst.wave.setSampleRate(options.sampleRate);
			// Avoid copying a long score for its release tail, but keep the
			// speculative reservation within the size of a short score.
			const auto reserveTail = (performance.scheduled ? std::min<size_t>(scoreEnd + extra, 5 * options.sampleRate) : 0);
			const auto capacity = (natural ? std::min(*end, scoreEnd + reserveTail) : *end);
			dst.wave.reserve(capacity + extra);
			dst.wave.resize(natural ? scoreEnd : *end);

			WaveRenderer renderer{ synth.get(), dst.wave, options.gain, options.pan };
			if (not performance.play(sequence, *timeline, renderer))
			{
				dst = {};
				return Err{ ResourceLimit() };
			}
			dst.tailLimited = renderer.renderTail(*end, natural);
			if (extra)
			{
				RepeatFrames(dst.wave, loop, extra);
			}
			dst.timeline = std::move(*timeline);
			dst.scoreEndFrame = (scoreEnd + extra);
			dst.loopInfo = loopInfo;
			dst.requestedNoteCount = performance.requested;
			dst.scheduledNoteCount = performance.scheduled;
			dst.diagnostics = std::move(performance.diagnostics.entries);
			return {};
		}
		catch (const std::bad_alloc&)
		{
			if (writing)
			{
				dst = {};
			}
			return Err{ ResourceLimit() };
		}
	}
}
