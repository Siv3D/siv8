# Scoped projective drawing

[ScopedQuadWarp2D.hpp](../../Siv3D/include/Siv3D/ScopedQuadWarp2D.hpp) applies a
projective `Mat3x3` homography to ordinary 2D draws;
[Mat3x3.hpp](../../Siv3D/include/Siv3D/Mat3x3.hpp) (`TryHomography(source, target)`)
solves normalized `double` 4-point correspondences in fixed storage (accepting
either winding/reflection, returning `none` on degenerate/unrepresentable
inputs, without OpenCV; gallery:
[ScopedQuadWarp2D.md](../../Test/Manual/ScopedQuadWarp2D.md)).

- **Transform order**: Row-vector composition is
  `Local * Camera * Warp * Screen` regardless of scope nesting order (compute
  homographies in post-`Local * Camera` coordinates relative to the viewport
  origin; nested warps apply inner before outer; `Identity` with `Target::Set`
  suspends an outer warp).
- **Boundaries**: `source` defines correspondence only, not clipping (drawing
  outside it requires homogeneous `W > 0`). Warp does **not** alter curve
  tessellation RMS scaling, cursor transforms, or `ScopedScissorRect2D`.
  Replaces v0.6 `Texture::drawQuadWarp`; `TextEffect::QuadWarp` wraps ordinary
  textured glyph draws in per-glyph post-`Local * Camera` scopes (skipping
  collapsed mappings).

## Vertex shader interface

All 2D vertex shaders use a **64-byte** standard constant block (`b0` in HLSL,
`[[buffer(1)]]` in Metal, with vertices at `[[buffer(0)]]`), replacing the legacy
48-byte block even when warp is identity:

| Member | Byte offset | Size | Layout for row-vector `Mat3x3 M` |
| --- | ---: | ---: | --- |
| `g_transform` | `0` | `48` | `(M11, M12, 0, M13)`, `(M21, M22, 0, M23)`, `(M31, M32, 0, M33)` |
| `g_colorMul` | `48` | `16` | Straight RGBA multiplier |

Preserve `clip.w` in `float4(clip.xy, 0, clip.w)` (do **not** divide `xy` by `w`
in the VS) so UV and vertex colors interpolate with perspective correction (for
built-in pattern PS pairing, forward drawing position in `uv` per
[pattern coordinates](patterns.md#coordinate-model)):

```hlsl
cbuffer VSConstants2D : register(b0) { row_major float3x4 g_transform; float4 g_colorMul; };
struct VSInput { float2 position : POSITION; float2 uv : TEXCOORD0; float4 color : COLOR0; };
struct PSInput { float4 position : SV_POSITION; float4 colorPMA : COLOR0; float2 uv : TEXCOORD0; };
PSInput VS(VSInput input)
{
    PSInput o;
    const float4 clip = mul(float3(input.position, 1), g_transform);
    o.position = float4(clip.xy, 0, clip.w);
    const float4 c = input.color * g_colorMul;
    o.colorPMA = float4(c.rgb * c.a, c.a);
    o.uv = input.uv;
    return o;
}
```

```metal
#include <metal_stdlib>
using namespace metal;
struct VSConstants2D { float3x4 g_transform; float4 g_colorMul; };
struct VSInput { float2 position; float2 uv; float4 color; };
struct PSInput { float4 position [[position]]; float4 colorPMA; float2 uv; };
vertex PSInput VS(uint id [[vertex_id]],
                  constant VSInput* vertices [[buffer(0)]],
                  constant VSConstants2D& c [[buffer(1)]])
{
    const VSInput input = vertices[id];
    PSInput o;
    const float4 clip = c.g_transform * float3(input.position, 1);
    o.position = float4(clip.xy, 0, clip.w);
    const float4 col = input.color * c.g_colorMul;
    o.colorPMA = float4(col.rgb * col.a, col.a);
    o.uv = input.uv;
    return o;
}
```

Keep [2d.hlsl](../../WindowsDesktop/App/engine/shader/d3d11/2d.hlsl) (plus
tracked Windows bytecode), [2d.metal](../../macOS/App/engine/shader/metal/2d.metal),
and CPU constants synchronized (`--test-case=Mat3x3.*,QuadWarp.*`).
