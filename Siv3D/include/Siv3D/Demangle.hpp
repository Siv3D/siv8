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
# include "String.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Demangle
	//
	////////////////////////////////////////////////////////////////

	/// @brief C++ のシンボル名をデマングルします。
	/// @param name デマングルするシンボル名
	/// @return デマングルされた文字列
	[[nodiscard]]
	String Demangle(const char* name);

	////////////////////////////////////////////////////////////////
	//
	//	DemangleUTF8
	//
	////////////////////////////////////////////////////////////////

	/// @brief C++ のシンボル名をデマングルします。
	/// @param name デマングルするシンボル名
	/// @return デマングルされた文字列
	[[nodiscard]]
	std::string DemangleUTF8(const char* name);
}
