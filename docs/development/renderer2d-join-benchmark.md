# Renderer2D JoinStyle CPU benchmark

[profile.cpp](../../tools/benchmarks/renderer2d-join-profile/profile.cpp) and
[run.sh](../../tools/benchmarks/renderer2d-join-profile/run.sh) isolate CPU preparation for
`Triangle` and `Quad` joined frames ([design guide](../renderer2d/gpu-joins.md))
from command recording and GPU execution.

## Reproduction (macOS)

```sh
./tools/benchmarks/renderer2d-join-profile/run.sh {timing|allocations|debug|frames-timing|frames-allocations|frames-debug} /tmp/siv8-join-out
/tmp/siv8-join-out/join-profile inspect
/tmp/siv8-join-out/join-profile scan 500
```

The runner writes `<mode>.csv` and `<mode>-counts.csv` beside the executable
in the requested directory. If omitted, it creates a temporary directory and
prints its path. Remove that directory when the comparison is complete.

- Compiles production buffer, Earcut, and `Vertex2DBuilder` sources directly
  with `clang++ -std=c++23 -O3 -DNDEBUG` (**without** linking `Siv3D.a`,
  preventing mixed Debug/Release Boost template instantiations) and no window or
  GPU context.
- `debug` / `frames-debug` compile with `-O0 -g -DDEBUG=1` and
  `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG` and run `scan 500` /
  `scan-frames 500` to catch strict-weak-ordering and multi-polygon clipping
  violations (reproducing the Boost `sort_by_side` comparator failure fixed by
  the GPU-local `side_robust` strategy; see
  [fallback robustness](../renderer2d/gpu-joins.md#fallback-robustness)).
- `allocations` / `frames-allocations` build a separate binary overriding
  `operator new`/`new[]` to count cumulative temporary heap traffic.

## Architectural takeaways

- **Direct convex mesh vs. forced Boost + Earcut fallback**: On eligible convex
  `Triangle`/`Quad` frames ([eligibility limits](../renderer2d/gpu-joins.md#common-shapes-and-width-limits)),
  direct emission (`new-total`, centered and asymmetric `inner`/`outer` widths)
  performs **zero heap allocations** and runs in ~`0.035–0.046` µs (`Bevel`/`Miter`)
  or ~`0.17–0.25` µs (`Round`) on Apple M2, compared to ~`17–49` µs and
  `194–499` temporary allocations (`58–142` KiB) in the forced Boost
  buffer + clipping + Earcut fallback (~`80–460x` CPU preparation difference,
  dominated by Boost buffering).
- **Boundary rule**: Keep the direct path restricted to strictly convex 3/4-vertex
  rings with forward-facing insets; concave/crossing rings and collapsed holes
  genuinely require topology resolution, and extending direct emission further
  requires real application frequency evidence rather than forced-fallback ratios.
