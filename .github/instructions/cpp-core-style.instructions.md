---
description: "Use when writing or reviewing C++ headers, tests, and examples."
applyTo: ["include/**/*.h", "include/**/*.hpp", "test/**/*.h", "test/**/*.hpp", "test/**/*.cpp", "examples/**/*.h", "examples/**/*.hpp", "examples/**/*.cpp"]
---

# C++ Code Style

Follow the repository-specific rules in [`agents.md`](../../agents.md) and its configured formatter. These general practices supplement, rather than replace, local conventions.

## Style And Safety

- Target C++23. Use standard C++ and the repository's existing naming, formatting, and error-handling conventions.
- Prefer clear ownership, RAII, value semantics, and narrow interfaces. Use non-owning references for observation and avoid raw owning pointers.
- Prefer `const` for immutable values and interfaces when it accurately expresses the contract. Do not add `const` where it changes observable volatile register access.
- Use compile-time constraints and validation where they make invalid register or field operations unrepresentable without needless complexity.
- Keep public headers self-contained, avoid unnecessary includes, and do not introduce broad `using namespace` directives in headers.
- Treat register reads and writes through `volatile` as hardware operations; do not remove or reorder them as a style optimization.

## Correctness

- Follow the surrounding code's error model and avoid mixing exceptions, status codes, and custom results without a clear design.
- Keep comments for intent, invariants, lifetime assumptions, and non-obvious trade-offs.
- Profile before optimizing, and preserve the library's zero-overhead access characteristics.
