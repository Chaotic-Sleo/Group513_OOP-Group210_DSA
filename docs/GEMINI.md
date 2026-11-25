# Documentation & Deliverable Rules (`docs/`)

- **Two Separate Report Packages:** Maintain `docs/oop/` (following OOP P1–P5 & 7 criteria) and `docs/dsa/` (following DSA Q1–Q4 & 7 criteria) separately while referencing the shared codebase.
- **No Premature Design Terms in D1/D2:** In `D1` and `D2` (both OOP and DSA), describe ONLY user needs, invariants/constraints, inputs/outputs, and edge cases in plain domain language—ZERO class names, pattern names, or data structure names.
- **Evidence-Based D3 & D6:** Every decision in D3 must state (a) 7-criteria comparison, (b) trade-offs accepted, (c) conditions under which the choice becomes invalid, and (d) the named member author. Every D6 critique must be `<= 0.5 page` and criterion-based.
- **Real Measurements Only:** Never fabricate unit test, sanitizer, lifetime log, or 10k/100k benchmark numbers. Cite exact logs stored in `artifacts/`.
- **Diagram Sync:** All Mermaid/diagrams in `docs/` must match actual class/method/ownership signatures in `src/`.
