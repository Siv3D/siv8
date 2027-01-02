#include <metal_stdlib>
using namespace metal;

struct VSInput
{
	float2 position;
	float2 uv;
	float4 color;
};

struct PSInput
{
	float4 position [[position]];
	float4 colorPMA;
	float2 uv;
};

struct VSConstants2D
{
	float3x4 g_transform;
	float4 g_colorMul;
};

struct PSConstants2D
{
	float4 g_patternBackgroundColorMul;
	float4 g_colorAdd;
	float4 g_sdfParam;
	float4 g_sdfOutlineColorPMA;
	float4 g_sdfShadowColorPMA;
};

struct PSEffectConstants2D
{
	// [0] = (m11, m12, m31, m32); [1] = (m21, m22, param0, param1).
	float2x4 g_patternUVTransform;
	float4 g_patternBackgroundColor;
	// Type-specific payload, decoded by the selected pattern shader.
	float4 g_patternExtraParams;
};

static_assert(sizeof(PSEffectConstants2D) == 64, "PSEffectConstants2D layout must match the CPU buffer");

inline float2 s3d_transformPoint2D(const float2 position, const float2x4 transform)
{
	const float2 translation = transform[0].zw;
	const float2 basisX = transform[0].xy;
	const float2 basisY = transform[1].xy;
	return (translation + (position.x * basisX) + (position.y * basisY));
}

inline float4 s3d_positionTransform(const float2 position, const float3x4 transform)
{
	const float4 clip = transform * float3(position, 1.0f);
	return float4(clip.xy, 0.0f, clip.w);
}

inline float4 s3d_premultiplyAlpha(float4 color)
{
	return float4((color.rgb * color.a), color.a);
}

inline float4 s3d_applyColorAdd(const float4 colorPMA, const float4 colorAdd)
{
	return (colorPMA + (colorAdd * colorPMA.a));
}

inline float4 s3d_textureColor(float4 vertexColorPMA, const float4 textureColorPMA, constant PSConstants2D* c)
{
	vertexColorPMA *= textureColorPMA;
	return s3d_applyColorAdd(vertexColorPMA, c->g_colorAdd);
}

////////////////////////////////////////////////////////////////
//
//	Basic VS / PS
//
////////////////////////////////////////////////////////////////

vertex
PSInput VS_Shape(	uint vertexID [[vertex_id]],
					constant VSInput* vertices,
					constant VSConstants2D* c0)
{
	PSInput result;
	result.position	= s3d_positionTransform(vertices[vertexID].position, c0->g_transform);
	result.colorPMA	= s3d_premultiplyAlpha(vertices[vertexID].color * c0->g_colorMul);
	result.uv		= vertices[vertexID].uv;
	return result;
}

// Pass drawing coordinates for perspective-correct pattern interpolation.
vertex
PSInput VS_Pattern(	uint vertexID [[vertex_id]],
					constant VSInput* vertices,
					constant VSConstants2D* c0)
{
	PSInput result;
	result.position	= s3d_positionTransform(vertices[vertexID].position, c0->g_transform);
	result.colorPMA	= s3d_premultiplyAlpha(vertices[vertexID].color * c0->g_colorMul);
	result.uv		= vertices[vertexID].position;
	return result;
}

fragment
float4 PS_Shape(	PSInput input [[stage_in]],
					constant PSConstants2D* c0 [[buffer(0)]])
{
	return s3d_applyColorAdd(input.colorPMA, c0->g_colorAdd);
}

fragment
float4 PS_Texture(	PSInput input [[stage_in]],
					constant PSConstants2D* c0 [[buffer(0)]],
					texture2d<float> texture0 [[texture(0)]],
					sampler sampler0 [[sampler(0)]])
{
	return s3d_textureColor(input.colorPMA, texture0.sample(sampler0, input.uv), c0);
}

////////////////////////////////////////////////////////////////
//
//	Line Patterns
//
////////////////////////////////////////////////////////////////

// Straight RoundDot lines share one quad regardless of the fitted pitch.
struct FittedRoundDotInput
{
	float4 position [[position]];
	float4 colorPMA;
	float3 uvPitch;
};

vertex
FittedRoundDotInput VS_FittedRoundDot(uint vertexID [[vertex_id]],
									constant VSInput* vertices,
									constant VSConstants2D* c0)
{
	const VSInput input = vertices[vertexID];
	FittedRoundDotInput result;
	result.position = s3d_positionTransform(input.position, c0->g_transform);
	result.colorPMA = s3d_premultiplyAlpha(input.color * c0->g_colorMul);
	result.uvPitch = float3(input.uv.x, sign(input.uv.y), abs(input.uv.y));
	return result;
}

fragment
float4 PS_FittedRoundDot(FittedRoundDotInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]])
{
	const float x = (2.0f * fract(input.uvPitch.x) - 1.0f) * input.uvPitch.z;
	const float w = 0.5f * fwidth(input.uvPitch.y);
	const float alpha = 1.0f - smoothstep(1.0f - w, 1.0f + w, length(float2(x, input.uvPitch.y)));
	return s3d_applyColorAdd(input.colorPMA * alpha, c0->g_colorAdd);
}

fragment
float4 PS_LineDot(	PSInput input [[stage_in]],
					constant PSConstants2D* c0 [[buffer(0)]])
{
	float4 result = input.colorPMA;

	const float u = (0.5f * (input.uv.x - 0.5f));
	const float w = fwidth(u);
	const float distance = abs(2.0f * fract(u) - 1.0f);
	const float alpha = smoothstep((0.5f - w), (0.5f + w), distance);
	result *= alpha;

	return s3d_applyColorAdd(result, c0->g_colorAdd);
}

fragment
float4 PS_LineDash(	PSInput input [[stage_in]],
					constant PSConstants2D* c0 [[buffer(0)]])
{
	float4 result = input.colorPMA;

	const float u = (0.25f * (input.uv.x - 1.0f));
	const float w = fwidth(u);
	const float distance = abs(2.0f * fract(u) - 1.0f);
	const float alpha = smoothstep((0.4f - w), (0.4f + w), distance);
	result *= alpha;

	return s3d_applyColorAdd(result, c0->g_colorAdd);
}

fragment
float4 PS_LineLongDash(	PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]])
{
	float4 result = input.colorPMA;

	const float u = (0.1f * (input.uv.x - 1.0f));
	const float w = fwidth(u);
	const float distance = abs(2.0f * fract(u) - 1.0f);
	const float alpha = smoothstep((0.3f - w), (0.3f + w), distance);
	result *= alpha;

	return s3d_applyColorAdd(result, c0->g_colorAdd);
}

fragment
float4 PS_LineDashDot(	PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]])
{
	float4 result = input.colorPMA;

	const float u = (0.1f * (input.uv.x - 1.0f));
	const float u2 = u + 0.5f;
	const float w = fwidth(u);
	const float distance = abs(2.0f * fract(u) - 1.0f);
	const float distance2 = abs(2.0f * fract(u2) - 1.0f);
	const float alpha1 = smoothstep((0.4f - w), (0.4f + w), distance);
	const float alpha2 = smoothstep((0.9f - w), (0.9f + w), distance2);
	result *= max(alpha1, alpha2);

	return s3d_applyColorAdd(result, c0->g_colorAdd);
}

fragment
float4 PS_LineRoundDot(	PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]])
{
	float4 result = input.colorPMA;

	const float2 uv = ((input.uv + float2(0.5f, 0.0f)) * float2(0.5f, 1.0f));
	const float w = fwidth(uv.y);
	const float distance = length(float2(4.0f, 2.0f) * fract(uv) - float2(2.0f, 1.0f));
	const float alpha = (1.0f - smoothstep((1.0f - w), (1.0f + w), distance));
	result *= alpha;

	return s3d_applyColorAdd(result, c0->g_colorAdd);
}

////////////////////////////////////////////////////////////////
//
//	Patterns
//
////////////////////////////////////////////////////////////////
	
inline float4 Pattern_BackgroundColorPMA(float4 backgroundColor, constant PSConstants2D* c)
{
	return s3d_premultiplyAlpha(backgroundColor * c->g_patternBackgroundColorMul);
}

inline float2 Pattern_UVTransform(const float2 drawingPosition, const float2x4 transform)
{
	return s3d_transformPoint2D(drawingPosition, transform);
}

inline float2 Pattern_Integral(float2 v)
{
	v /= 2.0f;
	return (floor(v) + max((2.0f * fract(v) - 1.0f), 0.0f));
}

inline float Pattern_CheckersFiltered(float2 p, float2 axisIntensity)
{
	// Each axis has its own footprint under nonuniform transforms.
	const float2 w = fwidth(p);
	float2 i = (Pattern_Integral(p + 0.5f * w) - Pattern_Integral(p - 0.5f * w));
	// A fixed mesh UV samples one cell on that axis. Keep the other axis filtered.
	const float2 fixedAxis = step(w, float2(0.0f, 0.0f));
	i += fixedAxis * step(float2(0.5f, 0.5f), fract(p * 0.5f));
	i *= axisIntensity;
	i /= (w + fixedAxis);
	return (i.x + i.y - 2.0f * i.x * i.y);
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
	const float2 dx = dfdx(patternUV);
	const float2 dy = dfdy(patternUV);
	const float inv = rsqrt(max(dot(dx, dx) + dot(dy, dy), 1.0e-24f));
	return (smoothstep(-1.0f, 1.0f, (radius - length(repeat)) * inv) * saturate(radius * inv));
}

inline float2 Pattern_Skew(float2 v)
{
	const float2x2 transform = float2x2(1.0f, (1.0f / tan(3.1415926535f / 3.0f)), 0.0f, (1.0f / sin(3.1415926535f / 3.0f)));
	return (v * transform);
}

inline float Pattern_Hex(float2 p)
{
	const float2 HEX = float2(1.0f, 1.73205081f);
	const float4 t = (floor(float4(p, p - float2(0.5f, 1.0f)) / HEX.xyxy) + float4(0.5f, 0.5f, 0.5f, 0.5f));
	const float4 h = float4((p - t.xy * HEX), (p - (t.zw + float2(0.5f, 0.5f)) * HEX));
	const float2 hex = abs((dot(h.xy, h.xy) < dot(h.zw, h.zw)) ? h.xy : h.zw);
	return max(dot(hex, (HEX * 0.5f)), hex.x);
}

fragment
float4 PS_PatternPolkaDot(	PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float2 repeat = (2.0f * fract(patternUV) - 1.0f);
	const float normalizedRadius = c1->g_patternUVTransform[1].z;
	const float coverage = Pattern_DotCoverage(patternUV, repeat, normalizedRadius);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, primary, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternHalftone(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float normalizedMinRadius = c1->g_patternUVTransform[1].z; // 2 * minRadius / pitch
	const float normalizedMaxRadius = c1->g_patternUVTransform[1].w; // 2 * maxRadius / pitch
	// Linear radius field expressed in pattern UV coordinates.
	const float2 radiusFieldGradient = c1->g_patternExtraParams.xy;
	const float radiusFieldBias = c1->g_patternExtraParams.z;

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float2 cellCenter = (floor(patternUV) + 0.5f);
	const float2 repeat = (2.0f * (patternUV - cellCenter));
	const float radiusBlend = saturate(dot(cellCenter, radiusFieldGradient) + radiusFieldBias);
	const float normalizedRadius = mix(normalizedMinRadius, normalizedMaxRadius,
		(radiusBlend * radiusBlend * (3.0f - 2.0f * radiusBlend)));
	const float coverage = Pattern_DotCoverage(patternUV, repeat, normalizedRadius);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, primary, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternWave(PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]],
						constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float normalizedThickness = c1->g_patternUVTransform[1].z; // thickness / pitch
	const float normalizedAmplitude = c1->g_patternUVTransform[1].w; // amplitude / pitch
	const float slopeAmplitude = c1->g_patternExtraParams.x; // 2 * pi * amplitude / wavelength

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float phase = (6.28318530718f * patternUV.x);
	const float waveCoord = (patternUV.y - normalizedAmplitude * sin(phase) + 0.5f);
	const float slope = (slopeAmplitude * cos(phase));
	// First-order normal-width correction, not an exact distance to the sine curve.
	const float width = saturate(normalizedThickness * sqrt(1.0f + slope * slope));
	// Differentiate before wrapping; zero amplitude uses the Stripe filter.
	const float fw = fwidth(waveCoord);
	const float value = abs(2.0f * fract(waveCoord) - 1.0f);
	const float coverage = Pattern_BandCoverage(width, value, fw);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, primary, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternRipple(PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]],
						constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float normalizedThickness = c1->g_patternUVTransform[1].z; // thickness / pitch
	const float normalizedRadiusOffset = c1->g_patternUVTransform[1].w; // radiusOffset / pitch

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float ringCoord = (length(patternUV) - normalizedRadiusOffset + 0.5f);
	// Continuous UV derivatives remain defined at the radial center, including
	// a 2x2 fragment quad whose four samples have equal distance to the center.
	const float fw = length(fwidth(patternUV));
	const float value = abs(2.0f * fract(ringCoord) - 1.0f);
	const float coverage = Pattern_BandCoverage(normalizedThickness, value, fw);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, primary, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternBurst(PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]],
						constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float cycles = c1->g_patternUVTransform[1].z; // rayCount / (2 * pi)
	const float ratio = c1->g_patternUVTransform[1].w;
	const float2 q = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	// Differentiate the direction analytically, across the atan2 seam as well.
	const float2 tangent = float2(-q.y, q.x);
	const float span = cycles * (abs(dot(tangent, dfdx(q))) + abs(dot(tangent, dfdy(q))));
	const float radiusSq = dot(q, q);
	// Use the mean at the center and where the footprint spans a full period.
	float coverage = ratio;
	if (span < radiusSq)
	{
		const float phase = atan2(q.x, -q.y) * cycles;
		const float value = abs(2.0f * fract(phase + 0.5f) - 1.0f);
		coverage = Pattern_BandCoverage(ratio, value, span / radiusSq);
	}
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternWeave(PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]],
						constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float normalizedBandWidth = c1->g_patternUVTransform[1].z; // thickness / pitch
	const float normalizedClearanceWidth = c1->g_patternUVTransform[1].w; // (thickness + 2 * gap) / pitch

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float2 fw = fwidth(patternUV);
	const float2 value = abs(2.0f * fract(patternUV + 0.5f) - 1.0f);
	const float2 band = float2(Pattern_BandCoverage(normalizedBandWidth, value.x, fw.x),
		Pattern_BandCoverage(normalizedBandWidth, value.y, fw.y));
	const float2 expanded = float2(Pattern_BandCoverage(normalizedClearanceWidth, value.x, fw.x),
		Pattern_BandCoverage(normalizedClearanceWidth, value.y, fw.y));
	// Filter the crossing parity too: at maximum gap, cuts reach cell boundaries.
	const float horizontalOver = Pattern_CheckersFiltered(patternUV + 0.5f, float2(1.0f));
	const float verticalCut = ((expanded.x - band.x) * band.y);
	const float horizontalCut = ((expanded.y - band.y) * band.x);
	const float coverage = (max(band.x, band.y) - mix(verticalCut, horizontalCut, horizontalOver));
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, primary, coverage), c0->g_colorAdd);
}

// Matches Pattern::Truchet::Layout.
constant uint Pattern_TruchetLayoutRandom = 0u;
constant uint Pattern_TruchetLayoutAlternating = 2u;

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
	uint2 key = as_type<uint2>(cell + 0.5f);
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

fragment
float4 PS_PatternTruchet(PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]],
						constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float normalizedThickness = c1->g_patternUVTransform[1].z; // thickness / pitch

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float2 cell = floor(patternUV);
	float2 tilePosition = (patternUV - cell);
	const uint layout = uint(c1->g_patternExtraParams.z);
	bool flip = false; // Uniform (1) keeps the original orientation.
	if (layout == Pattern_TruchetLayoutRandom)
	{
		const uint seed = Pattern_DecodeSeed(c1->g_patternExtraParams.xy);
		flip = ((Pattern_CellHash(cell, seed) & 1u) != 0u);
	}
	else if (layout == Pattern_TruchetLayoutAlternating)
	{
		flip = (fract(dot(cell, float2(0.5f))) > 0.25f);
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
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, primary, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternStripe(	PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float normalizedThickness = c1->g_patternUVTransform[1].z; // thicknessScale / 2

	const float2 drawingPosition = input.uv;
	const float stripeCoord = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform).x;
	const float fw = fwidth(stripeCoord);
	const float value = abs(2.0f * fract(stripeCoord) - 1.0f);
	const float coverage = Pattern_BandCoverage(normalizedThickness, value, fw);
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, primary, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternGrid(	PSInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]],
						constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float normalizedThickness = c1->g_patternUVTransform[1].z; // thicknessScale / 2 on both axes

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float2 fw = fwidth(patternUV);
	const float2 value = abs(2.0f * fract(patternUV) - 1.0f);
	const float coverage = max(Pattern_BandCoverage(normalizedThickness, value.x, fw.x),
		Pattern_BandCoverage(normalizedThickness, value.y, fw.y));
	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, primary, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternDashedGrid(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float width = c1->g_patternUVTransform[1].z; // thickness / pitch
	const float dashRatio = c1->g_patternUVTransform[1].w;
	const float dashesPerCell = c1->g_patternExtraParams.x;
	const float2 uv = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	const float2 fw = fwidth(uv);
	const float2 lineDistance = abs(2.0f * fract(uv + 0.5f) - 1.0f);
	const float2 band = float2(Pattern_BandCoverage(width, lineDistance.x, fw.x),
		Pattern_BandCoverage(width, lineDistance.y, fw.y));

	// Each crossing is a dash center. Filter along the line in dash periods.
	const float2 dashDistance = abs(2.0f * fract(uv * dashesPerCell + 0.5f) - 1.0f);
	const float2 dash = float2(Pattern_BandCoverage(dashRatio, dashDistance.x, fw.x * dashesPerCell),
		Pattern_BandCoverage(dashRatio, dashDistance.y, fw.y * dashesPerCell));
	const float coverage = max(band.x * dash.y, band.y * dash.x);
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternChecker(	PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float2 axisIntensity = c1->g_patternUVTransform[1].zw; // (verticalIntensity, horizontalIntensity)

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float t = Pattern_CheckersFiltered(patternUV, axisIntensity);

	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	
	return s3d_applyColorAdd(mix(primary, background, t), c0->g_colorAdd);
}

fragment
float4 PS_PatternTriangle(	PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float2 fw = (fwidth(patternUV) * 0.25f);

	const float2 s1 = Pattern_Skew(patternUV + float2(-fw.x, -fw.y));
	const float2 s2 = Pattern_Skew(patternUV + float2(fw.x, fw.y));
	const float2 s3 = Pattern_Skew(patternUV + float2(-fw.x, fw.y));
	const float2 s4 = Pattern_Skew(patternUV + float2(fw.x, -fw.y));

	const float4 f1 = fract(float4(s1, s2));
	const float4 f2 = fract(float4(s3, s4));
	const float4 ss = float4(step(f1.x, f1.y), step(f1.z, f1.w), step(f2.x, f2.y), step(f2.z, f2.w));
	const float t = dot(ss, 0.25f);

	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	
	return s3d_applyColorAdd(mix(primary, background, t), c0->g_colorAdd);
}

fragment
float4 PS_PatternHexGrid(	PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float cellEdgeThreshold = c1->g_patternUVTransform[1].z; // 0.5 - thicknessScale * 0.25

	const float2 drawingPosition = input.uv;
	const float2 patternUV = Pattern_UVTransform(drawingPosition, c1->g_patternUVTransform);
	const float2 fw = fwidth(patternUV);
	const float footprint = max(fw.x, fw.y);
	const float width = (1.0f - 2.0f * cellEdgeThreshold);
	const float distance2 = (1.0f - 2.0f * Pattern_Hex(patternUV));
	const float band = Pattern_BandCoverage(width, distance2, footprint);
	// The unpainted hexagon has side length (1 - width) relative to its cell.
	const float mean = (width * (2.0f - width));
	const float t = mix(band, mean, saturate(4.0f * footprint - 1.0f));

	const float4 primary = input.colorPMA;
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	
	return s3d_applyColorAdd(mix(background, primary, t), c0->g_colorAdd);
}

// One screen pixel in a square lattice. Compute from continuous UVs before folding cells.
inline float Pattern_PixelSize(float2 uv)
{
	const float2 dx = dfdx(uv);
	const float2 dy = dfdy(uv);
	return sqrt(max(0.5f * (dot(dx, dx) + dot(dy, dy)), 1.0e-24f));
}

fragment
float4 PS_PatternZigzag(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float width = c1->g_patternUVTransform[1].z; // Vertical span, corrected for the slope.
	const float amplitude = c1->g_patternUVTransform[1].w;
	const float2 uv = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	const float x = fract(uv.x);
	const float wave = (1.0f - abs(4.0f * x - 2.0f));
	const float phase = (uv.y - amplitude * wave);
	// Differentiate the current segment, even when a quad straddles a corner.
	const float slope = ((x < 0.5f) ? 4.0f : -4.0f) * amplitude;
	const float2 normal = float2(-slope, 1.0f);
	const float fw = (abs(dot(normal, dfdx(uv))) + abs(dot(normal, dfdy(uv))));
	const float value = abs(2.0f * fract(phase + 0.5f) - 1.0f);
	const float coverage = Pattern_BandCoverage(width, value, fw);
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternBrick(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float2 joint = c1->g_patternUVTransform[1].zw;
	const float rowOffset = c1->g_patternExtraParams.z;
	const float variation = c1->g_patternExtraParams.w;
	float2 uv = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	const float2 fw = fwidth(uv);
	uv.x -= (floor(uv.y) * rowOffset);

	const float2 d = abs(2.0f * fract(uv + 0.5f) - 1.0f);
	const float x = Pattern_BandCoverage(joint.x, d.x, fw.x);
	const float y = Pattern_BandCoverage(joint.y, d.y, fw.y);
	float tone = 0.0f;
	if (variation > 0.0f)
	{
		const uint seed = Pattern_DecodeSeed(c1->g_patternExtraParams.xy);
		const uint hash = Pattern_CellHash(floor(uv), seed);
		const float random = (float(hash & 0xFFFFu) / 65536.0f);
		tone = variation * mix(random, 0.5f, saturate(2.0f * max(fw.x, fw.y) - 0.5f));
	}
	// Only the area between both pairs of joints shows the brick color.
	const float coverage = (1.0f - (1.0f - tone) * (1.0f - x) * (1.0f - y));
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

inline float Pattern_TileRow(uint2 words, uint row, uint3 shifts, float3 weights)
{
	const uint word = (((row & 4u) != 0u) ? words.y : words.x);
	const uint bits = (word >> ((row & 3u) * 8u));
	return dot(float3((uint3(bits, bits, bits) >> shifts) & 1u), weights);
}

fragment
float4 PS_PatternPixelTile(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float mean = c1->g_patternUVTransform[1].z;
	const uint4 pairs = uint4(c1->g_patternExtraParams);
	const uint2 words = (pairs.xz | (pairs.yw << 16u));
	const float2 uv = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	const float2 fw = fwidth(uv);
	// Up to two dots per pixel, the footprint can reach at most one neighbor on each side.
	const float2 span = clamp(fw, 1.0e-12f, 2.0f);
	const float2 local = fract(uv);
	const float2 before = max(0.5f - local / span, 0.0f);
	const float2 after = max(0.5f - (1.0f - local) / span, 0.0f);
	const float3 weights = float3(before.x, 1.0f - before.x - after.x, after.x);
	const uint2 cell = uint2(fract(uv * 0.125f) * 8.0f);
	const uint3 shifts = ((uint3(8u, 7u, 6u) - cell.x) & 7u);
	const float above = Pattern_TileRow(words, (cell.y + 7u), shifts, weights);
	const float here = Pattern_TileRow(words, cell.y, shifts, weights);
	const float below = Pattern_TileRow(words, (cell.y + 1u), shifts, weights);
	const float value = (here + before.y * (above - here) + after.y * (below - here));
	const float coverage = mix(value, mean, saturate(0.5f * max(fw.x, fw.y) - 1.0f));
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

// Matches Pattern::Motif::Shape.
constant uint Pattern_MotifPlus = 0u;
constant uint Pattern_MotifDiamond = 1u;
constant uint Pattern_MotifStar = 2u;
constant uint Pattern_MotifSparkle = 3u;
constant uint Pattern_MotifHeart = 4u;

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

fragment
float4 PS_PatternMotif(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float radius = c1->g_patternUVTransform[1].z;
	const uint shape = uint(c1->g_patternUVTransform[1].w);
	const float2 rotation = c1->g_patternExtraParams.xy;
	const float rowOffset = c1->g_patternExtraParams.z;
	const float mean = c1->g_patternExtraParams.w;
	float2 uv = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	const float fw = Pattern_PixelSize(uv);
	uv.x -= (floor(uv.y) * rowOffset);
	const float2 d = (fract(uv) - 0.5f);
	const float2 p = float2(dot(rotation, d), rotation.x * d.y - rotation.y * d.x);
	const float scale = max(radius, 1.0e-5f);
	const float distance = (Pattern_MotifDistance(p / scale, shape) * scale);
	const float mask = (saturate(0.5f - distance / fw) * saturate(2.0f * radius / fw));
	const float coverage = mix(mask, mean, saturate(2.0f * fw - 0.5f));
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternSpiral(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float ratio = c1->g_patternUVTransform[1].z;
	const float turns = c1->g_patternUVTransform[1].w; // Signed arm count / (2 * pi).
	const float2 q = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	const float2 dx = dfdx(q);
	const float2 dy = dfdy(q);
	const float radiusSq = dot(q, q);
	float coverage = ratio;
	if (radiusSq > 0.0f)
	{
		const float invRadius = rsqrt(radiusSq);
		// Differentiate the unwrapped phase analytically across the atan2 seam.
		const float2 gradient = (q * invRadius - (turns * invRadius * invRadius) * float2(-q.y, q.x));
		const float fw = (abs(dot(gradient, dx)) + abs(dot(gradient, dy)));
		// Metal fast atan2 can reverse the angle on the horizontal axis when its second argument is -0.
		const float phase = (radiusSq * invRadius - turns * atan2(q.x, 1e-30f - q.y));
		const float value = abs(2.0f * fract(phase + 0.5f) - 1.0f);
		coverage = Pattern_BandCoverage(ratio, value, fw);
	}
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternScales(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float count = c1->g_patternUVTransform[1].z;
	const float ratio = c1->g_patternUVTransform[1].w;
	const float mean = c1->g_patternExtraParams.x;
	const float2 uv = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	const float fw = Pattern_PixelSize(uv);
	const float row = floor(2.0f * uv.y);
	// Rows are half a radius apart. The nearest centers alternate between x and 1-x.
	const float x = abs(2.0f * fract((uv.x - row) * 0.5f + 0.5f) - 1.0f);
	const float y = (uv.y - row * 0.5f);
	float ink = 0.0f;
	float remaining = 1.0f;
	// One row for antialiasing above its crest, then three rows covering the plane.
	for (uint i = 0u; i < 4u; ++i)
	{
		const float2 p = float2(((i & 1u) != 0u) ? x : (1.0f - x), y - 1.5f + float(i) * 0.5f);
		const float depth = (1.0f - length(p));
		const float inside = ((i == 3u) ? 1.0f : saturate(0.5f + depth / fw));
		// The clip handles the outside edge. Extend the first band through the clip.
		const float phase = max(depth * count - 0.5f * ratio, 0.0f);
		const float value = abs(2.0f * fract(phase + 0.5f) - 1.0f);
		const float layer = Pattern_BandCoverage(ratio, value, fw * count);
		ink += (remaining * inside * layer);
		remaining *= (1.0f - inside);
	}
	const float coverage = mix(ink, mean, saturate(4.0f * fw - 0.5f));
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternPolarGrid(PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float width = c1->g_patternUVTransform[1].z;
	const float rayCount = c1->g_patternUVTransform[1].w;
	const float cycles = c1->g_patternExtraParams.x;
	const float stepAngle = c1->g_patternExtraParams.y;
	const float2 q = Pattern_UVTransform(input.uv, c1->g_patternUVTransform);
	const float fw = Pattern_PixelSize(q);
	const float radius = length(q);
	const float value = abs(2.0f * fract(radius + 0.5f) - 1.0f);
	const float rings = Pattern_BandCoverage(width, value, fw);
	// At the pole, use the angular mean at half a pixel instead of sampling atan2(0, 0).
	const float period = (max(radius, 0.5f * fw) * stepAngle);
	const float ratio = saturate(width / period);
	float rays = ratio;
	if ((radius > 0.0f) && (fw < period))
	{
		const float phase = atan2(q.x, -q.y) * cycles;
		const float angle = (abs(fract(phase + 0.5f) - 0.5f) * stepAngle);
		// A single ray ends at the origin instead of extending into the opposite half-plane.
		const float distance = (((rayCount == 1.0f) && (q.y > 0.0f)) ? radius : (radius * sin(angle)));
		rays = Pattern_BandCoverage(ratio, 2.0f * distance / period, fw / period);
	}
	const float coverage = max(rings, rays);
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(background, input.colorPMA, coverage), c0->g_colorAdd);
}

fragment
float4 PS_PatternLinearGradient(PSInput input [[stage_in]],
								constant PSConstants2D* c0 [[buffer(0)]],
								constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float t = saturate(Pattern_UVTransform(input.uv, c1->g_patternUVTransform).x);
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(input.colorPMA, background, t), c0->g_colorAdd);
}

fragment
float4 PS_PatternRadialGradient(PSInput input [[stage_in]],
								constant PSConstants2D* c0 [[buffer(0)]],
								constant PSEffectConstants2D* c1 [[buffer(1)]])
{
	const float t = saturate(length(Pattern_UVTransform(input.uv, c1->g_patternUVTransform)));
	const float4 background = Pattern_BackgroundColorPMA(c1->g_patternBackgroundColor, c0);
	return s3d_applyColorAdd(mix(input.colorPMA, background, t), c0->g_colorAdd);
}

////////////////////////////////////////////////////////////////
//
//	Multi-stop gradients
//
////////////////////////////////////////////////////////////////

struct GradientRampInput
{
	float4 position [[position]];
	float4 colorPMA;
	float2 drawingPos;
	float4 placement [[flat]];
};

inline GradientRampInput GradientRampVertex(VSInput input, constant VSConstants2D* c0)
{
	GradientRampInput result;
	result.position = s3d_positionTransform(input.position, c0->g_transform);
	result.colorPMA = s3d_premultiplyAlpha(c0->g_colorMul);
	result.drawingPos = input.position;
	result.placement = input.color;
	return result;
}

vertex
GradientRampInput VS_GradientRamp(uint vertexID [[vertex_id]],
								constant VSInput* vertices,
								constant VSConstants2D* c0)
{
	return GradientRampVertex(vertices[vertexID], c0);
}

vertex
GradientRampInput VS_GradientRampLinearUV(uint vertexID [[vertex_id]],
										constant VSInput* vertices,
										constant VSConstants2D* c0)
{
	const VSInput input = vertices[vertexID];
	GradientRampInput result = GradientRampVertex(input, c0);
	result.drawingPos = input.uv;
	return result;
}

// Interpolate the displacement in radius units before taking the length.
vertex
GradientRampInput VS_GradientRampRadialUV(uint vertexID [[vertex_id]],
										constant VSInput* vertices,
										constant VSConstants2D* c0)
{
	const VSInput input = vertices[vertexID];
	GradientRampInput result = GradientRampVertex(input, c0);
	result.drawingPos = input.uv * input.color.xy + input.color.zw;
	result.placement = float4(1, 0, 0, 1);
	return result;
}

// Each stop pairs interval bounds (.xy) with premultiplied RGB or OKLab. The first .z holds the stop count.
inline float4 SampleGradientRamp(GradientRampInput input, constant float4* stops)
{
	const float4 p = input.placement;
	const float t = saturate((p.w != 0.0f)
		? length(p.yz + input.drawingPos * p.x)
		: (p.z + input.drawingPos.x * p.x + input.drawingPos.y * p.y));

	// A single stop uses [0, 1] as its interval and the same color at both ends.
	uint lo = 0;
	uint hi = uint(stops[0].z) - 1;
	while ((hi - lo) > 1)
	{
		const uint mid = (lo + hi) / 2;
		if (stops[2 * mid].x <= t)
		{
			lo = mid;
		}
		else
		{
			hi = mid;
		}
	}
	const float2 bounds = stops[2 * lo].xy;
	const float u = saturate((t - bounds.x) / (bounds.y - bounds.x));
	return mix(stops[2 * lo + 1], stops[2 * hi + 1], u);
}

fragment
float4 PS_GradientRamp(GradientRampInput input [[stage_in]],
						constant PSConstants2D* c0 [[buffer(0)]],
						constant float4* stops [[buffer(2)]])
{
	return s3d_textureColor(input.colorPMA, SampleGradientRamp(input, stops), c0);
}

fragment
float4 PS_GradientRampOKLab(GradientRampInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							constant float4* stops [[buffer(2)]])
{
	// Undo alpha weighting before the nonlinear conversion, then premultiply in sRGB.
	const float4 labPMA = SampleGradientRamp(input, stops);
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
	const float3 curved = 1.055f * pow(rgb, float3(1.0f / 2.4f)) - 0.055f;
	const float3 srgb = select(curved, 12.92f * rgb, rgb < 0.0031308f);
	return s3d_textureColor(input.colorPMA, s3d_premultiplyAlpha(float4(srgb, labPMA.a)), c0);
}

////////////////////////////////////////////////////////////////
//
//	MSDF Font
//
////////////////////////////////////////////////////////////////

constant float MSDF_PixelRange = 16.0f;
constant float MSDF_TextThreshold = 0.5f;

struct MSDFState
{
	float2 invTextureSize;
	float coverageScale;
	float texelScale;
};

inline MSDFState MSDF_Init(texture2d<float> texture, float2 uv)
{
	const float2 textureSize = float2(texture.get_width(), texture.get_height());

	MSDFState state;
	state.invTextureSize = (1.0f / (textureSize));
	
	// Combine atlas dimensions and UV derivatives before taking the reciprocal.
	const float2 screenPixelRange = ((0.5f * MSDF_PixelRange) / (textureSize * fwidth(uv)));
	const float range = (screenPixelRange.x + screenPixelRange.y);
	state.coverageScale = max(1.0f, range);
	state.texelScale = (range / MSDF_PixelRange);

	return state;
}

inline float MSDF_Median(const float3 rgb)
{
	return median3(rgb.r, rgb.g, rgb.b);
}

inline float MSDF_SampleDistance(const texture2d<float> texture, const sampler sampler, const float2 uv)
{
	return MSDF_Median(texture.sample(sampler, uv).rgb);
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

inline float MSDF_AlphaAt(const texture2d<float> texture, const sampler sampler, const float2 uv, const float threshold, const MSDFState state)
{
	return MSDF_Coverage(MSDF_SampleDistance(texture, sampler, uv), threshold, state.coverageScale);
}

fragment
float4 PS_MSDFFont( PSInput input [[stage_in]],
					constant PSConstants2D* c0 [[buffer(0)]],
					texture2d<float> texture0 [[texture(0)]],
					sampler sampler0 [[sampler(0)]])
{
	const MSDFState state = MSDF_Init(texture0, input.uv);
	
	const float textAlpha = MSDF_AlphaAt(texture0, sampler0, input.uv, MSDF_TextThreshold, state);
	
	const float4 textPMA = (input.colorPMA * textAlpha);
	return s3d_applyColorAdd(textPMA, c0->g_colorAdd);
}

fragment
float4 PS_MSDFFont_Outline( PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							texture2d<float> texture0 [[texture(0)]],
							sampler sampler0 [[sampler(0)]])
{
	// The VS has already multiplied the text fill; tint only the style colors here.
	const float4 colorMulPMA = s3d_premultiplyAlpha(c0->g_patternBackgroundColorMul);
	const float4 outlineColorPMA = (c0->g_sdfOutlineColorPMA * colorMulPMA);

	const float textThreshold = c0->g_sdfParam.x;
	const float outlineThreshold = c0->g_sdfParam.y;

	const MSDFState state = MSDF_Init(texture0, input.uv);
	const float sampledDistance = MSDF_SampleDistance(texture0, sampler0, input.uv);
	
	const float outlineAlpha = MSDF_OutlineCoverage(sampledDistance, outlineThreshold, state.coverageScale);
	const float textAlpha = MSDF_Coverage(sampledDistance, textThreshold, state.coverageScale);

	const float4 colorPMA = MSDF_OutlinedColor(input.colorPMA, outlineColorPMA, textAlpha, outlineAlpha);
	return s3d_applyColorAdd(colorPMA, c0->g_colorAdd);
}

fragment
float4 PS_MSDFFont_Shadow(	PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							texture2d<float> texture0 [[texture(0)]],
							sampler sampler0 [[sampler(0)]])
{
	// The VS has already multiplied the text fill; tint only the style colors here.
	const float4 colorMulPMA = s3d_premultiplyAlpha(c0->g_patternBackgroundColorMul);
	const float4 shadowColorPMA = (c0->g_sdfShadowColorPMA * colorMulPMA);

	const float2 shadowOffsetTexels = c0->g_sdfParam.zw;

	const MSDFState state = MSDF_Init(texture0, input.uv);

	const float textAlpha = MSDF_AlphaAt(texture0, sampler0, input.uv, MSDF_TextThreshold, state);

	const float2 shadowOffsetUV = (shadowOffsetTexels * state.invTextureSize);
	const float shadowAlpha = MSDF_AlphaAt(texture0, sampler0, (input.uv - shadowOffsetUV), MSDF_TextThreshold, state);

	const float shadowOnlyAlpha = (shadowAlpha * (1.0 - textAlpha));
	const float4 textPMA = (input.colorPMA * textAlpha);
	const float4 shadowPMA = (shadowColorPMA * shadowOnlyAlpha);

	const float4 finalPMA = (textPMA + shadowPMA);
	return s3d_applyColorAdd(finalPMA, c0->g_colorAdd);
}

fragment
float4 PS_MSDFFont_OutlineShadow(	PSInput input [[stage_in]],
									constant PSConstants2D* c0 [[buffer(0)]],
									texture2d<float> texture0 [[texture(0)]],
									sampler sampler0 [[sampler(0)]])
{
	// The VS has already multiplied the text fill; tint only the style colors here.
	const float4 colorMulPMA = s3d_premultiplyAlpha(c0->g_patternBackgroundColorMul);
	const float4 outlineColorPMA = (c0->g_sdfOutlineColorPMA * colorMulPMA);
	const float4 shadowColorPMA = (c0->g_sdfShadowColorPMA * colorMulPMA);

	const float textThreshold = c0->g_sdfParam.x;
	const float outlineThreshold = c0->g_sdfParam.y;
	const float2 shadowOffsetTexels = c0->g_sdfParam.zw;

	const MSDFState state = MSDF_Init(texture0, input.uv);
	const float sampledDistance = MSDF_SampleDistance(texture0, sampler0, input.uv);

	const float outlineAlpha = MSDF_OutlineCoverage(sampledDistance, outlineThreshold, state.coverageScale);
	const float textAlpha = MSDF_Coverage(sampledDistance, textThreshold, state.coverageScale);

	const float2 shadowOffsetUV = (shadowOffsetTexels * state.invTextureSize);
	const float shadowDistance = MSDF_SampleDistance(texture0, sampler0, (input.uv - shadowOffsetUV));
	const float shadowAlpha = MSDF_OutlineCoverage(shadowDistance, outlineThreshold, state.coverageScale);

	const float4 colorPMA = MSDF_OutlinedColor(input.colorPMA, outlineColorPMA, textAlpha, outlineAlpha);
	const float shadowCoverage = saturate(shadowAlpha * (1.0 - outlineAlpha));
	const float4 shadowPMA = (shadowColorPMA * shadowCoverage);

	const float4 finalPMA = (colorPMA + shadowPMA);
	return s3d_applyColorAdd(finalPMA, c0->g_colorAdd);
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

inline float4 MSDF_RoundColor(PSInput input, constant PSConstants2D* c0, texture2d<float> texture0, sampler sampler0, const bool withShadow)
{
	const MSDFState state = MSDF_Init(texture0, input.uv);
	const float4 colorMulPMA = s3d_premultiplyAlpha(c0->g_patternBackgroundColorMul);
	const float4 glyph = texture0.sample(sampler0, input.uv);
	const float textAlpha = MSDF_Coverage(MSDF_Median(glyph.rgb), c0->g_sdfParam.x, state.coverageScale);
	const float outlineAlpha = MSDF_RoundCoverage(glyph, c0->g_sdfParam.y, state);
	float4 colorPMA = MSDF_OutlinedColor(input.colorPMA, (c0->g_sdfOutlineColorPMA * colorMulPMA), textAlpha, outlineAlpha);

	if (withShadow)
	{
		const float2 shadowUV = (input.uv - c0->g_sdfParam.zw * state.invTextureSize);
		const float shadowAlpha = MSDF_RoundCoverage(texture0.sample(sampler0, shadowUV), c0->g_sdfParam.y, state);
		colorPMA += (c0->g_sdfShadowColorPMA * colorMulPMA * (shadowAlpha * (1.0f - outlineAlpha)));
	}

	return s3d_applyColorAdd(colorPMA, c0->g_colorAdd);
}

fragment
float4 PS_MSDFFont_RoundOutline(PSInput input [[stage_in]],
		constant PSConstants2D* c0 [[buffer(0)]],
		texture2d<float> texture0 [[texture(0)]],
		sampler sampler0 [[sampler(0)]])
{
	return MSDF_RoundColor(input, c0, texture0, sampler0, false);
}

fragment
float4 PS_MSDFFont_RoundOutlineShadow(PSInput input [[stage_in]],
		constant PSConstants2D* c0 [[buffer(0)]],
		texture2d<float> texture0 [[texture(0)]],
		sampler sampler0 [[sampler(0)]])
{
	return MSDF_RoundColor(input, c0, texture0, sampler0, true);
}

fragment
float4 PS_MSDFFont_SoftShadow(PSInput input [[stage_in]],
		constant PSConstants2D* c0 [[buffer(0)]],
		texture2d<float> texture0 [[texture(0)]],
		sampler sampler0 [[sampler(0)]])
{
	const MSDFState state = MSDF_Init(texture0, input.uv);
	const float textAlpha = MSDF_AlphaAt(texture0, sampler0, input.uv, MSDF_TextThreshold, state);
	const float2 shadowUV = (input.uv - c0->g_sdfParam.zw * state.invTextureSize);
	const float4 shadow = texture0.sample(sampler0, shadowUV);
	const float sharp = MSDF_Coverage(MSDF_Median(shadow.rgb), MSDF_TextThreshold, state.coverageScale);
	const float signedDistance = (24.0f * shadow.a - 16.0f);
	const float soft = smoothstep(-1.0f, 1.0f, (signedDistance * c0->g_sdfParam.y));
	const float shadowAlpha = mix(sharp, soft, saturate(c0->g_sdfParam.x * state.texelScale));

	const float4 shadowColorPMA = (c0->g_sdfShadowColorPMA * s3d_premultiplyAlpha(c0->g_patternBackgroundColorMul));
	const float4 colorPMA = ((input.colorPMA * textAlpha) + (shadowColorPMA * (shadowAlpha * (1.0f - textAlpha))));
	return s3d_applyColorAdd(colorPMA, c0->g_colorAdd);
}

fragment
float4 PS_MSDFFont_OuterGlow(PSInput input [[stage_in]],
		constant PSConstants2D* c0 [[buffer(0)]],
		texture2d<float> texture0 [[texture(0)]],
		sampler sampler0 [[sampler(0)]])
{
	const MSDFState state = MSDF_Init(texture0, input.uv);
	const float4 glyph = texture0.sample(sampler0, input.uv);
	const float textAlpha = MSDF_Coverage(MSDF_Median(glyph.rgb), MSDF_TextThreshold, state.coverageScale);
	const float signedDistance = (24.0f * glyph.a - 16.0f);
	const float falloff = saturate(1.0f + signedDistance * c0->g_sdfParam.y);
	const float glowAlpha = (falloff * falloff * saturate(c0->g_sdfParam.x * state.texelScale) * (1.0f - textAlpha));

	const float4 glowColorPMA = (c0->g_sdfOutlineColorPMA * s3d_premultiplyAlpha(c0->g_patternBackgroundColorMul));
	const float4 colorPMA = ((input.colorPMA * textAlpha) + (glowColorPMA * glowAlpha));
	return s3d_applyColorAdd(colorPMA, c0->g_colorAdd);
}

fragment
float4 PS_MSDFFont_Glow( PSInput input [[stage_in]],
						 constant PSConstants2D* c0 [[buffer(0)]],
						 texture2d<float> texture0 [[texture(0)]],
						 sampler sampler0 [[sampler(0)]])
{
	const float glowExponent = c0->g_sdfParam.x;

	// Keep the original falloff over the outer 8 texels.
	const float glowBase = saturate(texture0.sample(sampler0, input.uv).a * 3.0f - 1.0f);
	const float glowFactor = pow(glowBase, glowExponent);

	const float4 finalPMA = float4((input.colorPMA.rgb * glowFactor), (input.colorPMA.a * glowFactor));
	return s3d_applyColorAdd(finalPMA, c0->g_colorAdd);
}

fragment
float4 PS_MSDFFont_Print(	PSInput input [[stage_in]],
							constant PSConstants2D* c0 [[buffer(0)]],
							texture2d<float> texture0 [[texture(0)]],
							sampler sampler0 [[sampler(0)]])
{
	const MSDFState state = MSDF_Init(texture0, input.uv);
	const float sampledDistance = MSDF_SampleDistance(texture0, sampler0, input.uv);

	const float outlineDistanceOffset = 0.04;
	const float outlineThreshold = (MSDF_TextThreshold - outlineDistanceOffset);

	const float textAlpha = sqrt(MSDF_Coverage(sampledDistance, MSDF_TextThreshold, state.coverageScale));
	const float outlineAlpha = sqrt(MSDF_OutlineCoverage(sampledDistance, outlineThreshold, state.coverageScale));

	const float2 shadowOffsetTexels = float2(0.625, 0.625);
	const float2 shadowOffsetUV = (shadowOffsetTexels * state.invTextureSize);
	const float shadowDistance = MSDF_SampleDistance(texture0, sampler0, (input.uv - shadowOffsetUV));
	const float shadowAlpha = sqrt(MSDF_OutlineCoverage(shadowDistance, outlineThreshold, state.coverageScale));

	float3 color = mix(float3(0.0, 0.0, 0.0), float3(1.0, 1.0, 1.0), textAlpha);
	const float hollowShadowAlpha = saturate(shadowAlpha * (1.0 - outlineAlpha));
	color = mix(color, float3(0.0, 0.0, 0.0), hollowShadowAlpha);

	const float finalAlpha = saturate(outlineAlpha + hollowShadowAlpha);
	return float4(color, finalAlpha);
}
