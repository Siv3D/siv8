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
# include <string>
# include <Siv3D/Optional.hpp>

namespace s3d
{
	class JSON;

	namespace detail
	{
		// Reject discarded values at any depth before writing minified UTF-8.
		[[nodiscard]]
		Optional<std::string> SerializeJSON(const JSON& value);
	}
}
