# Vertex-ID procedural triangles

`Graphics2D::DrawTriangles(count)` ([Graphics2D.hpp](../../Siv3D/include/Siv3D/Graphics2D.hpp))
submits a procedural triangle list (`3 * count` vertices; non-instanced) driven
by a custom vertex shader (`vertexID / 3` = triangle index, `vertexID % 3` =
corner; each call restarts `vertexID` at `0`). Complete HLSL/MSL example: page 5
of [ScopedCustomShader2D.md](../../Test/Manual/ScopedCustomShader2D.md).

## Shader interface and command integration

| Input | HLSL | MSL |
| --- | --- | --- |
| Vertex ID | `SV_VertexID` | `[[vertex_id]]` |
| Standard VS constants ([64-byte layout](quad-warp.md#vertex-shader-interface)) | `b0` | `[[buffer(1)]]` |
| User VS constants ([snapshot rules](README.md#custom-constant-buffers)) | `b2..b13` | `[[buffer(2..13)]]` |
| Vertex buffer | None (`null` input layout) | Unused (`[[buffer(0)]]` unread) |

- **`SubmitProcedural`**
  ([Renderer2DDrawSubmission.hpp](../../Siv3D/src/Siv3D/Renderer2D/Renderer2DDrawSubmission.hpp)):
  Selects fallback engine PS when no custom PS is active, never overrides the
  custom VS, flushes any pending indexed batch, stores a dedicated 32-bit vertex
  count, and never merges calls or advances the indexed-draw cursor.
- **D3D11**: Binds a `null` `ID3D11InputLayout` only around `Draw(vertexCount, 0)`
  and immediately restores the standard layout, adding zero mode branches to
  ordinary `pushDraw()`.
- **Metal**: Calls `drawPrimitives(vertexStart: 0)` with the unchanged PSO key
  and counts procedural commands in `hasDraws()` so intermediate flushes open
  the render pass. Do not add deferred initial VB binding or input-mode state
  machines without measuring mixed workloads first.

## Validation and benchmarks

```sh
./macOS/run-tests.sh '--test-case=~[benchmark]Graphics2DDrawTriangles.*'
CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=Graphics2DDrawTriangles.cpu_benchmark'
```

For GPU-time comparisons on Metal, measure command-buffer
`GPUEndTime - GPUStartTime` in an isolated Release app (subtracting empty-frame
pass/presentation overhead, without screenshots or Instruments active).
