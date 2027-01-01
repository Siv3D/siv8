# Scoped color multiplication and addition

[ScopedColorMul2D.hpp](../../Siv3D/include/Siv3D/ScopedColorMul2D.hpp) and
[ScopedColorAdd2D.hpp](../../Siv3D/include/Siv3D/ScopedColorAdd2D.hpp) default
to `Target::Push` (`Mul` accumulates component-wise in RGBA; `Add` accumulates
component-wise in RGB only).

- **Independent accumulation & PMA**: `Mul` and `Add` accumulate independently
  regardless of declaration order (an outer `ScopedColorMul2D` never scales an
  inner `ScopedColorAdd2D`; standard shaders compute `color * Mul + Add`,
  converting straight input colors to PMA and weighting `Add.rgb` by fragment
  alpha while leaving fragment alpha unchanged). Alpha multiplication is
  per-draw. Use [Layer2D](render-texture.md#layer2d) to fade a group after compositing.
- **Isolation (`Target::Set`)**: `Target::Set` temporarily replaces only its own
  channel (`ScopedColorMul2D{ Palette::White, Target::Set }` +
  `ScopedColorAdd2D{ 0.0, Target::Set }` isolates a draw; without `Set`, white
  `Mul` and zero `Add` preserve parent scopes).
- **Migration from v0.6**: Nested v0.6 scopes replaced prior values (use
  `Target::Set` where replacement is intended, and drop manual
  `Graphics2D::GetColorMul() * local` accumulation). `ScopedColorAdd2D` no longer
  accepts numeric alpha arguments and ignores `ColorF::a`. Focused tests:
  `--test-case=ScopedColor2D.*` ([Test_ScopedColor2D.cpp](../../Test/Test_ScopedColor2D.cpp)).
