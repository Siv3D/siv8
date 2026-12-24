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
# include <Siv3D/Image.hpp>
# include <span>

namespace s3d
{
	class IWriter;

	namespace detail
	{
		// 透過色は高々 1 色。cgif の引数は非 const だが、インデックスは読み取り専用で使う。
		[[nodiscard]]
		bool WriteGIF(IWriter& writer, Size size, std::span<const Color> palette, std::span<uint8> indices);
	}
}
