# Project Rules: Unified OOP & DSA Capstone (C++17 + Python 3.12+)

Team: **Hào** (Lead), **Được**, **Hân**, **Long**, **Đạt** | Domain: **E-Commerce Inventory & Order Processing**

## 1. Design Before Code (Mandatory)
- NEVER propose class hierarchies, design patterns, or data structures before analyzing invariants/responsibilities (P1–P5) and access patterns (Q1–Q4).
- NEVER generate reflexive setters, "Manager" God objects, `switch`/`dynamic_cast` on type tags, or Graph/DP/Backtracking features (out of DSA Ch.1–16 scope).

## 2. Architecture & Dependency Boundaries
- `src/presentation/`: I/O & CLI only. NO business rules, NO DSA logic.
- `src/domain/`: OOP Domain Core. Pure C++17, NO generic templates, NO `#include <iostream|fstream|chrono|random>`.
- `src/dsa/`: From-scratch DSA engines (`template<typename K, typename V>` allowed) implementing `src/domain/ports/` interfaces.
- `src/infrastructure/`: RAII CSV/JSON storage, clock/logger, and test fakes. Storage only loads/saves—NEVER executes queries.
- `src/main.cpp`: The ONLY Composition Root wiring dependencies via constructor injection.

## 3. Modern C++17 & Memory Safety
- Compile cleanly with `-std=c++17 -Wall -Wextra -Wpedantic`; pass `-fsanitize=address,undefined` on Ubuntu.
- `src/domain/`: Rule of Zero, value members & `std::unique_ptr`, zero raw owning `new`/`delete`.
- `src/dsa/`: Manual `new`/`delete` allowed ONLY with full **Rule of Five** + dedicated copy/move/lifetime unit tests passing ASan/UBSan.

## 4. Context Window & Academic Integrity
- Keep separate reports (`docs/oop/` vs `docs/dsa/`) pointing to the same repo.
- NEVER read `GiaoTrinhDSA.pdf` directly; use `python scripts/search_pdf.py`.
- Read `@docs/state/PROGRESS.md` at session start. Explain invariants, ownership, or Big-O for Core suggestions so owners can defend without AI.
