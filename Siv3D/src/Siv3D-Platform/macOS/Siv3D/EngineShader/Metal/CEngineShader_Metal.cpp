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

# include "CEngineShader_Metal.hpp"
# include <Siv3D/MSL.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CEngineShader_Metal::~CEngineShader_Metal()
	{
		LOG_SCOPED_DEBUG("CEngineShader_Metal::~CEngineShader_Metal()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CEngineShader_Metal::init()
	{
		LOG_SCOPED_DEBUG("CEngineShader_Metal::init()");
		
		{
			m_vertexShaders << MSL{ U"VS_FullscreenTriangle" };
			m_vertexShaders << MSL{ U"VS_Shape" };
			m_vertexShaders << MSL{ U"VS_Pattern" };
			m_vertexShaders << MSL{ U"VS_FittedRoundDot" };
			m_vertexShaders << MSL{ U"VS_GradientRamp" };
			m_vertexShaders << MSL{ U"VS_GradientRampLinearUV" };
			m_vertexShaders << MSL{ U"VS_GradientRampRadialUV" };
			m_vertexShaders << MSL{ U"VS_TextureProcessing" };
			
			if (not m_vertexShaders.all([](const auto& vs) { return static_cast<bool>(vs); })) // もしロードに失敗したシェーダがあれば
			{
				throw InternalEngineError{ "Failed to load a engine shader" };
			}
		}
		
		{
			m_pixelShaders << MSL{ U"PS_FullscreenTriangle" };
			m_pixelShaders << MSL{ U"PS_Shape" };
			m_pixelShaders << MSL{ U"PS_Texture" };
			m_pixelShaders << MSL{ U"PS_LineDot" };
			m_pixelShaders << MSL{ U"PS_LineDash" };
			m_pixelShaders << MSL{ U"PS_LineLongDash" };
			m_pixelShaders << MSL{ U"PS_LineDashDot" };
			m_pixelShaders << MSL{ U"PS_LineRoundDot" };
			m_pixelShaders << MSL{ U"PS_PatternPolkaDot" };
			m_pixelShaders << MSL{ U"PS_PatternStripe" };
			m_pixelShaders << MSL{ U"PS_PatternGrid" };
			m_pixelShaders << MSL{ U"PS_PatternChecker" };
			m_pixelShaders << MSL{ U"PS_PatternTriangle" };
			m_pixelShaders << MSL{ U"PS_PatternHexGrid" };
			m_pixelShaders << MSL{ U"PS_MSDFFont" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_Outline" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_Shadow" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_OutlineShadow" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_Glow" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_RoundOutline" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_RoundOutlineShadow" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_SoftShadow" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_OuterGlow" };
			m_pixelShaders << MSL{ U"PS_MSDFFont_Print" };
			m_pixelShaders << MSL{ U"PS_PatternHalftone" };
			m_pixelShaders << MSL{ U"PS_PatternWave" };
			m_pixelShaders << MSL{ U"PS_PatternRipple" };
			m_pixelShaders << MSL{ U"PS_PatternWeave" };
			m_pixelShaders << MSL{ U"PS_PatternTruchet" };
			m_pixelShaders << MSL{ U"PS_PatternDashedGrid" };
			m_pixelShaders << MSL{ U"PS_PatternBurst" };
			m_pixelShaders << MSL{ U"PS_PatternZigzag" };
			m_pixelShaders << MSL{ U"PS_PatternBrick" };
			m_pixelShaders << MSL{ U"PS_PatternPixelTile" };
			m_pixelShaders << MSL{ U"PS_PatternMotif" };
			m_pixelShaders << MSL{ U"PS_PatternSpiral" };
			m_pixelShaders << MSL{ U"PS_PatternScales" };
			m_pixelShaders << MSL{ U"PS_PatternPolarGrid" };
			m_pixelShaders << MSL{ U"PS_PatternLinearGradient" };
			m_pixelShaders << MSL{ U"PS_PatternRadialGradient" };
			m_pixelShaders << MSL{ U"PS_FittedRoundDot" };
			m_pixelShaders << MSL{ U"PS_GradientRamp" };
			m_pixelShaders << MSL{ U"PS_GradientRampOKLab" };
			m_pixelShaders << MSL{ U"PS_ProcessingResample" };
			m_pixelShaders << MSL{ U"PS_ProcessingResampleRegion" };
			m_pixelShaders << MSL{ U"PS_ProcessingDownsample" };
			m_pixelShaders << MSL{ U"PS_ProcessingDownsampleRegion" };
			m_pixelShaders << MSL{ U"PS_ProcessingGaussian" };
			m_pixelShaders << MSL{ U"PS_ProcessingGaussianRegion" };
			m_pixelShaders << MSL{ U"PS_ProcessingDualUp" };
			m_pixelShaders << MSL{ U"PS_ProcessingDualUpRegion" };
			m_pixelShaders << MSL{ U"PS_ProcessingDualBlend" };
			m_pixelShaders << MSL{ U"PS_ProcessingDualBlendRegion" };
			
			if (not m_pixelShaders.all([](const auto& ps) { return static_cast<bool>(ps); })) // もしロードに失敗したシェーダがあれば
			{
				throw InternalEngineError{ "Failed to load a engine shader" };
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	getVS
	//
	////////////////////////////////////////////////////////////////

	const VertexShader& CEngineShader_Metal::getVS(const EngineVS vs) const
	{
		return m_vertexShaders[FromEnum(vs)];
	}

	////////////////////////////////////////////////////////////////
	//
	//	getPS
	//
	////////////////////////////////////////////////////////////////

	const PixelShader& CEngineShader_Metal::getPS(const EnginePS ps) const
	{
		return m_pixelShaders[FromEnum(ps)];
	}
}
