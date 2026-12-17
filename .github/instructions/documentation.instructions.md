---
description: "Use when creating, moving, or reviewing project documentation, choosing a docs/ structure, or updating docs alongside code changes."
---

# Project Documentation

## Choose Structure From Content

- Inspect the existing documentation and follow its established structure before adding files or directories.
- Keep `docs/` organization proportional to the amount and audience of the material. The structure below is an optional starting point, not a required layout.
- Create a subdirectory only when it groups multiple related documents or makes navigation clearer. Do not add empty placeholder directories.
- For a small documentation set, a flat `docs/` directory with a short `docs/README.md` index may be enough.

```text
docs/
├── README.md          # Index of maintained documentation
├── user/              # User and operator guides, when needed
├── development/       # Contributor setup and workflows, when needed
├── architecture/      # System overviews and design rationale, when needed
└── decisions/         # Accepted architecture decisions, when the project uses ADRs
```

## Put Information In Its Canonical Home

- Use `agents.md` for project context and assistant-specific entry points; use `build.md` for canonical build, test, and analysis commands.
- Update the repository's existing changelog or release notes when one is maintained; ask before introducing a new release-document process.
- Put user, operator, contributor, architecture, and design explanations in `docs/` according to their audience and the repository's conventions.
- Keep API reference generation separate from hand-maintained guides. Follow the repository's chosen tool, such as Doxygen, and do not commit generated output unless the repository explicitly requires it.
- Record architectural decisions as ADRs only if the project has adopted that practice. Follow its existing location, naming, status, and format conventions; ask before introducing a new decision-record process.

## Keep Documentation Reliable

- Update the relevant documentation when a code change alters observable behavior, public interfaces, configuration, supported platforms, or developer workflows.
- Prefer one canonical explanation with links over duplicated instructions that can drift.
- Add or update an index only when the repository has a documentation set large enough to need one; remove stale links and entries when documents move or are deleted.
- Use relative links for repository-local documents and verify them after moving files.
- Distinguish verified behavior from proposals, examples, and unresolved questions. Do not invent product facts or claim that an undocumented check passed.
- Ask the user when the intended audience, canonical source, or design decision is unclear before creating a new document structure.
