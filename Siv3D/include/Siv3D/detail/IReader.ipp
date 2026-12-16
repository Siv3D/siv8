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

	inline IReader::operator bool() const noexcept
	{
		return isOpen();
	}

	////////////////////////////////////////////////////////////////
	//
	//	read
	//
	////////////////////////////////////////////////////////////////

	bool IReader::read(detail::BinaryReadDestination auto& dst)
	{
		return (read(std::addressof(dst), sizeof(dst)) == sizeof(dst));
	}

	template <detail::BinaryReadValue Type>
	Optional<Type> IReader::read()
	{
		Type value;

		if (read(value))
		{
			return value;
		}

		return none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	readFully
	//
	////////////////////////////////////////////////////////////////

	inline bool IReader::readFully(void* dst, int64 size)
	{
		auto* out = static_cast<Byte*>(dst);

		while (0 < size)
		{
			const int64 count = read(out, size);

			if ((count <= 0) || (size < count))
			{
				return false;
			}

			out += count;
			size -= count;
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	readBytes
	//
	////////////////////////////////////////////////////////////////

	inline int64 IReader::readBytes(const std::span<Byte> dst)
	{
		return read(dst.data(), static_cast<int64>(dst.size_bytes()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	lookahead
	//
	////////////////////////////////////////////////////////////////

	bool IReader::lookahead(detail::BinaryReadDestination auto& dst) const
	{
		return (lookahead(std::addressof(dst), sizeof(dst)) == sizeof(dst));
	}

	template <detail::BinaryReadValue Type>
	Optional<Type> IReader::lookahead() const
	{
		Type value;

		if (lookahead(value))
		{
			return value;
		}

		return none;
	}

	////////////////////////////////////////////////////////////////
	//
	//	lookaheadFully
	//
	////////////////////////////////////////////////////////////////

	inline bool IReader::lookaheadFully(void* dst, const int64 size) const
	{
		return ((size <= 0) || lookaheadFully(dst, getPos(), size));
	}

	inline bool IReader::lookaheadFully(void* dst, int64 pos, int64 size) const
	{
		if (size <= 0)
		{
			return true;
		}

		if (not supportsLookahead())
		{
			return false;
		}

		auto* out = static_cast<Byte*>(dst);

		while (0 < size)
		{
			const int64 count = lookahead(out, pos, size);

			if ((count <= 0) || (size < count))
			{
				return false;
			}

			out += count;
			pos += count;
			size -= count;
		}

		return true;
	}
}
