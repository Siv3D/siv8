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

namespace s3d
{
	inline AlphaSampler2D::AlphaSampler2D(const ImageView src)
	{
		reset(src);
	}

	inline bool AlphaSampler2D::isEmpty() const noexcept
	{
		return m_blocks.empty();
	}

	inline Optional<Point> AlphaSampler2D::sample() const
	{
		return sample(GetDefaultRNG());
	}

	Optional<Point> AlphaSampler2D::sample(Concept::UniformRandomBitGenerator auto&& urbg) const
	{
		if (isEmpty())
		{
			return none;
		}

		return pointAt(Random((m_totalWeight - 1), urbg));
	}
}
