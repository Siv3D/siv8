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

# include "CEngineShader_D3D11.hpp"
# include <Siv3D/HLSL.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CEngineShader_D3D11::~CEngineShader_D3D11()
	{
		LOG_SCOPED_DEBUG("CEngineShader_D3D11::~CEngineShader_D3D11()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CEngineShader_D3D11::init()
	{
		LOG_SCOPED_DEBUG("CEngineShader_D3D11::init()");

		// エンジンシェーダを再コンパイルする場合、0 を 1 に変更する
	# if 1

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/fullscreen_triangle.hlsl", U"engine/shader/d3d11/fullscreen_triangle.vs", ShaderStage::Vertex, U"VS"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/fullscreen_triangle.hlsl", U"engine/shader/d3d11/fullscreen_triangle.ps", ShaderStage::Pixel, U"PS"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d.vs", ShaderStage::Vertex, U"VS_Shape"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern.vs", ShaderStage::Vertex, U"VS_Pattern"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_shape.ps", ShaderStage::Pixel, U"PS_Shape"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_texture.ps", ShaderStage::Pixel, U"PS_Texture"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_line_dot.ps", ShaderStage::Pixel, U"PS_LineDot"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_line_dash.ps", ShaderStage::Pixel, U"PS_LineDash"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_line_long_dash.ps", ShaderStage::Pixel, U"PS_LineLongDash"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_line_dash_dot.ps", ShaderStage::Pixel, U"PS_LineDashDot"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_line_round_dot.ps", ShaderStage::Pixel, U"PS_LineRoundDot"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_fitted_round_dot.vs", ShaderStage::Vertex, U"VS_FittedRoundDot"))
		{
			throw InternalEngineError{ "Failed to compile VS_FittedRoundDot" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_fitted_round_dot.ps", ShaderStage::Pixel, U"PS_FittedRoundDot"))
		{
			throw InternalEngineError{ "Failed to compile PS_FittedRoundDot" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_polka_dot.ps", ShaderStage::Pixel, U"PS_PatternPolkaDot"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_stripe.ps", ShaderStage::Pixel, U"PS_PatternStripe"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_grid.ps", ShaderStage::Pixel, U"PS_PatternGrid"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_checker.ps", ShaderStage::Pixel, U"PS_PatternChecker"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_triangle.ps", ShaderStage::Pixel, U"PS_PatternTriangle"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_hex_grid.ps", ShaderStage::Pixel, U"PS_PatternHexGrid"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont.ps", ShaderStage::Pixel, U"PS_MSDFFont"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_outline.ps", ShaderStage::Pixel, U"PS_MSDFFont_Outline"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_shadow.ps", ShaderStage::Pixel, U"PS_MSDFFont_Shadow"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_outline_shadow.ps", ShaderStage::Pixel, U"PS_MSDFFont_OutlineShadow"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_glow.ps", ShaderStage::Pixel, U"PS_MSDFFont_Glow"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_round_outline.ps", ShaderStage::Pixel, U"PS_MSDFFont_RoundOutline"))
		{
			throw InternalEngineError{ "Failed to compile PS_MSDFFont_RoundOutline" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_round_outline_shadow.ps", ShaderStage::Pixel, U"PS_MSDFFont_RoundOutlineShadow"))
		{
			throw InternalEngineError{ "Failed to compile PS_MSDFFont_RoundOutlineShadow" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_soft_shadow.ps", ShaderStage::Pixel, U"PS_MSDFFont_SoftShadow"))
		{
			throw InternalEngineError{ "Failed to compile PS_MSDFFont_SoftShadow" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_outer_glow.ps", ShaderStage::Pixel, U"PS_MSDFFont_OuterGlow"))
		{
			throw InternalEngineError{ "Failed to compile PS_MSDFFont_OuterGlow" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/msdffont_print.ps", ShaderStage::Pixel, U"PS_MSDFFont_Print"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_halftone.ps", ShaderStage::Pixel, U"PS_PatternHalftone"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_wave.ps", ShaderStage::Pixel, U"PS_PatternWave"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_ripple.ps", ShaderStage::Pixel, U"PS_PatternRipple"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_weave.ps", ShaderStage::Pixel, U"PS_PatternWeave"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_truchet.ps", ShaderStage::Pixel, U"PS_PatternTruchet"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_dashed_grid.ps", ShaderStage::Pixel, U"PS_PatternDashedGrid"))
		{
			throw InternalEngineError{ "Failed to compile PS_PatternDashedGrid" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/2d.hlsl", U"engine/shader/d3d11/2d_pattern_burst.ps", ShaderStage::Pixel, U"PS_PatternBurst"))
		{
			throw InternalEngineError{ "Failed to compile PS_PatternBurst" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing.vs", ShaderStage::Vertex, U"VS_TextureProcessing"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_resample.ps", ShaderStage::Pixel, U"PS_ProcessingResample"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_resample_region.ps", ShaderStage::Pixel, U"PS_ProcessingResampleRegion"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_downsample.ps", ShaderStage::Pixel, U"PS_ProcessingDownsample"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_downsample_region.ps", ShaderStage::Pixel, U"PS_ProcessingDownsampleRegion"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_gaussian.ps", ShaderStage::Pixel, U"PS_ProcessingGaussian"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_gaussian_region.ps", ShaderStage::Pixel, U"PS_ProcessingGaussianRegion"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_dual_up.ps", ShaderStage::Pixel, U"PS_ProcessingDualUp"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_dual_up_region.ps", ShaderStage::Pixel, U"PS_ProcessingDualUpRegion"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_dual_blend.ps", ShaderStage::Pixel, U"PS_ProcessingDualBlend"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

		if (not Platform::Windows::CompileHLSLFromFile(U"engine/shader/d3d11/texture_processing.hlsl", U"engine/shader/d3d11/texture_processing_dual_blend_region.ps", ShaderStage::Pixel, U"PS_ProcessingDualBlendRegion"))
		{
			throw InternalEngineError{ "Failed to compile a engine shader" };
		}

	# endif

		{
			m_vertexShaders << HLSL{ U"engine/shader/d3d11/fullscreen_triangle.vs" };
			m_vertexShaders << HLSL{ U"engine/shader/d3d11/2d.vs" };
			m_vertexShaders << HLSL{ U"engine/shader/d3d11/2d_pattern.vs" };
			m_vertexShaders << HLSL{ U"engine/shader/d3d11/2d_fitted_round_dot.vs" };
			m_vertexShaders << HLSL{ U"engine/shader/d3d11/texture_processing.vs" };

			if (not m_vertexShaders.all([](const auto& vs) { return static_cast<bool>(vs); })) // もしロードに失敗したシェーダがあれば
			{
				throw InternalEngineError{ "Failed to load a engine shader" };
			}
		}

		{
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/fullscreen_triangle.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_shape.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_texture.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_line_dot.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_line_dash.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_line_long_dash.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_line_dash_dot.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_line_round_dot.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_polka_dot.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_stripe.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_grid.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_checker.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_triangle.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_hex_grid.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_outline.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_shadow.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_outline_shadow.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_glow.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_round_outline.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_round_outline_shadow.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_soft_shadow.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_outer_glow.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/msdffont_print.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_halftone.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_wave.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_ripple.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_weave.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_truchet.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_dashed_grid.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_pattern_burst.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/2d_fitted_round_dot.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_resample.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_resample_region.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_downsample.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_downsample_region.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_gaussian.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_gaussian_region.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_dual_up.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_dual_up_region.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_dual_blend.ps" };
			m_pixelShaders << HLSL{ U"engine/shader/d3d11/texture_processing_dual_blend_region.ps" };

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

	const VertexShader& CEngineShader_D3D11::getVS(const EngineVS vs) const
	{
		return m_vertexShaders[FromEnum(vs)];
	}

	////////////////////////////////////////////////////////////////
	//
	//	getPS
	//
	////////////////////////////////////////////////////////////////

	const PixelShader& CEngineShader_D3D11::getPS(const EnginePS ps) const
	{
		return m_pixelShaders[FromEnum(ps)];
	}
}
