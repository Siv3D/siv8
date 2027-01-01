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
# include "WaveTime.hpp"

namespace s3d
{
	constexpr WaveView::WaveView(const std::span<const StereoSampleFloat32> frames, const uint32 sampleRate) noexcept
		: m_frames{ frames }
		, m_sampleRate{ sampleRate } {}

	constexpr bool WaveView::empty() const noexcept
	{
		return m_frames.empty();
	}

	constexpr size_t WaveView::size() const noexcept
	{
		return m_frames.size();
	}

	constexpr uint32 WaveView::sampleRate() const noexcept
	{
		return m_sampleRate;
	}

	constexpr Duration WaveView::duration() const noexcept
	{
		return Duration{ static_cast<double>(size()) / m_sampleRate };
	}

	constexpr const StereoSampleFloat32* WaveView::data() const noexcept
	{
		return m_frames.data();
	}

	constexpr auto WaveView::begin() const noexcept
	{
		return m_frames.begin();
	}

	constexpr auto WaveView::end() const noexcept
	{
		return m_frames.end();
	}

	constexpr const StereoSampleFloat32& WaveView::operator [](const size_t index) const noexcept
	{
		return m_frames[index];
	}

	constexpr size_t WaveView::sampleIndex(const Duration time) const noexcept
	{
		return detail::WaveSampleIndex(time, m_sampleRate, size());
	}

	constexpr Duration WaveView::timeAt(const size_t index) const noexcept
	{
		return Duration{ static_cast<double>(Min(index, size())) / m_sampleRate };
	}

	constexpr WaveView WaveView::subview(const size_t pos, const size_t count) const noexcept
	{
		const size_t start = Min(pos, size());
		return WaveView{ m_frames.subspan(start, Min(count, (size() - start))), m_sampleRate };
	}

	constexpr WaveView WaveView::subviewByTime(const Duration start, const Duration length) const noexcept
	{
		const size_t first = sampleIndex(start);
		const size_t last = (length.count() > 0) ? sampleIndex(start + length) : first;
		return subview(first, (last - first));
	}
}
