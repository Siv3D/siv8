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

# include "TrailMeshBuilder.hpp"
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Stroke/StrokeMeshBuilder.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include <cmath>

namespace s3d
{
	Trail::Trail(Trail&& other) noexcept
		: Trail{}
	{
		*this = std::move(other);
	}

	Trail& Trail::operator =(Trail&& other) noexcept
	{
		if (this != &other)
		{
			m_buffer = std::move(other.m_buffer);
			m_first = other.m_first;
			m_size = other.m_size;
			m_time = other.m_time;
			m_rounding = other.m_rounding;
			m_lifeTime = other.m_lifeTime;
			m_tailTime = other.m_tailTime;
			m_newSegment = other.m_newSegment;
			other.clear();
		}

		return *this;
	}

	Trail& Trail::setLifeTime(const double lifeTimeSec) noexcept
	{
		m_lifeTime = lifeTimeSec;
		return update(0.0);
	}

	Trail& Trail::reserve(const size_t count)
	{
		if ((count == 0) || (count < m_buffer.size()))
		{
			return *this;
		}

		// Keep one spare slot before the first live point for the clipped tail.
		Array<Entry> buffer(Arg::reserve = (count + 1));
		for (size_t i = 0; i < m_size; ++i)
		{
			buffer.push_back(m_buffer[slot(i)]);
		}
		buffer.resize(count);
		buffer.emplace_back();
		if (m_tailTime)
		{
			buffer.back() = m_buffer[slot(m_buffer.size() - 1)];
		}
		m_buffer.swap(buffer);
		m_first = 0;
		return *this;
	}

	Trail& Trail::add(const Vec2 pos, const ColorF& color, const double width)
	{
		if (m_lifeTime == 0.0)
		{
			return *this;
		}

		Entry entry{ { pos, color, width }, m_time, m_time, 0.0, { 0, 0 } };

		if (not m_newSegment)
		{
			Entry& last = m_buffer[slot(m_size - 1)];
			if (last.point.pos == pos)
			{
				last.point = entry.point;
				last.time = m_time;
				return *this;
			}

			const Vec2 delta = (pos - last.point.pos);
			const double length = delta.length();
			entry.direction = (delta / length);
			entry.distance = (last.distance + length);
		}

		if (m_buffer.size() <= (m_size + 1))
		{
			reserve(m_size ? (m_size * 2) : 16);
		}

		m_buffer[slot(m_size)] = entry;
		++m_size;
		m_newSegment = false;
		return *this;
	}

	Trail& Trail::update(const double deltaSec) noexcept
	{
		if ((m_size == 0) || (m_lifeTime <= deltaSec))
		{
			return clear();
		}

		// Keep the lifetime boundary consistent across partitions of a fixed step.
		const double delta = (deltaSec - m_rounding);
		const double before = m_time;
		m_time += delta;
		m_rounding = ((m_time - before) - delta);
		const double cutoff = ((m_time - m_lifeTime) + Min(0.5e-9, m_lifeTime * 1e-6));
		while (m_buffer[m_first].time <= cutoff)
		{
			if (--m_size == 0)
			{
				return clear();
			}

			m_tailTime = m_buffer[m_first].time;
			m_first = slot(1);
		}

		if (m_tailTime)
		{
			// A pause at a point refreshes its expiry, not the incoming movement.
			const Entry& first = m_buffer[m_first];
			if ((first.distance == 0.0) || (first.arrival <= cutoff))
			{
				m_tailTime.reset();
			}
			else
			{
				// Extending the lifetime must not rewind an already clipped edge.
				*m_tailTime = Max(*m_tailTime, (m_time - m_lifeTime));
			}
		}

		return *this;
	}

	namespace
	{
		[[nodiscard]]
		inline double Curve(double (*curve)(double), const double t)
		{
			return ((curve == EaseInQuad) ? (t * t) : (curve ? curve(t) : 1.0));
		}
	}

	void detail::TrailMeshBuilder::Build(const Trail& trail, const double width, const ColorF& color, const TrailStyle& style,
		const bool textured, Mesh2D& mesh, FunctionRef<void(const Mesh2D&)> submit, const float rasterScale)
	{
		const size_t extra = (trail.m_tailTime ? 1 : 0);
		const size_t pointCount = (trail.size() + extra);
		if ((pointCount < 2) || (width <= 0.0))
		{
			mesh.vertices.clear();
			mesh.indices.clear();
			return;
		}

		// Only the oldest visible segment can straddle the lifetime boundary.
		// Always interpolate from the recorded samples, never from a previous frame.
		Optional<Trail::Entry> tail;
		if (trail.m_tailTime)
		{
			const auto& a = trail.m_buffer[trail.slot(trail.m_buffer.size() - 1)];
			const auto& b = trail.m_buffer[trail.m_first];
			const double time = *trail.m_tailTime;
			const double f = ((time - a.time) / (b.arrival - a.time));
			const Trail::Point point{ a.point.pos.lerp(b.point.pos, f), a.point.color.lerp(b.point.color, f),
				std::lerp(a.point.width, b.point.width, f) };
			tail = Trail::Entry{ point, time, time, std::lerp(a.distance, b.distance, f), b.direction };
		}

		const auto entry = [&](const size_t i) -> const Trail::Entry&
		{
			return ((i < extra) ? *tail : trail.m_buffer[trail.slot(i - extra)]);
		};

		StrokeMeshBuilder ribbon{ mesh, submit, pointCount };
		const double invLife = (1.0 / trail.m_lifeTime);
		const bool tiled = (textured && (0.0 < style.tileLength));
		const double invTile = (tiled ? (1.0 / style.tileLength) : 0.0);
		const bool normalized = (style.endColor || (textured && (not tiled)));

		for (size_t begin = 0; begin < pointCount;)
		{
			size_t end = (begin + 1);
			while ((end < pointCount) && (entry(end).distance != 0.0))
			{
				++end;
			}

			if (end == (begin + 1))
			{
				begin = end;
				continue;
			}

			const double start = entry(begin).distance;
			const double invLength = (normalized ? (1.0 / (entry(end - 1).distance - start)) : 0.0);
			// Remove only whole repeats common to the strip. Wrapping individual
			// vertices reverses interpolation at a tile boundary.
			const double phase = (tiled ? (style.uOffset - std::floor(start * invTile + style.uOffset)) : 0.0);

			for (size_t i = begin; i < end; ++i)
			{
				const auto& sample = entry(i);
				const auto& point = sample.point;
				const double t = (i < extra) ? Max(0.0, (sample.time - (trail.m_time - trail.m_lifeTime)) * invLife)
					: (1.0 - (trail.m_time - sample.time) * invLife);
				const double radius = (0.5 * width * point.width * Max(0.0, Curve(style.scale, t)));
				const double fraction = (normalized ? ((sample.distance - start) * invLength) : 0.0);
				const ColorF tint = (style.endColor ? color.lerp(*style.endColor, fraction) : color);
				const ColorF base = (point.color * tint);
				const double alpha = (base.a * Clamp(Curve(style.alpha, t), 0.0, 1.0));
				const float u = static_cast<float>(tiled ? (sample.distance * invTile + phase) : fraction);
				const StrokeMeshBuilder::Section section{ u, base.withAlpha(alpha * style.edgeAlpha.x).toFloat4(),
					base.withAlpha(alpha * style.edgeAlpha.y).toFloat4() };

				if ((i == begin) || (i == (end - 1)))
				{
					const bool first = (i == begin);
					const Vec2 dir = (first ? entry(i + 1).direction : sample.direction);
					ribbon.endpoint(point.pos, dir, radius, section, first,
						(first ? style.startCap : style.endCap), rasterScale, invTile);
				}
				else
				{
					const auto& next = entry(i + 1);
					const double shorter = Min((sample.distance - entry(i - 1).distance), (next.distance - sample.distance));
					ribbon.join(point.pos, sample.direction, next.direction, shorter, radius, section);
				}
			}
			begin = end;
		}

		ribbon.flush();
	}

	namespace
	{
		void DrawTrail(const Trail& trail, const double width, const ColorF& color, const TrailStyle& style, const Texture* texture)
		{
			if (trail.isEmpty() || (width <= 0.0))
			{
				return;
			}

			const float scale = (((style.startCap == LineCap::Round) || (style.endCap == LineCap::Round))
				? SIV3D_ENGINE(Renderer2D)->getRasterScaling() : 1.0f);

			// Share CPU storage across trails, leaving it available for nested draw calls.
			thread_local Mesh2D scratch;
			Mesh2D mesh = std::move(scratch);
			detail::TrailMeshBuilder::Build(trail, width, color, style, (texture != nullptr), mesh, [&](const Mesh2D& batch)
			{
				if (not texture)
				{
					batch.draw();
				}
				else if (0.0 < style.tileLength)
				{
					const SamplerState previous = Graphics2D::GetPSSamplerState();
					SamplerState sampler = previous;
					sampler.uAddressMode = TextureAddressMode::Repeat;
					sampler.vAddressMode = TextureAddressMode::Clamp;
					const ScopeExit restore{ [previous] { Graphics2D::Internal::SetPSSamplerState(0, previous); } };
					Graphics2D::Internal::SetPSSamplerState(0, sampler);
					batch.draw(*texture);
				}
				else
				{
					batch.draw(*texture);
				}
			}, scale);
			scratch = std::move(mesh);
		}
	}

	const Trail& Trail::draw(const double width, const ColorF& color, const TrailStyle& style) const
	{
		DrawTrail(*this, width, color, style, nullptr);
		return *this;
	}

	const Trail& Trail::draw(const double width, const Texture& texture, const ColorF& color, const TrailStyle& style) const
	{
		DrawTrail(*this, width, color, style, &texture);
		return *this;
	}
}
