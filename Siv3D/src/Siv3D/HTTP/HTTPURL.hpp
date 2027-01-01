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
# include <string_view>
# include <Siv3D/Optional.hpp>

namespace s3d::detail
{
	struct HTTPAuthority
	{
		std::string host;
		uint16 port;
	};

	[[nodiscard]]
	Optional<HTTPAuthority> ParseHTTPAuthority(std::string_view authority, bool secure);

	[[nodiscard]]
	bool IsHTTPToken(std::string_view value);
}
