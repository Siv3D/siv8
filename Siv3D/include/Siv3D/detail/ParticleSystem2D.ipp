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
# include <algorithm>

namespace s3d
{
	template <class T>
	constexpr ParticleRange<T>::ParticleRange(const T value) noexcept
		: min{ value }, max{ value } {}

	template <class T>
	constexpr ParticleRange<T>::ParticleRange(const T _min, const T _max) noexcept
		: min{ _min }, max{ _max } {}

	template <class T>
	template <class Rep, class Period>
	constexpr ParticleRange<T>::ParticleRange(const std::chrono::duration<Rep, Period> value) noexcept requires std::same_as<T, Duration>
		: ParticleRange{ Duration{ value } } {}

	template <class T>
	constexpr ParticleRange<T>::ParticleRange(const double seconds) noexcept requires std::same_as<T, Duration>
		: ParticleRange{ Duration{ seconds } } {}

	template <class T>
	constexpr ParticleRange<T>::ParticleRange(const double minSec, const double maxSec) noexcept requires std::same_as<T, Duration>
		: ParticleRange{ Duration{ minSec }, Duration{ maxSec } } {}

	constexpr double Particle2D::progress() const noexcept
	{
		return ((lifeTime <= age) ? 1.0 : std::max(0.0, (age / lifeTime)));
	}

	constexpr ParticleFrame2D::ParticleFrame2D(const Mode mode, const int32 variants, const Hertz frameRate, const bool phaseByTag) noexcept
		: m_mode{ mode }
		, m_phaseByTag{ phaseByTag }
		, m_variants{ variants }
		, m_frameRate{ frameRate } {}

	constexpr ParticleFrame2D ParticleFrame2D::ByTag() noexcept
	{
		return { Mode::ByTag, 1, 0_Hz, false };
	}

	constexpr ParticleFrame2D ParticleFrame2D::OverLife(const int32 variants) noexcept
	{
		return { Mode::OverLife, variants, 0_Hz, false };
	}

	constexpr ParticleFrame2D ParticleFrame2D::Loop(const Hertz frameRate, const ParticleLoopOptions2D options) noexcept
	{
		return { Mode::Loop, options.variants, frameRate, options.phaseByTag };
	}

	inline ParticleSystem2D& ParticleSystem2D::setEmitterPos(const Vec2 pos) noexcept
	{
		m_emitterPos = pos;
		return *this;
	}

	inline ParticleSystem2D& ParticleSystem2D::stopEmission() noexcept
	{
		m_rate = m_phase = 0.0;
		return *this;
	}

	inline ParticleSystem2D& ParticleSystem2D::update(const Duration& deltaTime)
	{
		return update(deltaTime.count());
	}

	inline ParticleSystem2D& ParticleSystem2D::update(const Vec2 pos, const Duration& deltaTime)
	{
		return update(pos, deltaTime.count());
	}

	inline ParticleSystem2D& ParticleSystem2D::updateWithVelocity(const VelocityFunction velocity, const Duration& deltaTime)
	{
		return updateWithVelocity(velocity, deltaTime.count());
	}

	inline ParticleSystem2D& ParticleSystem2D::updateWithVelocity(const Vec2 pos, const VelocityFunction velocity, const Duration& deltaTime)
	{
		return updateWithVelocity(pos, velocity, deltaTime.count());
	}

	inline const ParticleSystem2D& ParticleSystem2D::draw(const SpriteSheet& sheet, const ParticleStyle2D& style) const
	{
		return draw(sheet, ParticleFrame2D::ByTag(), style);
	}

	inline std::span<const Particle2D> ParticleSystem2D::particles() const& noexcept
	{
		return{ m_particles.data(), m_particles.size() };
	}

	inline size_t ParticleSystem2D::size() const noexcept
	{
		return m_particles.size();
	}

	inline bool ParticleSystem2D::isEmpty() const noexcept
	{
		return m_particles.isEmpty();
	}

	inline size_t ParticleSystem2D::maxParticles() const noexcept
	{
		return m_maxParticles;
	}

	inline ParticleSystem2D& ParticleSystem2D::reserve(const size_t count)
	{
		m_particles.reserve(std::min(count, m_maxParticles));
		return *this;
	}

	inline ParticleSystem2D& ParticleSystem2D::clear() noexcept
	{
		m_particles.clear();
		return *this;
	}

	inline ParticleSystem2D& ParticleSystem2D::restart() noexcept
	{
		m_phase = 0.0;
		m_emitterPos.reset();
		m_rng.seed(m_seed);
		return clear();
	}

	inline ParticleSystem2D& ParticleSystem2D::restart(const uint64 seed) noexcept
	{
		m_seed = seed;
		return restart();
	}
}
