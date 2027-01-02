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

Texture2D		g_texture0 : register(t0);
SamplerState	g_sampler0 : register(s0);

struct VSInput
{
	float2 position	: POSITION;
	float2 uv		: TEXCOORD0;
	float4 color	: COLOR0;
};

struct PSInput
{
	float4 position	: SV_POSITION;
	float4 colorPMA	: COLOR0;
	float2 uv		: TEXCOORD0;
};

cbuffer VSConstants2D : register(b0)
{
	row_major float3x4 g_transform;
	float4 g_colorMul;
}

cbuffer PSConstants2D : register(b0)
{
	float4 g_patternBackgroundColorMul;
	float4 g_colorAdd;
	float4 g_sdfParam;
	float4 g_sdfOutlineColorPMA;
	float4 g_sdfShadowColorPMA;
}

cbuffer PSEffectConstants2D : register(b1)
{
	// [0] = (m11, m12, m31, m32); [1] = (m21, m22, param0, param1).
	row_major float2x4 g_patternUVTransform;
	float4 g_patternBackgroundColor;
	// Type-specific payload, decoded by the selected pattern shader.
	float4 g_patternExtraParams;
}

inline float2 s3d_transformPoint2D(const float2 position, const float2x4 transform)
{
	const float2 translation = transform._13_14;
	const float2 basisX = transform._11_12;
	const float2 basisY = transform._21_22;
	return (translation + (position.x * basisX) + (position.y * basisY));
}

inline float4 s3d_positionTransform(const float2 position, const float3x4 transform)
{
	const float4 clip = mul(float3(position, 1.0f), transform);
	return float4(clip.xy, 0.0f, clip.w);
}

inline float4 s3d_premultiplyAlpha(const float4 color)
{
	return float4((color.rgb * color.a), color.a);
}

inline float4 s3d_applyColorAdd(const float4 colorPMA, const float4 colorAdd)
{
	return (colorPMA + (colorAdd * colorPMA.a));
}

inline float4 s3d_textureColor(float4 vertexColorPMA, const float4 textureColorPMA)
{
	vertexColorPMA *= textureColorPMA;
	return s3d_applyColorAdd(vertexColorPMA, g_colorAdd);
}

////////////////////////////////////////////////////////////////
//
//	Basic VS / PS
//
////////////////////////////////////////////////////////////////

PSInput VS_Shape(VSInput input)
{
	PSInput result;
	result.position	= s3d_positionTransform(input.position, g_transform);
	result.colorPMA = s3d_premultiplyAlpha(input.color * g_colorMul);
	result.uv		= input.uv;
	return result;
}

// Pass drawing coordinates for perspective-correct pattern interpolation.
PSInput VS_Pattern(VSInput input)
{
	PSInput result;
	result.position	= s3d_positionTransform(input.position, g_transform);
	result.colorPMA = s3d_premultiplyAlpha(input.color * g_colorMul);
	result.uv		= input.position;
	return result;
}

float4 PS_Shape(PSInput input) : SV_TARGET
{
	return s3d_applyColorAdd(input.colorPMA, g_colorAdd);
}

float4 PS_Texture(PSInput input) : SV_TARGET
{
	return s3d_textureColor(input.colorPMA, g_texture0.Sample(g_sampler0, input.uv));
}

////////////////////////////////////////////////////////////////
//
//	Line Patterns
//
////////////////////////////////////////////////////////////////

// Straight RoundDot lines share one quad regardless of the fitted pitch.
struct FittedRoundDotInput
{
	float4 position : SV_POSITION;
	float4 colorPMA : COLOR0;
	float3 uvPitch  : TEXCOORD0;
};

FittedRoundDotInput VS_FittedRoundDot(VSInput input)
{
	FittedRoundDotInput result;
	result.position = s3d_positionTransform(input.position, g_transform);
	result.colorPMA = s3d_premultiplyAlpha(input.color * g_colorMul);
	result.uvPitch = float3(input.uv.x, sign(input.uv.y), abs(input.uv.y));
	return result;
}

float4 PS_FittedRoundDot(FittedRoundDotInput input) : SV_TARGET
{
	const float x = (2.0f * frac(input.uvPitch.x) - 1.0f) * input.uvPitch.z;
	const float w = 0.5f * fwidth(input.uvPitch.y);
	const float alpha = 1.0f - smoothstep(1.0f - w, 1.0f + w, length(float2(x, input.uvPitch.y)));
	return s3d_applyColorAdd(input.colorPMA * alpha, g_colorAdd);
}

float4 PS_LineDot(PSInput input) : SV_TARGET
{
	float4 result = input.colorPMA;

	const float u = (0.5 * (input.uv.x - 0.5));
	const float w = fwidth(u);
	const float value = abs(2.0 * frac(u) - 1.0);
	const float alpha = smoothstep((0.5 - w), (0.5 + w), value);
	result *= alpha;

	return s3d_applyColorAdd(result, g_colorAdd);
}

float4 PS_LineDash(PSInput input) : SV_TARGET
{
	float4 result = input.colorPMA;

	const float u = (0.25 * (input.uv.x - 1.0));
	const float w = fwidth(u);
	const float distance = abs(2.0 * frac(u) - 1.0);
	const float alpha = smoothstep((0.4 - w), (0.4 + w), distance);
	result *= alpha;

	return s3d_applyColorAdd(result, g_colorAdd);
}

float4 PS_LineLongDash(PSInput input) : SV_TARGET
{
	float4 result = input.colorPMA;

	const float u = (0.1 * (input.uv.x - 1.0));
	const float w = fwidth(u);
	const float distance = abs(2.0 * frac(u) - 1.0);
	const float alpha = smoothstep((0.3 - w), (0.3 + w), distance);
	result *= alpha;

	return s3d_applyColorAdd(result, g_colorAdd);
}

float4 PS_LineDashDot(PSInput input) : SV_TARGET
{
	float4 result = input.colorPMA;

	const float u = (0.1 * (input.uv.x - 1.0));
	const float u2 = (u + 0.5);
	const float w = fwidth(u);
	const float distance = abs(2.0 * frac(u) - 1.0);
	const float distance2 = abs(2.0 * frac(u2) - 1.0);
	const float alpha1 = smoothstep((0.4 - w), (0.4 + w), distance);
	const float alpha2 = smoothstep((0.9 - w), (0.9 + w), distance2);
	result *= max(alpha1, alpha2);

	return s3d_applyColorAdd(result, g_colorAdd);
}

float4 PS_LineRoundDot(PSInput input) : SV_TARGET
{
	float4 result = input.colorPMA;

	const float2 uv = ((input.uv + float2(0.5, 0.0)) * float2(0.5, 1));
	const float w = fwidth(uv.y);
	const float distance = length(float2(4.0, 2.0) * frac(uv) - float2(2.0, 1.0));
	const float alpha = (1.0 - smoothstep((1.0 - w), (1.0 + w), distance));
	result *= alpha;

	return s3d_applyColorAdd(result, g_colorAdd);
}

////////////////////////////////////////////////////////////////
//
//	Patterns
//
////////////////////////////////////////////////////////////////
	
inline float4 Pattern_BackgroundColorPMA()
{
	return s3d_premultiplyAlpha(g_patternBackgroundColor * g_patternBackgroundColorMul);
}

inline float2 Pattern_UVTransform(const float2 drawingPosition)
{
	return s3d_transformPoint2D(drawingPosition, g_patternUVTransform);
}

inline float2 Pattern_Integral(float2 v)
{
	v /= 2.0;
	return (floor(v) + max((2.0 * frac(v) - 1.0), 0.0));
}

inline float Pattern_CheckersFiltered(const float2 p, const float2 axisIntensity)
{
	// Each axis has its own footprint under nonuniform transforms.
	const float2 w = fwidth(p);
	float2 i = (Pattern_Integral(p + 0.5 * w) - Pattern_Integral(p - 0.5 * w));
	// A fixed mesh UV samples one cell on that axis. Keep the other axis filtered.
	const float2 fixedAxis = step(w, float2(0.0f, 0.0f));
	i += fixedAxis * step(float2(0.5f, 0.5f), frac(p * 0.5f));
	i *= axisIntensity;
	i /= (w + fixedAxis);
	return (i.x + i.y - 2.0 * i.x * i.y);
}

// Box filter a periodic band. Width and footprint are in periods, distance2
// is twice the distance to the nearest centerline. Above one period use the mean.
inline float Pattern_BandCoverage(float width, float distance2, float footprint)
{
	// Constant UVs are valid. At a band edge use the symmetric limit of the filter.
	const float inv = 1.0f / clamp(footprint, 1.0e-12f, 1.0f);
	const float ramp = 0.5f + 0.5f * (width - distance2) * inv;
	// A pixel can contain at most one band's width and at most one gap's width.
	const float lower = saturate(1.0f - (1.0f - width) * inv);
	const float upper = saturate(width * inv);
	return min(upper, max(lower, ramp));
}

inline float Pattern_DotCoverage(float2 patternUV, float2 repeat, float radius)
{
	// Equal distances on a symmetric 2x2 quad can have zero derivatives.
	// Use the UV Jacobian's norm to keep this circular filter invariant under rotation.
	const float2 dx = ddx(patternUV);
	const float2 dy = ddy(patternUV);
	const float inv = rsqrt(max(dot(dx, dx) + dot(dy, dy), 1.0e-24f));
	return (smoothstep(-1.0f, 1.0f, (radius - length(repeat)) * inv) * saturate(radius * inv));
}

inline float2 Pattern_Skew(const float2 v)
{
	const float2x2 transform = float2x2(1.0, (1.0 / tan(3.1415926535 / 3.0)), 0.0, (1.0 / sin(3.1415926535 / 3.0)));
	return mul(transform, v);
}

inline float Pattern_Hex(const float2 p)
{
	const float2 HEX = float2(1, 1.73205081);
	const float4 t = (floor(float4(p, p - float2(0.5, 1)) / HEX.xyxy) + float4(0.5, 0.5, 0.5, 0.5));
	const float4 h = float4((p - t.xy * HEX), (p - (t.zw + float2(0.5, 0.5)) * HEX));
	const float2 hex = abs((dot(h.xy, h.xy) < dot(h.zw, h.zw)) ? h.xy : h.zw);
	return max(dot(hex, (HEX * 0.5)), hex.x);
}

float4 PS_PatternPolkaDot(PSInput input) : SV_TARGET
{
	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float2 repeat = (2.0 * frac(patternUV) - 1.0);
	const float normalizedRadius = g_patternUVTransform[1].z;
	const float coverage = Pattern_DotCoverage(patternUV, repeat, normalizedRadius);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, primary, coverage), g_colorAdd);
}

float4 PS_PatternHalftone(PSInput input) : SV_TARGET
{
	const float normalizedMinRadius = g_patternUVTransform[1].z; // 2 * minRadius / pitch
	const float normalizedMaxRadius = g_patternUVTransform[1].w; // 2 * maxRadius / pitch
	// Linear radius field expressed in pattern UV coordinates.
	const float2 radiusFieldGradient = g_patternExtraParams.xy;
	const float radiusFieldBias = g_patternExtraParams.z;

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float2 cellCenter = (floor(patternUV) + 0.5f);
	const float2 repeat = (2.0f * (patternUV - cellCenter));
	const float radiusBlend = saturate(dot(cellCenter, radiusFieldGradient) + radiusFieldBias);
	const float normalizedRadius = lerp(normalizedMinRadius, normalizedMaxRadius,
		(radiusBlend * radiusBlend * (3.0f - 2.0f * radiusBlend)));
	const float coverage = Pattern_DotCoverage(patternUV, repeat, normalizedRadius);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, primary, coverage), g_colorAdd);
}

float4 PS_PatternWave(PSInput input) : SV_TARGET
{
	const float normalizedThickness = g_patternUVTransform[1].z; // thickness / pitch
	const float normalizedAmplitude = g_patternUVTransform[1].w; // amplitude / pitch
	const float slopeAmplitude = g_patternExtraParams.x; // 2 * pi * amplitude / wavelength

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float phase = (6.28318530718f * patternUV.x);
	const float waveCoord = (patternUV.y - normalizedAmplitude * sin(phase) + 0.5f);
	const float slope = (slopeAmplitude * cos(phase));
	// First-order normal-width correction, not an exact distance to the sine curve.
	const float width = saturate(normalizedThickness * sqrt(1.0f + slope * slope));
	// Differentiate before wrapping; zero amplitude uses the Stripe filter.
	const float fw = fwidth(waveCoord);
	const float value = abs(2.0f * frac(waveCoord) - 1.0f);
	const float coverage = Pattern_BandCoverage(width, value, fw);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, primary, coverage), g_colorAdd);
}

float4 PS_PatternRipple(PSInput input) : SV_TARGET
{
	const float normalizedThickness = g_patternUVTransform[1].z; // thickness / pitch
	const float normalizedRadiusOffset = g_patternUVTransform[1].w; // radiusOffset / pitch

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float ringCoord = (length(patternUV) - normalizedRadiusOffset + 0.5f);
	// Continuous UV derivatives remain defined at the radial center, including
	// a 2x2 fragment quad whose four samples have equal distance to the center.
	const float fw = length(fwidth(patternUV));
	const float value = abs(2.0f * frac(ringCoord) - 1.0f);
	const float coverage = Pattern_BandCoverage(normalizedThickness, value, fw);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, primary, coverage), g_colorAdd);
}

float4 PS_PatternBurst(PSInput input) : SV_TARGET
{
	const float cycles = g_patternUVTransform[1].z; // rayCount / (2 * pi)
	const float ratio = g_patternUVTransform[1].w;
	const float2 q = Pattern_UVTransform(input.uv);
	// Differentiate the direction analytically, across the atan2 seam as well.
	const float2 tangent = float2(-q.y, q.x);
	const float span = cycles * (abs(dot(tangent, ddx(q))) + abs(dot(tangent, ddy(q))));
	const float radiusSq = dot(q, q);
	// Use the mean at the center and where the footprint spans a full period.
	float coverage = ratio;
	if (span < radiusSq)
	{
		const float phase = atan2(q.x, -q.y) * cycles;
		const float value = abs(2.0f * frac(phase + 0.5f) - 1.0f);
		coverage = Pattern_BandCoverage(ratio, value, span / radiusSq);
	}
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

float4 PS_PatternWeave(PSInput input) : SV_TARGET
{
	const float normalizedBandWidth = g_patternUVTransform[1].z; // thickness / pitch
	const float normalizedClearanceWidth = g_patternUVTransform[1].w; // (thickness + 2 * gap) / pitch

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float2 fw = fwidth(patternUV);
	const float2 value = abs(2.0f * frac(patternUV + 0.5f) - 1.0f);
	const float2 band = float2(Pattern_BandCoverage(normalizedBandWidth, value.x, fw.x),
		Pattern_BandCoverage(normalizedBandWidth, value.y, fw.y));
	const float2 expanded = float2(Pattern_BandCoverage(normalizedClearanceWidth, value.x, fw.x),
		Pattern_BandCoverage(normalizedClearanceWidth, value.y, fw.y));
	// Filter the crossing parity too: at maximum gap, cuts reach cell boundaries.
	const float horizontalOver = Pattern_CheckersFiltered(patternUV + 0.5f, float2(1.0f, 1.0f));
	const float verticalCut = ((expanded.x - band.x) * band.y);
	const float horizontalCut = ((expanded.y - band.y) * band.x);
	const float coverage = (max(band.x, band.y) - lerp(verticalCut, horizontalCut, horizontalOver));
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, primary, coverage), g_colorAdd);
}

// Matches Pattern::Truchet::Layout.
static const uint Pattern_TruchetLayoutRandom = 0u;
static const uint Pattern_TruchetLayoutAlternating = 2u;

inline uint Pattern_DecodeSeed(float2 seedHalves)
{
	// The CPU stores finite numeric 16-bit halves, not bit-cast float payloads.
	const uint seedLow = uint(seedHalves.x);
	const uint seedHigh = uint(seedHalves.y);
	return (seedLow | (seedHigh << 16));
}

inline uint Pattern_CellHash(float2 cell, uint seed)
{
	// Hash exact IEEE-754 bits of half-integer cell centers. This avoids signed
	// float-to-int conversion limits and gives +0/-0 the same key at the origin.
	uint2 key = asuint(cell + 0.5f);
	// Keep the two sign bits from canceling in the XOR across the origin.
	key.y ^= (key.y >> 31u);
	uint h = ((key.x * 0x9E3779B9u) ^ (key.y * 0x85EBCA6Bu) ^ seed);
	h ^= (h >> 16);
	h *= 0x7FEB352Du;
	h ^= (h >> 15);
	h *= 0x846CA68Bu;
	h ^= (h >> 16);
	return h;
}

float4 PS_PatternTruchet(PSInput input) : SV_TARGET
{
	const float normalizedThickness = g_patternUVTransform[1].z; // thickness / pitch

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float2 cell = floor(patternUV);
	float2 tilePosition = (patternUV - cell);
	const uint layout = uint(g_patternExtraParams.z);
	bool flip = false; // Uniform (1) keeps the original orientation.
	if (layout == Pattern_TruchetLayoutRandom)
	{
		const uint seed = Pattern_DecodeSeed(g_patternExtraParams.xy);
		flip = ((Pattern_CellHash(cell, seed) & 1u) != 0u);
	}
	else if (layout == Pattern_TruchetLayoutAlternating)
	{
		flip = (frac(dot(cell, float2(0.5f, 0.5f))) > 0.25f);
	}
	tilePosition.x = (flip ? (1.0f - tilePosition.x) : tilePosition.x);
	// These equal-radius circles are disjoint, so the nearer center gives the nearer arc.
	const float2 oppositeCornerOffset = (tilePosition - 1.0f);
	const float distance = abs(sqrt(min(dot(tilePosition, tilePosition),
		dot(oppositeCornerOffset, oppositeCornerOffset))) - 0.5f);
	// Differentiate the continuous coordinates, not tile-dependent arc distances.
	const float fw = length(fwidth(patternUV));
	const float coverage = Pattern_BandCoverage(normalizedThickness, 2.0f * distance, fw);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, primary, coverage), g_colorAdd);
}

float4 PS_PatternStripe(PSInput input) : SV_TARGET
{
	const float normalizedThickness = g_patternUVTransform[1].z; // thicknessScale / 2

	const float2 drawingPosition = input.uv;
	const float stripeCoord = Pattern_UVTransform(drawingPosition).x;
	const float fw = fwidth(stripeCoord);
	const float value = abs(2.0f * frac(stripeCoord) - 1.0f);
	const float coverage = Pattern_BandCoverage(normalizedThickness, value, fw);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, primary, coverage), g_colorAdd);
}

float4 PS_PatternGrid(PSInput input) : SV_TARGET
{
	const float normalizedThickness = g_patternUVTransform[1].z; // thicknessScale / 2 on both axes

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float2 fw = fwidth(patternUV);
	const float2 value = abs(2.0f * frac(patternUV) - 1.0f);
	const float coverage = max(Pattern_BandCoverage(normalizedThickness, value.x, fw.x),
		Pattern_BandCoverage(normalizedThickness, value.y, fw.y));
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, primary, coverage), g_colorAdd);
}

float4 PS_PatternDashedGrid(PSInput input) : SV_TARGET
{
	const float width = g_patternUVTransform[1].z; // thickness / pitch
	const float dashRatio = g_patternUVTransform[1].w;
	const float dashesPerCell = g_patternExtraParams.x;
	const float2 uv = Pattern_UVTransform(input.uv);
	const float2 fw = fwidth(uv);
	const float2 lineDistance = abs(2.0f * frac(uv + 0.5f) - 1.0f);
	const float2 band = float2(Pattern_BandCoverage(width, lineDistance.x, fw.x),
		Pattern_BandCoverage(width, lineDistance.y, fw.y));

	// Each crossing is a dash center. Filter along the line in dash periods.
	const float2 dashDistance = abs(2.0f * frac(uv * dashesPerCell + 0.5f) - 1.0f);
	const float2 dash = float2(Pattern_BandCoverage(dashRatio, dashDistance.x, fw.x * dashesPerCell),
		Pattern_BandCoverage(dashRatio, dashDistance.y, fw.y * dashesPerCell));
	const float coverage = max(band.x * dash.y, band.y * dash.x);
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

float4 PS_PatternChecker(PSInput input) : SV_TARGET
{
	const float2 axisIntensity = g_patternUVTransform[1].zw; // (verticalIntensity, horizontalIntensity)

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float c = Pattern_CheckersFiltered(patternUV, axisIntensity);

	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();

	return s3d_applyColorAdd(lerp(primary, background, c), g_colorAdd);
}

float4 PS_PatternTriangle(PSInput input) : SV_TARGET
{
	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float2 fw = (fwidth(patternUV) * 0.25);

	const float2 s1 = Pattern_Skew(patternUV + float2(-fw.x, -fw.y));
	const float2 s2 = Pattern_Skew(patternUV + float2(fw.x, fw.y));
	const float2 s3 = Pattern_Skew(patternUV + float2(-fw.x, fw.y));
	const float2 s4 = Pattern_Skew(patternUV + float2(fw.x, -fw.y));

	const float4 f1 = frac(float4(s1, s2));
	const float4 f2 = frac(float4(s3, s4));
	const float4 ss = float4(step(f1.x, f1.y), step(f1.z, f1.w), step(f2.x, f2.y), step(f2.z, f2.w));
	const float c = dot(ss, 0.25);

	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();

	return s3d_applyColorAdd(lerp(primary, background, c), g_colorAdd);
}

float4 PS_PatternHexGrid(PSInput input) : SV_TARGET
{
	const float cellEdgeThreshold = g_patternUVTransform[1].z; // 0.5 - thicknessScale * 0.25

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition);
	const float2 fw = fwidth(patternUV);
	const float footprint = max(fw.x, fw.y);
	const float width = (1.0f - 2.0f * cellEdgeThreshold);
	const float distance2 = (1.0f - 2.0f * Pattern_Hex(patternUV));
	const float band = Pattern_BandCoverage(width, distance2, footprint);
	// The unpainted hexagon has side length (1 - width) relative to its cell.
	const float mean = (width * (2.0f - width));
	const float c = lerp(band, mean, saturate(4.0f * footprint - 1.0f));

	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA();

	return s3d_applyColorAdd(lerp(background, primary, c), g_colorAdd);
}

// One screen pixel in a square lattice. Compute from continuous UVs before folding cells.
inline float Pattern_PixelSize(float2 uv)
{
	const float2 dx = ddx(uv);
	const float2 dy = ddy(uv);
	return sqrt(max(0.5f * (dot(dx, dx) + dot(dy, dy)), 1.0e-24f));
}

float4 PS_PatternZigzag(PSInput input) : SV_TARGET
{
	const float width = g_patternUVTransform[1].z; // Vertical span, corrected for the slope.
	const float amplitude = g_patternUVTransform[1].w;
	const float2 uv = Pattern_UVTransform(input.uv);
	const float x = frac(uv.x);
	const float wave = (1.0f - abs(4.0f * x - 2.0f));
	const float phase = (uv.y - amplitude * wave);
	// Differentiate the current segment, even when a quad straddles a corner.
	const float slope = ((x < 0.5f) ? 4.0f : -4.0f) * amplitude;
	const float2 normal = float2(-slope, 1.0f);
	const float fw = (abs(dot(normal, ddx(uv))) + abs(dot(normal, ddy(uv))));
	const float value = abs(2.0f * frac(phase + 0.5f) - 1.0f);
	const float coverage = Pattern_BandCoverage(width, value, fw);
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

float4 PS_PatternBrick(PSInput input) : SV_TARGET
{
	const float2 joint = g_patternUVTransform[1].zw;
	const float rowOffset = g_patternExtraParams.z;
	const float variation = g_patternExtraParams.w;
	float2 uv = Pattern_UVTransform(input.uv);
	const float2 fw = fwidth(uv);
	uv.x -= (floor(uv.y) * rowOffset);

	const float2 d = abs(2.0f * frac(uv + 0.5f) - 1.0f);
	const float x = Pattern_BandCoverage(joint.x, d.x, fw.x);
	const float y = Pattern_BandCoverage(joint.y, d.y, fw.y);
	float tone = 0.0f;
	if (variation > 0.0f)
	{
		const uint seed = Pattern_DecodeSeed(g_patternExtraParams.xy);
		const uint hash = Pattern_CellHash(floor(uv), seed);
		const float random = (float(hash & 0xFFFFu) / 65536.0f);
		tone = variation * lerp(random, 0.5f, saturate(2.0f * max(fw.x, fw.y) - 0.5f));
	}
	// Only the area between both pairs of joints shows the brick color.
	const float coverage = (1.0f - (1.0f - tone) * (1.0f - x) * (1.0f - y));
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

inline float Pattern_TileRow(uint2 words, uint row, uint3 shifts, float3 weights)
{
	const uint word = (((row & 4u) != 0u) ? words.y : words.x);
	const uint bits = (word >> ((row & 3u) * 8u));
	return dot(float3((uint3(bits, bits, bits) >> shifts) & 1u), weights);
}

float4 PS_PatternPixelTile(PSInput input) : SV_TARGET
{
	const float mean = g_patternUVTransform[1].z;
	const uint4 pairs = uint4(g_patternExtraParams);
	const uint2 words = (pairs.xz | (pairs.yw << 16u));
	const float2 uv = Pattern_UVTransform(input.uv);
	const float2 fw = fwidth(uv);
	// Up to two dots per pixel, the footprint can reach at most one neighbor on each side.
	const float2 span = clamp(fw, 1.0e-12f, 2.0f);
	const float2 local = frac(uv);
	const float2 before = max(0.5f - local / span, 0.0f);
	const float2 after = max(0.5f - (1.0f - local) / span, 0.0f);
	const float3 weights = float3(before.x, 1.0f - before.x - after.x, after.x);
	const uint2 cell = uint2(frac(uv * 0.125f) * 8.0f);
	const uint3 shifts = ((uint3(8u, 7u, 6u) - cell.x) & 7u);
	const float above = Pattern_TileRow(words, (cell.y + 7u), shifts, weights);
	const float here = Pattern_TileRow(words, cell.y, shifts, weights);
	const float below = Pattern_TileRow(words, (cell.y + 1u), shifts, weights);
	const float value = (here + before.y * (above - here) + after.y * (below - here));
	const float coverage = lerp(value, mean, saturate(0.5f * max(fw.x, fw.y) - 1.0f));
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

// Matches Pattern::Motif::Shape.
static const uint Pattern_MotifPlus = 0u;
static const uint Pattern_MotifDiamond = 1u;
static const uint Pattern_MotifStar = 2u;
static const uint Pattern_MotifSparkle = 3u;
static const uint Pattern_MotifHeart = 4u;

// Fold around the 108 and 36 degree axes to get the nearest of five tips.
// Coordinates here have +Y pointing up, with the first tip at (0, 1).
inline float2 Pattern_FoldFive(float2 p)
{
	const float2 n0 = float2(-0.30901699f, -0.95105652f);
	const float2 n1 = float2(0.80901699f, -0.58778525f);
	float2 q = float2(abs(p.x), -p.y);
	q -= 2.0f * max(dot(q, n0), 0.0f) * n0;
	q -= 2.0f * max(dot(q, n1), 0.0f) * n1;
	return float2(abs(q.x), q.y);
}

inline float Pattern_StarDistance(float2 q, float2 notch)
{
	const float2 edge = (notch - float2(0.0f, 1.0f));
	const float2 v = (q - float2(0.0f, 1.0f));
	const float2 nearest = (v - edge * saturate(dot(v, edge) / dot(edge, edge)));
	return length(nearest) * ((edge.x * v.y > edge.y * v.x) ? 1.0f : -1.0f);
}

inline float Pattern_MotifDistance(float2 p, uint shape)
{
	const float2 a = abs(p);
	if (shape == Pattern_MotifPlus)
	{
		const float2 v = (float2(max(a.x, a.y), min(a.x, a.y)) - float2(0.95782629f, 0.28734789f));
		return (length(max(v, 0.0f)) + min(max(v.x, v.y), 0.0f));
	}
	if (shape == Pattern_MotifDiamond)
	{
		return ((a.x + a.y - 1.0f) * 0.70710678f);
	}
	if (shape == Pattern_MotifStar)
	{
		return Pattern_StarDistance(Pattern_FoldFive(p), float2(0.26450336f, 0.36405765f));
	}
	if (shape == Pattern_MotifSparkle)
	{
		const float2 q = float2(min(a.x, a.y), max(a.x, a.y));
		return Pattern_StarDistance(q, float2(0.21213203f, 0.21213203f));
	}
	if (shape == Pattern_MotifHeart)
	{
		// Two semicircles on adjacent sides of a diamond, fitted to the unit disk.
		const float2 q = (float2(a.x, 1.0f - p.y) * 0.6307f);
		if ((q.x + q.y) > 1.0f)
		{
			return ((length(q - float2(0.25f, 0.75f)) - 0.35355339f) / 0.6307f);
		}
		const float2 v = (q - float2(0.0f, 1.0f));
		const float2 w = (q - 0.5f * max(q.x + q.y, 0.0f));
		return (sqrt(min(dot(v, v), dot(w, w))) * sign(q.x - q.y) / 0.6307f);
	}
	// Flower: the nearest petal and the central disk.
	const float petal = (length(Pattern_FoldFive(p) - float2(0.0f, 0.6f)) - 0.4f);
	return min(petal, length(p) - 0.45f);
}

float4 PS_PatternMotif(PSInput input) : SV_TARGET
{
	const float radius = g_patternUVTransform[1].z;
	const uint shape = uint(g_patternUVTransform[1].w);
	const float2 rotation = g_patternExtraParams.xy;
	const float rowOffset = g_patternExtraParams.z;
	const float mean = g_patternExtraParams.w;
	float2 uv = Pattern_UVTransform(input.uv);
	const float fw = Pattern_PixelSize(uv);
	uv.x -= (floor(uv.y) * rowOffset);
	const float2 d = (frac(uv) - 0.5f);
	const float2 p = float2(dot(rotation, d), rotation.x * d.y - rotation.y * d.x);
	const float scale = max(radius, 1.0e-5f);
	const float distance = (Pattern_MotifDistance(p / scale, shape) * scale);
	const float mask = (saturate(0.5f - distance / fw) * saturate(2.0f * radius / fw));
	const float coverage = lerp(mask, mean, saturate(2.0f * fw - 0.5f));
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

float4 PS_PatternSpiral(PSInput input) : SV_TARGET
{
	const float ratio = g_patternUVTransform[1].z;
	const float turns = g_patternUVTransform[1].w; // Signed arm count / (2 * pi).
	const float2 q = Pattern_UVTransform(input.uv);
	const float2 dx = ddx(q);
	const float2 dy = ddy(q);
	const float radiusSq = dot(q, q);
	float coverage = ratio;
	if (radiusSq > 0.0f)
	{
		const float invRadius = rsqrt(radiusSq);
		// Differentiate the unwrapped phase analytically across the atan2 seam.
		const float2 gradient = (q * invRadius - (turns * invRadius * invRadius) * float2(-q.y, q.x));
		const float fw = (abs(dot(gradient, dx)) + abs(dot(gradient, dy)));
		const float phase = (radiusSq * invRadius - turns * atan2(q.x, -q.y));
		const float value = abs(2.0f * frac(phase + 0.5f) - 1.0f);
		coverage = Pattern_BandCoverage(ratio, value, fw);
	}
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

float4 PS_PatternScales(PSInput input) : SV_TARGET
{
	const float count = g_patternUVTransform[1].z;
	const float ratio = g_patternUVTransform[1].w;
	const float mean = g_patternExtraParams.x;
	const float2 uv = Pattern_UVTransform(input.uv);
	const float fw = Pattern_PixelSize(uv);
	const float row = floor(2.0f * uv.y);
	// Rows are half a radius apart. The nearest centers alternate between x and 1-x.
	const float x = abs(2.0f * frac((uv.x - row) * 0.5f + 0.5f) - 1.0f);
	const float y = (uv.y - row * 0.5f);
	float ink = 0.0f;
	float remaining = 1.0f;
	// One row for antialiasing above its crest, then three rows covering the plane.
	[unroll] for (uint i = 0u; i < 4u; ++i)
	{
		const float2 p = float2(((i & 1u) != 0u) ? x : (1.0f - x), y - 1.5f + float(i) * 0.5f);
		const float depth = (1.0f - length(p));
		const float inside = ((i == 3u) ? 1.0f : saturate(0.5f + depth / fw));
		// The clip handles the outside edge. Extend the first band through the clip.
		const float phase = max(depth * count - 0.5f * ratio, 0.0f);
		const float value = abs(2.0f * frac(phase + 0.5f) - 1.0f);
		const float layer = Pattern_BandCoverage(ratio, value, fw * count);
		ink += (remaining * inside * layer);
		remaining *= (1.0f - inside);
	}
	const float coverage = lerp(ink, mean, saturate(4.0f * fw - 0.5f));
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

float4 PS_PatternPolarGrid(PSInput input) : SV_TARGET
{
	const float width = g_patternUVTransform[1].z;
	const float rayCount = g_patternUVTransform[1].w;
	const float cycles = g_patternExtraParams.x;
	const float stepAngle = g_patternExtraParams.y;
	const float2 q = Pattern_UVTransform(input.uv);
	const float fw = Pattern_PixelSize(q);
	const float radius = length(q);
	const float value = abs(2.0f * frac(radius + 0.5f) - 1.0f);
	const float rings = Pattern_BandCoverage(width, value, fw);
	// At the pole, use the angular mean at half a pixel instead of sampling atan2(0, 0).
	const float period = (max(radius, 0.5f * fw) * stepAngle);
	const float ratio = saturate(width / period);
	float rays = ratio;
	if ((radius > 0.0f) && (fw < period))
	{
		const float phase = atan2(q.x, -q.y) * cycles;
		const float angle = (abs(frac(phase + 0.5f) - 0.5f) * stepAngle);
		// A single ray ends at the origin instead of extending into the opposite half-plane.
		const float distance = (((rayCount == 1.0f) && (q.y > 0.0f)) ? radius : (radius * sin(angle)));
		rays = Pattern_BandCoverage(ratio, 2.0f * distance / period, fw / period);
	}
	const float coverage = max(rings, rays);
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(background, input.colorPMA, coverage), g_colorAdd);
}

float4 PS_PatternLinearGradient(PSInput input) : SV_TARGET
{
	const float t = saturate(Pattern_UVTransform(input.uv).x);
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(input.colorPMA, background, t), g_colorAdd);
}

float4 PS_PatternRadialGradient(PSInput input) : SV_TARGET
{
	const float t = saturate(length(Pattern_UVTransform(input.uv)));
	const float4 background = Pattern_BackgroundColorPMA();
	return s3d_applyColorAdd(lerp(input.colorPMA, background, t), g_colorAdd);
}

////////////////////////////////////////////////////////////////
//
//	Multi-stop gradients
//
////////////////////////////////////////////////////////////////

// Each stop pairs interval bounds (.xy) with premultiplied RGB or OKLab. The first .z holds the stop count.
cbuffer PSGradientRamp : register(b2)
{
	float4 g_gradientStops[2 * 128];
}

struct GradientRampInput
{
	float4 position : SV_POSITION;
	float4 colorPMA : COLOR0;
	float2 drawingPos : TEXCOORD0;
	nointerpolation float4 placement : TEXCOORD1;
};

GradientRampInput VS_GradientRamp(VSInput input)
{
	GradientRampInput result;
	result.position = s3d_positionTransform(input.position, g_transform);
	result.colorPMA = s3d_premultiplyAlpha(g_colorMul);
	result.drawingPos = input.position;
	result.placement = input.color;
	return result;
}

GradientRampInput VS_GradientRampLinearUV(VSInput input)
{
	GradientRampInput result = VS_GradientRamp(input);
	result.drawingPos = input.uv;
	return result;
}

// A rectangular map has independent U and V scales. Interpolate the
// displacement from the center and evaluate its length only in the PS.
GradientRampInput VS_GradientRampRadialUV(VSInput input)
{
	GradientRampInput result = VS_GradientRamp(input);
	result.drawingPos = input.uv * input.color.xy + input.color.zw;
	result.placement = float4(1, 0, 0, 1);
	return result;
}

inline float4 SampleGradientRamp(GradientRampInput input)
{
	const float4 p = input.placement;
	const float t = saturate((p.w != 0.0f)
		? length(p.yz + input.drawingPos * p.x)
		: (p.z + input.drawingPos.x * p.x + input.drawingPos.y * p.y));

	// A single stop uses [0, 1] as its interval and the same color at both ends.
	uint lo = 0;
	uint hi = (uint)g_gradientStops[0].z - 1;
	[loop] while ((hi - lo) > 1)
	{
		const uint mid = (lo + hi) / 2;
		if (g_gradientStops[2 * mid].x <= t)
		{
			lo = mid;
		}
		else
		{
			hi = mid;
		}
	}
	const float2 bounds = g_gradientStops[2 * lo].xy;
	const float u = saturate((t - bounds.x) / (bounds.y - bounds.x));
	return lerp(g_gradientStops[2 * lo + 1], g_gradientStops[2 * hi + 1], u);
}

float4 PS_GradientRamp(GradientRampInput input) : SV_TARGET
{
	return s3d_textureColor(input.colorPMA, SampleGradientRamp(input));
}

float4 PS_GradientRampOKLab(GradientRampInput input) : SV_TARGET
{
	// Undo alpha weighting before the nonlinear conversion, then premultiply in sRGB.
	const float4 labPMA = SampleGradientRamp(input);
	const float3 lab = labPMA.xyz / ((labPMA.a > 0.0f) ? labPMA.a : 1.0f);
	const float3 lmsRoot = float3(
		lab.x + 0.3963377774f * lab.y + 0.2158037573f * lab.z,
		lab.x - 0.1055613458f * lab.y - 0.0638541728f * lab.z,
		lab.x - 0.0894841775f * lab.y - 1.2914855480f * lab.z);
	const float3 lms = lmsRoot * lmsRoot * lmsRoot;
	const float3 rgb = saturate(float3(
		dot(lms, float3(4.0767416621f, -3.3077115913f, 0.2309699292f)),
		dot(lms, float3(-1.2684380046f, 2.6097574011f, -0.3413193965f)),
		dot(lms, float3(-0.0041960863f, -0.7034186147f, 1.7076147010f))));
	const float3 curved = 1.055f * pow(abs(rgb), 1.0f / 2.4f) - 0.055f;
	const float3 srgb = (rgb < 0.0031308f) ? (12.92f * rgb) : curved;
	return s3d_textureColor(input.colorPMA, s3d_premultiplyAlpha(float4(srgb, labPMA.a)));
}

////////////////////////////////////////////////////////////////
//
//	MSDF Font
//
////////////////////////////////////////////////////////////////

static const float MSDF_PixelRange = 16.0;
static const float MSDF_TextThreshold = 0.5;

struct MSDFState
{
	float2 invTextureSize;
	float coverageScale;
	float texelScale;
};

inline MSDFState MSDF_Init(const float2 uv)
{
	float2 textureSize;
	g_texture0.GetDimensions(textureSize.x, textureSize.y);

	MSDFState state;
	state.invTextureSize = rcp(textureSize);

	// Combine atlas dimensions and UV derivatives before taking the reciprocal.
	const float2 screenPixelRange = ((0.5f * MSDF_PixelRange) / (textureSize * fwidth(uv)));
	const float range = (screenPixelRange.x + screenPixelRange.y);
	state.coverageScale = max(1.0f, range);
	state.texelScale = (range / MSDF_PixelRange);

	return state;
}

inline float MSDF_Median(const float r, const float g, const float b)
{
	return max(min(r, g), min(max(r, g), b));
}

inline float MSDF_Median(const float3 rgb)
{
	return MSDF_Median(rgb.r, rgb.g, rgb.b);
}

inline float MSDF_SampleDistance(const float2 uv)
{
	return MSDF_Median(g_texture0.Sample(g_sampler0, uv).rgb);
}

inline float MSDF_Coverage(const float sampledDistance, const float threshold, const float coverageScale)
{
	return saturate((sampledDistance - threshold) * coverageScale + 0.5);
}

inline float MSDF_OutlineCoverage(const float sampledDistance, const float threshold, const float coverageScale)
{
	// Reserve half a screen pixel for AA at the outer distance limit without dividing by coverageScale.
	return saturate(min((sampledDistance - threshold) * coverageScale + 0.5f, sampledDistance * coverageScale));
}

inline float4 MSDF_OutlinedColor(const float4 textPMA, const float4 outlinePMA, const float textAlpha, const float outlineAlpha)
{
	return ((textPMA * textAlpha) + (outlinePMA * saturate(outlineAlpha - textAlpha)));
}

inline float MSDF_AlphaAt(const float2 uv, const float threshold, const MSDFState state)
{
	return MSDF_Coverage(MSDF_SampleDistance(uv), threshold, state.coverageScale);
}

float4 PS_MSDFFont(PSInput input) : SV_TARGET
{
	const MSDFState state = MSDF_Init(input.uv);
	
	const float textAlpha = MSDF_AlphaAt(input.uv, MSDF_TextThreshold, state);
	
	const float4 textPMA = (input.colorPMA * textAlpha);
	return s3d_applyColorAdd(textPMA, g_colorAdd);
}

float4 PS_MSDFFont_Outline(PSInput input) : SV_TARGET
{
	// The VS has already multiplied the text fill; tint only the style colors here.
	const float4 colorMulPMA = s3d_premultiplyAlpha(g_patternBackgroundColorMul);
	const float4 outlineColorPMA = (g_sdfOutlineColorPMA * colorMulPMA);

	const float textThreshold = g_sdfParam.x;
	const float outlineThreshold = g_sdfParam.y;

	const MSDFState state = MSDF_Init(input.uv);
	const float sampledDistance = MSDF_SampleDistance(input.uv);
	
	const float outlineAlpha = MSDF_OutlineCoverage(sampledDistance, outlineThreshold, state.coverageScale);
	const float textAlpha = MSDF_Coverage(sampledDistance, textThreshold, state.coverageScale);

	const float4 colorPMA = MSDF_OutlinedColor(input.colorPMA, outlineColorPMA, textAlpha, outlineAlpha);
	return s3d_applyColorAdd(colorPMA, g_colorAdd);
}

float4 PS_MSDFFont_Shadow(PSInput input) : SV_TARGET
{
	// The VS has already multiplied the text fill; tint only the style colors here.
	const float4 colorMulPMA = s3d_premultiplyAlpha(g_patternBackgroundColorMul);
	const float4 shadowColorPMA = (g_sdfShadowColorPMA * colorMulPMA);

	const float2 shadowOffsetTexels = g_sdfParam.zw;

	const MSDFState state = MSDF_Init(input.uv);

	const float textAlpha = MSDF_AlphaAt(input.uv, MSDF_TextThreshold, state);
	
	const float2 shadowOffsetUV = (shadowOffsetTexels * state.invTextureSize);
	const float shadowAlpha = MSDF_AlphaAt((input.uv - shadowOffsetUV), MSDF_TextThreshold, state);

	const float shadowOnlyAlpha = (shadowAlpha * (1.0 - textAlpha));
	const float4 textPMA = (input.colorPMA * textAlpha);
	const float4 shadowPMA = (shadowColorPMA * shadowOnlyAlpha);

	const float4 finalPMA = (textPMA + shadowPMA);
	return s3d_applyColorAdd(finalPMA, g_colorAdd);
}

float4 PS_MSDFFont_OutlineShadow(PSInput input) : SV_TARGET
{
	// The VS has already multiplied the text fill; tint only the style colors here.
	const float4 colorMulPMA = s3d_premultiplyAlpha(g_patternBackgroundColorMul);
	const float4 outlineColorPMA = (g_sdfOutlineColorPMA * colorMulPMA);
	const float4 shadowColorPMA = (g_sdfShadowColorPMA * colorMulPMA);

	const float textThreshold = g_sdfParam.x;
	const float outlineThreshold = g_sdfParam.y;
	const float2 shadowOffsetTexels = g_sdfParam.zw;

	const MSDFState state = MSDF_Init(input.uv);
	const float sampledDistance = MSDF_SampleDistance(input.uv);

	const float outlineAlpha = MSDF_OutlineCoverage(sampledDistance, outlineThreshold, state.coverageScale);
	const float textAlpha = MSDF_Coverage(sampledDistance, textThreshold, state.coverageScale);

	const float2 shadowOffsetUV = (shadowOffsetTexels * state.invTextureSize);
	const float shadowDistance = MSDF_SampleDistance((input.uv - shadowOffsetUV));
	const float shadowAlpha = MSDF_OutlineCoverage(shadowDistance, outlineThreshold, state.coverageScale);

	const float4 colorPMA = MSDF_OutlinedColor(input.colorPMA, outlineColorPMA, textAlpha, outlineAlpha);
	const float shadowCoverage = saturate(shadowAlpha * (1.0 - outlineAlpha));
	const float4 shadowPMA = shadowColorPMA * shadowCoverage;

	const float4 finalPMA = (colorPMA + shadowPMA);
	return s3d_applyColorAdd(finalPMA, g_colorAdd);
}

// MTSDF alpha stores true distance in [-16, +8] texels. RGB preserves the sharp fill.
inline float MSDF_RoundCoverage(const float4 sampleValue, const float width, const MSDFState state)
{
	const float sharp = MSDF_Coverage(MSDF_Median(sampleValue.rgb), MSDF_TextThreshold, state.coverageScale);
	const float scale = max(1.0f, (24.0f * state.texelScale));
	const float rounded = MSDF_OutlineCoverage(sampleValue.a, ((16.0f - width) / 24.0f), scale);

	// The two contours may disagree at corners. Approach the sharp contour continuously at zero width.
	return clamp(rounded, sharp, (sharp + width * state.texelScale));
}

inline float4 MSDF_RoundColor(PSInput input, const bool withShadow)
{
	const MSDFState state = MSDF_Init(input.uv);
	const float4 colorMulPMA = s3d_premultiplyAlpha(g_patternBackgroundColorMul);
	const float4 glyph = g_texture0.Sample(g_sampler0, input.uv);
	const float textAlpha = MSDF_Coverage(MSDF_Median(glyph.rgb), g_sdfParam.x, state.coverageScale);
	const float outlineAlpha = MSDF_RoundCoverage(glyph, g_sdfParam.y, state);
	float4 colorPMA = MSDF_OutlinedColor(input.colorPMA, (g_sdfOutlineColorPMA * colorMulPMA), textAlpha, outlineAlpha);

	if (withShadow)
	{
		const float2 shadowUV = (input.uv - g_sdfParam.zw * state.invTextureSize);
		const float shadowAlpha = MSDF_RoundCoverage(g_texture0.Sample(g_sampler0, shadowUV), g_sdfParam.y, state);
		colorPMA += (g_sdfShadowColorPMA * colorMulPMA * (shadowAlpha * (1.0f - outlineAlpha)));
	}

	return s3d_applyColorAdd(colorPMA, g_colorAdd);
}

float4 PS_MSDFFont_RoundOutline(PSInput input) : SV_TARGET
{
	return MSDF_RoundColor(input, false);
}

float4 PS_MSDFFont_RoundOutlineShadow(PSInput input) : SV_TARGET
{
	return MSDF_RoundColor(input, true);
}

float4 PS_MSDFFont_SoftShadow(PSInput input) : SV_TARGET
{
	const MSDFState state = MSDF_Init(input.uv);
	const float textAlpha = MSDF_AlphaAt(input.uv, MSDF_TextThreshold, state);
	const float2 shadowUV = (input.uv - g_sdfParam.zw * state.invTextureSize);
	const float4 shadow = g_texture0.Sample(g_sampler0, shadowUV);
	const float sharp = MSDF_Coverage(MSDF_Median(shadow.rgb), MSDF_TextThreshold, state.coverageScale);
	const float signedDistance = (24.0f * shadow.a - 16.0f);
	const float soft = smoothstep(-1.0f, 1.0f, (signedDistance * g_sdfParam.y));
	const float shadowAlpha = lerp(sharp, soft, saturate(g_sdfParam.x * state.texelScale));

	const float4 shadowColorPMA = (g_sdfShadowColorPMA * s3d_premultiplyAlpha(g_patternBackgroundColorMul));
	const float4 colorPMA = ((input.colorPMA * textAlpha) + (shadowColorPMA * (shadowAlpha * (1.0f - textAlpha))));
	return s3d_applyColorAdd(colorPMA, g_colorAdd);
}

float4 PS_MSDFFont_OuterGlow(PSInput input) : SV_TARGET
{
	const MSDFState state = MSDF_Init(input.uv);
	const float4 glyph = g_texture0.Sample(g_sampler0, input.uv);
	const float textAlpha = MSDF_Coverage(MSDF_Median(glyph.rgb), MSDF_TextThreshold, state.coverageScale);
	const float signedDistance = (24.0f * glyph.a - 16.0f);
	const float falloff = saturate(1.0f + signedDistance * g_sdfParam.y);
	const float glowAlpha = (falloff * falloff * saturate(g_sdfParam.x * state.texelScale) * (1.0f - textAlpha));

	const float4 glowColorPMA = (g_sdfOutlineColorPMA * s3d_premultiplyAlpha(g_patternBackgroundColorMul));
	const float4 colorPMA = ((input.colorPMA * textAlpha) + (glowColorPMA * glowAlpha));
	return s3d_applyColorAdd(colorPMA, g_colorAdd);
}

float4 PS_MSDFFont_Glow(PSInput input) : SV_TARGET
{
	const float glowExponent = g_sdfParam.x;

	// Keep the original falloff over the outer 8 texels.
	const float glowBase = saturate(g_texture0.Sample(g_sampler0, input.uv).a * 3.0f - 1.0f);
	const float glowFactor = pow(abs(glowBase), glowExponent);

	const float4 finalPMA = float4((input.colorPMA.rgb * glowFactor), (input.colorPMA.a * glowFactor));
	return s3d_applyColorAdd(finalPMA, g_colorAdd);
}

float4 PS_MSDFFont_Print(PSInput input) : SV_TARGET
{
	const MSDFState state = MSDF_Init(input.uv);
	const float sampledDistance = MSDF_SampleDistance(input.uv);

	const float outlineDistanceOffset = 0.04;
	const float outlineThreshold = (MSDF_TextThreshold - outlineDistanceOffset);

	const float textAlpha = sqrt(MSDF_Coverage(sampledDistance, MSDF_TextThreshold, state.coverageScale));
	const float outlineAlpha = sqrt(MSDF_OutlineCoverage(sampledDistance, outlineThreshold, state.coverageScale));

	const float2 shadowOffsetTexels = float2(0.625, 0.625);
	const float2 shadowOffsetUV = (shadowOffsetTexels * state.invTextureSize);
	const float shadowDistance = MSDF_SampleDistance(input.uv - shadowOffsetUV);
	const float shadowAlpha = sqrt(MSDF_OutlineCoverage(shadowDistance, outlineThreshold, state.coverageScale));

	float3 color = lerp(float3(0.0, 0.0, 0.0), float3(1.0, 1.0, 1.0), textAlpha);
	const float hollowShadowAlpha = saturate(shadowAlpha * (1.0 - outlineAlpha));
	color = lerp(color, float3(0.0, 0.0, 0.0), hollowShadowAlpha);

	const float finalAlpha = saturate(outlineAlpha + hollowShadowAlpha);
	return float4(color, finalAlpha);
}
