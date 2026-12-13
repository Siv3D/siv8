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
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <algorithm>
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
		if (count <= m_buffer.size())
		{
			return *this;
		}

		Array<Entry> buffer(Arg::reserve = count);
		for (size_t i = 0; i < m_size; ++i)
		{
			buffer.push_back(m_buffer[slot(i)]);
		}
		buffer.resize(count);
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

		Entry entry{ { pos, color, width }, m_time, 0.0, { 0, 0 } };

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

		if (m_size == m_buffer.size())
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
		const double cutoff = ((m_time - m_lifeTime) + std::min(0.5e-9, m_lifeTime * 1e-6));
		while (m_buffer[m_first].time <= cutoff)
		{
			if (--m_size == 0)
			{
				return clear();
			}

			m_first = slot(1);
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

		struct Section
		{
			float u;
			Float4 left;
			Float4 right;
		};

		class Ribbon
		{
		public:

			Ribbon(Mesh2D& mesh, FunctionRef<void(const Mesh2D&)> submit)
				: m_mesh{ mesh }
				, m_submit{ submit } {}

			void append(const Vec2 left, const Vec2 right, const Section& section, const bool connect = true)
			{
				auto& vertices = m_mesh.vertices;
				auto& indices = m_mesh.indices;
				if (Mesh2D::MaxVertexCount < (vertices.size() + 2))
				{
					m_submit(m_mesh);

					// Carry the previous cross-section across a batch boundary, including its UVs.
					if (connect)
					{
						vertices[0] = vertices[vertices.size() - 2];
						vertices[1] = vertices.back();
					}
					vertices.resize(connect ? 2 : 0);
					indices.clear();
				}

				const size_t i = vertices.size();
				vertices.push_back(Vertex2D{ left, { section.u, 0 }, section.left });
				vertices.push_back(Vertex2D{ right, { section.u, 1 }, section.right });
				if (not connect)
				{
					return;
				}

				const auto a = static_cast<uint16>(i - 2);
				const auto b = static_cast<uint16>(i - 1);
				const auto c = static_cast<uint16>(i);
				const auto d = static_cast<uint16>(i + 1);

				// A fast width change at a bend can make the quad concave.
				// Choose the interior diagonal to avoid blending a triangle twice.
				const Float2 ac = (vertices[c].pos - vertices[a].pos);
				const Float2 bd = (vertices[d].pos - vertices[b].pos);
				const Float2 bc = (vertices[c].pos - vertices[b].pos);
				if ((bc.cross(ac) < 0) || (bc.cross(bd) < 0))
				{
					indices.push_back(TriangleIndex{ a, c, d });
					indices.push_back(TriangleIndex{ a, d, b });
				}
				else
				{
					indices.push_back(TriangleIndex{ a, c, b });
					indices.push_back(TriangleIndex{ b, c, d });
				}
			}

			void join(const Vec2 p, const Vec2 in, const Vec2 out, const double shorter, const double radius, const Section& section)
			{
				const Vec2 a{ in.y, -in.x };
				const Vec2 b{ out.y, -out.x };
				const double dot = in.dot(out);
				if (dot < -0.9999)
				{
					// A reversal has no common normal. End and restart at the same sample.
					append((p + a * radius), (p - a * radius), section);
					append((p + b * radius), (p - b * radius), section, false);
					return;
				}

				const double turn = in.cross(out);
				const double scale = (radius / (1.0 + dot));
				const double reach = (scale * std::abs(turn));
				const double limit = (shorter * 0.5);
				if ((-0.5 <= dot) && (reach <= limit))
				{
					const Vec2 offset = ((a + b) * scale);
					append((p + offset), (p - offset), section);
					return;
				}

				// Bevel the outside. Limit the inside to half of either incident
				// edge so two adjacent joins cannot fold over one another.
				const Vec2 inner = ((a + b) * std::min(radius / std::sqrt(2.0 * (1.0 + dot)), limit / std::abs(turn)));
				if (0.0 < turn)
				{
					append((p + a * radius), (p - inner), section);
					append((p + b * radius), (p - inner), section);
				}
				else
				{
					append((p + inner), (p - a * radius), section);
					append((p + inner), (p - b * radius), section);
				}
			}

		private:

			Mesh2D& m_mesh;
			FunctionRef<void(const Mesh2D&)> m_submit;
		};
	}

	void detail::TrailMeshBuilder::Build(const Trail& trail, const double width, const ColorF& color, const TrailStyle& style,
		const bool textured, Mesh2D& mesh, FunctionRef<void(const Mesh2D&)> submit)
	{
		mesh.vertices.clear();
		mesh.indices.clear();
		if ((trail.size() < 2) || (width <= 0.0))
		{
			return;
		}

		if (mesh.vertices.capacity() == 0)
		{
			const size_t count = std::min((trail.size() * 2), Mesh2D::MaxVertexCount);
			mesh.vertices.reserve(count);
			mesh.indices.reserve(count);
		}

		const auto entry = [&trail](const size_t i) -> const Trail::Entry&
		{
			return trail.m_buffer[trail.slot(i)];
		};

		Ribbon ribbon{ mesh, submit };
		const double invLife = (1.0 / trail.m_lifeTime);
		const bool tiled = (textured && (0.0 < style.tileLength));
		const double invTile = (tiled ? (1.0 / style.tileLength) : 0.0);
		const bool normalized = (style.endColor || (textured && (not tiled)));

		for (size_t begin = 0; begin < trail.size();)
		{
			size_t end = (begin + 1);
			while ((end < trail.size()) && (entry(end).distance != 0.0))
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
				const double t = (1.0 - (trail.m_time - sample.time) * invLife);
				const double radius = (0.5 * width * point.width * std::max(0.0, Curve(style.scale, t)));
				const double fraction = (normalized ? ((sample.distance - start) * invLength) : 0.0);
				const ColorF tint = (style.endColor ? color.lerp(*style.endColor, fraction) : color);
				const ColorF base = (point.color * tint);
				const double alpha = (base.a * std::clamp(Curve(style.alpha, t), 0.0, 1.0));
				const float u = static_cast<float>(tiled ? (sample.distance * invTile + phase) : fraction);
				const Section section{ u, base.withAlpha(alpha * style.edgeAlpha.x).toFloat4(),
					base.withAlpha(alpha * style.edgeAlpha.y).toFloat4() };

				if ((i == begin) || (i == (end - 1)))
				{
					const Vec2 dir = ((i == begin) ? entry(i + 1).direction : sample.direction);
					const Vec2 offset = (Vec2{ dir.y, -dir.x } * radius);
					ribbon.append((point.pos + offset), (point.pos - offset), section, (i != begin));
				}
				else
				{
					const auto& next = entry(i + 1);
					const double shorter = std::min((sample.distance - entry(i - 1).distance), (next.distance - sample.distance));
					ribbon.join(point.pos, sample.direction, next.direction, shorter, radius, section);
				}
			}
			begin = end;
		}

		if (not mesh.indices.empty())
		{
			submit(mesh);
		}
	}

	namespace
	{
		void DrawTrail(const Trail& trail, const double width, const ColorF& color, const TrailStyle& style, const Texture* texture)
		{
			if ((trail.size() < 2) || (width <= 0.0))
			{
				return;
			}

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
			});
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
