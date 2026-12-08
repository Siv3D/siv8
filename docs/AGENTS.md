# Documentation rules

- `docs/` holds internal design and engineering notes for implementation AI
  agents and engine maintainers, not end-user manuals. Public-header Doxygen
  owns user-facing API contracts and examples; `Test/` owns test coverage,
  fixtures, and expected results; root `TODO.md` owns unfinished work.
- Record durable knowledge that is not self-evident from reading the source:
  design rationale, rejected alternatives, cross-cutting or OS/GPU/math
  invariants, migration hazards, and reproducible benchmark or validation
  procedures.
- Do not duplicate code or tests in prose: never paraphrase `.cpp` internal
  structs, helper control flow, or algorithms line by line, never list or
  summarize assertions already visible in `Test/Test_*.cpp`, and omit generic
  disclaimers (for example, repeating that one host OS does not validate
  another). Link directly to the relevant source or test files instead.
- Organize notes under `docs/<subject>/` with a subject `README.md` linked from
  `docs/README.md`, keeping every document reachable from that index. Add
  subdirectories only when needed; root `README.md` and `AGENTS.md` remain
  entry points. Use lowercase kebab-case filenames and relative Markdown links.
  Japanese and English are both acceptable in `docs/`; avoid translation-only
  churn.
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
- Update links when moving or removing documents. From the repository root, run
  `python3 tools/check_docs.py` and `git diff --check` after documentation
  changes.
