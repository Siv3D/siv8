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
	//	supportsLookahead
	//
	////////////////////////////////////////////////////////////////

	constexpr bool BinaryFileReader::supportsLookahead() const noexcept
	{
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	readExact
	//
	////////////////////////////////////////////////////////////////

	bool BinaryFileReader::readExact(detail::BinaryReadDestination auto& dst)
	{
		return readExact(std::addressof(dst), sizeof(dst));
	}

	template <detail::BinaryReadValue Type>
	Optional<Type> BinaryFileReader::readExact()
	{
		Type value;

		if (readExact(value))
		{
			return value;
		}

		return none;
	}
}
