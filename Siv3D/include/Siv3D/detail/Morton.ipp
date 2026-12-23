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
# include <array>

namespace s3d::Morton
{
	namespace detail
	{
		// Spread the low 16 bits of each 32-bit lane into its even positions.
		[[nodiscard]]
		constexpr uint64 SpreadLanes(uint64 v) noexcept
		{
			v = ((v | (v << 8)) & 0x00FF00FF00FF00FFull);
			v = ((v | (v << 4)) & 0x0F0F0F0F0F0F0F0Full);
			v = ((v | (v << 2)) & 0x3333333333333333ull);
			return ((v | (v << 1)) & 0x5555555555555555ull);
		}

		[[nodiscard]]
		constexpr uint64 CompactLanes(uint64 v) noexcept
		{
			v &= 0x5555555555555555ull;
			v = ((v | (v >> 1)) & 0x3333333333333333ull);
			v = ((v | (v >> 2)) & 0x0F0F0F0F0F0F0F0Full);
			v = ((v | (v >> 4)) & 0x00FF00FF00FF00FFull);
			return ((v | (v >> 8)) & 0x0000FFFF0000FFFFull);
		}

		[[nodiscard]]
		constexpr uint64 Spread2D(const uint64 v) noexcept
		{
			return SpreadLanes((v | (v << 16)) & 0x0000FFFF0000FFFFull);
		}

		[[nodiscard]]
		constexpr uint32 Compact2D(const uint64 v) noexcept
		{
			const uint64 lanes = CompactLanes(v);
			return static_cast<uint32>(lanes | (lanes >> 16));
		}

		// Interleave eight bits per axis with one shared 1 KiB table.
		inline constexpr auto SpreadByte = []() consteval
		{
			std::array<uint32, 256> table{};
			for (uint32 i = 1; i < table.size(); ++i)
			{
				table[i] = ((table[i >> 1] << 3) | (i & 1u));
			}
			return table;
		}();

		[[nodiscard]]
		constexpr uint32 InterleaveBytes(const uint32 x, const uint32 y, const uint32 z) noexcept
		{
			return (SpreadByte[x & 0xFF] | (SpreadByte[y & 0xFF] << 1) | (SpreadByte[z & 0xFF] << 2));
		}

		// Gather every third bit, including bit 63 for the x coordinate.
		[[nodiscard]]
		constexpr uint32 Compact3D(uint64 v) noexcept
		{
			v &= 0x9249249249249249ull;
			v = ((v | (v >>  2)) & 0x30C30C30C30C30C3ull);
			v = ((v | (v >>  4)) & 0x300F00F00F00F00Full);
			v = ((v | (v >>  8)) & 0x003F0000FF0000FFull);
			v = ((v | (v >> 16)) & 0x003F00000000FFFFull);
			return static_cast<uint32>((v | (v >> 32)) & 0x3FFFFFull);
		}
	}

	constexpr Morton32 Encode2D32(const uint16 x, const uint16 y) noexcept
	{
		const uint64 lanes = detail::SpreadLanes(x | (static_cast<uint64>(y) << 32));
		return static_cast<Morton32>(lanes | (lanes >> 31));
	}

	constexpr Morton64 Encode2D64(const uint32 x, const uint32 y) noexcept
	{
		return (detail::Spread2D(x) | (detail::Spread2D(y) << 1));
	}

	constexpr Morton32 Encode2D32(const Point pos) noexcept
	{
		return Encode2D32(static_cast<uint16>(pos.x), static_cast<uint16>(pos.y));
	}

	constexpr Morton64 Encode2D64(const Point pos) noexcept
	{
		return Encode2D64(static_cast<uint32>(pos.x), static_cast<uint32>(pos.y));
	}

	constexpr Point Decode2D32(const Morton32 morton) noexcept
	{
		const uint64 lanes = detail::CompactLanes(morton | (static_cast<uint64>(morton) << 31));
		return{ static_cast<uint16>(lanes), (lanes >> 32) };
	}

	constexpr Point Decode2D64(const Morton64 morton) noexcept
	{
		return{ detail::Compact2D(morton), detail::Compact2D(morton >> 1) };
	}

	constexpr Morton32 Encode3D32(const uint16 x, const uint16 y, const uint16 z) noexcept
	{
		return (detail::InterleaveBytes(x, y, z)
			| (detail::InterleaveBytes((x >> 8), (y >> 8), (z >> 8)) << 24));
	}

	constexpr Morton64 Encode3D64(const uint32 x, const uint32 y, const uint32 z) noexcept
	{
		return (detail::InterleaveBytes(x, y, z)
			| (static_cast<uint64>(detail::InterleaveBytes((x >> 8), (y >> 8), (z >> 8))) << 24)
			| (static_cast<uint64>(detail::InterleaveBytes((x >> 16), (y >> 16), (z >> 16))) << 48));
	}

	constexpr Morton32 Encode3D32(const Point3D pos) noexcept
	{
		return Encode3D32(static_cast<uint16>(pos.x), static_cast<uint16>(pos.y), static_cast<uint16>(pos.z));
	}

	constexpr Morton64 Encode3D64(const Point3D pos) noexcept
	{
		return Encode3D64(static_cast<uint32>(pos.x), static_cast<uint32>(pos.y), static_cast<uint32>(pos.z));
	}

	constexpr Point3D Decode3D32(const Morton32 morton) noexcept
	{
		return{ detail::Compact3D(morton), detail::Compact3D(morton >> 1), detail::Compact3D(morton >> 2) };
	}

	constexpr Point3D Decode3D64(const Morton64 morton) noexcept
	{
		return{ detail::Compact3D(morton), detail::Compact3D(morton >> 1), detail::Compact3D(morton >> 2) };
	}
}
