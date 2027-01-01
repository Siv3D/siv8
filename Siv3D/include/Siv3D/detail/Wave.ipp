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
# include "../Error.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::Wave(const Arg::sampleRate_<uint32> sampleRate)
		: m_sampleRate{ Clamp(*sampleRate, MinSampleRate, MaxSampleRate) } {}

	constexpr Wave::Wave(const container_type& other, const Arg::sampleRate_<uint32> sampleRate)
		: m_container{ other }
		, m_sampleRate{ Clamp(*sampleRate, MinSampleRate, MaxSampleRate) } {}

	constexpr Wave::Wave(container_type&& other, const Arg::sampleRate_<uint32> sampleRate)
		: m_container{ std::move(other) }
		, m_sampleRate{ Clamp(*sampleRate, MinSampleRate, MaxSampleRate) } {}

	constexpr Wave::Wave(const size_type count, const Arg::sampleRate_<uint32> sampleRate)
		: m_container(count)
		, m_sampleRate{ Clamp(*sampleRate, MinSampleRate, MaxSampleRate) } {}

	constexpr Wave::Wave(const Duration& duration, const Arg::sampleRate_<uint32> sampleRate)
		: Wave{ sampleRate }
	{
		m_container.resize(detail::WaveFrameCount(duration, m_sampleRate));
	}

	template <std::input_iterator Iterator>
	constexpr Wave::Wave(Iterator first, Iterator last, const Arg::sampleRate_<uint32> sampleRate)
		: m_container(first, last)
		, m_sampleRate{ Clamp(*sampleRate, MinSampleRate, MaxSampleRate) } {}

	constexpr Wave::Wave(const size_type count, Arg::generator_<FunctionRef<double(double)>> generator, const Arg::sampleRate_<uint32> sampleRate)
		: Wave{ Generate(count, *generator, sampleRate) } {}

	constexpr Wave::Wave(const Duration& duration, Arg::generator_<FunctionRef<double(double)>> generator, const Arg::sampleRate_<uint32> sampleRate)
		: Wave{ Generate(duration, *generator, sampleRate) } {}

	constexpr Wave::Wave(const size_type count, Arg::generator_<FunctionRef<value_type(double)>> generator, const Arg::sampleRate_<uint32> sampleRate)
		: Wave{ Generate(count, *generator, sampleRate) } {}

	constexpr Wave::Wave(const Duration& duration, Arg::generator_<FunctionRef<value_type(double)>> generator, const Arg::sampleRate_<uint32> sampleRate)
		: Wave{ Generate(duration, *generator, sampleRate) } {}

	constexpr Wave::Wave(const Arg::reserve_<size_type> size, const Arg::sampleRate_<uint32> sampleRate)
		: m_container(size)
		, m_sampleRate{ Clamp(*sampleRate, MinSampleRate, MaxSampleRate) } {}

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave& Wave::operator =(Wave&& other) noexcept
	{
		if (&other != this)
		{
			m_container		= std::move(other.m_container);
			m_sampleRate	= other.m_sampleRate;
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	at
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::reference Wave::at(const size_type index) &
	{
		return m_container.at(index);
	}

	constexpr Wave::const_reference Wave::at(const size_type index) const&
	{
		return m_container.at(index);
	}

	constexpr Wave::value_type Wave::at(const size_type index) &&
	{
		return m_container.at(index);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator []
	//
	////////////////////////////////////////////////////////////////

	constexpr const Wave::value_type& Wave::operator [](const size_type index) const& noexcept
	{
		return m_container[index];
	}

	constexpr Wave::value_type& Wave::operator [](const size_type index) & noexcept
	{
		return m_container[index];
	}

	constexpr Wave::value_type Wave::operator [](const size_type index) && noexcept
	{
		return m_container[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	front
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::reference Wave::front() & noexcept
	{
		return m_container.front();
	}

	constexpr Wave::const_reference Wave::front() const& noexcept
	{
		return m_container.front();
	}

	constexpr Wave::value_type Wave::front() && noexcept
	{
		return m_container.front();
	}

	////////////////////////////////////////////////////////////////
	//
	//	back
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::reference Wave::back() & noexcept
	{
		return m_container.back();
	}

	constexpr Wave::const_reference Wave::back() const& noexcept
	{
		return m_container.back();
	}

	constexpr Wave::value_type Wave::back() && noexcept
	{
		return m_container.back();
	}

	////////////////////////////////////////////////////////////////
	//
	//	data
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::value_type* Wave::data() & noexcept
	{
		return m_container.data();
	}

	constexpr const Wave::value_type* Wave::data() const& noexcept
	{
		return m_container.data();
	}

	////////////////////////////////////////////////////////////////
	//
	//	begin, end
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::iterator Wave::begin() & noexcept
	{
		return m_container.begin();
	}

	constexpr Wave::iterator Wave::end() & noexcept
	{
		return m_container.end();
	}

	constexpr Wave::const_iterator Wave::begin() const& noexcept
	{
		return m_container.begin();
	}

	constexpr Wave::const_iterator Wave::end() const& noexcept
	{
		return m_container.end();
	}

	////////////////////////////////////////////////////////////////
	//
	//	cbegin, cend
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::const_iterator Wave::cbegin() const& noexcept
	{
		return m_container.cbegin();
	}

	constexpr Wave::const_iterator Wave::cend() const& noexcept
	{
		return m_container.cend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	rbegin, rend
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::reverse_iterator Wave::rbegin() & noexcept
	{
		return m_container.rbegin();
	}

	constexpr Wave::reverse_iterator Wave::rend() & noexcept
	{
		return m_container.rend();
	}

	constexpr Wave::const_reverse_iterator Wave::rbegin() const& noexcept
	{
		return m_container.rbegin();
	}

	constexpr Wave::const_reverse_iterator Wave::rend() const& noexcept
	{
		return m_container.rend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	crbegin, crend
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::const_reverse_iterator Wave::crbegin() const& noexcept
	{
		return m_container.crbegin();
	}

	constexpr Wave::const_reverse_iterator Wave::crend() const& noexcept
	{
		return m_container.crend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	empty, isEmpty
	//
	////////////////////////////////////////////////////////////////

	constexpr bool Wave::empty() const noexcept
	{
		return m_container.empty();
	}

	constexpr bool Wave::isEmpty() const noexcept
	{
		return m_container.empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	indexInBounds
	//
	////////////////////////////////////////////////////////////////

	constexpr bool Wave::indexInBounds(const size_type index) const noexcept
	{
		return m_container.indexInBounds(index);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::operator bool() const noexcept
	{
		return (not m_container.empty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	samples
	//
	////////////////////////////////////////////////////////////////

	constexpr size_t Wave::samples() const noexcept
	{
		return m_container.size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	ssamples
	//
	////////////////////////////////////////////////////////////////

	constexpr isize Wave::ssamples() const noexcept
	{
		return m_container.ssize();
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	constexpr size_t Wave::size() const noexcept
	{
		return m_container.size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	ssize
	//
	////////////////////////////////////////////////////////////////

	constexpr isize Wave::ssize() const noexcept
	{
		return m_container.ssize();
	}

	////////////////////////////////////////////////////////////////
	//
	//	size_bytes
	//
	////////////////////////////////////////////////////////////////

	constexpr size_t Wave::size_bytes() const noexcept
	{
		return m_container.size_bytes();
	}

	////////////////////////////////////////////////////////////////
	//
	//	duration
	//
	////////////////////////////////////////////////////////////////

	constexpr Duration Wave::duration() const noexcept
	{
		return SecondsF{ static_cast<double>(m_container.size()) / m_sampleRate };
	}

	////////////////////////////////////////////////////////////////
	//
	//	sampleRate
	//
	////////////////////////////////////////////////////////////////

	constexpr uint32 Wave::sampleRate() const noexcept
	{
		return m_sampleRate;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setSampleRate
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::setSampleRate(const uint32 sampleRate) noexcept
	{
		m_sampleRate = Clamp(sampleRate, MinSampleRate, MaxSampleRate);
	}

	////////////////////////////////////////////////////////////////
	//
	//	reserve
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::reserve(const size_type n)
	{
		m_container.reserve(n);
	}

	////////////////////////////////////////////////////////////////
	//
	//	capacity
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::size_type Wave::capacity() const noexcept
	{
		return m_container.capacity();
	}

	////////////////////////////////////////////////////////////////
	//
	//	shrink_to_fit
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::shrink_to_fit()
	{
		m_container.shrink_to_fit();
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::clear() noexcept
	{
		m_container.clear();
	}

	////////////////////////////////////////////////////////////////
	//
	//	release
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::release()
	{
		m_container.release();
	}

	////////////////////////////////////////////////////////////////
	//
	//	push_back
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::push_back(const value_type sample)
	{
		m_container.push_back(sample);
	}

	////////////////////////////////////////////////////////////////
	//
	//	emplace_back
	//
	////////////////////////////////////////////////////////////////

	template <class... Args>
	constexpr Wave::reference Wave::emplace_back(Args&&... args) &
	{
		return m_container.emplace_back(std::forward<Args>(args)...);
	}

	////////////////////////////////////////////////////////////////
	//
	//	pop_back
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::pop_back()
	{
		m_container.pop_back();
	}

	////////////////////////////////////////////////////////////////
	//
	//	resize
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::resize(const size_type count)
	{
		m_container.resize(count, value_type::Zero());
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	constexpr void Wave::swap(Wave& other) noexcept
	{
		m_container.swap(other.m_container);
		std::ranges::swap(m_sampleRate, other.m_sampleRate);
	}

	////////////////////////////////////////////////////////////////
	//
	//	append
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave& Wave::append(const Wave& other) &
	{
		if (m_sampleRate != other.m_sampleRate)
		{
			throw Error{ U"Wave::append(): sample rates must match" };
		}

		m_container.append(other.m_container);
		return *this;
	}

	constexpr Wave& Wave::append(Wave&& other) &
	{
		if (this == &other)
		{
			return *this;
		}

		if (empty() && (capacity() < other.size()) && (m_sampleRate == other.m_sampleRate))
		{
			return (*this = std::move(other));
		}

		return append(other);
	}

	constexpr Wave Wave::append(const Wave& other) &&
	{
		append(other);
		return std::move(*this);
	}

	constexpr Wave Wave::append(Wave&& other) &&
	{
		append(std::move(other));
		return std::move(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	subspan
	//
	////////////////////////////////////////////////////////////////

	constexpr std::span<Wave::value_type> Wave::subspan(const size_type pos, const size_type count) & noexcept
	{
		return m_container.subspan(pos, count);
	}

	constexpr std::span<const Wave::value_type> Wave::subspan(const size_type pos, const size_type count) const& noexcept
	{
		return m_container.subspan(pos, count);
	}

	////////////////////////////////////////////////////////////////
	//
	//	fillZero
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave& Wave::fillZero() & noexcept
	{
		return fill(value_type::Zero());
	}

	constexpr Wave Wave::fillZero() && noexcept
	{
		return std::move(fillZero());
	}

	////////////////////////////////////////////////////////////////
	//
	//	drop
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave Wave::drop(size_type n) const&
	{
		return Wave{ m_container.drop(n), Arg::sampleRate = m_sampleRate };
	}

	constexpr Wave Wave::drop(size_type n) &&
	{
		return Wave{ std::move(m_container).drop(n), Arg::sampleRate = m_sampleRate };
	}

	////////////////////////////////////////////////////////////////
	//
	//	fill
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave& Wave::fill(const value_type sample) & noexcept
	{
		m_container.fill(sample);
		return *this;
	}

	constexpr Wave Wave::fill(const value_type sample) && noexcept
	{
		return std::move(fill(sample));
	}

	////////////////////////////////////////////////////////////////
	//
	//	get_if
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave::value_type* Wave::get_if(size_type index) & noexcept
	{
		return m_container.get_if(index);
	}

	constexpr const Wave::value_type* Wave::get_if(size_type index) const& noexcept
	{
		return m_container.get_if(index);
	}

	////////////////////////////////////////////////////////////////
	//
	//	head_span
	//
	////////////////////////////////////////////////////////////////

	constexpr std::span<Wave::value_type> Wave::head_span(const size_type n) & noexcept
	{
		return m_container.head_span(n);
	}

	constexpr std::span<const Wave::value_type> Wave::head_span(const size_type n) const& noexcept
	{
		return m_container.head_span(n);
	}

	////////////////////////////////////////////////////////////////
	//
	//	reverse, reversed
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave& Wave::reverse() & noexcept
	{
		m_container.reverse();
		return *this;
	}

	constexpr Wave Wave::reverse() && noexcept
	{
		return std::move(reverse());
	}

	constexpr Wave Wave::reversed() const&
	{
		return Wave{ m_container.reversed(), Arg::sampleRate = m_sampleRate };
	}

	constexpr Wave Wave::reversed() && noexcept
	{
		return std::move(*this).reverse();
	}

	////////////////////////////////////////////////////////////////
	//
	//	slice
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave Wave::slice(size_type index) const&
	{
		return Wave{ m_container.slice(index), Arg::sampleRate = m_sampleRate };
	}

	constexpr Wave Wave::slice(size_type index) &&
	{
		return Wave{ std::move(m_container).slice(index), Arg::sampleRate = m_sampleRate };
	}

	constexpr Wave Wave::slice(size_type index, size_type length) const&
	{
		return Wave{ m_container.slice(index, length), Arg::sampleRate = m_sampleRate };
	}

	constexpr Wave Wave::slice(size_type index, size_type length) &&
	{
		return Wave{ std::move(m_container).slice(index, length), Arg::sampleRate = m_sampleRate };
	}

	////////////////////////////////////////////////////////////////
	//
	//	tail_span
	//
	////////////////////////////////////////////////////////////////

	constexpr std::span<Wave::value_type> Wave::tail_span(const size_type n) & noexcept
	{
		return m_container.tail_span(n);
	}

	constexpr std::span<const Wave::value_type> Wave::tail_span(const size_type n) const& noexcept
	{
		return m_container.tail_span(n);
	}

	////////////////////////////////////////////////////////////////
	//
	//	take
	//
	////////////////////////////////////////////////////////////////

	constexpr Wave Wave::take(size_type n) const&
	{
		return Wave{ m_container.take(n), Arg::sampleRate = m_sampleRate };
	}

	constexpr Wave Wave::take(size_type n) &&
	{
		return Wave{ std::move(m_container).take(n), Arg::sampleRate = m_sampleRate };
	}

	constexpr Wave::size_type Wave::sampleIndex(const Duration time) const noexcept
	{
		return detail::WaveSampleIndex(time, m_sampleRate, size());
	}

	constexpr Duration Wave::timeAt(const size_type index) const noexcept
	{
		return Duration{ static_cast<double>(Min(index, size())) / m_sampleRate };
	}

	inline WaveView Wave::subview(const size_type pos, const size_type count) const& noexcept
	{
		return WaveView{ *this }.subview(pos, count);
	}

	inline WaveView Wave::subviewByTime(const Duration start, const Duration length) const& noexcept
	{
		return WaveView{ *this }.subviewByTime(start, length);
	}

	inline Wave Wave::sliceByTime(const Duration start, const Duration length) const&
	{
		return subviewByTime(start, length).cloned();
	}

	inline Wave Wave::sliceByTime(const Duration start, const Duration length) &&
	{
		const size_t first = sampleIndex(start);
		const size_t count = subviewByTime(start, length).size();
		return std::move(*this).slice(first, count);
	}

	constexpr Wave Wave::take(const Duration time) const&
	{
		return take(sampleIndex(time));
	}

	constexpr Wave Wave::take(const Duration time) &&
	{
		return std::move(*this).take(sampleIndex(time));
	}

	constexpr Wave Wave::drop(const Duration time) const&
	{
		return drop(sampleIndex(time));
	}

	constexpr Wave Wave::drop(const Duration time) &&
	{
		return std::move(*this).drop(sampleIndex(time));
	}

	inline Wave& Wave::assign(const WaveView src) &
	{
		src.copyTo(*this);
		return *this;
	}

	inline Wave Wave::assign(const WaveView src) &&
	{
		return std::move(assign(src));
	}

	inline Wave Wave::append(const WaveView src) &&
	{
		return std::move(append(src));
	}

	constexpr const Wave::container_type& Wave::asArray() const& noexcept
	{
		return m_container;
	}

	constexpr Wave::container_type Wave::asArray() && noexcept
	{
		return std::move(m_container);
	}

	inline Wave Wave::applyGain(const float gain) && noexcept
	{
		return std::move(applyGain(gain));
	}

	inline Wave Wave::swapChannels() && noexcept
	{
		return std::move(swapChannels());
	}

	inline Wave Wave::fadeIn(const size_type count) && noexcept
	{
		return std::move(fadeIn(count));
	}

	inline Wave& Wave::fadeIn(const Duration length) & noexcept
	{
		return fadeIn(sampleIndex(length));
	}

	inline Wave Wave::fadeIn(const Duration length) && noexcept
	{
		return std::move(fadeIn(length));
	}

	inline Wave Wave::fadeOut(const size_type count) && noexcept
	{
		return std::move(fadeOut(count));
	}

	inline Wave& Wave::fadeOut(const Duration length) & noexcept
	{
		return fadeOut(sampleIndex(length));
	}

	inline Wave Wave::fadeOut(const Duration length) && noexcept
	{
		return std::move(fadeOut(length));
	}

	inline Wave Wave::removeSilenceFromStart(const double threshold) && noexcept
	{
		return std::move(removeSilenceFromStart(threshold));
	}

	inline Wave Wave::removeSilenceFromEnd(const double threshold) && noexcept
	{
		return std::move(removeSilenceFromEnd(threshold));
	}

	////////////////////////////////////////////////////////////////
	//
	//	Generate
	//
	////////////////////////////////////////////////////////////////

	template <detail::WaveGenerator F>
	constexpr Wave Wave::Generate(const size_type count, F&& generator, const Arg::sampleRate_<uint32> sampleRate)
	{
		Wave result{ Arg::reserve = count, sampleRate };
		const double rate = result.sampleRate();
		for (size_type i = 0; i < count; ++i)
		{
			if constexpr (std::is_invocable_r_v<value_type, F&, double>)
			{
				result.push_back(generator(static_cast<double>(i) / rate));
			}
			else
			{
				result.emplace_back(static_cast<float>(generator(static_cast<double>(i) / rate)));
			}
		}

		return result;
	}

	template <detail::WaveGenerator F>
	constexpr Wave Wave::Generate(const Duration& duration, F&& generator, const Arg::sampleRate_<uint32> sampleRate)
	{
		const size_type count = detail::WaveFrameCount(duration, Clamp(*sampleRate, MinSampleRate, MaxSampleRate));
		return Generate(count, std::forward<F>(generator), sampleRate);
	}
}
