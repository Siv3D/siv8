//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Renderer2DEngineShaders.hpp"
# if SIV3D_PLATFORM(WINDOWS)
# include "D3D11TestHelper.hpp"
# endif
# include <iterator>
# include <utility>

TEST_CASE("Renderer2D.engine_shader_inventory")
{
	const auto& engine = *SIV3D_ENGINE(EngineShader);
	HashSet<VertexShader::IDType> vertexIDs;
	for (int32 i = 0; i < FromEnum(EngineVS::Count); ++i)
	{
		CAPTURE(i);
		const auto& vs = engine.getVS(static_cast<EngineVS>(i));
		REQUIRE(vs);
		CHECK(vertexIDs.insert(vs.id()).second);
	}

	Renderer2DEngineShaders shaders;
	shaders.init(engine);
	HashSet<PixelShader::IDType> pixelIDs;
	for (int32 i = 0; i < FromEnum(EnginePS::Count); ++i)
	{
		CAPTURE(i);
		const auto type = static_cast<EnginePS>(i);
		const auto& ps = engine.getPS(type);
		REQUIRE(ps);
		CHECK(pixelIDs.insert(ps.id()).second);
		CHECK(shaders.isStandardPS(ps.id()) == (type < EnginePS::ProcessingResample));
	}
}

# if SIV3D_PLATFORM(WINDOWS)

TEST_CASE("Renderer2D.engine_shader_d3d11_entry_points")
{
	static_cast<void>(Test::RequireD3D11Renderer());
	const auto& engine = *SIV3D_ENGINE(EngineShader);
	constexpr FilePathView shape = U"engine/shader/d3d11/2d.hlsl";
	constexpr FilePathView processing = U"engine/shader/d3d11/texture_processing.hlsl";

	// Compile independently of the registration table to detect swapped entry points.
	const auto check = [](const Blob& actual, const FilePathView path, const ShaderStage stage, const StringView entry)
	{
		CAPTURE(entry);
		const auto expected = Platform::Windows::CompileHLSLFromFile(path, stage, entry);
		REQUIRE(expected.has_value());
		CHECK(actual == *expected);
	};
	check(engine.getVS(EngineVS::FittedRoundDot).getBytecode(), shape, ShaderStage::Vertex, U"VS_FittedRoundDot");
	check(engine.getVS(EngineVS::GradientRamp).getBytecode(), shape, ShaderStage::Vertex, U"VS_GradientRamp");
	check(engine.getVS(EngineVS::GradientRampLinearUV).getBytecode(), shape, ShaderStage::Vertex, U"VS_GradientRampLinearUV");
	check(engine.getVS(EngineVS::GradientRampRadialUV).getBytecode(), shape, ShaderStage::Vertex, U"VS_GradientRampRadialUV");
	check(engine.getVS(EngineVS::TextureProcessing).getBytecode(), processing, ShaderStage::Vertex, U"VS_TextureProcessing");
	check(engine.getPS(EnginePS::FittedRoundDot).getBytecode(), shape, ShaderStage::Pixel, U"PS_FittedRoundDot");
	check(engine.getPS(EnginePS::GradientRamp).getBytecode(), shape, ShaderStage::Pixel, U"PS_GradientRamp");
	check(engine.getPS(EnginePS::GradientRampOKLab).getBytecode(), shape, ShaderStage::Pixel, U"PS_GradientRampOKLab");
	check(engine.getPS(EnginePS::PatternPolkaDot).getBytecode(), shape, ShaderStage::Pixel, U"PS_PatternPolkaDot");
	check(engine.getPS(EnginePS::PatternLinearGradient).getBytecode(), shape, ShaderStage::Pixel, U"PS_PatternLinearGradient");
	check(engine.getPS(EnginePS::PatternRadialGradient).getBytecode(), shape, ShaderStage::Pixel, U"PS_PatternRadialGradient");
	check(engine.getPS(EnginePS::FontMSDF_Outline).getBytecode(), shape, ShaderStage::Pixel, U"PS_MSDFFont_Outline");
	check(engine.getPS(EnginePS::ProcessingResample).getBytecode(), processing, ShaderStage::Pixel, U"PS_ProcessingResample");
	check(engine.getPS(EnginePS::ProcessingDualBlendRegion).getBytecode(), processing, ShaderStage::Pixel, U"PS_ProcessingDualBlendRegion");
}

# endif

TEST_CASE("Renderer2D.engine_shader_initialization")
{
	const auto& engine = *SIV3D_ENGINE(EngineShader);
	Renderer2DEngineShaders shaders;
	shaders.init(engine);

	const std::pair<VertexShader::IDType Renderer2DEngineShaders::*, EngineVS> vertexShaders[] =
	{
		{ &Renderer2DEngineShaders::vsShape, EngineVS::Shape2D },
		{ &Renderer2DEngineShaders::vsPattern, EngineVS::Pattern2D },
		{ &Renderer2DEngineShaders::vsFittedRoundDot, EngineVS::FittedRoundDot },
		{ &Renderer2DEngineShaders::vsGradientRamp, EngineVS::GradientRamp },
		{ &Renderer2DEngineShaders::vsGradientRampLinearUV, EngineVS::GradientRampLinearUV },
		{ &Renderer2DEngineShaders::vsGradientRampRadialUV, EngineVS::GradientRampRadialUV },
	};
	for (const auto& [member, type] : vertexShaders)
	{
		CAPTURE(static_cast<int32>(type));
		REQUIRE(engine.getVS(type));
		CHECK((shaders.*member) == engine.getVS(type).id());
	}

	const std::pair<PixelShader::IDType Renderer2DEngineShaders::*, EnginePS> pixelShaders[] =
	{
		{ &Renderer2DEngineShaders::psShape, EnginePS::Shape2D },
		{ &Renderer2DEngineShaders::psTexture, EnginePS::Texture2D },
		{ &Renderer2DEngineShaders::psLineDot, EnginePS::LineDot },
		{ &Renderer2DEngineShaders::psLineDash, EnginePS::LineDash },
		{ &Renderer2DEngineShaders::psLineLongDash, EnginePS::LineLongDash },
		{ &Renderer2DEngineShaders::psLineDashDot, EnginePS::LineDashDot },
		{ &Renderer2DEngineShaders::psLineRoundDot, EnginePS::LineRoundDot },
		{ &Renderer2DEngineShaders::psFittedRoundDot, EnginePS::FittedRoundDot },
		{ &Renderer2DEngineShaders::psGradientRamp, EnginePS::GradientRamp },
		{ &Renderer2DEngineShaders::psGradientRampOKLab, EnginePS::GradientRampOKLab },
		{ &Renderer2DEngineShaders::psPatternPolkaDot, EnginePS::PatternPolkaDot },
		{ &Renderer2DEngineShaders::psPatternStripe, EnginePS::PatternStripe },
		{ &Renderer2DEngineShaders::psPatternGrid, EnginePS::PatternGrid },
		{ &Renderer2DEngineShaders::psPatternChecker, EnginePS::PatternChecker },
		{ &Renderer2DEngineShaders::psPatternTriangle, EnginePS::PatternTriangle },
		{ &Renderer2DEngineShaders::psPatternHexGrid, EnginePS::PatternHexGrid },
		{ &Renderer2DEngineShaders::psPatternHalftone, EnginePS::PatternHalftone },
		{ &Renderer2DEngineShaders::psPatternWave, EnginePS::PatternWave },
		{ &Renderer2DEngineShaders::psPatternRipple, EnginePS::PatternRipple },
		{ &Renderer2DEngineShaders::psPatternWeave, EnginePS::PatternWeave },
		{ &Renderer2DEngineShaders::psPatternTruchet, EnginePS::PatternTruchet },
		{ &Renderer2DEngineShaders::psPatternDashedGrid, EnginePS::PatternDashedGrid },
		{ &Renderer2DEngineShaders::psPatternBurst, EnginePS::PatternBurst },
		{ &Renderer2DEngineShaders::psPatternZigzag, EnginePS::PatternZigzag },
		{ &Renderer2DEngineShaders::psPatternBrick, EnginePS::PatternBrick },
		{ &Renderer2DEngineShaders::psPatternPixelTile, EnginePS::PatternPixelTile },
		{ &Renderer2DEngineShaders::psPatternMotif, EnginePS::PatternMotif },
		{ &Renderer2DEngineShaders::psPatternSpiral, EnginePS::PatternSpiral },
		{ &Renderer2DEngineShaders::psPatternScales, EnginePS::PatternScales },
		{ &Renderer2DEngineShaders::psPatternPolarGrid, EnginePS::PatternPolarGrid },
		{ &Renderer2DEngineShaders::psPatternLinearGradient, EnginePS::PatternLinearGradient },
		{ &Renderer2DEngineShaders::psPatternRadialGradient, EnginePS::PatternRadialGradient },
	};
	for (const auto& [member, type] : pixelShaders)
	{
		CAPTURE(static_cast<int32>(type));
		REQUIRE(engine.getPS(type));
		CHECK((shaders.*member) == engine.getPS(type).id());
		CHECK(shaders.isStandardPS(engine.getPS(type).id()));
	}
}

TEST_CASE("Renderer2D.pattern_shader_selection")
{
	Renderer2DEngineShaders shaders;
	shaders.psShape = PixelShader::IDType{ 100 };
	const std::pair<PatternType, PixelShader::IDType Renderer2DEngineShaders::*> patterns[] =
	{
		{ PatternType::PolkaDot, &Renderer2DEngineShaders::psPatternPolkaDot },
		{ PatternType::Stripe, &Renderer2DEngineShaders::psPatternStripe },
		{ PatternType::Grid, &Renderer2DEngineShaders::psPatternGrid },
		{ PatternType::Checker, &Renderer2DEngineShaders::psPatternChecker },
		{ PatternType::Triangle, &Renderer2DEngineShaders::psPatternTriangle },
		{ PatternType::HexGrid, &Renderer2DEngineShaders::psPatternHexGrid },
		{ PatternType::Halftone, &Renderer2DEngineShaders::psPatternHalftone },
		{ PatternType::Wave, &Renderer2DEngineShaders::psPatternWave },
		{ PatternType::Ripple, &Renderer2DEngineShaders::psPatternRipple },
		{ PatternType::Weave, &Renderer2DEngineShaders::psPatternWeave },
		{ PatternType::Truchet, &Renderer2DEngineShaders::psPatternTruchet },
		{ PatternType::DashedGrid, &Renderer2DEngineShaders::psPatternDashedGrid },
		{ PatternType::Burst, &Renderer2DEngineShaders::psPatternBurst },
		{ PatternType::Zigzag, &Renderer2DEngineShaders::psPatternZigzag },
		{ PatternType::Brick, &Renderer2DEngineShaders::psPatternBrick },
		{ PatternType::PixelTile, &Renderer2DEngineShaders::psPatternPixelTile },
		{ PatternType::Motif, &Renderer2DEngineShaders::psPatternMotif },
		{ PatternType::Spiral, &Renderer2DEngineShaders::psPatternSpiral },
		{ PatternType::Scales, &Renderer2DEngineShaders::psPatternScales },
		{ PatternType::PolarGrid, &Renderer2DEngineShaders::psPatternPolarGrid },
		{ PatternType::LinearGradient, &Renderer2DEngineShaders::psPatternLinearGradient },
		{ PatternType::RadialGradient, &Renderer2DEngineShaders::psPatternRadialGradient },
	};
	uint32 id = 1;
	for (const auto& [pattern, member] : patterns)
	{
		shaders.*member = PixelShader::IDType{ id++ };
	}
	for (const auto& [pattern, member] : patterns)
	{
		CAPTURE(static_cast<int32>(pattern));
		CHECK(shaders.getPatternShader(pattern) == (shaders.*member));
	}
	CHECK(shaders.getPatternShader(static_cast<PatternType>(std::size(patterns))) == shaders.psShape);
	CHECK(shaders.getPatternShader(static_cast<PatternType>(255)) == shaders.psShape);
}
