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
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	constexpr MutableMappedMemoryView::operator bool() const noexcept
	{
		return (data != nullptr);
	}

	////////////////////////////////////////////////////////////////
	//
	//	asSpan
	//
	////////////////////////////////////////////////////////////////

	inline std::span<Byte> MutableMappedMemoryView::asSpan() const noexcept
	{
		return{ static_cast<Byte*>(data), size };
	}
}
