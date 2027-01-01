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

# include <Siv3D/Wave.hpp>
# include <Siv3D/WaveView.hpp>
# include <cstring>
# include <functional>

namespace s3d
{
	WaveView::WaveView() noexcept
		: m_sampleRate{ Wave::DefaultSampleRate } {}

	WaveView::WaveView(const Wave& wave) noexcept
		: WaveView{ { wave.data(), wave.size() }, wave.sampleRate() } {}

	Wave WaveView::cloned() const
	{
		Wave result;
		copyTo(result);
		return result;
	}

	void WaveView::copyTo(Wave& dst) const
	{
		if (size() <= dst.size())
		{
			// Copy before shrinking: this view may point into the tail of dst.
			if (not empty())
			{
				std::memmove(dst.data(), data(), m_frames.size_bytes());
			}
			dst.resize(size());
		}
		else
		{
			// A longer view cannot be a subrange of dst.
			dst.m_container.assign(begin(), end());
		}

		dst.m_sampleRate = m_sampleRate;
	}

	Wave& Wave::append(const WaveView src) &
	{
		if (sampleRate() != src.sampleRate())
		{
			throw Error{ U"Wave::append(): sample rates must match" };
		}

		if (src.empty())
		{
			return *this;
		}

		const std::less<const value_type*> less;
		if (not empty() && not less(src.data(), data()) && less(src.data(), (data() + size())))
		{
			// Remember the offset, since extending the array may invalidate src.
			const size_type offset = static_cast<size_type>(src.data() - data());
			const size_type oldSize = size();
			resize(oldSize + src.size());
			std::memcpy((data() + oldSize), (data() + offset), (src.size() * sizeof(value_type)));
		}
		else
		{
			m_container.append(src.begin(), src.end());
		}

		return *this;
	}
}
