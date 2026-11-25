---
name: oop-design-p1-p5
description: >-
  Use this skill when designing, reviewing, or documenting any OOP class or
  relationship in src/domain/, preparing CRC cards, writing D3_OOP, or
  evaluating competing design alternatives under P1-P5 and the 7 OOP criteria.
---

# OOP Design Workflow (P1–P5 & 7 Criteria)

Follow this strict order—NEVER jump to inheritance trees, pattern names, or getters/setters before completing steps 1–3.

## Steps

1. **Apply P1–P5 Questions (for every important class & relationship):**
   - **P1 (Promises / Invariants):** What state invariants does this object guarantee? Which constructor establishes them? Which public methods could break them, and how does the interface reject invalid calls?
   - **P2 (Responsibilities):** Who holds the information needed? Is cohesion balanced (no God object)? Are callers using *tell-don't-ask*?
   - **P3 (Lifetime & Ownership):** Who creates, owns (`std::unique_ptr` / value), observes (ref / non-owning raw pointer), and destroys it? Should it be copyable, movable, or neither (Rule of Zero in `src/domain/`)? Value object or Entity?
   - **P4 (Relationships):** *Is-a* or *has-a*? If inheritance, does the subclass preserve every base invariant (Liskov substitutability)? If composition, can a part outlive the whole?
   - **P5 (Variation & Dependencies):** What varies and what must stay stable? Which external dependency (clock, storage, logger, DSA engine) belongs behind a pure interface in `src/domain/ports/`?
2. **Score Against the 7 Criteria:** `responsibility`, `cohesion`, `coupling`, `substitutability`, `extensibility`, `complexity`, `lifetime safety`.
3. **Document Alternatives & Trade-offs:** For any competing design decision, sketch both viable options, compare across the 7 criteria, state accepted trade-offs, and state **when the chosen option stops being valid**.
4. **Sync Artifacts:** Add `// Invariant: ...` at the top of the `.hpp` class and keep CRC cards / Mermaid class diagrams in `docs/oop/` aligned 100% with code.
