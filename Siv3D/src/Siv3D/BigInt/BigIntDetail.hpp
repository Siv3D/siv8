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
SIV3D_DISABLE_MSVC_WARNINGS_PUSH(5311)
# include <boost/multiprecision/cpp_int.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()
# include <Siv3D/BigInt.hpp>

namespace s3d
{
	struct BigInt::BigIntDetail
	{
		using value_type = boost::multiprecision::cpp_int;

		value_type value;

		BigIntDetail()
			: value{ 0 } {}

		BigIntDetail(const int64 i)
			: value{ i } {}

		BigIntDetail(const uint64 i)
			: value{ i } {}

		BigIntDetail(const std::string_view number)
			: value{ Parse(number) } {}

		[[nodiscard]]
		static value_type Parse(const std::string_view number)
		{
			// cpp_int accepts a missing magnitude as zero. Leave digit and radix checks to it.
			auto magnitude = number;
			if (magnitude.starts_with('-'))
			{
				magnitude.remove_prefix(1);
			}

			if (magnitude.empty() || (magnitude == "0x") || (magnitude == "0X"))
			{
				throw std::runtime_error{ "BigInt: expected an integer with at least one digit" };
			}

			return value_type{ number };
		}
	};
}
