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
# include "MIDIData.hpp"

namespace s3d::detail::smf
{
	inline constexpr uint32 Header = 0x4D54'6864; // MThd
	inline constexpr uint32 MTrk   = 0x4D54'726B; // MTrk

	// The reader and encoder unwind to the nearest checked operation on failure.
	struct Position
	{
		Optional<uint64> tick;
		Optional<uint32> track, event;

		[[noreturn]]
		void fail(const MIDIErrorCode code, const char32_t* message, const Optional<uint64> offset = none) const
		{
			throw MIDIError{ code, message, offset, tick, track, event };
		}

		template <class F>
		auto checked(F&& operation) const -> decltype(operation())
		{
			try
			{
				return operation();
			}
			catch (MIDIError& error)
			{
				return Err{ std::move(error) };
			}
			catch (const std::length_error&)
			{
				return Err{ MIDIError{ MIDIErrorCode::LimitExceeded, U"MIDI size limit exceeded", none, tick, track, event } };
			}
			catch (const std::bad_alloc&)
			{
				return Err{ MIDIError{ MIDIErrorCode::LimitExceeded, U"OOM", none, tick, track, event } };
			}
			catch (const std::out_of_range&)
			{
				return Err{ MIDIError{ MIDIErrorCode::InvalidEvent, U"Invalid MIDI payload", none, tick, track, event } };
			}
		}

		void checkMeta(const uint8 tag, const std::span<const uint8> data, const Optional<uint64> offset = none) const
		{
			if (const auto error = ValidateMeta(tag, data))
			{
				fail(*error, U"Invalid MIDI meta event", offset);
			}
		}

		void requireComplete(const bool pending, const Optional<uint64> offset = none) const
		{
			if (pending)
			{
				fail(MIDIErrorCode::IncompleteSysEx, U"Missing MIDI SysEx continuation", offset);
			}
		}

		void sysEx(bool& pending, const uint8 status, const std::span<const uint8> data, const Optional<uint64> offset = none) const
		{
			if (status == 0xF0)
			{
				requireComplete(pending, offset);
			}

			// F7 outside a divided SysEx is an opaque escape, even if it contains status bytes.
			if ((status == 0xF0) || pending)
			{
				pending = (data.empty() || (data.back() != 0xF7));
			}
		}
	};

	inline void CheckHeader(const uint32 format, const size_t tracks, const uint32 ppq, const bool reading)
	{
		const auto offset = [reading](const uint64 at) { return (reading ? Optional<uint64>{ at } : none); };

		if (1 < format)
		{
			Position{}.fail(MIDIErrorCode::UnsupportedFormat, U"Only MIDI formats 0 and 1 are supported", offset(8));
		}

		if ((tracks == 0) || (UINT16_MAX < tracks) || ((format == 0) && (tracks != 1)))
		{
			Position{}.fail(MIDIErrorCode::InvalidTrack, U"Invalid MIDI track count", offset(10));
		}

		if (reading && (ppq & 0x8000))
		{
			Position{}.fail(MIDIErrorCode::UnsupportedSMPTE, U"SMPTE time division is unsupported", offset(12));
		}

		if ((ppq == 0) || (0x7FFF < ppq))
		{
			Position{}.fail(MIDIErrorCode::InvalidDivision, U"MIDI division must be 1 to 32767 PPQ", offset(12));
		}
	}
}
