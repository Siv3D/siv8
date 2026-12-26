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

# include "StrokeMeshBuilder.hpp"
# include <algorithm>
# include <cmath>
# include <type_traits>
# include <Siv3D/BezierCurves.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Stroke.hpp>

namespace s3d
{
	namespace
	{
		using detail::StrokeMeshBuilder;

		void DrawStroke(const size_t count, const StrokeOptions options, FunctionRef<void(StrokeMeshBuilder&, float)> emit)
		{
			// Share storage across all overloads. A sample function may draw another stroke or throw.
			thread_local Mesh2D scratch;
			Mesh2D mesh = std::move(scratch);
			const ScopeExit restore{ [&] { scratch = std::move(mesh); } };
			const auto submit = [](const Mesh2D& batch) { batch.draw(); };
			StrokeMeshBuilder builder{ mesh, submit, count };
			const float scale = (((options.startCap == LineCap::Round) || (options.endCap == LineCap::Round))
				? SIV3D_ENGINE(Renderer2D)->getRasterScaling() : 1.0f);
			emit(builder, scale);
			builder.flush();
		}

		template <class Radius>
		void DrawLineStroke(const LineString& path, const ColorF& color, const StrokeOptions options, Radius radiusAt)
		{
			if (path.size() < 2)
			{
				return;
			}

			DrawStroke(path.size(), options, [&](StrokeMeshBuilder& builder, const float scale)
			{
				const Float4 tint = color.toFloat4();
				const StrokeMeshBuilder::Section section{ 0.0f, tint, tint };
				Vec2 incoming{ 0, 0 };
				double previousLength = 0.0;
				double distance = 0.0;
				for (size_t i = 0; i < (path.size() - 1); ++i)
				{
					// Skip the edge, so the last sample at this position supplies the width.
					const Vec2 delta = (path[i + 1] - path[i]);
					if (delta.isZero())
					{
						continue;
					}

					const double length = delta.length();
					const Vec2 outgoing = (delta / length);
					const double radius = radiusAt(i, distance);
					if (previousLength == 0.0)
					{
						builder.endpoint(path[i], outgoing, radius, section, true, options.startCap, scale);
					}
					else
					{
						builder.join(path[i], incoming, outgoing, Min(previousLength, length), radius, section);
					}
					incoming = outgoing;
					previousLength = length;
					distance += length;
				}

				if (0.0 < previousLength)
				{
					builder.endpoint(path.back(), incoming, radiusAt(path.size() - 1, distance), section, false, options.endCap, scale);
				}
			});
		}

		template <class Curve>
		[[nodiscard]]
		bool SamplesCoincide(const Curve& curve, const int32 segments)
		{
			const auto points = curve.controlPoints();
			if (points.front() != points.back())
			{
				return false;
			}

			// Four distinct parameter values can only coincide on a constant cubic or quadratic.
			if ((segments == 1) || std::all_of(points.begin() + 1, points.end() - 1, [&](Vec2 p) { return (p == points.front()); }))
			{
				return true;
			}
			return ((segments == 2) && (curve.pointAt(0.5) == points.front()));
		}

		template <class Curve>
		void DrawBezierStroke(const Curve curve, const int32 segments, FunctionRef<StrokeSample(double)> sample, const StrokeOptions options)
		{
			// Even two sections at every sample and two round caps fit in a single batch.
			// This lets us emit directly while sampling, without submitting until the last call.
			constexpr int32 MaxSegments = 4096;
			static_assert((4 * (MaxSegments + 1) + 4 * QuarterArcTable::MaxQuality) <= Mesh2D::MaxVertexCount);
			if (not InRange(segments, 1, MaxSegments))
			{
				return;
			}

			if (SamplesCoincide(curve, segments))
			{
				for (int32 i = 0; i <= segments; ++i)
				{
					sample(static_cast<double>(i) / segments);
				}
				return;
			}

			DrawStroke((segments + 1), options, [&](StrokeMeshBuilder& builder, const float scale)
			{
				for (int32 i = 0; i <= segments; ++i)
				{
					const double t = (static_cast<double>(i) / segments);
					const StrokeSample s = sample(t);
					const double radius = (Max(0.0, s.width) * 0.5);
					const StrokeMeshBuilder::Section section{ static_cast<float>(t), s.left.toFloat4(), s.right.toFloat4() };
					const Vec2 p = curve.pointAt(t);
					Vec2 direction = curve.derivativeAt(t);
					if (direction.isZero())
					{
						// A nonzero second derivative gives opposite one-sided tangents.
						// A stationary inflection keeps the direction of the third derivative.
						if constexpr (std::is_same_v<Curve, Bezier2>)
						{
							direction = curve.secondDerivative();
						}
						else
						{
							direction = curve.secondDerivativeAt(t);
						}

						if (not direction.isZero())
						{
							const Vec2 dir = direction.normalized();
							if (i != 0)
							{
								builder.endpoint(p, -dir, radius, section, false, ((i == segments) ? options.endCap : LineCap::Flat), scale);
							}
							if (i != segments)
							{
								builder.endpoint(p, dir, radius, section, true, ((i == 0) ? options.startCap : LineCap::Flat), scale);
							}
							continue;
						}
						if constexpr (std::is_same_v<Curve, Bezier3>)
						{
							direction = curve.thirdDerivative();
						}
					}
					const LineCap cap = ((i == 0) ? options.startCap : ((i == segments) ? options.endCap : LineCap::Flat));
					builder.endpoint(p, direction.normalized(), radius, section, (i == 0), cap, scale);
				}
			});
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawStroke
	//
	////////////////////////////////////////////////////////////////

	const LineString& LineString::drawStroke(const std::span<const double> widths, const ColorF& color, const StrokeOptions& options) const
	{
		if (widths.size() == size())
		{
			DrawLineStroke(*this, color, options, [&](const size_t i, double) { return (Max(0.0, widths[i]) * 0.5); });
		}
		return *this;
	}

	const LineString& LineString::drawStroke(const double startWidth, const double endWidth, const ColorF& color, const StrokeOptions& options) const
	{
		const double start = (Max(0.0, startWidth) * 0.5);
		const double end = (Max(0.0, endWidth) * 0.5);
		if ((start == 0.0) && (end == 0.0))
		{
			return *this;
		}
		const double length = computeLength();
		if (0.0 < length)
		{
			DrawLineStroke(*this, color, options, [&](size_t, const double distance) { return std::lerp(start, end, (distance / length)); });
		}
		return *this;
	}

	const Bezier2& Bezier2::drawStroke(const int32 segments, FunctionRef<StrokeSample(double)> sample, const StrokeOptions& options) const
	{
		DrawBezierStroke(*this, segments, sample, options);
		return *this;
	}

	const Bezier3& Bezier3::drawStroke(const int32 segments, FunctionRef<StrokeSample(double)> sample, const StrokeOptions& options) const
	{
		DrawBezierStroke(*this, segments, sample, options);
		return *this;
	}
}
