//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "ShadowTexture.hpp"
# include <algorithm>
# include <cmath>
# include <iterator>
# include <Siv3D/MathConstants.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d::ShadowTexture
{
	namespace
	{
		constexpr double InvSqrtTwoPi = 0.3989422804014327;

		[[nodiscard]]
		double Phi(const double z) noexcept
		{
			return (0.5 * std::erfc(-z * (1.0 / Math::Sqrt2)));
		}

		[[nodiscard]]
		Color White(const double coverage) noexcept
		{
			const uint8 alpha = static_cast<uint8>(Clamp(coverage, 0.0, 1.0) * 255 + 0.5);
			return Color{ alpha, alpha };
		}

		// Convolve an infinite quadrant, then subtract the area removed by rounding.
		// Substituting y = r(1 - sin(a)) avoids the singularity at the tangent.
		void WriteCorner(Color* dst, const int32 side, double radius, const Gaussian& cdf)
		{
			static constexpr int32 MaxSide = []()
			{
				int32 largest = 0;
				for (int32 i = 0; i <= Last; ++i)
				{
					largest = Max(largest, Layout(i).side);
				}
				return largest;
			}();
			double x[MaxSide], edge[MaxSide], mask[MaxSide][MaxSide];

			// For the coarser profiles, subtract the variance of the linear filter.
			const double step = (Span(radius) / (side - 1));
			const double scale = ((radius >= 3.75) ? (1.0 / std::sqrt(1.0 - step * step / 6)) : 1.0);
			radius *= scale;
			for (int32 i = 0; i < side; ++i)
			{
				x[i] = ((step * i - 3) * scale);
				edge[i] = cdf(x[i]);
			}
			for (int32 j = 0; j < side; ++j)
			{
				for (int32 i = 0; i < side; ++i)
				{
					mask[j][i] = (edge[i] * edge[j]);
				}
			}

			constexpr int32 Strips = 24;
			constexpr double AngleStep = (Math::HalfPi / Strips);
			for (int32 k = 0; (k < Strips) && (0.0 < radius); ++k)
			{
				const double angle = ((k + 0.5) * AngleStep);
				const double height = (radius * std::cos(angle));
				const double width = (radius - height);
				const double y = (radius * (1.0 - std::sin(angle)));
				double strip[MaxSide];
				for (int32 i = 0; i < side; ++i)
				{
					strip[i] = (edge[i] - cdf(x[i] - width));
				}
				for (int32 j = 0; j < side; ++j)
				{
					const double d = (y - x[j]);
					const double weight = (InvSqrtTwoPi * height * AngleStep * std::exp(-0.5 * d * d));
					for (int32 i = 0; i < side; ++i)
					{
						mask[j][i] -= (weight * strip[i]);
					}
				}
			}

			// Average both integration directions for exact reflection symmetry.
			for (int32 j = 0; j < side; ++j)
			{
				for (int32 i = 0; i <= j; ++i)
				{
					const Color color = White((mask[j][i] + mask[i][j]) * 0.5);
					dst[j * Width + i] = color;
					dst[i * Width + j] = color;
				}
			}

			// Match the straight edge at the inner ends of shortened patches.
			if (1.5 < radius)
			{
				for (int32 i = 0; i < (side - 1); ++i)
				{
					const Color color = White(edge[i]);
					dst[i * Width + side - 1] = color;
					dst[(side - 1) * Width + i] = color;
				}
			}
			dst[(side - 1) * (Width + 1)] = Color{ 255 };
		}

		// Under MSAA the pixel center may lie outside the triangle. Extend each
		// tile's border so extrapolated UVs still sample the same profile.
		void ExtendBorder(Color* tile, const int32 side, const int32 guard)
		{
			const int32 pitch = (side + 2 * guard);
			for (int32 y = guard; y < (guard + side); ++y)
			{
				Color* row = (tile + y * Width);
				std::fill_n(row, guard, row[guard]);
				std::fill_n(row + guard + side, guard, row[guard + side - 1]);
			}
			for (int32 y = 0; y < guard; ++y)
			{
				std::copy_n(tile + guard * Width, pitch, tile + y * Width);
				std::copy_n(tile + (guard + side - 1) * Width, pitch, tile + (guard + side + y) * Width);
			}
		}

		// Integrate symmetric disk chords. Columns run from -3 to +3 sigma
		// inward from the edge, continuing across the center of small disks.
		void WriteDisk(Color* dst, const double radius, const Gaussian& cdf)
		{
			constexpr int32 Strips = 12;
			constexpr double AngleStep = (Math::HalfPi / Strips);
			const double limit = Min(radius, 8.0);
			double values[CircleWidth]{};
			for (int32 k = 0; k < Strips; ++k)
			{
				const double angle = ((k + 0.5) * AngleStep);
				const double y = (limit * std::sin(angle));
				const double half = std::sqrt(radius * radius - y * y);
				const double weight = (std::exp(-0.5 * y * y) * std::cos(angle) * limit * AngleStep * (2 * InvSqrtTwoPi));
				for (int32 i = 0; i < CircleWidth; ++i)
				{
					const double p = (radius + 3 - 6.0 * i / (CircleWidth - 1));
					values[i] += ((cdf(half - p) - cdf(-half - p)) * weight);
				}
			}
			for (int32 i = 0; i < CircleWidth; ++i)
			{
				dst[i] = White(values[i]);
			}
		}

		void WriteProfiles(Color* rows, const Gaussian& cdf)
		{
			// Linear spacing up to 3 sigma, then uniform steps in curvature.
			// The last row is the straight-edge limit.
			constexpr int32 LastRow = (CircleHeight - 1);
			for (int32 y = 0; y < LastRow; ++y)
			{
				const double radius = ((y <= 16) ? (3.0 * y / 16) : (45.0 / (LastRow - y)));
				WriteDisk(rows + y * Width, radius, cdf);
			}
			for (int32 x = 0; x < CircleWidth; ++x)
			{
				rows[LastRow * Width + x] = White(cdf(6.0 * x / (CircleWidth - 1) - 3));
			}
			for (int32 y = 0; y < CircleHeight; ++y)
			{
				Color* row = (rows + y * Width);
				std::fill_n(row + CircleWidth, Width - CircleWidth, row[CircleWidth - 1]);

				// A bilinear sample blends the blurred edge with transparent or
				// opaque white on the outside or inside of the solid contour.
				row[EdgeX] = Color{ 0, 0 };
				row[EdgeX + 1] = White(Phi((y - EdgeRow) * 0.3));
				row[EdgeX + 2] = Color{ 255 };
			}
		}

		[[nodiscard]]
		float SampleProfile(const Color* profile, const float t) noexcept
		{
			const int32 i = Min(static_cast<int32>(t), (CircleWidth - 2));
			const float a = profile[i].a;
			const float b = profile[i + 1].a;
			return (a + (b - a) * (t - i));
		}

		// Normalize a reference disk by its peak and width. Matching both peak
		// and area gives a width scale of radius / sqrt(2 * peak).
		void WriteDot(Color* rows)
		{
			constexpr float DotRadius = (3.0f * Arc::DotRow / 16);
			constexpr float Center = ((CircleHeight - 1) * 0.5f);
			const float peak = -std::expm1(-0.5f * DotRadius * DotRadius);
			const float step = ((1.0f / Arc::DotScale) * DotRadius / std::sqrt(2 * peak));
			const Color* profile = (rows + Arc::DotRow * Width);
			for (int32 y = 0; y < CircleHeight; ++y)
			{
				for (int32 x = 0; x < CircleHeight; ++x)
				{
					const float d = (step * std::hypot(x - Center, y - Center));
					const float t = ((DotRadius + 3 - d) * ((CircleWidth - 1) / 6.0f));
					const float value = ((t <= 0) ? 0.0f : (SampleProfile(profile, t) / (255 * peak)));
					rows[y * Width + Arc::DotX + x] = White(value);
				}
			}
		}

		[[nodiscard]]
		float SampleArc(const Color* profile, const float p, const float v) noexcept
		{
			const float d = (Arc::Radius - std::sqrt(p * p + Arc::Radius * v * v));
			const float t = (Clamp((d + 3) / 6, 0.0f, 1.0f) * (CircleWidth - 1));
			return SampleProfile(profile, t);
		}

		void WriteArcs(Color* rows)
		{
			const Color* profile = (rows + Arc::Row * Width);
			for (int32 y = 0; y < Arc::Height; ++y)
			{
				Color* dst = (rows + y * Width + Arc::Start + Arc::Guard);
				const float v = (Arc::MaxV * (2 * y - (Arc::Height - 1)) / (Arc::Height - 1));
				for (int32 x = 0; x < Arc::Width; ++x)
				{
					const float u = (Arc::MinU + (Arc::MaxU - Arc::MinU) * x / (Arc::Width - 1));
					const uint8 alpha = static_cast<uint8>(SampleArc(profile, Arc::Radius + u, v) + 0.5f);
					dst[x] = Color{ alpha, alpha };
				}
				std::fill_n(dst - Arc::Guard, Arc::Guard, dst[0]);
				std::fill_n(dst + Arc::Width, Arc::Guard, dst[Arc::Width - 1]);
			}

			// For a center fan, point the normal down. Clamp addressing repeats
			// the opaque bottom row all the way to the center.
			Color* compact = (rows + Width - CircleHeight);
			for (int32 y = 0; y < (CircleHeight - 1); ++y)
			{
				const float p = (Arc::Radius + (Arc::InsideRow - y) * EdgeStep);
				for (int32 x = 0; x < CircleHeight; ++x)
				{
					const float v = (Arc::MaxV * (2 * x - (CircleHeight - 1)) / (CircleHeight - 1));
					compact[y * Width + x] = White(SampleArc(profile, p, v) / 255);
				}
			}
			std::fill_n(compact + (CircleHeight - 1) * Width, CircleHeight, Color{ 255 });
		}
	}

	Gaussian::Gaussian() noexcept
	{
		for (int32 i = 0; i < std::ssize(m_table); ++i)
		{
			m_table[i] = Phi((i - 512) / 64.0);
		}
	}

	const Gaussian& GetGaussian() noexcept
	{
		static const Gaussian cdf;
		return cdf;
	}

	Image Generate()
	{
		Image image{ Width, Height, Color{ 0, 0 } };
		const Gaussian& cdf = GetGaussian();
		for (int32 tile = 0; tile <= Last; ++tile)
		{
			const Region region = Layout(tile);
			Color* dst = (image[region.y] + region.x);
			WriteCorner(dst + region.guard * (Width + 1), region.side, Radius(tile), cdf);
			ExtendBorder(dst, region.side, region.guard);
		}

		Color* rows = image[CircleY];
		WriteProfiles(rows, cdf);
		WriteDot(rows);
		WriteArcs(rows);
		return image;
	}
}
