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

// PS_Mask multiplies the tinted texture at slot 0 by the alpha of the mask at slot 1.
// Both textures use the same UVs and sampler 0.

#include <metal_stdlib>
using namespace metal;

struct PSInput
{
	float4 position [[position]];
	float4 colorPMA;
	float2 uv;
};

struct PSConstants2D
{
	float4 g_patternBackgroundColorMul;
	float4 g_colorAdd;
	float4 g_sdfParam;
	float4 g_sdfOutlineColorPMA;
	float4 g_sdfShadowColorPMA;
};

inline float4 s3d_textureColor(float4 vertexColorPMA, const float4 textureColorPMA, constant PSConstants2D* c)
{
	vertexColorPMA *= textureColorPMA;
	return (vertexColorPMA + (c->g_colorAdd * vertexColorPMA.a));
}

fragment
float4 PS_Mask(	PSInput input [[stage_in]],
				constant PSConstants2D* c0 [[buffer(0)]],
				texture2d<float> texture0 [[texture(0)]],
				texture2d<float> mask [[texture(1)]],
				sampler sampler0 [[sampler(0)]])
{
	const float4 colorPMA = s3d_textureColor(input.colorPMA, texture0.sample(sampler0, input.uv), c0);
	return (colorPMA * mask.sample(sampler0, input.uv).a);
}
