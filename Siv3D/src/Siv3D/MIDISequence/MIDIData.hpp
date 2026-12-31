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
# include <functional>
# include <span>
# include <stdexcept>
# include <vector>
# include <Siv3D/Blob.hpp>
# include <Siv3D/MIDITypes.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/Result.hpp>

namespace s3d::detail::smf
{
	inline constexpr uint32 MaxDelta = 0x0FFF'FFFF;

	[[nodiscard]]
	constexpr bool oneByte(const uint8 status) noexcept
	{
		return ((0xC0 <= status) && (status <= 0xDF));
	}

	struct Event
	{
		uint64 tick;
		uint32 payload;
		uint8 status, a, b;

		[[nodiscard]]
		static constexpr Event channel(const uint64 tick, const uint8 status, const uint8 a, const uint8 b = 0) noexcept
		{
			return { tick, 0, status, a, b };
		}
	};

	static_assert(sizeof(Event) == 16);

	struct Track
	{
		std::vector<Event> events;
		uint64 endTick = 0;
		uint32 endExtra = 0;
		bool repairedEnd = false;
	};

	struct Slice
	{
		uint32 offset, size;
	};

	struct Extra
	{
		size_t beforeTrack;
		uint32 tag, payload;
	};

	struct Song
	{
		MIDIFileFormat format = MIDIFileFormat::Format1;
		uint32 ppq = 480;
		std::vector<Track> tracks;
		uint32 headerExtra = 0;
		std::vector<Extra> extras;

		// Keep variable-length data out of the common channel-event path. ID 0 is empty.
		std::vector<uint8> pool;
		std::vector<Slice> slices{ { 0, 0 } };

		[[nodiscard]]
		uint32 store(const std::span<const uint8> data)
		{
			if (data.empty())
			{
				return 0;
			}

			if ((data.size() > (UINT32_MAX - pool.size())) || (slices.size() >= UINT32_MAX))
			{
				throw std::length_error{ "MIDI payload limit exceeded" };
			}

			// An edit may reuse part of an existing payload. Avoid inserting from the same vector.
			const std::less<const uint8*> less;
			if ((not pool.empty()) && (not less(data.data(), pool.data())) && less(data.data(), (pool.data() + pool.size())))
			{
				return store(std::vector<uint8>{ data.begin(), data.end() });
			}

			const uint32 offset = static_cast<uint32>(pool.size());
			pool.insert(pool.end(), data.begin(), data.end());
			slices.push_back({ offset, static_cast<uint32>(data.size()) });
			return static_cast<uint32>(slices.size() - 1);
		}

		[[nodiscard]]
		std::span<const uint8> bytes(const uint32 id) const
		{
			const auto [offset, size] = slices.at(id);
			if ((offset > pool.size()) || (size > (pool.size() - offset)))
			{
				throw std::out_of_range{ "Invalid MIDI payload range" };
			}

			return std::span<const uint8>{ pool }.subspan(offset, size);
		}

		[[nodiscard]]
		Event meta(const uint64 tick, const uint8 type, const std::span<const uint8> data)
		{
			return { tick, store(data), 0xFF, type, 0 };
		}
	};

	[[nodiscard]]
	constexpr Optional<MIDIErrorCode> ValidateMeta(const uint8 tag, const std::span<const uint8> data) noexcept
	{
		if (0x80 <= tag)
		{
			return MIDIErrorCode::InvalidMeta;
		}

		// Standard meta events may have extension bytes after the defined fields.
		size_t minimum = 0;
		switch (tag)
		{
		case 0x00: minimum = (data.empty() ? 0 : 2); break;
		case 0x20:
		case 0x21: minimum = 1; break;
		case 0x51: minimum = 3; break;
		case 0x54: minimum = 5; break;
		case 0x58: minimum = 4; break;
		case 0x59: minimum = 2; break;
		}

		if (data.size() < minimum)
		{
			return MIDIErrorCode::InvalidMeta;
		}

		if ((tag == 0x51) && ((data[0] | data[1] | data[2]) == 0))
		{
			return MIDIErrorCode::InvalidTempo;
		}

		if ((tag == 0x58) && (data[0] == 0))
		{
			return MIDIErrorCode::InvalidTimeSignature;
		}

		return none;
	}

	[[nodiscard]]
	Result<Song, MIDIError> Decode(std::span<const uint8> input, const MIDIReadOptions& options);

	[[nodiscard]]
	Result<void, MIDIError> Validate(const Song& song);

	[[nodiscard]]
	Result<Blob, MIDIError> Encode(const Song& song);
}
