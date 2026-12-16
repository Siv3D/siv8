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
# include "Types.hpp"

namespace s3d
{
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	ParserErrorReason
	//
	////////////////////////////////////////////////////////////////

	/// @brief パースに失敗した理由
	enum class ParseErrorReason : uint8
	{
		/// @brief 入力が空または空白文字のみである
		EmptyInput,

		/// @brief 不正な基数である
		InvalidRadix,

		/// @brief 不正な文字やフォーマットである
		InvalidFormat,

		/// @brief 数値が範囲外である
		NumericOverflow,

		/// @brief 型に対する不適切な値である（unsigned int に対する負の数値など）
		InvalidValueForType,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, ParseErrorReason value);
}
