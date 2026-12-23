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
	//	TIFFCompression
	//
	////////////////////////////////////////////////////////////////

	/// @brief TIFF 画像の保存時に使う圧縮方式。どの方式でも画素値は変わりません。
	/// @see TIFFEncoder
	enum class TIFFCompression : uint8
	{
		/// @brief 非圧縮
		Uncompressed,

		/// @brief LZW 圧縮
		LZW,

		/// @brief Deflate 圧縮
		Deflate,

		/// @brief PackBits 圧縮（ランレングス圧縮）
		PackBits,
	};
}
