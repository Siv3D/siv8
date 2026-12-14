# Documentation

Internal design notes and engineering guides for implementation agents and
maintainers are organized by subject. Public API contracts live in the public
headers; executable tests and their expected results live in `Test/`; unfinished
work is tracked in [TODO](../TODO.md).

- [Development](development/README.md): repository workflow, documentation ownership, and validation.
- [Array](array/README.md): sequence operations, Array-like owners and views, allocators, and migration.
- [FileSystem](filesystem/README.md): filesystem behavior, diagnostics, and foundation design review.
- [Geometry2D](geometry2d/README.md): boundary queries, continued rays, and spline paths.
- [Image](image/README.md): CPU image operations, member-function inventory, and rectangular-view design.
- [JSON](json/README.md): JSON data handling, ownership, representation limits, and validation.
- [Mesh3D](mesh3d/README.md): CPU modeling, assembly, export, and implementation guidance.
- [Physics2D](physics2d/README.md) maps gameplay tasks to Siv3D APIs, with guides to [v0.6 migration](physics2d/v06-samples.md), [design](physics2d/design.md), [performance](physics2d/performance.md) and [Box2D upgrades](physics2d/box2d-behavior.md).
- [Renderer2D](renderer2d/README.md): pattern coordinates, transforms, and rendering checks.
- [Time](time/README.md) covers duration, frequency, periodic functions, fixed-step timing, fades, keyframe tracks, reversible transitions and smoothing.
- [Window](window/README.md): desktop coordinates, mixed-DPI placement, and macOS coordinate migration.

For documentation changes, follow the [documentation rules](AGENTS.md) and run
`python3 tools/check_docs.py` from the repository root. Add a subject when needed;
there is no requirement to pre-create a directory for every API class.
