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

# include "Siv3DTest.hpp"

TEST_CASE("Pentablet.capabilities")
{
	static_assert(std::same_as<decltype(Pentablet::GetCapabilities()), const PenCapabilities&>);

	const PenCapabilities capabilities{};
	CHECK_FALSE(capabilities.normalPressure);
	CHECK_FALSE(capabilities.tangentialPressure);
	CHECK_FALSE(capabilities.orientation);
	CHECK_FALSE(capabilities.rotation);
	CHECK_FALSE(capabilities.normalPressureLevels.has_value());
	CHECK_FALSE(capabilities.tangentialPressureLevels.has_value());
}
