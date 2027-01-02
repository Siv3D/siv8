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
# include <array>
# include <algorithm>
# include <Siv3D/Pattern/PatternType.hpp>
# include <Siv3D/EngineShader/IEngineShader.hpp>

namespace s3d
{
	struct Renderer2DEngineShaders
	{
		VertexShader::IDType vsShape;

		VertexShader::IDType vsPattern;

		VertexShader::IDType vsFittedRoundDot;

		VertexShader::IDType vsGradientRamp;

		VertexShader::IDType vsGradientRampLinearUV;

		VertexShader::IDType vsGradientRampRadialUV;

		PixelShader::IDType psShape;

		PixelShader::IDType psTexture;

		PixelShader::IDType psLineDot;

		PixelShader::IDType psLineDash;

		PixelShader::IDType psLineLongDash;

		PixelShader::IDType psLineDashDot;

		PixelShader::IDType psLineRoundDot;

		PixelShader::IDType psFittedRoundDot;

		PixelShader::IDType psGradientRamp;

		PixelShader::IDType psGradientRampOKLab;

		PixelShader::IDType psPatternPolkaDot;

		PixelShader::IDType psPatternStripe;

		PixelShader::IDType psPatternGrid;

		PixelShader::IDType psPatternChecker;

		PixelShader::IDType psPatternTriangle;

		PixelShader::IDType psPatternHexGrid;

		PixelShader::IDType psPatternHalftone;

		PixelShader::IDType psPatternWave;

		PixelShader::IDType psPatternRipple;

		PixelShader::IDType psPatternWeave;

		PixelShader::IDType psPatternTruchet;

		PixelShader::IDType psPatternDashedGrid;

		PixelShader::IDType psPatternBurst;

		PixelShader::IDType psPatternZigzag;

		PixelShader::IDType psPatternBrick;

		PixelShader::IDType psPatternPixelTile;

		PixelShader::IDType psPatternMotif;

		PixelShader::IDType psPatternSpiral;

		PixelShader::IDType psPatternScales;

		PixelShader::IDType psPatternPolarGrid;

		PixelShader::IDType psPatternLinearGradient;

		PixelShader::IDType psPatternRadialGradient;

		void init(const ISiv3DEngineShader& engineShader)
		{
			for (size_t i = 0; i < standardPS.size(); ++i)
			{
				standardPS[i] = engineShader.getPS(static_cast<EnginePS>(i)).id();
			}
			vsShape = engineShader.getVS(EngineVS::Shape2D).id();
			vsPattern = engineShader.getVS(EngineVS::Pattern2D).id();
			vsFittedRoundDot = engineShader.getVS(EngineVS::FittedRoundDot).id();
			vsGradientRamp = engineShader.getVS(EngineVS::GradientRamp).id();
			vsGradientRampLinearUV = engineShader.getVS(EngineVS::GradientRampLinearUV).id();
			vsGradientRampRadialUV = engineShader.getVS(EngineVS::GradientRampRadialUV).id();
			psShape = engineShader.getPS(EnginePS::Shape2D).id();
			psTexture = engineShader.getPS(EnginePS::Texture2D).id();
			psLineDot = engineShader.getPS(EnginePS::LineDot).id();
			psLineDash = engineShader.getPS(EnginePS::LineDash).id();
			psLineLongDash = engineShader.getPS(EnginePS::LineLongDash).id();
			psLineDashDot = engineShader.getPS(EnginePS::LineDashDot).id();
			psLineRoundDot = engineShader.getPS(EnginePS::LineRoundDot).id();
			psFittedRoundDot = engineShader.getPS(EnginePS::FittedRoundDot).id();
			psGradientRamp = engineShader.getPS(EnginePS::GradientRamp).id();
			psGradientRampOKLab = engineShader.getPS(EnginePS::GradientRampOKLab).id();
			psPatternPolkaDot = engineShader.getPS(EnginePS::PatternPolkaDot).id();
			psPatternStripe = engineShader.getPS(EnginePS::PatternStripe).id();
			psPatternGrid = engineShader.getPS(EnginePS::PatternGrid).id();
			psPatternChecker = engineShader.getPS(EnginePS::PatternChecker).id();
			psPatternTriangle = engineShader.getPS(EnginePS::PatternTriangle).id();
			psPatternHexGrid = engineShader.getPS(EnginePS::PatternHexGrid).id();
			psPatternHalftone = engineShader.getPS(EnginePS::PatternHalftone).id();
			psPatternWave = engineShader.getPS(EnginePS::PatternWave).id();
			psPatternRipple = engineShader.getPS(EnginePS::PatternRipple).id();
			psPatternWeave = engineShader.getPS(EnginePS::PatternWeave).id();
			psPatternTruchet = engineShader.getPS(EnginePS::PatternTruchet).id();
			psPatternDashedGrid = engineShader.getPS(EnginePS::PatternDashedGrid).id();
			psPatternBurst = engineShader.getPS(EnginePS::PatternBurst).id();
			psPatternZigzag = engineShader.getPS(EnginePS::PatternZigzag).id();
			psPatternBrick = engineShader.getPS(EnginePS::PatternBrick).id();
			psPatternPixelTile = engineShader.getPS(EnginePS::PatternPixelTile).id();
			psPatternMotif = engineShader.getPS(EnginePS::PatternMotif).id();
			psPatternSpiral = engineShader.getPS(EnginePS::PatternSpiral).id();
			psPatternScales = engineShader.getPS(EnginePS::PatternScales).id();
			psPatternPolarGrid = engineShader.getPS(EnginePS::PatternPolarGrid).id();
			psPatternLinearGradient = engineShader.getPS(EnginePS::PatternLinearGradient).id();
			psPatternRadialGradient = engineShader.getPS(EnginePS::PatternRadialGradient).id();
		}

		// Includes font shaders, which are submitted through custom-shader scopes.
		[[nodiscard]]
		bool isStandardPS(const PixelShader::IDType id) const noexcept
		{
			return (std::find(standardPS.begin(), standardPS.end(), id) != standardPS.end());
		}

		std::array<PixelShader::IDType, static_cast<size_t>(EnginePS::ProcessingResample)> standardPS{};

		[[nodiscard]]
		PixelShader::IDType getPatternShader(const PatternType pattern) const noexcept
		{
			switch (pattern)
			{
			case PatternType::PolkaDot:
				return psPatternPolkaDot;
			case PatternType::Stripe:
				return psPatternStripe;
			case PatternType::Checker:
				return psPatternChecker;
			case PatternType::Grid:
				return psPatternGrid;
			case PatternType::Triangle:
				return psPatternTriangle;
			case PatternType::HexGrid:
				return psPatternHexGrid;
			case PatternType::Halftone:
				return psPatternHalftone;
			case PatternType::Wave:
				return psPatternWave;
			case PatternType::Ripple:
				return psPatternRipple;
			case PatternType::Weave:
				return psPatternWeave;
			case PatternType::Truchet:
				return psPatternTruchet;
			case PatternType::DashedGrid:
				return psPatternDashedGrid;
			case PatternType::Burst:
				return psPatternBurst;
			case PatternType::Zigzag:
				return psPatternZigzag;
			case PatternType::Brick:
				return psPatternBrick;
			case PatternType::PixelTile:
				return psPatternPixelTile;
			case PatternType::Motif:
				return psPatternMotif;
			case PatternType::Spiral:
				return psPatternSpiral;
			case PatternType::Scales:
				return psPatternScales;
			case PatternType::PolarGrid:
				return psPatternPolarGrid;
			case PatternType::LinearGradient:
				return psPatternLinearGradient;
			case PatternType::RadialGradient:
				return psPatternRadialGradient;
			default:
				return psShape;
			}
		}
	};
}
