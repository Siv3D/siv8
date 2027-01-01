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
# include <Siv3D/AlphaSampler2D.hpp>

namespace s3d
{
	void AlphaSampler2D::reset(const ImageView src)
	{
		m_blocks.clear();
		m_totalWeight = 0;
		m_width = static_cast<uint32>(src.width());

		// A 32-byte record stores the prefix and up to 20 consecutive alpha
		// values. Omit transparent runs between blocks, including row breaks.
		uint32 offset = 0;
		constexpr size_t BlockSize = Block{}.weights.size();
		size_t used = BlockSize;
		for (int32 y = 0; y < src.height(); ++y)
		{
			for (const Color c : src.row(y))
			{
				if (used == BlockSize)
				{
					if (not c.a)
					{
						++offset;
						continue;
					}
					m_blocks.push_back(Block{ m_totalWeight, offset, {} });
					used = 0;
				}
				m_blocks.back().weights[used++] = c.a;
				m_totalWeight += c.a;
				++offset;
			}
		}
	}

	Point AlphaSampler2D::pointAt(uint64 weight) const noexcept
	{
		const auto end = std::upper_bound(m_blocks.begin(), m_blocks.end(), weight,
			[](const uint64 value, const Block& block) { return (value < block.begin); });
		const Block& block = *(end - 1);
		weight -= block.begin;

		// The selected block always contains a prefix strictly above weight.
		uint32 index = 0;
		while (block.weights[index] <= weight)
		{
			weight -= block.weights[index++];
		}

		const uint32 offset = (block.offset + index);
		return Point{ (offset % m_width), (offset / m_width) };
	}
}
