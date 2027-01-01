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

namespace s3d::Zlib
{
	////////////////////////////////////////////////////////////////
	//
	//	Compress
	//
	////////////////////////////////////////////////////////////////

	template <size_t N, std::integral Size>
	Blob Compress(const Byte (&data)[N], const Size size, const int32 compressionLevel)
	{
		const size_t count = static_cast<size_t>(size);
		if (N < count)
		{
			return{};
		}
		return Compress(static_cast<const void*>(data), count, compressionLevel);
	}
}
