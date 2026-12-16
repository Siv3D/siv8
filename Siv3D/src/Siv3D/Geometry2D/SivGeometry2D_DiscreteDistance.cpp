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

# include <array>
# include <cmath>
# include <memory>
# include <span>
# include <utility>
# include <Siv3D/Geometry2D/DiscreteDistance.hpp>
# include <Siv3D/MathConstants.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d
{
	namespace Geometry2D
	{
		//////////////////////////////////////////////////
		//
		//	DiscreteFrechetDistance
		//
		//////////////////////////////////////////////////

		double DiscreteFrechetDistance(const LineString& a, const LineString& b)
		{
			if (a.isEmpty() || b.isEmpty())
			{
				return Math::Inf;
			}

			// Keep one row along the shorter path. Neither path changes direction.
			std::span<const Vec2> rows{ a };
			std::span<const Vec2> columns{ b };
			if (rows.size() < columns.size())
			{
				std::swap(rows, columns);
			}

			std::array<double, 32> local;
			const auto storage = ((local.size() < columns.size()) ? std::make_unique_for_overwrite<double[]>(columns.size()) : nullptr);
			const std::span<double> row{ (storage ? storage.get() : local.data()), columns.size() };

			row[0] = rows.front().distanceFromSq(columns.front());
			for (size_t j = 1; j < columns.size(); ++j)
			{
				row[j] = Max(row[j - 1], rows.front().distanceFromSq(columns[j]));
			}

			for (const Vec2 p : rows.subspan(1))
			{
				double diagonal = row[0];
				row[0] = Max(diagonal, p.distanceFromSq(columns.front()));

				for (size_t j = 1; j < columns.size(); ++j)
				{
					// Save the previous row's value before overwriting it.
					const double above = row[j];
					row[j] = Max(Min(above, diagonal, row[j - 1]), p.distanceFromSq(columns[j]));
					diagonal = above;
				}
			}

			return std::sqrt(row.back());
		}

		//////////////////////////////////////////////////
		//
		//	DiscreteHausdorffDistance
		//
		//////////////////////////////////////////////////

		double DiscreteHausdorffDistance(const LineString& a, const LineString& b)
		{
			if (a.isEmpty() || b.isEmpty())
			{
				return Math::Inf;
			}

			// Start with 1 to 4 vertices so the rest form complete groups of four.
			const size_t prefixSize = (1 + ((b.size() - 1) % 4));
			double maxSq = 0.0;
			for (const Vec2 p : a)
			{
				double minSq = p.distanceFromSq(b.front());
				for (size_t j = 1; j < prefixSize; ++j)
				{
					minSq = Min(minSq, p.distanceFromSq(b[j]));
				}

				// Once a match is within maxSq, this vertex cannot increase the result.
				for (size_t j = prefixSize; (j < b.size()) && (maxSq < minSq); j += 4)
				{
					const double d01 = Min(p.distanceFromSq(b[j]), p.distanceFromSq(b[j + 1]));
					const double d23 = Min(p.distanceFromSq(b[j + 2]), p.distanceFromSq(b[j + 3]));
					minSq = Min(minSq, Min(d01, d23));
				}

				maxSq = Max(maxSq, minSq);
			}

			return std::sqrt(maxSq);
		}
	}
}
