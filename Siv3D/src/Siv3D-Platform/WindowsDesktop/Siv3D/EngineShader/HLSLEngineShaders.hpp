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
# include <Siv3D/EngineShader/IEngineShader.hpp>

namespace s3d::HLSLEngineShaders
{
	template <class ID>
	struct Entry
	{
		ID id;
		FilePathView source;
		StringView entryPoint;
		FilePathView output;
	};

	inline constexpr Entry<EngineVS> VertexShaders[] =
	{
		{ EngineVS::FullScreenTriangle, U"fullscreen_triangle.hlsl", U"VS", U"fullscreen_triangle.vs" },
		{ EngineVS::Shape2D, U"2d.hlsl", U"VS_Shape", U"2d.vs" },
		{ EngineVS::Pattern2D, U"2d.hlsl", U"VS_Pattern", U"2d_pattern.vs" },
		{ EngineVS::FittedRoundDot, U"2d.hlsl", U"VS_FittedRoundDot", U"2d_fitted_round_dot.vs" },
		{ EngineVS::GradientRamp, U"2d.hlsl", U"VS_GradientRamp", U"2d_gradient_ramp.vs" },
		{ EngineVS::GradientRampLinearUV, U"2d.hlsl", U"VS_GradientRampLinearUV", U"2d_gradient_ramp_linear_uv.vs" },
		{ EngineVS::GradientRampRadialUV, U"2d.hlsl", U"VS_GradientRampRadialUV", U"2d_gradient_ramp_radial_uv.vs" },
		{ EngineVS::TextureProcessing, U"texture_processing.hlsl", U"VS_TextureProcessing", U"texture_processing.vs" },
	};

	inline constexpr Entry<EnginePS> PixelShaders[] =
	{
		{ EnginePS::FullScreenTriangle, U"fullscreen_triangle.hlsl", U"PS", U"fullscreen_triangle.ps" },
		{ EnginePS::Shape2D, U"2d.hlsl", U"PS_Shape", U"2d_shape.ps" },
		{ EnginePS::Texture2D, U"2d.hlsl", U"PS_Texture", U"2d_texture.ps" },

		{ EnginePS::LineDot, U"2d.hlsl", U"PS_LineDot", U"2d_line_dot.ps" },
		{ EnginePS::LineDash, U"2d.hlsl", U"PS_LineDash", U"2d_line_dash.ps" },
		{ EnginePS::LineLongDash, U"2d.hlsl", U"PS_LineLongDash", U"2d_line_long_dash.ps" },
		{ EnginePS::LineDashDot, U"2d.hlsl", U"PS_LineDashDot", U"2d_line_dash_dot.ps" },
		{ EnginePS::LineRoundDot, U"2d.hlsl", U"PS_LineRoundDot", U"2d_line_round_dot.ps" },

		{ EnginePS::PatternPolkaDot, U"2d.hlsl", U"PS_PatternPolkaDot", U"2d_pattern_polka_dot.ps" },
		{ EnginePS::PatternStripe, U"2d.hlsl", U"PS_PatternStripe", U"2d_pattern_stripe.ps" },
		{ EnginePS::PatternGrid, U"2d.hlsl", U"PS_PatternGrid", U"2d_pattern_grid.ps" },
		{ EnginePS::PatternChecker, U"2d.hlsl", U"PS_PatternChecker", U"2d_pattern_checker.ps" },
		{ EnginePS::PatternTriangle, U"2d.hlsl", U"PS_PatternTriangle", U"2d_pattern_triangle.ps" },
		{ EnginePS::PatternHexGrid, U"2d.hlsl", U"PS_PatternHexGrid", U"2d_pattern_hex_grid.ps" },

		{ EnginePS::FontMSDF, U"2d.hlsl", U"PS_MSDFFont", U"msdffont.ps" },
		{ EnginePS::FontMSDF_Outline, U"2d.hlsl", U"PS_MSDFFont_Outline", U"msdffont_outline.ps" },
		{ EnginePS::FontMSDF_Shadow, U"2d.hlsl", U"PS_MSDFFont_Shadow", U"msdffont_shadow.ps" },
		{ EnginePS::FontMSDF_OutlineShadow, U"2d.hlsl", U"PS_MSDFFont_OutlineShadow", U"msdffont_outline_shadow.ps" },
		{ EnginePS::FontMSDF_Glow, U"2d.hlsl", U"PS_MSDFFont_Glow", U"msdffont_glow.ps" },
		{ EnginePS::FontMSDF_RoundOutline, U"2d.hlsl", U"PS_MSDFFont_RoundOutline", U"msdffont_round_outline.ps" },
		{ EnginePS::FontMSDF_RoundOutlineShadow, U"2d.hlsl", U"PS_MSDFFont_RoundOutlineShadow", U"msdffont_round_outline_shadow.ps" },
		{ EnginePS::FontMSDF_SoftShadow, U"2d.hlsl", U"PS_MSDFFont_SoftShadow", U"msdffont_soft_shadow.ps" },
		{ EnginePS::FontMSDF_OuterGlow, U"2d.hlsl", U"PS_MSDFFont_OuterGlow", U"msdffont_outer_glow.ps" },
		{ EnginePS::FontPrint, U"2d.hlsl", U"PS_MSDFFont_Print", U"msdffont_print.ps" },

		{ EnginePS::PatternHalftone, U"2d.hlsl", U"PS_PatternHalftone", U"2d_pattern_halftone.ps" },
		{ EnginePS::PatternWave, U"2d.hlsl", U"PS_PatternWave", U"2d_pattern_wave.ps" },
		{ EnginePS::PatternRipple, U"2d.hlsl", U"PS_PatternRipple", U"2d_pattern_ripple.ps" },
		{ EnginePS::PatternWeave, U"2d.hlsl", U"PS_PatternWeave", U"2d_pattern_weave.ps" },
		{ EnginePS::PatternTruchet, U"2d.hlsl", U"PS_PatternTruchet", U"2d_pattern_truchet.ps" },
		{ EnginePS::PatternDashedGrid, U"2d.hlsl", U"PS_PatternDashedGrid", U"2d_pattern_dashed_grid.ps" },
		{ EnginePS::PatternBurst, U"2d.hlsl", U"PS_PatternBurst", U"2d_pattern_burst.ps" },
		{ EnginePS::PatternZigzag, U"2d.hlsl", U"PS_PatternZigzag", U"2d_pattern_zigzag.ps" },
		{ EnginePS::PatternBrick, U"2d.hlsl", U"PS_PatternBrick", U"2d_pattern_brick.ps" },
		{ EnginePS::PatternPixelTile, U"2d.hlsl", U"PS_PatternPixelTile", U"2d_pattern_pixel_tile.ps" },
		{ EnginePS::PatternMotif, U"2d.hlsl", U"PS_PatternMotif", U"2d_pattern_motif.ps" },
		{ EnginePS::PatternSpiral, U"2d.hlsl", U"PS_PatternSpiral", U"2d_pattern_spiral.ps" },
		{ EnginePS::PatternScales, U"2d.hlsl", U"PS_PatternScales", U"2d_pattern_scales.ps" },
		{ EnginePS::PatternPolarGrid, U"2d.hlsl", U"PS_PatternPolarGrid", U"2d_pattern_polar_grid.ps" },
		{ EnginePS::PatternLinearGradient, U"2d.hlsl", U"PS_PatternLinearGradient", U"2d_pattern_linear_gradient.ps" },
		{ EnginePS::PatternRadialGradient, U"2d.hlsl", U"PS_PatternRadialGradient", U"2d_pattern_radial_gradient.ps" },

		{ EnginePS::FittedRoundDot, U"2d.hlsl", U"PS_FittedRoundDot", U"2d_fitted_round_dot.ps" },
		{ EnginePS::GradientRamp, U"2d.hlsl", U"PS_GradientRamp", U"2d_gradient_ramp.ps" },
		{ EnginePS::GradientRampOKLab, U"2d.hlsl", U"PS_GradientRampOKLab", U"2d_gradient_ramp_oklab.ps" },

		{ EnginePS::ProcessingResample, U"texture_processing.hlsl", U"PS_ProcessingResample", U"texture_processing_resample.ps" },
		{ EnginePS::ProcessingResampleRegion, U"texture_processing.hlsl", U"PS_ProcessingResampleRegion", U"texture_processing_resample_region.ps" },
		{ EnginePS::ProcessingDownsample, U"texture_processing.hlsl", U"PS_ProcessingDownsample", U"texture_processing_downsample.ps" },
		{ EnginePS::ProcessingDownsampleRegion, U"texture_processing.hlsl", U"PS_ProcessingDownsampleRegion", U"texture_processing_downsample_region.ps" },
		{ EnginePS::ProcessingGaussian, U"texture_processing.hlsl", U"PS_ProcessingGaussian", U"texture_processing_gaussian.ps" },
		{ EnginePS::ProcessingGaussianRegion, U"texture_processing.hlsl", U"PS_ProcessingGaussianRegion", U"texture_processing_gaussian_region.ps" },
		{ EnginePS::ProcessingDualUp, U"texture_processing.hlsl", U"PS_ProcessingDualUp", U"texture_processing_dual_up.ps" },
		{ EnginePS::ProcessingDualUpRegion, U"texture_processing.hlsl", U"PS_ProcessingDualUpRegion", U"texture_processing_dual_up_region.ps" },
		{ EnginePS::ProcessingDualBlend, U"texture_processing.hlsl", U"PS_ProcessingDualBlend", U"texture_processing_dual_blend.ps" },
		{ EnginePS::ProcessingDualBlendRegion, U"texture_processing.hlsl", U"PS_ProcessingDualBlendRegion", U"texture_processing_dual_blend_region.ps" },
	};

	// 登録時にそのまま配列に追加できるよう、全 ID が列挙順に一度ずつ現れることを保証する。
	template <class ID, size_t N>
	[[nodiscard]]
	consteval bool IsValid(const Entry<ID> (&entries)[N], const StringView extension)
	{
		if (N != static_cast<size_t>(ID::Count))
		{
			return false;
		}

		for (size_t i = 0; i < N; ++i)
		{
			const auto& entry = entries[i];
			if ((static_cast<size_t>(entry.id) != i) || entry.source.isEmpty()
				|| entry.entryPoint.isEmpty() || (not entry.output.ends_with(extension)))
			{
				return false;
			}

			for (size_t j = 0; j < i; ++j)
			{
				if ((entries[j].output == entry.output)
					|| ((entries[j].entryPoint == entry.entryPoint) && (entries[j].source == entry.source)))
				{
					return false;
				}
			}
		}

		return true;
	}

	static_assert(IsValid(VertexShaders, U".vs"));
	static_assert(IsValid(PixelShaders, U".ps"));
}
