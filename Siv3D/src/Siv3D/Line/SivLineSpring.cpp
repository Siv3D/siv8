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

# include <Siv3D/2DShapes.hpp>
# include <Siv3D/LineCap.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Renderer2D/Vertex2DBuilder.hpp>
# include <algorithm>
# include <array>
# include <cmath>

namespace s3d
{
	namespace
	{
		constexpr int32 MaxTurns = 64;
		constexpr int32 MaxArcSteps = 8;

		// Keep the two edges connected through each bend, including the fan on its outside.
		template <size_t MaxOuterPoints>
		struct SpringStrip
		{
			static constexpr size_t Capacity = (4 + (MaxTurns * 2 + 2) * (MaxOuterPoints + 1));
			std::array<Float2, Capacity> vertices;
			std::array<TriangleIndex, Capacity - 2> triangles;
			uint16 top = 0, bottom = 1, count = 2;

			void append(uint16& edge, const Vec2 point)
			{
				vertices[count] = Float2{ point };
				triangles[count - 2] = { top, count, bottom };
				edge = count;
				++count;
			}

			void peak(const Vec2 p, const Vec2 inner, const std::span<const Vec2> outer)
			{
				append(top, (p + outer.front()));
				append(bottom, (p + inner));
				for (const Vec2 offset : outer.subspan(1))
				{
					append(top, (p + offset));
				}
			}

			void valley(const Vec2 p, const Vec2 inner, const std::span<const Vec2> outer)
			{
				append(top, (p - inner));
				for (size_t i = outer.size(); i > 0; --i)
				{
					append(bottom, (p - outer[i - 1]));
				}
			}
		};

		template <bool Round>
		void DrawSpring(const Line& line, const Vec2 axis, const int32 turns, const double lead,
			const double pitch, const double height, const double radius, const ColorF& color, const JoinStyle joinStyle)
		{
			const Vec2 normal = axis.rotated90();
			const double run = (pitch * 0.25);
			const double slopeLength = std::sqrt(run * run + height * height);
			const double sine = (height / slopeLength);
			const double cosine = (run / slopeLength);
			const Vec2 inner = (normal * (radius / cosine));
			const Vec2 cut = (axis * (radius * sine / (1 + cosine)));
			const Vec2 leadInner = (normal * radius + cut);

			// The same offsets serve all turns. A lead uses just half of the rounded bend.
			constexpr size_t MaxOuterPoints = (Round ? (2 * MaxArcSteps + 1) : 2);
			std::array<Vec2, MaxOuterPoints> offsets;
			const Vec2 leadMiter = -leadInner;
			std::span<const Vec2> leadOuter{ &leadMiter, 1 };
			std::span<const Vec2> outer;
			auto* renderer = SIV3D_ENGINE(Renderer2D);
			if constexpr (Round)
			{
				const double angle = std::atan2(height, run);
				const auto quality = Vertex2DBuilder::CalculateCircleArcQuality(
					static_cast<float>(radius * renderer->getRMSScaling()), static_cast<float>(angle));
				const int32 steps = std::min(MaxArcSteps, (quality - 1));
				offsets[steps] = (-normal * radius);
				for (int32 i = 1; i <= steps; ++i)
				{
					const double a = (angle * i / steps);
					const Vec2 x = (axis * (radius * std::sin(a)));
					const Vec2 y = (normal * (radius * std::cos(a)));
					offsets[steps - i] = (-x - y);
					offsets[steps + i] = (x - y);
				}
				outer = std::span{ offsets }.first(2 * steps + 1);
				leadOuter = outer.first(steps + 1);
			}
			else if ((joinStyle == JoinStyle::Bevel) && (cosine < (0.5 - 1e-12)))
			{
				// Like frame joins, keep a 60-degree corner on the miter side after rotation.
				offsets[0] = leadMiter;
				offsets[1] = (cut - normal * radius);
				outer = offsets;
			}
			else
			{
				offsets[0] = -inner;
				outer = std::span{ offsets }.first(1);
			}

			SpringStrip<MaxOuterPoints> strip;
			const Vec2 cap = ((lead > 0) ? normal : (axis * sine + normal * cosine)) * radius;
			strip.vertices[0] = Float2{ line.start - cap };
			strip.vertices[1] = Float2{ line.start + cap };
			if (lead > 0)
			{
				strip.valley((line.start + axis * lead), leadInner, leadOuter);
			}

			const Vec2 first = (line.start + axis * (lead + run) - normal * height);
			const Vec2 stride = (axis * pitch);
			const Vec2 toValley = (stride * 0.5 + normal * (2 * height));
			for (int32 i = 0; i < turns; ++i)
			{
				const Vec2 p = (first + stride * i);
				strip.peak(p, inner, outer);
				strip.valley((p + toValley), inner, outer);
			}

			if (lead > 0)
			{
				strip.peak((line.end - axis * lead), leadInner, leadOuter);
			}
			strip.append(strip.top, (line.end - cap));
			strip.append(strip.bottom, (line.end + cap));

			renderer->addPolygon(std::span{ strip.vertices }.first(strip.count),
				std::span{ strip.triangles }.first(strip.count - 2), none, color.toFloat4());
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawSpring
	//
	////////////////////////////////////////////////////////////////

	const Line& Line::drawSpring(const double thickness, const ColorF& color, const JoinStyle joinStyle) const
	{
		return drawSpring(SpringStyle{}, thickness, color, joinStyle);
	}

	const Line& Line::drawSpring(const SpringStyle& style, const double thickness, const ColorF& color, const JoinStyle joinStyle) const
	{
		if ((thickness <= 0) || (start == end))
		{
			return *this;
		}

		const double radius = (thickness * 0.5);
		const double lead = ((style.leadLength <= 0) ? 0.0 : std::max(style.leadLength, radius));
		const double distance = length();
		const int32 turns = std::min(style.turns, MaxTurns);
		const double span = (distance - 2 * lead);
		if ((turns <= 0) || (style.width <= 0) || (span <= (2 * thickness * turns)))
		{
			return draw(LineCap::Flat, LineCap::Flat, thickness, color);
		}

		// Fade the amplitude before the inner edges of successive turns would cross.
		const double pitch = (span / turns);
		const double height = (style.width * 0.5 * std::min(1.0, (pitch / thickness - 2)));
		const Vec2 axis = ((end - start) / distance);
		if (joinStyle == JoinStyle::Round)
		{
			DrawSpring<true>(*this, axis, turns, lead, pitch, height, radius, color, joinStyle);
		}
		else
		{
			DrawSpring<false>(*this, axis, turns, lead, pitch, height, radius, color, joinStyle);
		}

		return *this;
	}
}
