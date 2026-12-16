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

namespace
{
	constexpr StringView HLSLVertexSource = UR"(
		float4 VS(uint id : SV_VertexID) : SV_POSITION
		{
			return float4(float(id), 0.0, 0.0, 1.0);
		}
	)";

	constexpr StringView HLSLPixelSource = UR"(
		float4 PS() : SV_TARGET
		{
			return float4(1.0, 0.0, 0.0, 1.0);
		}
	)";

	constexpr StringView MSLVertexSource = UR"(
		#include <metal_stdlib>
		using namespace metal;
		vertex float4 VS(uint id [[vertex_id]])
		{
			return float4(float(id), 0.0, 0.0, 1.0);
		}
	)";

	constexpr StringView MSLPixelSource = UR"(
		#include <metal_stdlib>
		using namespace metal;
		fragment float4 PS()
		{
			return float4(1.0, 0.0, 0.0, 1.0);
		}
	)";
}

TEMPLATE_TEST_CASE("PlatformShaderDesc.platform_selection", "", VertexShader, PixelShader)
{
	constexpr bool isVertex = std::is_same_v<TestType, VertexShader>;
	constexpr StringView entryPoint = (isVertex ? U"VS" : U"PS");
	constexpr StringView hlslSource = (isVertex ? HLSLVertexSource : HLSLPixelSource);
	constexpr StringView mslSource = (isVertex ? MSLVertexSource : MSLPixelSource);
	const HLSL hlsl = HLSL::FromSource(hlslSource, entryPoint);
	const MSL msl = MSL::FromSource(mslSource, entryPoint);
	static_assert(std::same_as<decltype(hlsl | msl), PlatformShaderDesc>);
	static_assert(std::same_as<decltype(msl | hlsl), PlatformShaderDesc>);

	SECTION("Default entry point")
	{
		CHECK(TestType{ HLSL::FromSource(hlslSource) | MSL::FromSource(mslSource) });
	}

	SECTION("Custom entry point")
	{
		constexpr StringView custom = U"CustomMain";
		const HLSL customHLSL = HLSL::FromSource(hlslSource.replaced(entryPoint, custom), custom);
		const MSL customMSL = MSL::FromSource(mslSource.replaced(entryPoint, custom), custom);
		CHECK(TestType{ customHLSL | customMSL });
	}

	SECTION("HLSL first")
	{
		const TestType shader = hlsl | msl;
		CHECK(shader);
	}

	SECTION("MSL first")
	{
		const TestType shader = msl | hlsl;
		CHECK(shader);
	}

	SECTION("Unused platform shader can be absent")
	{
	# if SIV3D_PLATFORM(WINDOWS)
		const PlatformShaderDesc desc{ hlsl, none };
	# elif SIV3D_PLATFORM(MACOS)
		const PlatformShaderDesc desc{ none, msl };
	# endif
		CHECK(TestType{ desc });
	}

	SECTION("Unused platform shader is not compiled")
	{
	# if SIV3D_PLATFORM(WINDOWS)
		const PlatformShaderDesc desc{ hlsl, MSL::FromSource(U"invalid shader", entryPoint) };
	# elif SIV3D_PLATFORM(MACOS)
		const PlatformShaderDesc desc{ HLSL::FromSource(U"invalid shader", entryPoint), msl };
	# endif
		CHECK(TestType{ desc });
	}

	SECTION("Selected shader creation failure returns an empty shader")
	{
	# if SIV3D_PLATFORM(WINDOWS)
		const PlatformShaderDesc desc{ HLSL::FromSource(hlslSource, U"MissingEntryPoint"), msl };
	# elif SIV3D_PLATFORM(MACOS)
		const PlatformShaderDesc desc{ hlsl, MSL::FromSource(mslSource, U"MissingEntryPoint") };
	# endif
		CHECK_FALSE(TestType{ desc });
	}
}
