---
name: python-contract-translator
description: >-
  Use this skill when translating 2-4 C++17 domain classes (including a value
  object and an interface) into Python 3.12+ in translation_python/, running
  pytest/mypy, or writing the semantic comparison table for D3_OOP.
---

# Bounded C++17 → Python 3.12+ Contract Translation

Scope (OOP Section 6.2 & 19): Translate **2–4 domain classes** (recommended: `Money`, `IPromotionPolicy`, and 2 concrete promotion policies) while preserving every contract/invariant.

## Steps

1. **Translate Contracts Idiomatically in `translation_python/`:**
   - **Value Objects (`Money`):** Use `@dataclass(frozen=True)` with validation in `__post_init__` and value-based `__eq__`/`__hash__`.
   - **Interfaces (`IPromotionPolicy`):** Use `typing.Protocol` (structural/duck typing) or `abc.ABC` (nominal) deliberately—note which model was chosen and why.
   - **Type Annotations:** Annotate all parameters and return types for `mypy --strict`.
2. **Verify Parity & Types:**
   ```bash
   python -m unittest discover -s translation_python -v
   pytest translation_python
   mypy --strict translation_python
   ```
   Ensure invalid inputs raise equivalent exceptions (`ValueError`) just like C++ invariants.
3. **Write Semantic Comparison Table (for `docs/oop/D3_oop_design_dossier.md`):**
   Compare C++17 vs Python 3.12+ across 4 mandatory axes:
   - **Equality & Hash:** `operator==` / value semantics vs `__eq__` / `__hash__` / `is` identity.
   - **Ownership & Lifetime:** `unique_ptr` + deterministic RAII destructor vs GC / reference counting + `with` context manager.
   - **Polymorphism & Interface Typing:** Nominal (`virtual`/`override`) vs Structural (`Protocol`) / ABC / Duck typing.
   - **Access Control & Immutability:** Compile-time `private`/`const` vs runtime `_` convention / `frozen=True`.
