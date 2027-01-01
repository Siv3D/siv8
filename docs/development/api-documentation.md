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

## File saves

For a normal file save, document the destination, format, and result. A
`bool` result can use `保存に成功した場合は true、失敗した場合は false`.
Keep general advice about overwriting files and partial writes in the
[app guide](../../app-dev/README.md#ファイルを保存するとき). Omit generic warnings
and links to that advice from individual declarations.

State additional guarantees and conditions where they affect the caller.

- **Existing files.** If a failed save preserves the original, say
  `失敗時は既存のファイルを保持します。` For a new file only, say
  `保存先がすでに存在する場合は失敗します。` If overwriting is optional,
  describe the default and when replacement occurs.
- **Completion.** For a multi-step save, identify the call that completes it
  and what happens on failure or cancellation. For asynchronous requests,
  distinguish starting a request from successfully saving the file.
- **Specific effects.** Preserve useful distinctions such as rejecting invalid
  input before opening a file, exceptions during formatting, and which files
  change in a multi-file export. Keep borrowed `IWriter&` ownership and partial
  output rules separate from file guarantees.

Scope each guarantee to the formats and overloads that provide it. Check the
actual encoder when an API delegates by extension or format. Keep the
[choice of writer](../filesystem/binary-file-io.md#atomicfilewriter-の採用基準)
and its implementation details in the engineering guide.
