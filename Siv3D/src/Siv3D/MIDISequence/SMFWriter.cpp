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

# include "SMFValidation.hpp"

namespace s3d::detail::smf
{
	namespace
	{
		// Builder validation follows the same rules and size accounting without allocating a file.
		template <bool Emit>
		struct Writer
		{
			Position where;
			Blob output;
			size_t size = 0;

			void grow(const size_t count)
			{
				if ((UINT32_MAX - size) < count)
				{
					where.fail(MIDIErrorCode::LimitExceeded, U"MIDI file exceeds the 32-bit size limit");
				}

				size += count;
			}

			void put(const uint32 value, uint32 width = 1)
			{
				grow(width);
				if constexpr (Emit)
				{
					while (width)
					{
						--width;
						output.push_back(static_cast<Byte>(value >> (width * 8)));
					}
				}
			}

			void vlq(const uint32 value)
			{
				if (0x20'0000 <= value)
				{
					put(0x80 | (value >> 21));
				}

				if (0x4000 <= value)
				{
					put(0x80 | ((value >> 14) & 0x7F));
				}

				if (0x80 <= value)
				{
					put(0x80 | ((value >> 7) & 0x7F));
				}

				put(value & 0x7F);
			}

			void delta(const uint64 previous, const uint64 tick)
			{
				where.tick = tick;
				if (tick < previous)
				{
					where.fail(MIDIErrorCode::OrderConflict, U"MIDI events must be in tick order");
				}

				if (MaxDelta < (tick - previous))
				{
					where.fail(MIDIErrorCode::DeltaTooLong, U"MIDI delta time exceeds four bytes");
				}

				vlq(static_cast<uint32>(tick - previous));
			}

			void append(const std::span<const uint8> data)
			{
				grow(data.size());
				if constexpr (Emit)
				{
					output.append(data.data(), data.size());
				}
			}

			void payload(const std::span<const uint8> data)
			{
				if (MaxDelta < data.size())
				{
					where.fail(MIDIErrorCode::LimitExceeded, U"MIDI event payload exceeds the VLQ limit");
				}

				vlq(static_cast<uint32>(data.size()));
				append(data);
			}

			void writeTrack(const Song& song, const Track& track)
			{
				put(MTrk, 4);
				const size_t mark = size;
				put(0, 4);

				uint64 tick = 0;
				uint8 running = 0;
				bool pending = false;

				for (size_t i = 0; i < track.events.size(); ++i)
				{
					const auto& e = track.events[i];
					where.event = static_cast<uint32>(i);
					delta(tick, e.tick);
					tick = e.tick;

					if ((0x80 <= e.status) && (e.status <= 0xEF))
					{
						where.requireComplete(pending);
						const bool shortMessage = oneByte(e.status);
						if (((e.a | e.b) & 0x80) || (shortMessage && e.b) || e.payload)
						{
							where.fail(MIDIErrorCode::InvalidData, U"Invalid MIDI channel message data");
						}

						if (running != e.status)
						{
							put(e.status);
							running = e.status;
						}

						put(e.a);
						if (not shortMessage)
						{
							put(e.b);
						}

						continue;
					}

					running = 0;
					if ((e.status != 0xFF) && (e.status != 0xF0) && (e.status != 0xF7))
					{
						where.fail(MIDIErrorCode::InvalidStatus, U"Invalid MIDI event status");
					}

					if (e.b || ((e.status != 0xFF) && e.a))
					{
						where.fail(MIDIErrorCode::InvalidData, U"Unexpected MIDI event data bytes");
					}

					const auto data = song.bytes(e.payload);
					put(e.status);
					if (e.status == 0xFF)
					{
						if (e.a == 0x2F)
						{
							where.fail(MIDIErrorCode::InvalidEnd, U"End of Track is reserved for the track ending");
						}

						where.checkMeta(e.a, data);
						put(e.a);
					}
					else
					{
						where.sysEx(pending, e.status, data);
					}

					payload(data);
				}

				where.event = none;
				where.requireComplete(pending);
				delta(tick, track.endTick);
				put(0xFF2F, 2);
				payload(song.bytes(track.endExtra));

				if constexpr (Emit)
				{
					const size_t length = (size - mark - 4);
					for (size_t i = 0; i < 4; ++i)
					{
						output[mark + i] = static_cast<Byte>(length >> (24 - i * 8));
					}
				}
			}

			void write(const Song& song)
			{
				CheckHeader(static_cast<uint32>(song.format), song.tracks.size(), song.ppq, false);
				if constexpr (Emit)
				{
					size_t estimate = (14 + song.pool.size());
					for (const auto& track : song.tracks)
					{
						estimate += (12 + 4 * track.events.size());
					}

					if (estimate <= UINT32_MAX)
					{
						output.reserve(estimate);
					}
				}

				const auto extension = song.bytes(song.headerExtra);
				if ((UINT32_MAX - 6) < extension.size())
				{
					where.fail(MIDIErrorCode::LimitExceeded, U"MIDI header extension is too large");
				}

				put(Header, 4);
				put(static_cast<uint32>(6 + extension.size()), 4);
				put(static_cast<uint32>(song.format), 2);
				put(static_cast<uint32>(song.tracks.size()), 2);
				put(song.ppq, 2);
				append(extension);

				size_t extra = 0;
				for (size_t i = 0; i <= song.tracks.size(); ++i)
				{
					while ((extra < song.extras.size()) && (song.extras[extra].beforeTrack == i))
					{
						const auto& chunk = song.extras[extra++];
						if ((chunk.tag == Header) || (chunk.tag == MTrk))
						{
							where.fail(MIDIErrorCode::InvalidChunk, U"Reserved MIDI chunk type");
						}

						const auto data = song.bytes(chunk.payload);
						put(chunk.tag, 4);
						put(static_cast<uint32>(data.size()), 4);
						append(data);
					}

					if (i < song.tracks.size())
					{
						where.track = static_cast<uint32>(i);
						writeTrack(song, song.tracks[i]);
						where = {};
					}
				}

				if (extra != song.extras.size())
				{
					where.fail(MIDIErrorCode::InvalidChunk, U"Invalid MIDI chunk position");
				}
			}
		};
	}

	Result<void, MIDIError> Validate(const Song& song)
	{
		Writer<false> writer;
		return writer.where.checked([&]() -> Result<void, MIDIError>
		{
			writer.write(song);
			return {};
		});
	}

	Result<Blob, MIDIError> Encode(const Song& song)
	{
		Writer<true> writer;
		return writer.where.checked([&]() -> Result<Blob, MIDIError>
		{
			writer.write(song);
			return std::move(writer.output);
		});
	}
}
