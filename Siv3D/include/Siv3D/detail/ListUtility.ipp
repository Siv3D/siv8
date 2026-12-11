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
	////////////////////////////////////////////////////////////////
	//
	//	Min
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
		requires (Concept::LessThanComparable<Type> && std::is_copy_constructible_v<Type>)
	constexpr Type Min(std::initializer_list<Type> values)
		noexcept(noexcept(*values.begin() < *values.begin()) && std::is_nothrow_copy_constructible_v<Type>)
	{
		assert(values.size() != 0);

		auto it = values.begin();
		const auto end = values.end();
		const Type* minElem = std::addressof(*it);

		for (++it; it != end; ++it)
		{
			if (*it < *minElem)
			{
				minElem = std::addressof(*it);
			}
		}

		return *minElem;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Max
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
		requires (Concept::LessThanComparable<Type> && std::is_copy_constructible_v<Type>)
	constexpr Type Max(std::initializer_list<Type> values)
		noexcept(noexcept(*values.begin() < *values.begin()) && std::is_nothrow_copy_constructible_v<Type>)
	{
		assert(values.size() != 0);

		auto it = values.begin();
		const auto end = values.end();
		const Type* maxElem = std::addressof(*it);

		for (++it; it != end; ++it)
		{
			if (*maxElem < *it)
			{
				maxElem = std::addressof(*it);
			}
		}

		return *maxElem;
	}

	////////////////////////////////////////////////////////////////
	//
	//	MinMax
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
		requires (Concept::LessThanComparable<Type> && std::is_copy_constructible_v<Type>)
	constexpr std::pair<Type, Type> MinMax(std::initializer_list<Type> values)
		noexcept(noexcept(*values.begin() < *values.begin()) && std::is_nothrow_copy_constructible_v<Type>)
	{
		assert(values.size() != 0);

		auto it = values.begin();
		const auto end = values.end();
		const Type* minElem = std::addressof(*it);
		const Type* maxElem = minElem;

		if (++it != end)
		{
			if (*it < *minElem)
			{
				minElem = std::addressof(*it);
			}
			else
			{
				maxElem = std::addressof(*it);
			}

			while (++it != end)
			{
				const Type* first = std::addressof(*it);

				if (++it == end)
				{
					if (*first < *minElem)
					{
						minElem = first;
					}
					else if (not (*first < *maxElem))
					{
						maxElem = first;
					}

					break;
				}

				const Type* second = std::addressof(*it);

				if (*second < *first)
				{
					if (*second < *minElem)
					{
						minElem = second;
					}

					if (not (*first < *maxElem))
					{
						maxElem = first;
					}
				}
				else
				{
					if (*first < *minElem)
					{
						minElem = first;
					}

					if (not (*second < *maxElem))
					{
						maxElem = second;
					}
				}
			}
		}

		return std::pair<Type, Type>{ *minElem, *maxElem };
	}
}
