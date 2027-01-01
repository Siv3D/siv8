# Documentation rules

## Choose the owner

Keep each fact or procedure in one place. Link to it from other workflows.

| What someone needs | Where it belongs |
|---|---|
| An API contract, parameter units, or a short example for one operation | [Public headers](../Siv3D/include/Siv3D/) and their [Doxygen rules](development/api-documentation.md) |
| Choosing or combining APIs for a recurring application task | [App guide](../app-dev/README.md), with focused walkthroughs in `app-dev/guides/` |
| A complete game or app to run, study, and adapt | [Sample catalog and contribution steps](../app-dev/samples/README.md), with one `app-dev/samples/<Name>/Main.cpp` per project |
| Rationale, implementation constraints, or validation for engine maintainers | [Engineering guides](README.md) under `docs/<subject>/` |
| Assertions, fixtures, visual or interactive checks, and expected results | [Test/](../Test/) and [Test/Manual/](../Test/Manual/) |
| A reusable repository check, diagnostic, benchmark, or preview | [Development tools](../tools/README.md) |
| How an agent selects sources and verifies its work | A focused [skill](../.agents/skills/) linking to those sources |
| Work still to do | Root [TODO.md](../TODO.md) |

## Keep frequent tasks easy to find

- Keep routine decisions and commands in the relevant entry point. Link directly
  to the section for a specialized workflow. Leave rare failure diagnosis and
  measurement details in the subject guide. Keep skills short and avoid copies
  of API inventories, changing feature status, and repository rules.
- Start with a link or a short section. Split out a guide when the reader or
  task changes enough that the sections can be used independently. When an
  application example exposes an engine problem, separate the working usage
  from the implementation rationale and link them where useful.
- Keep one-off experiments and generated output outside the source tree.
  Retain a tool when another developer can repeat a specific task with it.
  Reserve the top level of `tools/` for routine repository checks. Put special
  checks in `testing/`, measurements in `benchmarks/`, and visual inspection
  in `preview/`. Link the tool and its procedure from [the tool index](../tools/README.md).
  Document supported hosts, dependencies, invocation, expected output and cleanup
  in the relevant guide. Keep app-specific helpers with their application.
  If a reusable helper is meant to build or check arbitrary caller programs,
  introduce it under `app-dev/` when that workflow exists.

## Maintain the guides

- Record durable knowledge that is not self-evident from reading the source:
  design rationale, rejected alternatives, cross-cutting or OS/GPU/math
  invariants, migration hazards, and reproducible benchmark or validation
  procedures.
- Do not duplicate code or tests in prose: never paraphrase `.cpp` internal
  structs, helper control flow, or algorithms line by line, never list or
  summarize assertions already visible in `Test/Test_*.cpp`, and omit generic
  disclaimers (for example, repeating that one host OS does not validate
  another). Link directly to the relevant source or test files instead.
- Keep guides reachable from their own area's `README.md` through links inside
  that area. Link engineering subjects from `docs/README.md` via their subject
  `README.md`. Add subdirectories only when needed. Use lowercase kebab-case
  filenames and relative Markdown links. Japanese and English are both
  acceptable. Avoid translation-only churn.
- Put unadopted designs in the subject's `proposals/` directory with explicit
  status and release scope; never present them as implemented.
- Update affected docs with code changes and actively slim verbose prose while
  preserving all non-obvious design decisions and technical pitfalls. Omit
  transient counts, commit hashes, machine state, and "last updated" dates.
- At feature completion, consolidate durable lessons into existing guides and
  remove superseded galleries, completed handoffs, obsolete proposals, and
  temporary artifacts within scope. Keep one canonical gallery per feature in
  `Test/Manual/` (separate manual programs only for distinct validation needs)
  and reusable development utilities in `tools/`. Use Git history instead of
  archival copies.
- When moving a guide or tool, update links, fragments, commands, and paths in
  scripts. Exercise the affected commands on the supported host. Follow the
  [documentation checks](development/README.md#documentation-checks) from the
  repository root.
