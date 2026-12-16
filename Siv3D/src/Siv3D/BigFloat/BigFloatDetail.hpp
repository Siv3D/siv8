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
# include <stdexcept>
# include <boost/multiprecision/cpp_dec_float.hpp>
# include <Siv3D/BigFloat.hpp>
# include <Siv3D/BigInt/BigIntDetail.hpp>

namespace s3d
{
	struct BigFloat::BigFloatDetail
	{
		using value_type = boost::multiprecision::number<boost::multiprecision::cpp_dec_float<100>>;

		value_type value;

		BigFloatDetail()
			: value{ 0 } {}

		BigFloatDetail(const int64 i)
			: value{ i } {}

		BigFloatDetail(const uint64 i)
			: value{ i } {}

		BigFloatDetail(const long double f)
			: value{ f } {}

		BigFloatDetail(const BigInt& i)
		{
			AssignFromBigInt(value, i);
		}

		BigFloatDetail(const std::string_view number)
			: value{ Parse(number) } {}

		[[nodiscard]]
		static value_type Parse(const std::string_view number)
		{
			auto magnitude = number;
			if (magnitude.starts_with('+') || magnitude.starts_with('-'))
			{
				magnitude.remove_prefix(1);
			}

			// cpp_dec_float accepts arbitrary NaN suffixes and strips exponents before checking for infinity.
			if (magnitude.starts_with('n') || magnitude.starts_with('N')
				|| magnitude.starts_with('i') || magnitude.starts_with('I'))
			{
				const auto name = magnitude.substr(0, magnitude.find('\0'));
				if ((name != "nan") && (name != "NaN") && (name != "NAN")
					&& (name != "inf") && (name != "INF") && (name != "infinity") && (name != "INFINITY"))
				{
					throw std::runtime_error{ "Invalid BigFloat special value" };
				}
			}

			// Preserve cpp_dec_float's errors for malformed exponents before rejecting
			// missing significand digits that it accepts as zero.
			value_type result{ number };
			if (magnitude.starts_with('.'))
			{
				magnitude.remove_prefix(1);
			}
			if (magnitude.empty() || magnitude.starts_with('\0')
				|| magnitude.starts_with('e') || magnitude.starts_with('E'))
			{
				throw std::invalid_argument{ "Missing BigFloat significand digits" };
			}

			return result;
		}

		static void AssignFromBigInt(value_type& destination, const BigInt& i);

		[[nodiscard]]
		static value_type FromBigInt(const BigInt& i)
		{
			value_type result;
			AssignFromBigInt(result, i);
			return result;
		}
	};
}
