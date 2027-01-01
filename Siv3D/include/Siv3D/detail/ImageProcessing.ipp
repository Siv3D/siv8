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
# include <bit>

namespace s3d
{
	namespace detail
	{
		template <class Destination, class F>
		void GenerateImageUV(Destination& dst, F& generator)
		{
			if (dst.isEmpty())
			{
				return;
			}

			const double dx = (1.0 / dst.width());
			const double dy = (1.0 / dst.height());
			for (int32 y = 0; y < dst.height(); ++y)
			{
				auto* out = dst[y];
				using Value = std::remove_pointer_t<decltype(out)>;
				const double v = (y * dy + dy * 0.5);
				for (int32 x = 0; x < dst.width(); ++x)
				{
					const double u = (x * dx + dx * 0.5);
					if constexpr (std::is_invocable_v<F&, double, double>)
					{
						out[x] = static_cast<Value>(generator(u, v));
					}
					else
					{
						out[x] = static_cast<Value>(generator(Vec2{ u, v }));
					}
				}
			}
		}
	}

	namespace ImageProcessing
	{
		constexpr Size CalculateMipmapSize(const Size baseSize, const uint32 level) noexcept
		{
			if ((baseSize.x <= 0) || (baseSize.y <= 0)
				|| (static_cast<uint32>(std::bit_width(static_cast<uint32>((baseSize.x < baseSize.y) ? baseSize.y : baseSize.x))) <= level))
			{
				return{ 0, 0 };
			}
			const int32 width = (baseSize.x >> level);
			const int32 height = (baseSize.y >> level);
			return{ (width ? width : 1), (height ? height : 1) };
		}

		constexpr uint8 CalculateMipmapLevel(const size_t width, const size_t height) noexcept
		{
			if ((width == 0) || (height == 0))
			{
				return 0;
			}

			uint8 levels = 1;

			while ((width | height) >> levels)
			{
				++levels;
			}

			return levels;
		}

		template <class F>
		void Generate(const MutableImageView dst, F&& generator)
		{
			for (int32 y = 0; y < dst.height(); ++y)
			{
				Color* out = dst[y];
				for (int32 x = 0; x < dst.width(); ++x)
				{
					if constexpr (std::is_invocable_v<F&, int32, int32>)
					{
						out[x] = generator(x, y);
					}
					else if constexpr (std::is_invocable_v<F&, Point>)
					{
						out[x] = generator(Point{ x, y });
					}
					else
					{
						out[x] = generator();
					}
				}
			}
		}

		template <class F>
		void Generate0_1(const MutableImageView dst, F&& generator)
		{
			detail::GenerateImageUV(dst, generator);
		}

		template <class F>
		void Generate0_1(Grid<float>& dst, F&& generator)
		{
			detail::GenerateImageUV(dst, generator);
		}
	}
}
