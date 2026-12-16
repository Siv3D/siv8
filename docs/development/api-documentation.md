# Public API documentation

Use these rules when adding or revising public-header Doxygen. Documentation
ownership and organization follow [docs/AGENTS.md](../AGENTS.md).

- **Write Doxygen in Japanese.** Do not use `日本語 | English` bilingual comments
  in new or revised headers; English API references can be generated separately
  for releases when needed.
- Describe the adopted, observable caller contract concisely: preconditions,
  `@param`, `@return`, failure and return-value semantics (`Result`, `Optional`,
  `bool`, or thrown exceptions), side effects, ownership, and non-obvious
  boundary cases. State when a result is empty or absent without calling every
  absent outcome a failure. Preserve guarantees about partial results and
  rollback of side effects.
- Do not use `@copydoc` at present. Write a concise description directly at each
  declaration and link to shared contracts via `@see` or an `@anchor`. Keep
  shared behavior in one canonical contract instead of repeating long `@par`
  prose blocks across headers or adding a separate `@remark` for each tested
  case.
- Put each fact in its appropriate Doxygen field; do not repeat `@param` or
  `@return` information in `@remark`. Retain useful concrete examples,
  preferably input/output pairs; improve incomplete examples rather than
  deleting them, and omit obvious assurances (such as Unicode support).
- Keep internal algorithms, geometric derivations, migration states, incomplete
  backend ports, fix history, and verification status out of public headers;
  track design rationale in `docs/` and pending work in root `TODO.md`. Add
  platform notes only when observable public contracts differ.
- When simplifying documentation, check the implementation and tests so
  guarantees, meaningful preconditions, and actual platform differences are
  never silently altered.
- When adding or reorganizing includes in [Siv3D.hpp](../../Siv3D/include/Siv3D.hpp),
  use short Japanese descriptions that people can find without knowing the API
  name. Keep signatures and examples with the declarations.
