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

# include <Siv3D/ParticleSystem2D.hpp>
# include <Siv3D/RandomDuration.hpp>
# include <Siv3D/RandomVec2.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/FloatQuad.hpp>
# include <Siv3D/SpriteSheet.hpp>
# include <Siv3D/Utility.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace
	{
		void ValidateEmitter(const ParticleEmitter2D& e)
		{
			const auto reversed = [](const auto& range) { return (range.max < range.min); };

			if (reversed(e.speed) || reversed(e.direction) || reversed(e.lifeTime)
				|| reversed(e.size) || reversed(e.rotation) || reversed(e.angularVelocity) || reversed(e.tag))
			{
				throw Error{ "ParticleEmitter2D: A range minimum exceeds its maximum." };
			}

			if ((e.speed.min < 0.0) || (e.size.min < 0.0) || (e.lifeTime.min.count() <= 0.0))
			{
				throw Error{ "ParticleEmitter2D: Speed and size must be non-negative and lifeTime must be positive." };
			}
		}

		template <class T>
		[[nodiscard]]
		T Sample(const ParticleRange<T>& range, DefaultRNG& rng)
		{
			return ((range.min == range.max) ? range.min : Random(range.min, range.max, rng));
		}

		[[nodiscard]]
		Particle2D MakeParticle(const Vec2 pos, const ParticleEmitter2D& e, DefaultRNG& rng)
		{
			const Vec2 offset = std::visit([&rng](const auto& source) -> Vec2
			{
				if constexpr (std::same_as<std::decay_t<decltype(source)>, Vec2>)
				{
					return source;
				}
				else
				{
					return RandomVec2(source, rng);
				}
			}, e.source);

			const double speed = Sample(e.speed, rng);
			const double angle = Sample(e.direction, rng);

			return Particle2D{
				.pos = (pos + offset),
				.velocity = Vec2{ 0, -speed }.rotated(angle),
				.acceleration = e.acceleration,
				.lifeTime = Sample(e.lifeTime, rng),
				.size = Sample(e.size, rng),
				.color = e.color,
				.rotation = Sample(e.rotation, rng),
				.angularVelocity = Sample(e.angularVelocity, rng),
				.tag = Sample(e.tag, rng)
			};
		}

		// Fixed steps such as 120 * (1 / 120) can fall just short of the lifetime.
		template <class Velocity>
		[[nodiscard]]
		bool AdvanceParticle(Particle2D& p, const double dt, const Velocity& velocity)
		{
			const Duration age = (p.age + Duration{ dt });
			const double life = p.lifeTime.count();
			if ((life - Min(0.5e-9, (life * 1e-6))) <= age.count())
			{
				return false;
			}

			if constexpr (not std::same_as<Velocity, std::nullptr_t>)
			{
				if (0.0 < dt)
				{
					p.velocity = velocity(p, dt);
				}
			}

			p.age = age;
			const Vec2 dv = (p.acceleration * dt);
			p.pos += ((p.velocity + (dv * 0.5)) * dt);
			p.velocity += dv;
			p.rotation += (p.angularVelocity * dt);
			return true;
		}

		template <class Velocity>
		void AdvanceParticles(Array<Particle2D>& particles, const double deltaSec, const Velocity& velocity)
		{
			if (deltaSec < 0.0)
			{
				throw Error{ std::same_as<Velocity, std::nullptr_t>
					? "ParticleSystem2D::update(): Elapsed time must be non-negative."
					: "ParticleSystem2D::updateWithVelocity(): Elapsed time must be non-negative." };
			}

			if (deltaSec == 0.0)
			{
				return;
			}

			// Compact in place without changing the order of translucent particles.
			auto out = particles.begin();
			auto it = out;

			// If velocity throws, keep the current particle and the unprocessed tail.
			const ScopeExit compact{ [&]() noexcept { particles.erase(out, it); } };
			for (; it != particles.end(); ++it)
			{
				if (AdvanceParticle(*it, deltaSec, velocity))
				{
					if (out != it)
					{
						*out = *it;
					}
					++out;
				}
			}
		}

		[[nodiscard]]
		FloatQuad ParticleQuad(const Particle2D& p, const double w, const double h, const bool align)
		{
			const bool follow = (align && (not p.velocity.isZero()));
			if ((not follow) && (p.rotation == 0.0))
			{
				return FloatQuad::FromRect((p.pos.x - w * 0.5), (p.pos.y - h * 0.5), w, h);
			}

			// The top edge faces forward. Derive the axes directly from the velocity.
			Vec2 right = (follow ? p.velocity.normalized().rotated90() : Vec2{ 1, 0 });
			if (p.rotation != 0.0)
			{
				right.rotate(p.rotation);
			}

			const Vec2 x = (right * (w * 0.5));
			const Vec2 y = (right.rotated90() * (h * 0.5));
			return FloatQuad{ (p.pos - x - y), (p.pos + x - y), (p.pos + x + y), (p.pos - x + y) };
		}

		void DrawParticles(const std::span<const Particle2D> particles, const ParticleStyle2D& style,
			const double heightRatio, const auto& submit)
		{
			for (const auto& p : particles)
			{
				const double t = p.progress();
				const double size = (p.size * style.scale(t));
				const double w = (size * style.scaleX(t));
				const double h = (size * style.scaleY(t) * heightRatio);
				if ((size <= 0.0) || (w <= 0.0) || (h <= 0.0))
				{
					continue;
				}

				ColorF color = (p.color * style.tint(t));
				color.a = std::clamp((color.a * style.alpha(t)), 0.0, 1.0);
				submit(p, t, ParticleQuad(p, w, h, style.alignToVelocity), color.toFloat4());
			}
		}

		void DrawSprites(const std::span<const Particle2D> particles, const ParticleStyle2D& style,
			const SpriteSheet& sheet, const auto& selectFrame)
		{
			const Size cell = sheet.cellSize();
			const double ratio = (static_cast<double>(cell.y) / cell.x);
			const Texture& texture = sheet.texture();
			auto* renderer = SIV3D_ENGINE(Renderer2D);
			DrawParticles(particles, style, ratio, [&](const Particle2D& p, const double t, const FloatQuad& quad, const Float4& color)
			{
				const int32 index = selectFrame(p, t);
				if ((0 <= index) && (index < sheet.frameCount()))
				{
					renderer->addTexturedQuad(texture, quad, sheet.uvRect(index), color);
				}
			});
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	ParticleSystem2D::ParticleSystem2D(const size_t maxParticles)
		: m_maxParticles{ maxParticles }
		, m_seed{ RandomUint64() }
		, m_rng{ m_seed } {}

	////////////////////////////////////////////////////////////////
	//
	//	emit / add
	//
	////////////////////////////////////////////////////////////////

	size_t ParticleSystem2D::emit(const size_t count, const Vec2 pos, const ParticleEmitter2D& emitter)
	{
		ValidateEmitter(emitter);

		const size_t n = Min(count, (m_maxParticles - size()));
		const size_t required = (size() + n);
		if (m_particles.capacity() < required)
		{
			reserve(Max(required, (m_particles.capacity() * 2)));
		}

		for (size_t i = 0; i < n; ++i)
		{
			m_particles.push_back(MakeParticle(pos, emitter, m_rng));
		}

		return n;
	}

	bool ParticleSystem2D::add(const Particle2D& particle)
	{
		if ((particle.size < 0.0) || (particle.lifeTime.count() < 0.0) || (particle.age.count() < 0.0))
		{
			throw Error{ "ParticleSystem2D::add(): Size, lifeTime and age must be non-negative." };
		}

		if ((size() == m_maxParticles) || (particle.lifeTime <= particle.age))
		{
			return false;
		}

		m_particles.push_back(particle);
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setEmitter
	//
	////////////////////////////////////////////////////////////////

	ParticleSystem2D& ParticleSystem2D::setEmitter(const Hertz rate, const ParticleEmitter2D& emitter)
	{
		if (rate.count() < 0.0)
		{
			throw Error{ "ParticleSystem2D::setEmitter(): The emission rate must be non-negative." };
		}

		ValidateEmitter(emitter);
		if (rate.count() == 0.0)
		{
			return stopEmission();
		}

		m_emitter = emitter;
		m_rate = rate.count();
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	ParticleSystem2D& ParticleSystem2D::update(const double deltaSec)
	{
		return updateImpl(none, deltaSec, nullptr);
	}

	ParticleSystem2D& ParticleSystem2D::update(const Vec2 pos, const double deltaSec)
	{
		return updateImpl(pos, deltaSec, nullptr);
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateWithVelocity
	//
	////////////////////////////////////////////////////////////////

	ParticleSystem2D& ParticleSystem2D::updateWithVelocity(const VelocityFunction velocity, const double deltaSec)
	{
		return updateImpl(none, deltaSec, velocity);
	}

	ParticleSystem2D& ParticleSystem2D::updateWithVelocity(const Vec2 pos, const VelocityFunction velocity, const double deltaSec)
	{
		return updateImpl(pos, deltaSec, velocity);
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateImpl
	//
	////////////////////////////////////////////////////////////////

	template <class Velocity>
	ParticleSystem2D& ParticleSystem2D::updateImpl(const Optional<Vec2> pos, const double deltaSec, const Velocity velocity)
	{
		AdvanceParticles(m_particles, deltaSec, velocity);
		if ((m_rate == 0.0) || (deltaSec == 0.0))
		{
			// Updating bursts alone must not anchor a future moving emitter at the origin.
			if (pos)
			{
				m_emitterPos = *pos;
			}
			return *this;
		}

		const Vec2 to = pos.value_or(m_emitterPos.value_or(Vec2{ 0, 0 }));
		const Vec2 from = m_emitterPos.value_or(to);
		m_emitterPos = to;

		// Keep a fraction of a cycle, so a rate change preserves progress.
		const double cycles = (m_phase + (deltaSec * m_rate));
		const double nearest = std::round(cycles);
		const double total = (((1.0 <= nearest) && (std::abs(cycles - nearest) < 1e-12)) ? nearest : cycles);
		const double due = std::floor(total);
		m_phase = (total - due);

		// Count backwards from the frame end to bound work even after a long pause.
		const size_t count = ((due < static_cast<double>(m_maxParticles)) ? static_cast<size_t>(due) : m_maxParticles);
		for (size_t i = count; i && (size() < m_maxParticles); --i)
		{
			const double age = ((static_cast<double>(i - 1) + m_phase) / m_rate);
			const Vec2 origin = to.lerp(from, (age / deltaSec));
			Particle2D p = MakeParticle(origin, m_emitter, m_rng);
			if (AdvanceParticle(p, age, velocity))
			{
				m_particles.push_back(p);
			}
		}

		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	const ParticleSystem2D& ParticleSystem2D::draw(const ParticleStyle2D& style) const
	{
		if (not isEmpty())
		{
			auto* renderer = SIV3D_ENGINE(Renderer2D);
			DrawParticles(particles(), style, 1.0, [renderer](const Particle2D&, double, const FloatQuad& quad, const Float4& color)
			{
				renderer->addQuad(quad, color);
			});
		}

		return *this;
	}

	const ParticleSystem2D& ParticleSystem2D::draw(const Texture& texture, const ParticleStyle2D& style) const
	{
		if (isEmpty() || texture.isEmpty())
		{
			return *this;
		}

		return draw(TextureRegion{ texture }, style);
	}

	const ParticleSystem2D& ParticleSystem2D::draw(const TextureRegion& region, const ParticleStyle2D& style) const
	{
		if (isEmpty() || region.texture.isEmpty() || (region.size.x == 0) || (region.size.y == 0))
		{
			return *this;
		}

		FloatRect uv = region.uvRect;
		if (region.size.x < 0) { std::swap(uv.left, uv.right); }
		if (region.size.y < 0) { std::swap(uv.top, uv.bottom); }
		const double ratio = std::abs(static_cast<double>(region.size.y) / region.size.x);

		auto* renderer = SIV3D_ENGINE(Renderer2D);
		DrawParticles(particles(), style, ratio, [&](const Particle2D&, double, const FloatQuad& quad, const Float4& color)
		{
			renderer->addTexturedQuad(region.texture, quad, uv, color);
		});
		return *this;
	}

	const ParticleSystem2D& ParticleSystem2D::draw(const SpriteSheet& sheet, const ParticleFrame2D& frame, const ParticleStyle2D& style) const
	{
		if (isEmpty() || sheet.isEmpty() || sheet.texture().isEmpty())
		{
			return *this;
		}

		const int32 count = sheet.frameCount();
		if (frame.m_mode == ParticleFrame2D::Mode::ByTag)
		{
			DrawSprites(particles(), style, sheet, [count](const Particle2D& p, double)
			{
				return static_cast<int32>(p.tag % static_cast<uint32>(count));
			});
			return *this;
		}

		if ((frame.m_variants <= 0) || ((count % frame.m_variants) != 0))
		{
			return *this;
		}

		const uint32 variants = static_cast<uint32>(frame.m_variants);
		const int32 length = (count / frame.m_variants);
		const auto firstFrame = [=](const uint32 tag)
		{
			return ((variants == 1) ? 0 : (static_cast<int32>(tag % variants) * length));
		};
		if (frame.m_mode == ParticleFrame2D::Mode::OverLife)
		{
			DrawSprites(particles(), style, sheet, [=](const Particle2D& p, const double t)
			{
				return (firstFrame(p.tag) + detail::SpriteIndexAtProgress(length, t));
			});
		}
		else
		{
			DrawSprites(particles(), style, sheet, [=](const Particle2D& p, double)
			{
				const int32 first = firstFrame(p.tag);
				const int32 index = detail::LoopedSpriteIndex(length, p.age, frame.m_frameRate);
				if (not frame.m_phaseByTag)
				{
					return (first + index);
				}

				const uint32 n = static_cast<uint32>(length);
				// Reduce the tag before adding the offset, even for the largest uint32 tag.
				const uint32 shifted = (((p.tag / variants) % n) + static_cast<uint32>(index));
				return (first + static_cast<int32>((shifted < n) ? shifted : (shifted - n)));
			});
		}
		return *this;
	}

	const ParticleSystem2D& ParticleSystem2D::draw(const SpriteSheet& sheet, const FunctionRef<int32(const Particle2D&)> selectFrame,
		const ParticleStyle2D& style) const
	{
		if (not (isEmpty() || sheet.isEmpty() || sheet.texture().isEmpty()))
		{
			DrawSprites(particles(), style, sheet, [&](const Particle2D& p, double) { return selectFrame(p); });
		}
		return *this;
	}
}
