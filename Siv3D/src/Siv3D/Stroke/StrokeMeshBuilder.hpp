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
# include <Siv3D/FunctionRef.hpp>
# include <Siv3D/LineCap.hpp>
# include <Siv3D/Mesh2D.hpp>
# include <Siv3D/QuarterArcTable.hpp>
# include <Siv3D/Renderer2D/Vertex2DBuilder.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d::detail
{
	// Emit left/right sections into reusable CPU storage. Each submitted
	// batch is valid only until the callback returns.
	class StrokeMeshBuilder
	{
	public:

		struct Section
		{
			float u;
			Float4 left;
			Float4 right;
		};

		StrokeMeshBuilder(Mesh2D& mesh, FunctionRef<void(const Mesh2D&)> submit, const size_t pointCount)
			: m_mesh{ mesh }
			, m_submit{ submit }
		{
			// Reuse live elements. A continuous strip normally needs one pair per point.
			const size_t count = (2 * Min(pointCount, (Mesh2D::MaxVertexCount / 2)));
			EnsureSize(mesh.vertices, count);
			EnsureSize(mesh.indices, (count - 2));
		}

		void flush()
		{
			m_mesh.vertices.resize(m_vertexCount);
			m_mesh.indices.resize(m_triangleCount);
			if (m_triangleCount)
			{
				m_submit(m_mesh);
			}
			m_vertexCount = 0;
			m_triangleCount = 0;
		}

		void append(const Vec2 left, const Vec2 right, const Section& section, const bool connect = true, const float inset = 0.0f)
		{
			auto& vertices = m_mesh.vertices;
			auto& indices = m_mesh.indices;
			if (Mesh2D::MaxVertexCount < (m_vertexCount + 2))
			{
				flush();

				// Carry the previous cross-section across a batch boundary, including its UVs.
				if (connect)
				{
					vertices[0] = vertices[vertices.size() - 2];
					vertices[1] = vertices.back();
					m_vertexCount = 2;
				}
			}

			const size_t i = m_vertexCount;
			m_vertexCount += 2;
			EnsureSize(vertices, m_vertexCount);
			auto* const v = vertices.data();
			v[i] = Vertex2D{ left, { section.u, inset }, section.left };
			v[i + 1] = Vertex2D{ right, { section.u, (1.0f - inset) }, section.right };
			if (not connect)
			{
				return;
			}

			EnsureSize(indices, (m_triangleCount + 2));
			auto* const pair = (indices.data() + m_triangleCount);
			m_triangleCount += 2;
			const auto a = static_cast<uint16>(i - 2);
			const auto b = static_cast<uint16>(i - 1);
			const auto c = static_cast<uint16>(i);
			const auto d = static_cast<uint16>(i + 1);

			// A fast width change at a bend can make the quad concave.
			// Choose the interior diagonal to avoid blending a triangle twice.
			const Float2 ac = (v[c].pos - v[a].pos);
			const Float2 bd = (v[d].pos - v[b].pos);
			const Float2 bc = (v[c].pos - v[b].pos);
			if ((bc.cross(ac) < 0) || (bc.cross(bd) < 0))
			{
				pair[0] = TriangleIndex{ a, c, d };
				pair[1] = TriangleIndex{ a, d, b };
			}
			else
			{
				pair[0] = TriangleIndex{ a, c, b };
				pair[1] = TriangleIndex{ b, c, d };
			}
		}

		void endpoint(const Vec2 p, const Vec2 dir, const double radius, const Section& section,
			const bool start, const LineCap cap, const float rasterScale, const double invTile = 0.0)
		{
			const Vec2 offset = (Vec2{ dir.y, -dir.x } * radius);
			if ((cap == LineCap::Flat) || (radius == 0.0))
			{
				append((p + offset), (p - offset), section, (not start));
				return;
			}

			if (not start)
			{
				append((p + offset), (p - offset), section);
			}

			const double extension = (start ? -radius : radius);
			if (cap == LineCap::Square)
			{
				const Vec2 center = (p + dir * extension);
				const float u = static_cast<float>(section.u + extension * invTile);
				append((center + offset), (center - offset), { u, section.left, section.right }, (not start));
			}
			else
			{
				// Sweep the semicircle with transverse chords. Preserve the original
				// V and opacity across the width instead of pinching them at the tip.
				const auto count = Vertex2DBuilder::CalculateCircleArcQuality(static_cast<float>(radius) * rasterScale, Math::HalfPiF);
				const auto arc = QuarterArcTable::GetUnitVectors(count - 1);
				for (size_t i = 0; i < arc.size(); ++i)
				{
					const auto v = arc[start ? i : (arc.size() - 1 - i)];
					const double distance = (-v.y * extension);
					const Vec2 center = (p + dir * distance);
					const Vec2 half = (offset * v.x);
					const float u = static_cast<float>(section.u + distance * invTile);
					const float inset = ((1.0f - v.x) * 0.5f);
					const Section chord{ u, section.left.lerp(section.right, inset), section.right.lerp(section.left, inset) };
					append((center + half), (center - half), chord, ((not start) || (i != 0)), inset);
				}
			}

			if (start)
			{
				append((p + offset), (p - offset), section);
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
			const double sine = std::abs(turn);
			const bool sharp = (dot < -0.5);
			const double scale = (sharp ? (2.0 * radius) : (radius / (1.0 + dot)));
			const double reach = (scale * sine);
			const double limit = (shorter * 0.5);
			if ((not sharp) && (reach <= limit))
			{
				const Vec2 offset = ((a + b) * scale);
				append((p + offset), (p - offset), section);
				return;
			}

			// Open the bevel continuously at 120 degrees. Limit both sides
			// to half the shorter edge as the tail approaches a bend.
			const double extension = Min(reach, limit);
			const Vec2 inner = ((a + b) * Min(scale, (limit / sine)));
			if (0.0 < turn)
			{
				append((p + a * radius + in * extension), (p - inner), section);
				append((p + b * radius - out * extension), (p - inner), section);
			}
			else
			{
				append((p + inner), (p - a * radius + in * extension), section);
				append((p + inner), (p - b * radius - out * extension), section);
			}
		}

	private:

		template <class Type>
		static void EnsureSize(Array<Type>& buffer, const size_t count)
		{
			if (buffer.size() < count)
			{
				buffer.resize(count);
			}
		}

		Mesh2D& m_mesh;
		FunctionRef<void(const Mesh2D&)> m_submit;
		size_t m_vertexCount = 0;
		size_t m_triangleCount = 0;
	};
}
