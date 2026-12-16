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

	inline IWriter::operator bool() const noexcept
	{
		return isOpen();
	}

	////////////////////////////////////////////////////////////////
	//
	//	write
	//
	////////////////////////////////////////////////////////////////

	bool IWriter::write(const detail::BinaryWriteSource auto& src)
	{
		return (write(std::addressof(src), sizeof(src)) == sizeof(src));
	}

	////////////////////////////////////////////////////////////////
	//
	//	writeBytes
	//
	////////////////////////////////////////////////////////////////

	inline int64 IWriter::writeBytes(const std::span<const Byte> src)
	{
		return write(src.data(), static_cast<int64>(src.size_bytes()));
	}
}
