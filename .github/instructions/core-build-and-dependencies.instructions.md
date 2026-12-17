---
description: "Use when changing or diagnosing CMake configuration, dependencies, compiler settings, analysis, or developer tooling."
applyTo: ["CMakeLists.txt", "**/CMakeLists.txt", "**/*.cmake", "cmake/**", "conanfile.py", "conanfile.txt", "CMakePresets.json"]
---

# Build And Dependencies

For exact configure, build, test, formatting, and analysis commands, see [build.md](../../build.md). This file records agent-specific guardrails.

## Source Of Truth

- `build.md` is authoritative for supported presets, dependencies, and validation commands.
- Keep durable build rules here and avoid duplicating command sequences that can drift.
- Use the project's CMake presets and existing Conan or opt-in vcpkg integration. Do not silently change the default provider or add another dependency path without approval.

## Build System Expectations

- Prefer reproducible commands that work from a clean checkout and keep generated outputs in the active build directory.
- Preserve the configured C++23 baseline. Do not silently change standards, compiler flags, or supported toolchains.
- Follow [the shared AI policy](core-policy.instructions.md) before materially changing targets, package exports, dependency resolution, generator integration, or developer workflows.

## Analysis And Dependencies

- Keep static-analysis and sanitizer configuration aligned with documented compilers and platforms. Report unavailable checks rather than silently skipping them.
- Do not disable checks or relax warnings to make a build pass without approval.
- New third-party dependencies and dependency upgrades require explicit user review; describe compatibility and migration risks.
