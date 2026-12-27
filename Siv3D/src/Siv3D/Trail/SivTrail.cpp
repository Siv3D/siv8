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
# include <limits>

namespace s3d
{
	namespace
	{
		constexpr float Infinity = std::numeric_limits<float>::infinity();

		[[nodiscard]]
		float RoundDown(const double value) noexcept
		{
			const float f = static_cast<float>(value);
			return ((value < f) ? std::nextafter(f, -Infinity) : f);
		}

		[[nodiscard]]
		float RoundUp(const double value) noexcept
		{
			const float f = static_cast<float>(value);
			return ((f < value) ? std::nextafter(f, Infinity) : f);
		}

		// Keep extrema in the original precision until a segment is closed.
		[[nodiscard]]
		FloatRect Enclose(const auto& b, const double margin = 0.0) noexcept
		{
			return{ RoundDown(b.left - margin), RoundDown(b.top - margin),
				RoundUp(b.right + margin), RoundUp(b.bottom + margin) };
		}

		void Include(auto& bounds, const Vec2 point) noexcept
		{
			bounds.left = Min(bounds.left, point.x);
			bounds.top = Min(bounds.top, point.y);
			bounds.right = Max(bounds.right, point.x);
			bounds.bottom = Max(bounds.bottom, point.y);
		}
	}

	Trail::Trail(Trail&& other) noexcept
		: Trail{}
	{
		*this = std::move(other);
	}

	Trail& Trail::operator =(const Trail& other)
	{
		if (this != &other)
		{
			// Replace the two arrays together, even if allocating the second array fails.
			*this = Trail{ other };
		}
		return *this;
	}

	Trail& Trail::operator =(Trail&& other) noexcept
	{
		if (this != &other)
		{
			m_active = other.m_active;
			m_closed = std::move(other.m_closed);
			m_oldest = other.m_oldest;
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

		Entry entry{ pos, color.toFloat4(), width, m_time, m_time, 0.0, 0.0 };
		double settledWidth = 0.0;

		if (m_size)
		{
			Entry& last = m_buffer[slot(m_size - 1)];
			if (not m_newSegment)
			{
				if (last.pos == pos)
				{
					last.color = entry.color;
					last.width = width;
					last.time = m_time;
					return *this;
				}

				const double length = (pos - last.pos).length();
				entry.invEdgeLength = (1.0 / length);
				entry.distance = (last.distance + length);
			}

			settledWidth = Max(m_active.maxWidth, last.width);
		}

		if (m_buffer.size() <= (m_size + 1))
		{
			reserve(m_size ? (m_size * 2) : 16);
		}

		if (m_newSegment)
		{
			if (m_size)
			{
				// Compact only after at least as many segments expired as will move.
				if (m_oldest && ((m_closed.size() - m_oldest) <= m_oldest))
				{
					m_closed.erase(m_closed.begin(), (m_closed.begin() + m_oldest));
					m_oldest = 0;
				}
				m_closed.push_back({ Enclose(m_active.bounds), settledWidth, m_active.count });
			}
			m_active = { { pos.x, pos.y, pos.x, pos.y }, 0.0, 1 };
		}
		else
		{
			Include(m_active.bounds, pos);
			m_active.maxWidth = settledWidth;
			++m_active.count;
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
		const size_t previousSize = m_size;
		while (m_buffer[m_first].time <= cutoff)
		{
			if (--m_size == 0)
			{
				return clear();
			}

			m_tailTime = m_buffer[m_first].time;
			m_first = slot(1);
		}

		// Expiry is chronological. Only the oldest remaining bounds can be loose.
		size_t expired = (previousSize - m_size);
		if (expired)
		{
			while ((m_oldest < m_closed.size()) && (m_closed[m_oldest].count <= expired))
			{
				expired -= m_closed[m_oldest++].count;
			}
			if (m_oldest < m_closed.size())
			{
				m_closed[m_oldest].count -= expired;
			}
			else
			{
				if (m_oldest)
				{
					m_closed.clear();
					m_oldest = 0;
				}
				m_active.count -= expired;
			}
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

	Trail::Segment<Trail::Edges> Trail::rebuiltOldest() const noexcept
	{
		const bool active = m_closed.isEmpty();
		const size_t count = (active ? m_active.count : m_closed[m_oldest].count);
		const Vec2 pos = m_buffer[m_first].pos;
		Segment<Edges> segment{ { pos.x, pos.y, pos.x, pos.y }, 0.0, count };

		// The latest point, if present, must still be replaceable after rebuilding.
		const size_t confirmed = (count - static_cast<size_t>(active));
		for (size_t i = 0; i < confirmed; ++i)
		{
			const auto& point = m_buffer[slot(i)];
			Include(segment.bounds, point.pos);
			segment.maxWidth = Max(segment.maxWidth, point.width);
		}
		if (active)
		{
			Include(segment.bounds, m_buffer[slot(count - 1)].pos);
		}
		return segment;
	}

	Trail& Trail::rebuildBounds() noexcept
	{
		if (m_size)
		{
			const auto segment = rebuiltOldest();
			if (m_closed.isEmpty())
			{
				m_active = segment;
			}
			else
			{
				m_closed[m_oldest] = { Enclose(segment.bounds), segment.maxWidth, segment.count };
			}
		}
		return *this;
	}

	Optional<Trail::Entry> Trail::interpolatedTail() const noexcept
	{
		if (not m_tailTime)
		{
			return none;
		}

		// Always interpolate from recorded samples, never from a previous frame.
		const Entry& a = m_buffer[slot(m_buffer.size() - 1)];
		const Entry& b = m_buffer[m_first];
		const double time = *m_tailTime;
		const double f = ((time - a.time) / (b.arrival - a.time));
		return Entry{ a.pos.lerp(b.pos, f), ColorF{ a.color }.lerp(ColorF{ b.color }, f).toFloat4(),
			std::lerp(a.width, b.width, f), time, time, std::lerp(a.distance, b.distance, f), 0.0 };
	}

	namespace
	{
		[[nodiscard]]
		inline double Curve(double (*curve)(double), const double t)
		{
			return ((curve == EaseInQuad) ? (t * t) : (curve ? curve(t) : 1.0));
		}

		[[nodiscard]]
		bool CanCull(const TrailStyle& style) noexcept
		{
			// Preserve the evaluation order and call count of user functions.
			const auto known = [](double (*f)(double))
			{
				return ((not f) || (f == EaseInQuad) || (f == EaseOutQuad));
			};
			return (known(style.scale) && known(style.alpha));
		}

		[[nodiscard]]
		bool IsCulled(const detail::Culling2D& culling, const FloatRect& b) noexcept
		{
			return culling.isCulled(b.left, b.top, b.right, b.bottom);
		}

		[[nodiscard]]
		RectF ToRectF(const FloatRect& b) noexcept
		{
			return{ b.left, b.top, (static_cast<double>(b.right) - b.left), (static_cast<double>(b.bottom) - b.top) };
		}
	}

	// The last index is the inline segment. The clipped tail belongs to the
	// first segment even when that segment is completely outside the view.
	struct detail::TrailMeshBuilder::Segments
	{
		const Trail& trail;
		const double width;
		const Optional<Trail::Entry> tail;

		[[nodiscard]]
		size_t count(const size_t index) const noexcept
		{
			const size_t live = ((index == trail.m_closed.size()) ? trail.m_active.count : trail.m_closed[index].count);
			return (live + ((tail && (index == trail.m_oldest)) ? 1 : 0));
		}

		[[nodiscard]]
		FloatRect bounds(const size_t index) const noexcept
		{
			if (index == trail.m_closed.size())
			{
				return expand(index, trail.m_active);
			}
			return expand(index, trail.m_closed[index]);
		}

		[[nodiscard]]
		FloatRect rebuilt() const noexcept
		{
			const auto segment = trail.rebuiltOldest();
			if (trail.m_closed.isEmpty())
			{
				return expand(trail.m_oldest, segment);
			}
			const Trail::ClosedSegment closed{ Enclose(segment.bounds), segment.maxWidth, segment.count };
			return expand(trail.m_oldest, closed);
		}

	private:

		[[nodiscard]]
		FloatRect expand(const size_t index, const auto& segment) const noexcept
		{
			const auto& b = segment.bounds;
			Trail::Edges box{ b.left, b.top, b.right, b.bottom };
			double maxWidth = segment.maxWidth;
			if (index == trail.m_closed.size())
			{
				maxWidth = Max(maxWidth, trail.m_buffer[trail.slot(trail.m_size - 1)].width);
			}
			if (tail && (index == trail.m_oldest))
			{
				Include(box, tail->pos);
				maxWidth = Max(maxWidth, tail->width);
			}

			// Joins can reach two radii. Leave room for cancellation at the
			// bevel threshold, then enclose the final Float2 vertex positions.
			const double pad = (width * maxWidth);
			const double margin = ((0.0 < pad) ? std::nextafter(static_cast<float>(pad), Infinity) : 0.0);
			return Enclose(box, margin);
		}
	};

	void detail::TrailMeshBuilder::VisitBounds(const Trail& trail, const double width, const TrailStyle& style,
		FunctionRef<void(const RectF&, const RectF&, TrailBoundsStatus)> visit, const Culling2D& culling)
	{
		if (trail.isEmpty() || (width <= 0.0))
		{
			return;
		}
		const bool bounded = CanCull(style);
		const Segments segments{ trail, (bounded ? width : 0.0), trail.interpolatedTail() };
		for (size_t i = trail.m_oldest; i <= trail.m_closed.size(); ++i)
		{
			if (segments.count(i) < 2)
			{
				continue;
			}
			const auto current = segments.bounds(i);
			const auto rebuilt = ((i == trail.m_oldest) ? segments.rebuilt() : current);
			TrailBoundsStatus status = TrailBoundsStatus::Unchecked;
			if (culling.isEmpty() || (bounded && culling.isEnabled()))
			{
				if (IsCulled(culling, current))
				{
					status = TrailBoundsStatus::Culled;
				}
				else
				{
					status = (((i == trail.m_oldest) && IsCulled(culling, rebuilt))
						? TrailBoundsStatus::RebuildToCull : TrailBoundsStatus::Retained);
				}
			}
			visit(ToRectF(current), ToRectF(rebuilt), status);
		}
	}

	void detail::TrailMeshBuilder::Build(const Trail& trail, const double width, const ColorF& color, const TrailStyle& style,
		const bool textured, Mesh2D& mesh, FunctionRef<void(const Mesh2D&)> submit, const float rasterScale, const Culling2D& culling)
	{
		const size_t extra = (trail.m_tailTime ? 1 : 0);
		const size_t pointCount = (trail.size() + extra);
		if ((pointCount < 2) || (width <= 0.0) || culling.isEmpty())
		{
			mesh.vertices.clear();
			mesh.indices.clear();
			return;
		}

		const Segments segments{ trail, width, trail.interpolatedTail() };
		size_t visibleCount = pointCount;
		bool mixed = false;
		if (culling.isEnabled() && CanCull(style))
		{
			// Size the reusable working mesh for the retained strips only.
			for (size_t i = trail.m_oldest; i <= trail.m_closed.size(); ++i)
			{
				const size_t count = segments.count(i);
				if (count < 2)
				{
					visibleCount -= count;
				}
				else if (IsCulled(culling, segments.bounds(i)))
				{
					visibleCount -= count;
					mixed = true;
				}
			}
			if (visibleCount == 0)
			{
				mesh.vertices.clear();
				mesh.indices.clear();
				return;
			}
		}

		const auto entry = [&](const size_t i) -> const Trail::Entry&
		{
			return ((i < extra) ? *segments.tail : trail.m_buffer[trail.slot(i - extra)]);
		};

		StrokeMeshBuilder ribbon{ mesh, submit, visibleCount };
		const double invLife = (1.0 / trail.m_lifeTime);
		const bool tiled = (textured && (0.0 < style.tileLength));
		const double invTile = (tiled ? (1.0 / style.tileLength) : 0.0);
		const bool normalized = (style.endColor || (textured && (not tiled)));

		size_t begin = 0;
		for (size_t segment = trail.m_oldest; segment <= trail.m_closed.size(); ++segment)
		{
			const size_t end = (begin + segments.count(segment));
			if ((end == (begin + 1)) || (mixed && IsCulled(culling, segments.bounds(segment))))
			{
				begin = end;
				continue;
			}

			const double start = entry(begin).distance;
			const double invLength = (normalized ? (1.0 / (entry(end - 1).distance - start)) : 0.0);
			// Remove only whole repeats common to the strip. Wrapping individual
			// vertices reverses interpolation at a tile boundary.
			const double phase = (tiled ? (style.uOffset - std::floor(start * invTile + style.uOffset)) : 0.0);

			Vec2 incoming{ 0, 0 };
			for (size_t i = begin; i < end; ++i)
			{
				const auto& sample = entry(i);
				const double t = (i < extra) ? Max(0.0, (sample.time - (trail.m_time - trail.m_lifeTime)) * invLife)
					: (1.0 - (trail.m_time - sample.time) * invLife);
				const double radius = (0.5 * width * sample.width * Max(0.0, Curve(style.scale, t)));
				const double fraction = (normalized ? ((sample.distance - start) * invLength) : 0.0);
				const ColorF tint = (style.endColor ? color.lerp(*style.endColor, fraction) : color);
				const ColorF base = (ColorF{ sample.color } * tint);
				const double alpha = (base.a * Clamp(Curve(style.alpha, t), 0.0, 1.0));
				const float u = static_cast<float>(tiled ? (sample.distance * invTile + phase) : fraction);
				const StrokeMeshBuilder::Section section{ u, base.withAlpha(alpha * style.edgeAlpha.x).toFloat4(),
					base.withAlpha(alpha * style.edgeAlpha.y).toFloat4() };

				if (i == (end - 1))
				{
					ribbon.endpoint(sample.pos, incoming, radius, section, false, style.endCap, rasterScale, invTile);
					continue;
				}

				const auto& next = entry(i + 1);
				// A clipped tail still uses the original edge's reciprocal length.
				const Vec2 from = ((i < extra) ? trail.m_buffer[trail.slot(trail.m_buffer.size() - 1)].pos : sample.pos);
				const Vec2 outgoing = ((next.pos - from) * next.invEdgeLength);
				if (i == begin)
				{
					ribbon.endpoint(sample.pos, outgoing, radius, section, true, style.startCap, rasterScale, invTile);
				}
				else
				{
					const double shorter = Min((sample.distance - entry(i - 1).distance), (next.distance - sample.distance));
					ribbon.join(sample.pos, incoming, outgoing, shorter, radius, section);
				}
				incoming = outgoing;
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
			}, scale, detail::Culling2D::Current());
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
