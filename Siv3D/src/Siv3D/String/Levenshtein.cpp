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

# include <algorithm>
# include <array>
# include <bit>
# include <memory>
# include <utility>
# include <Siv3D/String.hpp>

namespace s3d
{
	namespace
	{
		// Store only the UTF-32 values in this block. Slot 0 has no matches.
		class BlockMasks
		{
		public:

			explicit BlockMasks(const StringView block) noexcept
			{
				m_entries[0] = {};
				for (size_t i = 0; i < block.size(); ++i)
				{
					const char32 ch = block[i];
					uint8& head = m_heads[hash(ch)];
					uint8 slot = head;
					while (slot && (m_entries[slot].key != ch))
					{
						slot = m_entries[slot].next;
					}
					if (slot)
					{
						m_entries[slot].mask |= (uint64{ 1 } << i);
					}
					else
					{
						m_entries[i + 1] = { (uint64{ 1 } << i), ch, head };
						head = static_cast<uint8>(i + 1);
					}
				}
			}

			[[nodiscard]]
			uint64 operator [](const char32 ch) const noexcept
			{
				uint8 slot = m_heads[hash(ch)];
				while (m_entries[slot].next && (m_entries[slot].key != ch))
				{
					slot = m_entries[slot].next;
				}
				return ((m_entries[slot].key == ch) ? m_entries[slot].mask : 0);
			}

		private:

			struct Entry
			{
				uint64 mask;
				char32 key;
				uint8 next;
			};

			std::array<uint8, 256> m_heads{};
			std::array<Entry, 65> m_entries;

			[[nodiscard]]
			static uint32 hash(const char32 ch) noexcept
			{
				return ((static_cast<uint32>(ch) * 0x9E3779B9u) >> 24);
			}
		};

		// Myers' bit-vector recurrence. Each bit describes a difference of
		// +1, -1 or 0 between adjacent columns of the edit-distance matrix.
		template <bool MultiBlock>
		[[nodiscard]]
		size_t AdvanceBlock(const StringView block, const StringView rows, size_t score, int8* boundary) noexcept
		{
			const BlockMasks masks{ block };
			uint64 positive = ~uint64{ 0 };
			uint64 negative = 0;

			for (const char32 ch : rows)
			{
				// The preceding block supplies the vertical difference on the
				// left. Save the right edge in its place for the next block.
				const int32 incoming = (MultiBlock ? *boundary : 1);
				const uint64 matches = masks[ch];
				const uint64 vertical = (matches | negative);
				const uint64 equal = (matches | (incoming < 0));
				const uint64 horizontal = ((((equal & positive) + positive) ^ positive) | equal);
				uint64 up = (negative | ~(horizontal | positive));
				uint64 down = (positive & horizontal);
				if constexpr (MultiBlock)
				{
					*boundary++ = static_cast<int8>(static_cast<int32>(up >> 63) - static_cast<int32>(down >> 63));
				}

				up = ((up << 1) | (incoming > 0));
				down = ((down << 1) | (incoming < 0));
				positive = (down | ~(vertical | up));
				negative = (up & vertical);
			}

			// Sum the bottom edge, excluding unused bits of a partial block.
			const uint64 valid = (~uint64{ 0 } >> (64 - block.size()));
			score += static_cast<size_t>(std::popcount(positive & valid));
			score -= static_cast<size_t>(std::popcount(negative & valid));
			return score;
		}

		[[nodiscard]]
		size_t LevenshteinDistance(StringView a, StringView b) noexcept
		{
			if (b.size() < a.size())
			{
				std::swap(a, b);
			}
			while (a && (a.front() == b.front()))
			{
				a.remove_prefix(1);
				b.remove_prefix(1);
			}
			while (a && (a.back() == b.back()))
			{
				a.remove_suffix(1);
				b.remove_suffix(1);
			}
			if (a.isEmpty())
			{
				return b.size();
			}
			if (a.size() == 1)
			{
				return (b.size() - b.contains(a.front()));
			}
			if (a.size() <= 64)
			{
				return AdvanceBlock<false>(a, b, b.size(), nullptr);
			}

			// For longer inputs keep just one byte per row of the shorter one.
			std::array<int8, 256> local;
			const auto storage = ((local.size() < a.size()) ? std::make_unique_for_overwrite<int8[]>(a.size()) : nullptr);
			int8* const boundary = (storage ? storage.get() : local.data());
			std::fill_n(boundary, a.size(), int8{ 1 });
			size_t score = a.size();
			while (b)
			{
				const StringView block = b.substr(0, 64);
				score = AdvanceBlock<true>(block, a, score, boundary);
				b.remove_prefix(block.size());
			}
			return score;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	levenshteinDistanceFrom
	//
	////////////////////////////////////////////////////////////////

	StringView::size_type StringView::levenshteinDistanceFrom(const StringView other) const noexcept
	{
		return LevenshteinDistance(*this, other);
	}

	////////////////////////////////////////////////////////////////
	//
	//	levenshteinDistanceTo
	//
	////////////////////////////////////////////////////////////////

	StringView::size_type StringView::levenshteinDistanceTo(const StringView other) const noexcept
	{
		return levenshteinDistanceFrom(other);
	}

	////////////////////////////////////////////////////////////////
	//
	//	levenshteinDistanceFrom
	//
	////////////////////////////////////////////////////////////////

	String::size_type String::levenshteinDistanceFrom(const StringView other) const noexcept
	{
		return StringView{ *this }.levenshteinDistanceFrom(other);
	}

	////////////////////////////////////////////////////////////////
	//
	//	levenshteinDistanceTo
	//
	////////////////////////////////////////////////////////////////

	String::size_type String::levenshteinDistanceTo(const StringView other) const noexcept
	{
		return StringView{ *this }.levenshteinDistanceFrom(other);
	}
}
