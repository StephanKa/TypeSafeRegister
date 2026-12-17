---
description: "Use when branching, staging, committing, or making repository-wide metadata changes in this project."
---

# Git Workflow

## Terminal Usage

- Always use `git --no-pager` for commands that may open a pager (e.g., `git --no-pager log`, `git --no-pager diff`, `git --no-pager show`).
- Never modify global git configuration (`git config --global`). All configuration changes must be scoped to the repository (`git config --local`) and require explicit user approval.

## Branching

- This repository does not encode a mandatory branching model in source. Follow the user's requested branch or the existing repository workflow instead of inventing one.
- Keep repository-meta changes to `.github/`, `.ai/agents/`, `agents.md`, and `build.md` separate from unrelated feature work when practical.

## Commits

- Keep commits focused and coherent.
- Commit messages should describe what changed and why, without padding or noting what did not change.
- Follow only commit-message and traceability conventions that this repository has actually adopted; do not invent requirement IDs or a commit policy.
- Never amend commits or rewrite git history without an explicit request from the user. Only use `git commit --amend` or `git rebase` when specifically asked.

## Pre-commit Rule

- All mandatory validation listed in `build.md` should pass before commit.
- Any commit that introduces new behavior should include tests for that behavior in the relevant supported test surface.
- Pure documentation or instruction-file changes may use narrower validation, but do not claim runtime validation that was not run.
