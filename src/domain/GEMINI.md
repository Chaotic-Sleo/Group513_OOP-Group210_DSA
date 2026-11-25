# Domain Core Rules (`src/domain/`) — OOPR230279

- **Invariant Header:** Every important class MUST start with a `// Invariant: ...` comment block stating what the object guarantees at all times.
- **Construction & Validation:** Use `explicit` on single-argument constructors. Reject invalid initial state or invalid state transitions safely (throw exceptions without leaving partial/corrupted state).
- **Encapsulation & Const-Correctness:** Do NOT add setters for every field. Mark non-mutating methods `const`; pass non-trivial read-only arguments by `const&`.
- **Ownership & Lifetime:** Default to **Rule of Zero** (`std::unique_ptr` or value members). Raw pointers/references are non-owning observers ONLY. Zero raw owning `new`/`delete`.
- **Polymorphism (MC3):** Use pure virtual interfaces (`virtual ~Base() = default;`, `override`). NEVER inspect concrete types via `switch`, type-tag `if`, or `dynamic_cast`.
- **Zero External I/O & No Generic Libraries:** NEVER `#include <iostream>`, `<fstream>`, `<chrono>`, `<random>`, or third-party headers here. Define abstract ports under `src/domain/ports/` instead. Keep domain classes concrete (no generic template libraries).
