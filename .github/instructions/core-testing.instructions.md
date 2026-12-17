---
description: "Use when planning, writing, reviewing, or diagnosing tests for register access or generated code."
applyTo: ["test/**", "**/*_test.cpp", "**/*_tests.cpp"]
---

# Testing

For test commands and configured build presets, see [build.md](../../build.md). This file records test-specific conventions.

## Test Workflow

- Add or update focused Catch2 coverage in `test/tests.cpp` for behavior changes.
- Keep tests aligned with the repository's existing assertions and test-time generated headers; do not add another test framework without approval.
- Exercise public behavior and compile-time constraints where they are observable. Include edge cases for register field bounds, type safety, and generator output when relevant.

## Test Boundaries

- Keep hardware-specific or target-only verification distinct from host-run tests; report when hardware or cross-compiler validation is unavailable.
- Do not weaken assertions, delete failing tests, or reclassify mandatory checks without approval.
- Use the narrowest applicable test/build command documented in `build.md`, then report exact commands, results, and any skipped checks with reasons.
