---
description: "Use for changes involving public register semantics, generator output, build configuration, or dependencies."
---

# C++ AI Guardrails

Follow [the shared AI policy](core-policy.instructions.md) for authorization, worktree preservation, and reporting.

## Review-Sensitive Areas

Treat non-trivial changes to these areas as compatibility-sensitive and explain their effects before proceeding when approval is required:

- Public headers in `include/` and register/bit-field semantics, including volatile MMIO behavior.
- SVD generator templates in `templates/generator/`, generated API shape, and generation inputs.
- `CMakeLists.txt`, files under `cmake/`, package exports, dependency configuration, and supported compiler settings.
- Test expectations, supported C++ standards, examples, and documented developer workflows.
- Ownership, lifetime, concurrency, and low-level performance behavior.

## Do Not

- Disable warnings, tests, static-analysis checks, or assertions to make a change appear successful.
- Hand-edit generated build outputs when the generator or template is the source of truth.
- Change public APIs, dependency policy, packaging, or supported toolchains without explaining compatibility impact and obtaining required approval.
- Introduce hidden allocations, unsafe casts, global mutable state, or extra runtime work on register-access paths without a clear, measured reason.

## Verification

- Prefer documented commands in `build.md`; do not guess at project-specific preset or target names.
- For behavior changes, add focused Catch2 coverage in `test/tests.cpp`.
- Report unavailable tools, cross-compilation, or hardware checks explicitly.
- When changing build or dependency configuration, describe the user-visible workflow and compatibility impact.
