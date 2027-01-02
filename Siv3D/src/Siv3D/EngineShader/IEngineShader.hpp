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
# include <Siv3D/Common.hpp>
# include <Siv3D/VertexShader.hpp>
# include <Siv3D/PixelShader.hpp>

namespace s3d
{
	enum class EngineVS
	{
		FullScreenTriangle,
		Shape2D,
		Pattern2D,
		FittedRoundDot,
		GradientRamp,
		GradientRampLinearUV,
		GradientRampRadialUV,
		TextureProcessing,

		Count,
	};

	enum class EnginePS
	{
		FullScreenTriangle,
		Shape2D,
		Texture2D,
		LineDot,
		LineDash,
		LineLongDash,
		LineDashDot,
		LineRoundDot,
		PatternPolkaDot,
		PatternStripe,
		PatternGrid,
		PatternChecker,
		PatternTriangle,
		PatternHexGrid,
		FontMSDF,
		FontMSDF_Outline,
		FontMSDF_Shadow,
		FontMSDF_OutlineShadow,
		FontMSDF_Glow,
		FontMSDF_RoundOutline,
		FontMSDF_RoundOutlineShadow,
		FontMSDF_SoftShadow,
		FontMSDF_OuterGlow,
		FontPrint,
		PatternHalftone,
		PatternWave,
		PatternRipple,
		PatternWeave,
		PatternTruchet,
		PatternDashedGrid,
		PatternBurst,
		PatternZigzag,
		PatternBrick,
		PatternPixelTile,
		PatternMotif,
		PatternSpiral,
		PatternScales,
		PatternPolarGrid,
		PatternLinearGradient,
		PatternRadialGradient,
		FittedRoundDot,
		GradientRamp,
		GradientRampOKLab,
		ProcessingResample,
		ProcessingResampleRegion,
		ProcessingDownsample,
		ProcessingDownsampleRegion,
		ProcessingGaussian,
		ProcessingGaussianRegion,
		ProcessingDualUp,
		ProcessingDualUpRegion,
		ProcessingDualBlend,
		ProcessingDualBlendRegion,

		Count,
	};

	class SIV3D_NOVTABLE ISiv3DEngineShader
	{
	public:

		[[nodiscard]]
		static ISiv3DEngineShader* Create();

		virtual ~ISiv3DEngineShader() = default;

		virtual void init() = 0;

		virtual const VertexShader& getVS(EngineVS vs) const = 0;

		virtual const PixelShader& getPS(EnginePS ps) const = 0;
	};
}
