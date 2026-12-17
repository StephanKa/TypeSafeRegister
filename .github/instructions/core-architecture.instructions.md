---
description: "Use when designing or reviewing the library, generator, and test boundaries."
applyTo: ["include/**", "templates/generator/**", "test/**", "examples/**"]
---

# Architecture

## Repository Shape

TypeSafeRegister is a C++23 library and generator for type-safe CMSIS-SVD peripheral-register access.

```text
include/                 Public runtime register and bit-field headers
templates/generator/     SVD-driven Python/Jinja generator templates
test/tests.cpp           Focused Catch2 test suite
examples/                Nordic and STMicro usage examples
build/                   Generated and configured build outputs
```

## Layer Rules

- Keep the public runtime implementation in `include/`; keep generator changes in their source templates under `templates/generator/`.
- Treat generated files as outputs. Change generator inputs under `templates/generator/` and keep generated build artifacts in the active build directory unless the task explicitly concerns generated output.
- Keep examples as consumers of the public library; avoid introducing example-specific dependencies into the core register-access API.
- Preserve the library's type-safe, zero-overhead access patterns and its C++23 baseline.
- Treat volatile MMIO reads and writes as observable operations. Do not elide, combine, or alter them without proving the hardware semantics remain correct.
- Keep compile-time SVD metadata and validation in compile-time paths where practical, without adding needless template complexity or compile-time cost.

## Architecture Changes

- Follow [the shared AI policy](core-policy.instructions.md) for authorization and worktree safety.
- Treat public API, register semantics, generator output shape, dependencies, and build/release behavior as compatibility-sensitive. Explain impact and obtain required user approval before changing them.
- Do not add a separate architecture specification or decision-record process unless the user asks for it.
