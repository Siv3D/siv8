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

# include "Vertex2DBuilder.hpp"
# include "ShadowTexture.hpp"
# include <Siv3D/FastMath.hpp>
# include <Siv3D/FloatQuad.hpp>
# include <Siv3D/Mat3x2.hpp>
# include <Siv3D/MSAASampleCount.hpp>
# include <Siv3D/QuarterArcTable.hpp>
# include <Siv3D/Utility.hpp>
# include <array>
# include <cmath>
# include <type_traits>

namespace s3d::Vertex2DBuilder
{
	namespace
	{
		using Index = Vertex2D::IndexType;
		namespace Atlas = ShadowTexture;
		namespace Arc = Atlas::Arc;

		constexpr int32 MaxHalfAngleQuality = (QuarterArcTable::MaxQuality / 2);
		static_assert(MaxHalfAngleQuality >= 31); // ceil(0.625 * sqrt(2400))

		// A narrow blur follows the hard contour. At high detail only the
		// first direction of a 2q table is needed for the rounded corner UVs.
		constexpr auto ExtraHalfAngles = []
		{
			std::array<Float2, MaxCircleQuarterSegments - MaxHalfAngleQuality> angles{};
			for (int32 q = MaxHalfAngleQuality + 1; q <= MaxCircleQuarterSegments; ++q)
			{
				const auto [sn, c] = FastMath::SinCos(Math::HalfPiF / (2 * q));
				angles[q - MaxHalfAngleQuality - 1] = { sn, -c };
			}
			return angles;
		}();

		constexpr float ArcStart = (Arc::Start + Arc::Guard + 0.5f) / Atlas::Width;
		constexpr float ArcMiddle = (Atlas::CircleY + Arc::Height * 0.5f) / Atlas::Height;
		constexpr float ArcDU = (Arc::Width - 1) / ((Arc::MaxU - Arc::MinU) * Atlas::Width);
		constexpr float ArcDV = (Arc::Height - 1) / (2 * Arc::MaxV * Atlas::Height);
		constexpr float EdgeMiddle = (Atlas::CircleY + Atlas::EdgeRow + 0.5f) / Atlas::Height;
		constexpr float EdgeSpan = (3.0f / Atlas::EdgeStep) / Atlas::Height;
		constexpr float ChordError = 0.20561676f; // (pi/2)^2 / 12
		constexpr Float2 Normals[]{ { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
		constexpr Float2 Corners[]{ { 1, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 } };

		struct Shadow
		{
			Float2 center, halfSize;
			float radius, blur;
			bool fill;
			Float4 color;

			bool isDisk() const noexcept
			{
				return (radius == halfSize.x && radius == halfSize.y);
			}

			float halfExtent() const noexcept
			{
				return Min(halfSize.x, halfSize.y);
			}

			FloatRect bounds() const noexcept
			{
				return { center.x - halfSize.x, center.y - halfSize.y, center.x + halfSize.x, center.y + halfSize.y };
			}
		};

		constexpr Float2 RotateQuadrant(const Float2 p, const int32 quadrant) noexcept
		{
			const Float2 directions[]{ p, { -p.y, p.x }, -p, { p.y, -p.x } };
			return directions[quadrant];
		}

		void WriteQuad(Index2DWritePointer& dst, Index a, Index b, Index c, Index d)
		{
			*dst++ = a;
			*dst++ = b;
			*dst++ = c;
			*dst++ = c;
			*dst++ = b;
			*dst++ = d;
		}

		struct Knot
		{
			float pos, uv, weight;

			float coverage(const Knot& other) const noexcept
			{
				return weight * other.weight;
			}
		};

		template <class Node, size_t X, size_t Y>
		Index WriteGrid(const Shadow& s, const std::array<Node, X>& xs, const std::array<Node, Y>& ys,
			const BufferCreatorFunc& allocate)
		{
			const auto nx = static_cast<Index>(xs.size()), ny = static_cast<Index>(ys.size());
			const Index count = (6 * (nx - 1) * (ny - 1));
			auto [v, i, base] = allocate(nx * ny, count);
			if (not v)
			{
				return 0;
			}

			for (const auto& y : ys)
			{
				for (const auto& x : xs)
				{
					auto color = s.color;
					color.w *= x.coverage(y);
					(v++)->set(x.pos, y.pos, x.uv, y.uv, color);
				}
			}
			for (Index y = 0; y < ny - 1; ++y)
			{
				for (Index x = 0; x < nx - 1; ++x)
				{
					const Index a = base + y * nx + x;
					WriteQuad(i, a, a + 1, a + nx, a + nx + 1);
				}
			}
			return count;
		}

		// Sharp rectangles with at least one dimension shorter than the blur.
		// The square corner tile contains the product of two half-plane CDFs.
		Index ThinRect(const Shadow& s, const BufferCreatorFunc& allocate)
		{
			const float pad = s.blur * 0.5f, sigma = s.blur / 6;
			constexpr float first = Atlas::Guard + 0.5f, last = first + Atlas::Side - 1;

			auto wide = [&](float center, float half, float scale)
			{
				return std::array<Knot, 4>{ {
					{ center - half - pad, first * scale, 1 },
					{ center - half + pad, last * scale, 1 },
					{ center + half - pad, last * scale, 1 },
					{ center + half + pad, first * scale, 1 },
				} };
			};
			auto narrow = [&](float center, float half, float scale)
			{
				// For x = distance from center in sigma units, fit
				// Phi(3t-x) - Phi(-3t-x) by weight(x) * Phi(3t-x + shift(x)).
				// Interpolate at x = 0, 1 and 3t+3. Joint least-squares fit of
				// the five cubic factors over 0 < t < 1, with large weight on
				// large residuals. Force zero mass at t=0 and the wide UVs at t=1.
				const float t = half / pad, z = 2 * t - 1;
				auto cubic = [z](float a, float b, float c, float d)
				{
					return a + z * (b + z * (c + z * d));
				};
				const float w = t * (1 - t);
				const float a0 = t + w * cubic(1.6274f, -0.7612f, 0.0028f, 0.1057f);
				const float a1 = t + w * cubic(1.8975f, -1.4185f, 0.6710f, -0.1181f);
				const float a2 = t + w * cubic(1.8453f, -1.5772f, 2.6523f, -2.0177f);
				const float d0 = (1 - t) * cubic(0.4417f, -0.3069f, -0.1013f, 0.0842f);
				const float d1 = (1 - t) * cubic(0.0687f, -0.2436f, 0.0601f, -0.0927f);
				const float step = (Atlas::Side - 1) / 6.0f;
				const float u0 = (first + (3 * t + 3 + d0) * step) * scale;
				const float u1 = (first + (3 * t + 2 + d1) * step) * scale;
				return std::array<Knot, 5>{ {
					{ center - half - pad, first * scale, a2 },
					{ center - sigma, u1, a1 },
					{ center, u0, a0 },
					{ center + sigma, u1, a1 },
					{ center + half + pad, first * scale, a2 },
				} };
			};
			auto emit = [&](const auto& xs, const auto& ys)
			{
				return WriteGrid(s, xs, ys, allocate);
			};
			constexpr float u = 1.0f / Atlas::Width, v = 1.0f / Atlas::Height;
			if (s.halfSize.x >= pad)
			{
				return emit(wide(s.center.x, s.halfSize.x, u), narrow(s.center.y, s.halfSize.y, v));
			}
			if (s.halfSize.y >= pad)
			{
				return emit(narrow(s.center.x, s.halfSize.x, u), wide(s.center.y, s.halfSize.y, v));
			}
			return emit(narrow(s.center.x, s.halfSize.x, u), narrow(s.center.y, s.halfSize.y, v));
		}

		// Folding the UVs at the center accounts for just the nearest corner.
		// Subtract all four missing pieces and add back the one in the tile.
		struct PatchKnot
		{
			float pos, uv, weight;
			float removed = 0, inTile = 0;

			float coverage(const PatchKnot& other) const noexcept
			{
				return weight * other.weight - removed * other.removed + inTile * other.inTile;
			}
		};

		// Mirror the overlapping edges. Normalize the Gaussian integrals by
		// the nearest half-plane CDF already sampled through the UVs.
		template <class Node>
		auto NarrowPatch(float center, float half, float pad, float uv, float slope,
			float cut = 0, float focus = 0)
		{
			constexpr int32 HalfIntervals = 4;
			const float outer = half + pad;
			const auto& cdf = Atlas::GetGaussian();
			std::array<Node, 2 * HalfIntervals + 1> knots;
			for (int32 i = 0; i <= HalfIntervals; ++i)
			{
				const float t = static_cast<float>(i) / HalfIntervals;
				const float distance = outer * (t + focus * t * (1 - t)), x = outer - distance;
				const float p = 3 * (half - x) / pad, q = -3 * (half + x) / pad;
				const double inv = 1 / cdf(p);
				const double weight = 1 - cdf(q) * inv;
				Node node{ center - x, uv + distance * slope, static_cast<float>(weight) };
				if constexpr (std::is_same_v<Node, PatchKnot>)
				{
					const double inner = cdf(p - cut);
					node.removed = static_cast<float>(weight - (inner - cdf(q + cut)) * inv);
					node.inTile = static_cast<float>(weight * (1 - inner * inv));
				}
				knots[i] = node;
				node.pos = center + x;
				knots[2 * HalfIntervals - i] = node;
			}
			return knots;
		}

		// Tile radius, extent and UV origins are all fixed for a given atlas.
		// Nudge only the outer corners to reduce error between adjacent radii.
		struct PatchInfo
		{
			float radius, size, factor, samples, u, v;
		};

		constexpr auto Patches = []
		{
			std::array<PatchInfo, Atlas::Last + 1> patches{};
			for (int32 k = 0; k <= Atlas::Last; ++k)
			{
				const auto tile = Atlas::Layout(k);
				const float radius = Atlas::Radius(k), start = tile.guard + 0.5f;
				patches[k] = { radius / 6,       Atlas::Span(radius) / 6,         0.62f - 0.01f * radius,
					           tile.side - 1.0f, (tile.x + start) / Atlas::Width, (tile.y + start) / Atlas::Height };
			}
			return patches;
		}();

		Index CornerPatches(const Shadow& s, int32 tile, const BufferCreatorFunc& allocate)
		{
			const float pad = s.blur * 0.5f;
			const auto& data = Patches[tile];
			const float patch = s.blur * data.size;
			const float slope = data.samples / patch;
			if (s.halfExtent() < pad)
			{
				const float du = slope / Atlas::Width, dv = slope / Atlas::Height;
				const auto wide = [=](float center, float half, float uv, float step)
				{
					const float outer = half + pad, inner = Max(0.0f, outer - patch);
					const float end = uv + (outer - inner) * step;
					return std::array<Knot, 4>{ {
						{ center - outer, uv, 1 }, { center - inner, end, 1 },
						{ center + inner, end, 1 }, { center + outer, uv, 1 },
					} };
				};
				if (s.halfSize.x >= pad)
				{
					return WriteGrid(s, wide(s.center.x, s.halfSize.x, data.u, du),
						NarrowPatch<Knot>(s.center.y, s.halfSize.y, pad, data.v, dv), allocate);
				}
				if (s.halfSize.y >= pad)
				{
					return WriteGrid(s, NarrowPatch<Knot>(s.center.x, s.halfSize.x, pad, data.u, du),
						wide(s.center.y, s.halfSize.y, data.v, dv), allocate);
				}

				// Approximate each missing corner by an equal-area square in sigma units.
				// Focus samples near the center. Fade both changes over the last half
				// sigma before the longer axis switches to four knots.
				constexpr float cutScale = 0.46325138f; // sqrt(1 - pi / 4)
				const float fade = Min(1.0f, 6 * (pad - Max(s.halfSize.x, s.halfSize.y)) / pad);
				const float cut = (3 * cutScale) * s.radius / pad * fade;
				return WriteGrid(s, NarrowPatch<PatchKnot>(s.center.x, s.halfSize.x, pad, data.u, du, cut, fade * 0.5f),
					NarrowPatch<PatchKnot>(s.center.y, s.halfSize.y, pad, data.v, dv, cut, fade * 0.5f), allocate);
			}

			const Index count = s.fill ? 54 : 48;
			auto [v, i, base] = allocate(16, count);
			if (not v)
			{
				return 0;
			}

			const Float2 outer = s.halfSize + Float2{ pad, pad };
			const float dx = Min(outer.x, patch), dy = Min(outer.y, patch);
			const float u0 = data.u, v0 = data.v;
			const float u1 = u0 + dx * (slope / Atlas::Width), v1 = v0 + dy * (slope / Atlas::Height);
			const float adjust = (s.radius - s.blur * data.radius) * data.factor * Min(s.radius / pad, 1.0f);

			auto row = [&](float y, float t, float shiftX, float shiftY)
			{
				(v++)->set(s.center.x - outer.x + shiftX, y + shiftY, u0, t, s.color);
				(v++)->set(s.center.x - (outer.x - dx), y, u1, t, s.color);
				(v++)->set(s.center.x + (outer.x - dx), y, u1, t, s.color);
				(v++)->set(s.center.x + outer.x - shiftX, y + shiftY, u0, t, s.color);
			};
			row(s.center.y - outer.y, v0, adjust, adjust);
			row(s.center.y - (outer.y - dy), v1, 0, 0);
			row(s.center.y + (outer.y - dy), v1, 0, 0);
			row(s.center.y + outer.y, v0, adjust, -adjust);
			// Mirror the corner diagonals and put the optional center last.
			static constexpr Index Order[]{
				0, 1, 5,  0, 5, 4,    1, 2, 5,  5, 2, 6,     2, 3, 6,   6, 3, 7,
				4, 5, 8,  8, 5, 9,                           6, 7, 10,  10, 7, 11,
				8, 9, 12, 12, 9, 13,  9, 10, 13, 13, 10, 14, 10, 11, 15, 10, 15, 14,
				5, 6, 10, 5, 10, 9,
			};
			for (Index k = 0; k < count; ++k)
			{
				*i++ = base + Order[k];
			}
			return count;
		}

		// Match both area and peak opacity of a disk smaller than the filter.
		// The quad's UV extent compensates for the scale of the reference disk.
		Index SoftDot(const Shadow& s, float ratio, const BufferCreatorFunc& allocate)
		{
			// Through z^6, the error in (1-exp(-z))/z is below 0.00006 for z <= 1.125.
			const float z = 0.5f * ratio * ratio;
			const float factor = 1 + z * (-0.5f + z * (1.0f / 6 + z * (-1.0f / 24 + z * (1.0f / 120 + z * (-1.0f / 720 + z / 5040)))));
			const float peak = z * factor;
			const float extent = s.radius + 0.5f * s.blur;
			const float width = (ratio + 3) * Arc::DotScale * std::sqrt(factor);
			constexpr float x = Arc::DotX + Atlas::CircleHeight / 2, y = Atlas::CircleY + Atlas::CircleHeight / 2;
			auto color = s.color;
			color.w *= peak;
			return BuildTexturedQuad(
			    allocate, FloatQuad::FromRect(s.center.x - extent, s.center.y - extent, 2 * extent, 2 * extent),
			    { (x - width) / Atlas::Width, (y - width) / Atlas::Height, (x + width) / Atlas::Width, (y + width) / Atlas::Height },
			    color);
		}

		// Alternate outer/inner vertices clockwise. When there is no inner circle,
		// one fan suffices. Large corners interpolate toward the half-plane profile
		// at their tangents. No per-vertex trig or reads from upload memory.
		Index RadialProfile(const Shadow& s, float ratio, bool circle, const BufferCreatorFunc& allocate)
		{
			using namespace Atlas;
			const float pad = s.blur * 0.5f;
			const float outer = s.radius + pad, inner = Max(s.radius - pad, 0.0f);
			// Cancel the leading mean radial error of the chords (angle² / 12).
			const int32 q = Clamp(static_cast<int32>(std::ceil(1.8f * std::sqrt(ratio + 3))), 4, MaxCircleQuarterSegments);
			const float correction = 1 + ChordError / (q * q);
			const int32 n = (q + (circle ? 0 : 1)) * 4;
			const bool band = inner > 0;
			const bool fan = s.fill || not band;
			const auto count = static_cast<Index>(n * (6 * band + 3 * fan));
			auto [v, i, base] = allocate(static_cast<uint16>(n * (1 + band) + fan), count);
			if (not v)
			{
				return 0;
			}

			const float u0 = 0.5f / Width;
			const float u1 = u0 + ((CircleWidth - 1.0f) / Width) * Min(1.0f, (ratio + 3) / 6);
			const float row = (ratio <= 3) ? ratio * (16.0f / 3) : (CircleHeight - 1 - 45 / ratio);
			const float vr = (CircleY + row + 0.5f) / Height, flat = (CircleY + CircleHeight - 0.5f) / Height;
			if (fan)
			{
				(v++)->set(s.center, u1, vr, s.color);
			}
			const Float2 corner = s.halfSize - Float2{ s.radius, s.radius };
			const auto arc = QuarterArcTable::GetUnitVectors(q);
			if (circle)
			{
				const int32 stride = (band ? 2 : 1) * q;
				auto quadrant = [&](Vertex2DWritePointer& out, Float2 dir)
				{
					(out++)->set(s.center + dir * (outer * correction), u0, vr, s.color);
					if (band)
					{
						(out++)->set(s.center + dir * (inner * correction), u1, vr, s.color);
					}
				};
				auto b = v + stride, c = v + 2 * stride, d = v + 3 * stride;
				for (const Float2 a : arc)
				{
					quadrant(v, a);
					quadrant(b, { -a.y, a.x });
					quadrant(c, -a);
					quadrant(d, { a.y, -a.x });
				}
			}
			else
			{
				for (int32 c = 0; c < 4; ++c)
				{
					const Float2 center = s.center + Corners[c] * corner;
					for (int32 j = 0; j <= q; ++j)
					{
						const Float2 a = (j < q) ? arc[j] : Float2{ 1, 0 };
						const bool endpoint = (j == 0 || j == q);
						const auto dir = RotateQuadrant(a, c) * (endpoint ? 1.0f : correction);
						const float t = endpoint ? flat : vr;
						(v++)->set(center + dir * outer, u0, t, s.color);
						(v++)->set(center + dir * inner, u1, t, s.color);
					}
				}
			}
			const Index start = base + fan;
			if (band)
			{
				for (int32 j = 0; j < n; ++j)
				{
					const auto a = static_cast<Index>(start + j * 2);
					const Index b = (j + 1 == n) ? start : a + 2;
					WriteQuad(i, a, b, a + 1, b + 1);
				}
			}
			if (fan)
			{
				const Index first = start + band;
				for (int32 j = 0; j < n; ++j)
				{
					const auto a = static_cast<Index>(first + j * (1 + band));
					*i++ = base;
					*i++ = a;
					*i++ = (j + 1 == n) ? first : a + 1 + band;
				}
			}

			return count;
		}

		// For radius/sigma >= 6. Each sector is a trapezoid with the same
		// affine UV map on both triangles. Reflect the tangent coordinate on
		// alternate sectors to share vertices across the seams.
		template <bool Octagon>
		Index DiskArc(const Shadow& s, float ratio, const BufferCreatorFunc& allocate)
		{
			// Keep the normalized tangential extent bounded as the radius grows.
			const int32 q = Octagon ? 2 : Max(3, static_cast<int32>(std::ceil(0.625f * std::sqrt(ratio))));
			const int32 n = 4 * q;
			const auto directions = Octagon ? std::span<const Float2>{} : QuarterArcTable::GetUnitVectors(2 * q);
			const float c = Octagon ? 0.923879533f : -directions[1].y;
			const float sn = Octagon ? 0.382683432f : directions[1].x;
			const auto count = static_cast<Index>(s.fill ? 9 * n : 6 * n);
			auto [v, i, base] = allocate(static_cast<uint16>(2 * n + s.fill), count);
			if (not v)
			{
				return 0;
			}

			// In sigma units, edge distance near the tangent is approximately
			// (x-R) + y^2/(2R). Scale y by 1/sqrt(R) and correct the curvature bias.
			const float shift = 0.5f * (1 / ratio - 1 / Arc::Radius);
			const float uOuter = ArcStart + (3 + shift - Arc::MinU) * ArcDU;
			const float uInner = ArcStart + ((ratio - 3) * c - ratio + shift - Arc::MinU) * ArcDU;
			const float scale = sn * ArcDV / std::sqrt(ratio);
			const float vOuter = (ratio + 3) * scale / c, vInner = (ratio - 3) * scale;
			const float outer = (s.radius + s.blur * 0.5f) / c, inner = s.radius - s.blur * 0.5f;
			// Axis-aligned sides keep the outer polygon inside the expanded bounds.
			auto sector = [&](int32 j, Float2 dir)
			{
				const float sign = (j & 1) ? 1.0f : -1.0f;
				(v++)->set(s.center + dir * outer, uOuter, ArcMiddle + sign * vOuter, s.color);
				(v++)->set(s.center + dir * inner, uInner, ArcMiddle + sign * vInner, s.color);
				const auto a = static_cast<Index>(base + 2 * j);
				const Index b = (j + 1 == n) ? base : a + 2;
				WriteQuad(i, a, b, a + 1, b + 1);
			};
			if constexpr (Octagon)
			{
				const Float2 oct[]{ { sn, -c }, { c, -sn }, { c, sn }, { sn, c }, { -sn, c }, { -c, sn }, { -c, -sn }, { -sn, -c } };
				for (int32 j = 0; j < n; ++j)
				{
					sector(j, oct[j]);
				}
			}
			else
			{
				int32 j = 0;
				for (int32 k = 1; k < 2 * q; k += 2)
				{
					sector(j++, directions[k]);
				}
				for (int32 k = 1; k < 2 * q; k += 2)
				{
					sector(j++, { -directions[k].y, directions[k].x });
				}
				for (int32 k = 1; k < 2 * q; k += 2)
				{
					sector(j++, -directions[k]);
				}
				for (int32 k = 1; k < 2 * q; k += 2)
				{
					sector(j++, { directions[k].y, -directions[k].x });
				}
			}
			if (s.fill)
			{
				v->set(s.center, ArcStart, ArcMiddle, s.color);
				const auto hub = static_cast<Index>(base + 2 * n);
				for (int32 j = 0; j < n; ++j)
				{
					*i++ = hub;
					*i++ = static_cast<Index>(base + 2 * j + 1);
					*i++ = static_cast<Index>((j + 1 == n) ? base + 1 : base + 2 * j + 3);
				}
			}

			return count;
		}

		// Both paths use paired endpoints on a straight and one fan per corner.
		// With stride 3 the hard contour occurs twice, with different UVs.
		template <int32 Stride>
		void RoundIndices(Index2DWritePointer i, Index base, int32 q, bool fill)
		{
			static_assert((Stride == 2) || (Stride == 3));
			constexpr Index inner = Stride - 1;
			const auto hubs = static_cast<Index>(base + Stride * 4 * (q + 1));
			Index p = base;
			for (int32 j = 0; j < 4; ++j)
			{
				const auto hub = static_cast<Index>(hubs + j);
				for (int32 k = 0; k < q; ++k, p += Stride)
				{
					WriteQuad(i, p, p + Stride, p + 1, p + Stride + 1);
					if (fill)
					{
						*i++ = hub;
						*i++ = p + inner;
						*i++ = p + Stride + inner;
					}
				}
				const Index next = (j == 3) ? base : p + Stride;
				WriteQuad(i, p, next, p + 1, next + 1);
				if (fill)
				{
					WriteQuad(i, p + inner, next + inner, hub, j == 3 ? hubs : hub + 1);
				}
				p += Stride;
			}
			if (fill)
			{
				WriteQuad(i, hubs, hubs + 1, hubs + 3, hubs + 2);
			}
		}

		// Shift the tangent toward the straight edge, fading out the
		// curvature adjustment there. A capsule can have no straight at all.
		Index RoundArc(const Shadow& s, float ratio, const BufferCreatorFunc& allocate)
		{
			// The half-angle entry uses a table of order 2q, at most 63.
			const int32 q = Clamp(static_cast<int32>(std::ceil(std::sqrt(ratio))), 4, MaxHalfAngleQuality), n = 4 * (q + 1);
			const auto count = static_cast<Index>(6 * n + s.fill * (3 * n + 18));
			auto [v, i, base] = allocate(static_cast<uint16>(2 * n + 4 * s.fill), count);
			if (not v)
			{
				return 0;
			}
			const float sigma = s.blur / 6;
			const auto a = QuarterArcTable::GetUnitVectors(2 * q)[1];
			const float c = -a.y, sn = a.x;
			const float bias = 0.5f * (1 / ratio - 1 / Arc::Radius);
			const float u = ArcStart + (ratio * (c - 1) + bias - Arc::MinU) * ArcDU;
			const float d = sn * ArcDV / std::sqrt(ratio);
			const Float2 half = s.halfSize - Float2{ s.radius, s.radius };
			const Float2 origins[]{ { half.x, -half.y }, half, { -half.x, half.y }, -half };
			const Float2 reach{ Min(0.375f * sigma, half.x), Min(0.375f * sigma, half.y) };
			const float factor = 0.5f * ArcDU / ratio;
			const float delta[]{ factor * Min(1.0f, half.x / sigma), factor * Min(1.0f, half.y / sigma) };
			const float outer = s.radius + s.blur * 0.5f, inner = s.radius - s.blur * 0.5f;
			const auto arcTable = QuarterArcTable::GetUnitVectors(q);
			float sign = -1;
			auto point = [&](Float2 center, Float2 dir, float adjust)
			{
				(v++)->set(center + dir * outer, u + 3 * c * ArcDU - adjust, ArcMiddle + sign * (ratio + 3) * d, s.color);
				(v++)->set(center + dir * inner, u - 3 * c * ArcDU - adjust, ArcMiddle + sign * (ratio - 3) * d, s.color);
			};

			for (int32 j = 0; j < 4; ++j)
			{
				const auto center = s.center + origins[j];
				point(s.center + (origins[j] - Normals[(j + 1) & 3] * reach), Normals[j], delta[j & 1]);
				for (int32 k = 1; k < q; ++k)
				{
					sign = -sign;
					point(center, RotateQuadrant(arcTable[k], j), 0);
				}
				sign = -sign;
				point(s.center + (origins[j] - Normals[j] * reach), Normals[(j + 1) & 3], delta[(j + 1) & 1]);
			}
			if (s.fill)
			{
				for (const auto xy : origins)
				{
					(v++)->set(s.center + xy, ArcStart, ArcMiddle, s.color);
				}
			}
			RoundIndices<2>(i, base, q, s.fill);

			return count;
		}

		// All distances in the atlas are measured in sigma = blur / 6.
		// A sector uses the half-angle entry of a table with at most 63 points.
		// Switch to the radial profile when the required tangential span grows
		// beyond the reference arc or when opposite sides of a disk overlap.
		Index Profile(const Shadow& s, const BufferCreatorFunc& allocate, float projected)
		{
			const float ratio = 6 * s.radius / s.blur;
			if (s.isDisk())
			{
				if (ratio <= 1.5f && projected >= 6)
				{
					return SoftDot(s, ratio, allocate);
				}
				if (ratio >= 6 && ratio <= 2400)
				{
					return ratio <= 18 ? DiskArc<true>(s, ratio, allocate) : DiskArc<false>(s, ratio, allocate);
				}
				return RadialProfile(s, ratio, true, allocate);
			}
			if (ratio > 1800)
			{
				return RadialProfile(s, ratio, false, allocate);
			}
			if (ratio > 9)
			{
				return RoundArc(s, ratio, allocate);
			}
			if (s.radius == 0 && s.halfExtent() < s.blur * 0.5f)
			{
				return ThinRect(s, allocate);
			}
			return CornerPatches(s, Atlas::Tile(ratio), allocate);
		}

		// Map the inside boundary to Phi^{-1}(1 - t/2), with a smooth
		// polynomial approximation capped at the 3-sigma extent of the LUT.
		// Its derivative at t=1 has magnitude sqrt(pi/2).
		float InsideShift(float t)
		{
			const float z = 1 - t;
			const float z2 = z * z;
			return z * (1.2533f + z2 * (0.2f + 0.3f * z2 + 1.2467f * z2 * z2 * z2));
		}

		// Split the outside of the square at the inner ends of the corner patches.
		// This keeps the 2D corner product even when the sample lies past the
		// diagonal of a triangle. The outside uses alpha t, the inside remaps
		// the CDF so the center of the edge approaches 1 as t falls to zero.
		enum class CornerType
		{
			Square,
			Clipped,
			Rounded
		};

		template <CornerType Type>
		Index MicroRect(const Shadow& s, float blur, float t, const BufferCreatorFunc& allocate)
		{
			constexpr bool clipped = Type == CornerType::Clipped;
			constexpr bool rounded = Type == CornerType::Rounded;
			constexpr bool compact = Type == CornerType::Square;
			const float pad = blur * 0.5f;
			const auto bounds = s.bounds();
			constexpr float edge = Atlas::Guard + 0.5f;
			constexpr float mid = edge + (Atlas::Side - 1) * 0.5f;
			constexpr float full = edge + (Atlas::Side - 1);
			constexpr float step = (Atlas::Side - 1) / 6.0f;
			const float shift = InsideShift(t);
			const float start = mid + step * shift;
			constexpr Index stride = rounded ? 16 : (compact ? 10 : 12);
			constexpr Index count = (rounded ? 198 : (compact ? 126 : 150));
			auto [v, i, base] = allocate(4 * stride, count);
			if (not v)
			{
				return 0;
			}
			auto color = s.color;
			color.w *= t;

			const Float2 corners[]{ { bounds.right, bounds.top },
				                    { bounds.right, bounds.bottom },
				                    { bounds.left, bounds.bottom },
				                    { bounds.left, bounds.top } };
			const Float2 scales{ 1.0f / Atlas::Width, 1.0f / Atlas::Height };
			// When the inner ring collapses on one axis, fold at the center
			// and subtract the contribution of the opposite edge at each knot.
			struct AxisWeights
			{
				float extent = 1, center = 1, side = 1, outer = 1;
			};
			auto weights = [&](float half) -> AxisWeights
			{
				if (not clipped || half >= pad)
				{
					return {};
				}
				const float z = 3 * half / pad;
				const auto& phi = Atlas::GetGaussian();
				return { half / pad, static_cast<float>(1 - phi(-z) / phi(z)),
					static_cast<float>(1 - 2 * phi(-2 * z)), static_cast<float>(1 - phi(-3 - 2 * z) / phi(-3)) };
			};
			const auto wx = weights(s.halfSize.x), wy = weights(s.halfSize.y);
			for (Index k = 0; k < 4; ++k)
			{
				const Float2 a = Corners[k];
				const Float2 p = corners[k];
				const Float2 dx{ a.x * pad, 0 }, dy{ 0, a.y * pad };
				const bool odd = k & 1;
				const Float2 u = odd ? Float2{ 0, 1 } : Float2{ 1, 0 }, w{ u.y, u.x };
				const auto x = odd ? dy : dx, y = odd ? dx : dy;
				auto vertex = [&](Float2 pos, float a0, float b0, const Float4& c)
				{
					(v++)->set(pos, (u * a0 + w * b0) * scales, c);
				};
				const auto aX = odd ? wy : wx, aY = odd ? wx : wy;
				const Float2 ix = x * aX.extent, iy = y * aY.extent;
				const float ex = mid + (full - mid) * aX.extent, ey = mid + (full - mid) * aY.extent;
				const float fx = start + (full - start) * aX.extent, fy = start + (full - start) * aY.extent;
				auto weighted = [=](Float4 c, float weight, bool inside = false)
				{
					if constexpr (clipped)
					{
						c.w *= inside ? 1 + t * (weight - 1) : weight;
					}
					return c;
				};
				const float r = rounded ? s.radius / pad : 0.0f;
				const float d = (1 - 0.70710678f) * r;
				const auto tip = p - (x + y) * d;
				vertex(p - ix + y, ex, edge, weighted(color, aX.center * aY.outer));
				if constexpr (not compact)
				{
					vertex(p + y, mid, edge, weighted(color, aX.side * aY.outer));
				}
				vertex(p + x + y, edge, edge, weighted(color, aX.outer * aY.outer));
				if constexpr (not compact)
				{
					vertex(p + x, edge, mid, weighted(color, aX.outer * aY.side));
				}
				vertex(p + x - iy, edge, ey, weighted(color, aX.outer * aY.center));
				vertex(p - ix, ex, mid, weighted(color, aX.center * aY.side));
				vertex(tip, mid + (full - mid) * d, mid + (full - mid) * d, weighted(color, aX.side * aY.side));
				vertex(p - iy, mid, ey, weighted(color, aX.side * aY.center));
				vertex(tip, start + (full - start) * d, start + (full - start) * d, weighted(s.color, aX.side * aY.side, true));
				vertex(p - ix, fx, start, weighted(s.color, aX.center * aY.side, true));
				vertex(p - iy, start, fy, weighted(s.color, aX.side * aY.center, true));
				vertex(p - ix - iy, fx, fy, weighted(s.color, aX.center * aY.center, true));
				if constexpr (rounded)
				{
					vertex(p - x * r, mid + (full - mid) * r, mid, color);
					vertex(p - y * r, mid, mid + (full - mid) * r, color);
					vertex(p - x * r, start + (full - start) * r, start, s.color);
					vertex(p - y * r, start, start + (full - start) * r, s.color);
				}
				// Vertices per corner are ordered as outer rim, hard edge (outside),
				// hard edge (inside), core, then optional rounded tangents.
				const Index a0 = base + stride * k, a1 = base + stride * ((k + 1) & 3);
				auto quad = [&](Index a, Index b, Index c, Index d)
				{
					*i++ = a;
					*i++ = b;
					*i++ = c;
					*i++ = a;
					*i++ = c;
					*i++ = d;
				};
				// With constant outer alpha, both outer midpoints lie on the
				// same lines in position and UV. Join adjacent triangles there.
				if constexpr (compact)
				{
					quad(a0, a0 + 1, a0 + 4, a0 + 3);
					quad(a0 + 4, a0 + 1, a0 + 2, a0 + 5);
					quad(a0 + 7, a0 + 6, a0 + 8, a0 + 9);
					quad(a0 + 2, a1, a1 + 3, a0 + 5);
					quad(a0 + 8, a1 + 7, a1 + 9, a0 + 9);
				}
				else
				{
					if constexpr (rounded)
					{
						quad(a0, a0 + 1, a0 + 12, a0 + 5);
						quad(a0 + 1, a0 + 2, a0 + 6, a0 + 12);
						quad(a0 + 2, a0 + 3, a0 + 13, a0 + 6);
						quad(a0 + 13, a0 + 3, a0 + 4, a0 + 7);
						quad(a0 + 9, a0 + 14, a0 + 8, a0 + 11);
						quad(a0 + 8, a0 + 15, a0 + 10, a0 + 11);
					}
					else
					{
						quad(a0, a0 + 1, a0 + 6, a0 + 5);
						quad(a0 + 1, a0 + 2, a0 + 3, a0 + 6);
						quad(a0 + 6, a0 + 3, a0 + 4, a0 + 7);
						quad(a0 + 9, a0 + 8, a0 + 10, a0 + 11);
					}
					quad(a0 + 4, a1, a1 + 5, a0 + 7);
					quad(a0 + 10, a1 + 9, a1 + 11, a0 + 11);
				}
			}
			const Index core = base + (compact ? 9 : 11);
			*i++ = core;
			*i++ = core + stride;
			*i++ = core + 2 * stride;
			*i++ = core;
			*i++ = core + 2 * stride;
			*i++ = core + 3 * stride;

			return count;
		}

		// If the arc cannot span the sector, sample a one-dimensional edge.
		// Bilinear filtering across the three columns yields t * Phi outside
		// and (1 - t) + t * Phi inside. Duplicate the contour at the UV seam.
		Index MicroRoundEdges(const Shadow& s, int32 q, float blur, float t, const BufferCreatorFunc& allocate)
		{
			const int32 n = 4 * (q + 1);
			const auto count = static_cast<Index>(15 * n);
			auto [v, i, base] = allocate(static_cast<uint16>(4 * n + 1), count);
			if (not v)
			{
				return 0;
			}
			const float pad = 0.5f * blur;
			const float uOut = (Atlas::EdgeX + 0.5f + t) / Atlas::Width;
			const float uIn = (Atlas::EdgeX + 2.5f - t) / Atlas::Width;
			// Suppress the large-radius expansion as the inner arc collapses.
			const float correction = (s.radius * ChordError / (q * q) - blur * blur / (72 * Max(s.radius, pad))) / pad;
			const auto bounds = s.bounds();
			const Float2 corners[]{ { bounds.right, bounds.top },
				                    { bounds.right, bounds.bottom },
				                    { bounds.left, bounds.bottom },
				                    { bounds.left, bounds.top } };
			const auto table = GetCircleContour(q);
			for (int32 j = 0; j < 4; ++j)
			{
				const auto origin = corners[j] - Corners[j] * s.radius;
				for (int32 h = 0; h <= q; ++h)
				{
					const auto dir = RotateQuadrant(h == q ? Float2{ 1, 0 } : table[h], j);
					const auto p = origin + dir * s.radius;
					const auto inner = s.radius < pad ? corners[j] - Corners[j] * pad : origin + dir * (s.radius - pad);
					const float offset = ((h == 0 || h == q) ? 0.0f : correction);
					const float mid = (EdgeMiddle + offset * EdgeSpan);
					(v++)->set(origin + dir * (s.radius + pad), uOut, mid - EdgeSpan, s.color);
					(v++)->set(p, uOut, mid, s.color);
					(v++)->set(p, uIn, mid, s.color);
					(v++)->set(inner, uIn, mid + EdgeSpan, s.color);
				}
			}
			v->set(s.center, uIn, EdgeMiddle + EdgeSpan, s.color);

			const auto hub = static_cast<Index>(base + 4 * n);
			for (int32 k = 0; k < n; ++k)
			{
				const auto a = static_cast<Index>(base + 4 * k);
				const Index b = (k + 1 == n) ? base : a + 4;
				WriteQuad(i, a, b, a + 1, b + 1);
				WriteQuad(i, a + 2, b + 2, a + 3, b + 3);
				*i++ = hub;
				*i++ = a + 3;
				*i++ = b + 3;
			}
			return count;
		}

		// The inner strip and fan share an affine mapping. Extend the sector
		// to its center, clamping beyond V = 1 to the last opaque row.
		template <bool Disk>
		Index MicroArc(const Shadow& s, int32 q, float blur, float t, const BufferCreatorFunc& allocate)
		{
			const float ratio = 6 * s.radius / blur;
			const bool curved = (ratio >= 6 && ratio < 8.0f * q * q);
			if ((not Disk) && (not curved))
			{
				return MicroRoundEdges(s, q, blur, t, allocate);
			}

			const int32 n = 4 * (q + (Disk ? 0 : 1));
			const auto count = static_cast<Index>(9 * n + (Disk ? 0 : 18));
			auto [v, i, base] = allocate(static_cast<uint16>(3 * n + (Disk ? 1 : 4)), count);
			if (not v)
			{
				return 0;
			}

			const float pad = 0.5f * blur;
			Float2 outer, edge, inside, center;
			Float2 outerStep{}, edgeStep{}, insideStep{};
			auto faded = s.color;
			if (curved)
			{
				const Float2 a = (q <= MaxHalfAngleQuality) ? QuarterArcTable::GetUnitVectors(2 * q)[1]
					: ExtraHalfAngles[q - MaxHalfAngleQuality - 1];
				const float sn = a.x, c = -a.y;
				const float bias = 0.5f * (1 / ratio - 1 / Arc::Radius);
				const float slope = sn / std::sqrt(ratio);
				// The sampled arc follows the same compensated chord as the fill.
				const float x = ratio * (c * CircleContourScale(q)) - ratio + bias;
				edge = { ArcStart + (x - Arc::MinU) * ArcDU, ArcMiddle };
				outer = { (edge.x + 3 * c * ArcDU), edge.y };
				outerStep.y = (ratio + 3) * slope * ArcDV;
				edgeStep.y = ratio * slope * ArcDV;
				faded.w *= t;

				const float shift = InsideShift(t), factor = Max(0.0f, 1 - shift / 3);
				auto inward = [=](float normal)
				{
					constexpr float u = (Atlas::Width - Atlas::CircleHeight * 0.5f) / Atlas::Width;
					const float row = Arc::InsideRow + 0.5f + Atlas::CircleY;
					return Float2{ u, (row + (shift - factor * normal) / Atlas::EdgeStep) / Atlas::Height };
				};
				inside = inward(x);
				center = inward(bias - ratio);
				insideStep.x = ratio * slope * std::sqrt(factor) * ((Atlas::CircleHeight - 1) / (2 * Arc::MaxV * Atlas::Width));
			}
			else
			{
				const float correction = (s.radius * ChordError / (q * q) - blur * blur / (72 * s.radius)) / pad;

				edge = { (Atlas::EdgeX + 0.5f + t) / Atlas::Width, EdgeMiddle + correction * EdgeSpan };
				outer = { edge.x, edge.y - EdgeSpan };
				inside = { (Atlas::EdgeX + 2.5f - t) / Atlas::Width, edge.y };
				center = { inside.x, inside.y + (s.radius / pad) * EdgeSpan };
			}

			float sign = -1;
			auto point = [&](Float2 origin, Float2 dir)
			{
				const Float2 p = origin + dir * s.radius;
				(v++)->set(origin + dir * (s.radius + pad), outer + outerStep * sign, faded);
				(v++)->set(p, edge + edgeStep * sign, faded);
				(v++)->set(p, inside + insideStep * sign, s.color);
			};

			const auto table = GetCircleContour(q);
			// Fold the quadrant into each loop. A runtime lookup would spill all
			// four rotations to the stack at every vertex. Flip only on curves.
			auto quadrant = [&] SIV3D_ALWAYS_INLINE (int32 j, Float2 origin)
			{
				for (const Float2 p : table)
				{
					point(origin, RotateQuadrant(p, j));
					sign = -sign;
				}
				if constexpr (not Disk)
				{
					point(origin, Normals[(j + 1) & 3]);
				}
			};

			if constexpr (Disk)
			{
				quadrant(0, s.center);
				quadrant(1, s.center);
				quadrant(2, s.center);
				quadrant(3, s.center);
				v->set(s.center, center, s.color);

				const auto hub = static_cast<Index>(base + 3 * n);
				auto sector = [&](Index k, Index next)
				{
					WriteQuad(i, k, next, k + 1, next + 1);
					*i++ = hub;
					*i++ = k + 2;
					*i++ = next + 2;
				};
				for (int32 k = base; k < hub - 3; k += 3)
				{
					sector(static_cast<Index>(k), static_cast<Index>(k + 3));
				}
				sector(hub - 3, base);
			}
			else
			{
				// Use the hard fill's rounding order, including coincident centers on capsules.
				const auto b = s.bounds();
				const float left = b.left + s.radius, top = b.top + s.radius;
				const float right = Max(left, b.right - s.radius), bottom = Max(top, b.bottom - s.radius);
				const Float2 centers[]{ { right, top }, { right, bottom }, { left, bottom }, { left, top } };
				quadrant(0, centers[0]);
				quadrant(1, centers[1]);
				quadrant(2, centers[2]);
				quadrant(3, centers[3]);
				for (Float2 p : centers)
				{
					(v++)->set(p, center, s.color);
				}
				RoundIndices<3>(i, base, q, true);
			}
			return count;
		}

		// A subpixel disk or capsule has no room for an inner strip. Blend the
		// original silhouette with a softened copy in one reservation. Both
		// builders report their sizes before writing, so neither needs a dry run.
		Index Overlap(const Shadow& s, float blur, float t, float scale, float join, const BufferCreatorFunc& allocate)
		{
			Shadow soft = s;
			soft.blur = blur;
			soft.color.w *= t;
			if (not s.fill)
			{
				return Profile(soft, allocate, join);
			}

			Index hardCount = 0;
			const auto reserveSoft = [&](uint16 softVertices, uint32 softIndices)
			{
				Vertex2DBufferPointer suffix{};
				const auto reserveBoth = [&](uint16 vertices, uint32 indices)
				{
					const auto buffer = allocate(vertices + softVertices, indices + softIndices);
					if (buffer.pVertex)
					{
						suffix = { buffer.pVertex + vertices, buffer.pIndex + indices,
							       static_cast<Index>(buffer.indexOffset + vertices) };
					}
					return buffer;
				};
				Float4 color = s.color;
				color.w *= 1 - t;
				constexpr FloatRect white{ 1, 1, 1, 1 };
				if (s.isDisk())
				{
					hardCount = BuildTexturedCircle(reserveBoth, Circle{ s.center, s.radius }, white, color, scale);
				}
				else
				{
					const auto bounds = s.bounds();
					if (bounds.left == bounds.right || bounds.top == bounds.bottom)
					{
						return allocate(softVertices, softIndices);
					}
					hardCount =
					    BuildTexturedRoundRect(reserveBoth, bounds, 2 * s.halfSize.x, 2 * s.halfSize.y, s.radius, white, color, scale);
				}
				return suffix;
			};
			const Index softCount = Profile(soft, reserveSoft, join);
			return hardCount + softCount;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	BuildShadow
	//
	////////////////////////////////////////////////////////////////

	Vertex2D::IndexType BuildShadow(const BufferCreatorFunc& bufferCreator, const Float2& center, const Float2& halfSize,
		const float radius, const float blur, const Float4& color, const bool fill,
		const float rasterScaling, const float minScaling, const MSAASampleCount sampleCount)
	{
		if (blur <= 0 || halfSize.x <= 0 || halfSize.y <= 0)
		{
			return 0;
		}

		const Shadow s{ center, halfSize, radius, blur, fill, color };
		const float projected = blur * minScaling;
		if (projected >= 3)
		{
			return Profile(s, bufferCreator, projected);
		}

		// Below a few pixels the shader samples at the pixel center while
		// MSAA covers the individual samples. Retain the hard contour and
		// gradually introduce a fixed-width soft profile. Limit its width
		// along the longer projected axis and on small shapes.
		const bool msaa = sampleCount != MSAASampleCount::NoMSAA;
		const float projection = msaa ? minScaling : rasterScaling;
		if (projection <= 0)
		{
			return 0;
		}

		const bool fourSamples = sampleCount == MSAASampleCount::X4MSAA;
		float join = msaa ? 1.625f : 0.625f;
		if (fourSamples)
		{
			const float extent = 1.5f * s.halfExtent() * minScaling;
			join = Clamp(Min(3 * minScaling / rasterScaling, extent), 1.625f, 3.0f);
		}
		const float width = msaa ? projected : (blur * rasterScaling);
		if (width >= join)
		{
			return Profile(s, bufferCreator, projected);
		}

		const float fraction = width / join;
		// Fit to the visible halo after covering the shadow with its opaque body.
		const float gain = 0.68f + (join - 1.625f) * (0.19f / 1.375f);
		const float f2 = fraction * fraction;
		const float weight = msaa ? fraction * (gain + (1 - gain) * f2 * f2) : fraction;
		const float softBlur = join / projection;
		if (not fill || s.halfExtent() < 0.5f * softBlur)
		{
			if (fill && radius == 0)
			{
				return MicroRect<CornerType::Clipped>(s, softBlur, weight, bufferCreator);
			}
			return Overlap(s, softBlur, weight, rasterScaling, join, bufferCreator);
		}
		if (radius == 0)
		{
			return MicroRect<CornerType::Square>(s, softBlur, weight, bufferCreator);
		}
		const int32 quality = CalculateCircleQuality(radius * rasterScaling);
		if (s.isDisk())
		{
			return MicroArc<true>(s, quality, softBlur, weight, bufferCreator);
		}
		if (radius < (fourSamples ? 0.25f : 0.12f) * softBlur && quality == 2)
		{
			return MicroRect<CornerType::Rounded>(s, softBlur, weight, bufferCreator);
		}
		return MicroArc<false>(s, quality, softBlur, weight, bufferCreator);
	}

	////////////////////////////////////////////////////////////////
	//
	//	BuildRotatedShadow
	//
	////////////////////////////////////////////////////////////////

	Vertex2D::IndexType BuildRotatedShadow(const BufferCreatorFunc& bufferCreator, Array<Vertex2D>& scratch,
		const Float2& center, const Float2& halfSize, const Float2& axis, const float radius, const float blur, const Float4& color,
		const bool fill, const float rasterScaling, const float minScaling, const MSAASampleCount sampleCount)
	{
		// Every shadow profile reserves one contiguous range, even for overlapping passes.
		// Indices can go directly to the upload buffer. Rotate only the CPU-side vertices.
		Vertex2DWritePointer dst{};
		uint16 count = 0;
		const auto reserve = [&](const uint16 vertices, const uint32 indices)
		{
			if (scratch.size() < vertices)
			{
				scratch.resize(vertices);
			}
			auto buffer = bufferCreator(vertices, indices);
			if (buffer.pVertex)
			{
				dst = buffer.pVertex;
				count = vertices;
				buffer.pVertex = scratch.data();
			}
			return buffer;
		};

		const auto indexCount = BuildShadow(reserve, {}, halfSize, radius, blur, color, fill, rasterScaling, minScaling, sampleCount);
		const Mat3x2 transform{ axis.x, axis.y, -axis.y, axis.x, center.x, center.y };
		for (uint16 i = 0; i < count; ++i)
		{
			const auto& v = scratch[i];
			dst[i].set(transform.transformPoint(v.pos), v.tex, v.color);
		}
		return indexCount;
	}
}
