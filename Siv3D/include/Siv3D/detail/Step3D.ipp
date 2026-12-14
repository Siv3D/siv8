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

namespace s3d
{
# ifndef __cpp_lib_ranges_cartesian_product

	namespace detail
	{
		struct Step3DIterator
		{
			using value_type = Point3D;
			using difference_type = std::ptrdiff_t;
			using iterator_concept = std::forward_iterator_tag;

			Point3D pos{};
			Size3D count{};

			[[nodiscard]]
			constexpr Point3D operator *() const noexcept
			{
				return pos;
			}

			constexpr Step3DIterator& operator ++() noexcept
			{
				if (++pos.x == count.x)
				{
					pos.x = 0;

					if (++pos.y == count.y)
					{
						pos.y = 0;
						++pos.z;
					}
				}

				return *this;
			}

			constexpr Step3DIterator operator ++(int) noexcept
			{
				const auto old = *this;
				++(*this);
				return old;
			}

			[[nodiscard]]
			constexpr bool operator ==(const Step3DIterator& other) const noexcept
			{
				return ((pos.x == other.pos.x) && (pos.y == other.pos.y) && (pos.z == other.pos.z));
			}
		};
	}

# endif

	////////////////////////////////////////////////////////////////
	//
	//	step
	//
	////////////////////////////////////////////////////////////////

	constexpr auto step(const Size3D n) noexcept
	{
	# ifdef __cpp_lib_ranges_cartesian_product

		const auto x = std::views::iota(0, Max(n.x, 0));
		const auto y = std::views::iota(0, Max(n.y, 0));
		const auto z = std::views::iota(0, Max(n.z, 0));

		return (std::views::cartesian_product(z, y, x)
			| std::views::transform([](const auto& p) -> Point3D
				{ return{ std::get<2>(p), std::get<1>(p), std::get<0>(p) }; }));

	# else

		const int32 endZ = (((n.x > 0) && (n.y > 0) && (n.z > 0)) ? n.z : 0);
		return std::ranges::subrange{ detail::Step3DIterator{ {}, n }, detail::Step3DIterator{ { 0, 0, endZ }, n } };

	# endif
	}

	constexpr auto step(const Point3D start, const Size3D n) noexcept
	{
		return (step(n) | std::views::transform([start](const Point3D p) -> Point3D
			{ return{ (start.x + p.x), (start.y + p.y), (start.z + p.z) }; }));
	}

	constexpr auto step(const Point3D start, const Size3D n, const Size3D stride) noexcept
	{
		return (step(n) | std::views::transform([start, stride](const Point3D p) -> Point3D
			{
				return{ (start.x + static_cast<int64>(p.x) * stride.x),
					(start.y + static_cast<int64>(p.y) * stride.y),
					(start.z + static_cast<int64>(p.z) * stride.z) };
			}));
	}

	////////////////////////////////////////////////////////////////
	//
	//	step_backward
	//
	////////////////////////////////////////////////////////////////

	constexpr auto step_backward(const Size3D n) noexcept
	{
	# ifdef __cpp_lib_ranges_cartesian_product

		return (step(n) | std::views::reverse);

	# else

		return (step(n) | std::views::transform([n](const Point3D p) -> Point3D
			{ return{ (n.x - 1 - p.x), (n.y - 1 - p.y), (n.z - 1 - p.z) }; }));

	# endif
	}
}
