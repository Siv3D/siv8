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
	////////////////////////////////////////////////////////////////
	//
	//	PPMType
	//
	////////////////////////////////////////////////////////////////

	/// @brief PPM・PGM・PBM 画像の保存形式
	/// @see PPMEncoder
	enum class PPMType : uint8
	{
		/// @brief テキスト形式の白黒 2 値画像（PBM）
		P1,

		/// @brief テキスト形式のグレースケール画像（PGM）
		P2,

		/// @brief テキスト形式の RGB 画像（PPM）
		P3,

		/// @brief バイナリ形式の白黒 2 値画像（PBM）
		P4,

		/// @brief バイナリ形式のグレースケール画像（PGM）
		P5,

		/// @brief バイナリ形式の RGB 画像（PPM）
		P6,

		Ascii01		= P1,
		AsciiGray	= P2,
		AsciiRGB	= P3,
		Binary01	= P4,
		BinaryGray	= P5,
		BinaryRGB	= P6,
	};
}
