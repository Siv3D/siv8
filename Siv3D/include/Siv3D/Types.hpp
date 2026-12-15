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
# include <cstdint>
# include <cstddef> // size_t

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	int8, int16, int32, int64
	//
	////////////////////////////////////////////////////////////////

	/// @brief 符号付き 8-bit 整数型
	using int8 = std::int8_t;

	/// @brief 符号付き 16-bit 整数型
	using int16 = std::int16_t;

	/// @brief 符号付き 32-bit 整数型
	using int32 = std::int32_t;

	/// @brief 符号付き 64-bit 整数型
	using int64 = std::int64_t;

	////////////////////////////////////////////////////////////////
	//
	//	uint8, uint16, uint32, uint64
	//
	////////////////////////////////////////////////////////////////

	/// @brief 符号無し 8-bit 整数型
	using uint8 = std::uint8_t;

	/// @brief 符号無し 16-bit 整数型
	using uint16 = std::uint16_t;

	/// @brief 符号無し 32-bit 整数型
	using uint32 = std::uint32_t;

	/// @brief 符号無し 64-bit 整数型
	using uint64 = std::uint64_t;

	////////////////////////////////////////////////////////////////
	//
	//	isize
	//
	////////////////////////////////////////////////////////////////

	/// @brief 配列のインデックス用の符号付き整数型
	using isize = std::ptrdiff_t;

	////////////////////////////////////////////////////////////////
	//
	//	char8, char16, char32
	//
	////////////////////////////////////////////////////////////////

	/// @brief UTF-8 文字
	using char8 = char;

	/// @brief UTF-16 文字
	using char16 = char16_t;
	static_assert(sizeof(char16) == 2);

	/// @brief UTF-32 文字
	using char32 = char32_t;
	static_assert(sizeof(char32) == 4);
}
