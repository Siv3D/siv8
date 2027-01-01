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
# include <algorithm>

namespace s3d::detail::smf
{
	namespace
	{
		struct Cursor
		{
			std::span<const uint8> input;
			size_t pos, end;
			Position& where;

			uint8 byte()
			{
				if (pos == end)
				{
					where.fail(MIDIErrorCode::Truncated, U"Unexpected end of MIDI data", pos);
				}

				return input[pos++];
			}

			uint32 bigEndian(const uint32 count)
			{
				uint32 value = 0;
				for (uint32 i = 0; i < count; ++i)
				{
					value = ((value << 8) | byte());
				}

				return value;
			}

			std::span<const uint8> take(const uint32 count)
			{
				if ((end - pos) < count)
				{
					where.fail(MIDIErrorCode::Truncated, U"Truncated MIDI chunk or event", end);
				}

				const auto data = input.subspan(pos, count);
				pos += count;
				return data;
			}

			uint32 vlq()
			{
				uint32 value = 0;
				for (uint32 i = 0; i < 4; ++i)
				{
					const uint8 b = byte();
					value = ((value << 7) | (b & 0x7F));
					if ((b & 0x80) == 0)
					{
						return value;
					}
				}

				where.fail(MIDIErrorCode::InvalidVLQ, U"MIDI variable-length quantity exceeds four bytes", (pos - 1));
			}
		};

		void ReadTrack(Song& song, Cursor cursor, uint32& remainingEvents, const bool recoverMissingEnd)
		{
			auto& where = cursor.where;
			auto& track = song.tracks.emplace_back();
			track.events.reserve(std::min<size_t>({ ((cursor.end - cursor.pos) / 4), remainingEvents, 65'536 }));

			uint64 tick = 0;
			uint8 running = 0;
			bool pending = false;

			while (cursor.pos < cursor.end)
			{
				where.event = static_cast<uint32>(track.events.size());
				where.tick = none;
				// At most UINT32_MAX input bytes, each delta bounded to 28 bits.
				tick += cursor.vlq();
				where.tick = tick;

				const size_t at = cursor.pos;
				uint8 status = cursor.byte();
				if (status < 0x80)
				{
					if (running == 0)
					{
						where.fail(MIDIErrorCode::InvalidStatus, U"Missing MIDI running status", at);
					}

					status = running;
					--cursor.pos;
				}

				const uint8 tag = ((status == 0xFF) ? cursor.byte() : 0);
				if ((status == 0xFF) && (tag == 0x2F))
				{
					where.requireComplete(pending, at);
					const auto data = cursor.take(cursor.vlq());
					if (cursor.pos != cursor.end)
					{
						where.fail(MIDIErrorCode::InvalidEnd, U"Unexpected data after MIDI End of Track", cursor.pos);
					}

					track.endTick = tick;
					track.endExtra = song.store(data);
					return;
				}

				if (remainingEvents == 0)
				{
					where.fail(MIDIErrorCode::LimitExceeded, U"MIDI event limit exceeded", at);
				}

				--remainingEvents;
				if (status <= 0xEF)
				{
					where.requireComplete(pending, at);
					running = status;
					const uint8 a = cursor.byte();
					const uint8 b = (oneByte(status) ? 0 : cursor.byte());
					if ((a | b) & 0x80)
					{
						where.fail(MIDIErrorCode::InvalidData, U"Invalid MIDI channel message data", at);
					}

					track.events.push_back(Event::channel(tick, status, a, b));
					continue;
				}

				running = 0;
				if ((status != 0xFF) && (status != 0xF0) && (status != 0xF7))
				{
					where.fail(MIDIErrorCode::InvalidStatus, U"Invalid MIDI event status", at);
				}

				const auto data = cursor.take(cursor.vlq());
				if (status == 0xFF)
				{
					where.checkMeta(tag, data, at);
				}
				else
				{
					where.sysEx(pending, status, data, at);
				}

				track.events.push_back({ tick, song.store(data), status, tag, 0 });
			}

			where.event = static_cast<uint32>(track.events.size());
			where.tick = tick;
			where.requireComplete(pending, cursor.pos);
			if (not recoverMissingEnd)
			{
				where.fail(MIDIErrorCode::MissingEnd, U"Missing MIDI End of Track", cursor.pos);
			}

			track.endTick = tick;
			track.repairedEnd = true;
		}
	}

	Result<Song, MIDIError> Decode(const std::span<const uint8> input, const MIDIReadOptions& options)
	{
		Position where;
		return where.checked([&]() -> Result<Song, MIDIError>
		{
			if ((options.maxInputBytes < input.size()) || (UINT32_MAX < input.size()))
			{
				where.fail(MIDIErrorCode::LimitExceeded, U"MIDI input size limit exceeded");
			}

			Cursor cursor{ input, 0, input.size(), where };
			if (cursor.bigEndian(4) != Header)
			{
				where.fail(MIDIErrorCode::InvalidHeader, U"Missing MIDI header", 0);
			}

			const uint32 length = cursor.bigEndian(4);
			if (length < 6)
			{
				where.fail(MIDIErrorCode::InvalidHeader, U"MIDI header is too short", 4);
			}

			const uint32 format = cursor.bigEndian(2);
			const uint32 tracks = cursor.bigEndian(2);
			const uint32 ppq = cursor.bigEndian(2);
			CheckHeader(format, tracks, ppq, true);

			Song song;
			song.format = static_cast<MIDIFileFormat>(format);
			song.ppq = ppq;
			song.headerExtra = song.store(cursor.take(length - 6));

			uint32 remainingEvents = options.maxEvents;
			while (cursor.pos < cursor.end)
			{
				const size_t start = cursor.pos;
				const uint32 tag = cursor.bigEndian(4);
				const uint32 size = cursor.bigEndian(4);
				if (tag == Header)
				{
					where.fail(MIDIErrorCode::InvalidChunk, U"Duplicate MIDI header", start);
				}

				if (tag != MTrk)
				{
					song.extras.push_back({ song.tracks.size(), tag, song.store(cursor.take(size)) });
					continue;
				}

				where.track = static_cast<uint32>(song.tracks.size());
				if (song.tracks.size() == tracks)
				{
					where.fail(MIDIErrorCode::InvalidTrack, U"Too many MIDI tracks", start);
				}

				const size_t begin = cursor.pos;
				cursor.take(size);
				ReadTrack(song, { input, begin, cursor.pos, where }, remainingEvents, options.recoverMissingEnd);
				where = {};
			}

			if (song.tracks.size() != tracks)
			{
				where.fail(MIDIErrorCode::InvalidTrack, U"Missing MIDI track", cursor.pos);
			}

			return song;
		});
	}
}
