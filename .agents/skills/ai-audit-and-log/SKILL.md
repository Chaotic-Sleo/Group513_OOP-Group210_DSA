---
name: ai-audit-and-log
description: >-
  Use this skill when auditing AI-assisted code or design suggestions, preparing
  the mandatory group AI-Audit reports for OOP and DSA, or compiling individual
  D7 AI usage logs and reflections.
---

# AI-Audit & D7 Academic Integrity Workflow

## Steps

1. **Inspect Raw AI Activity Log:** Review `.agents/logs/ai_usage_raw.jsonl` alongside recent `git log` commits by each member (**Hào, Được, Hân, Long, Đạt**).
2. **Conduct Mandatory 5-Area AI-Audit (for `D7_OOP` and `D7_DSA`):**
   Select at least one AI-generated design suggestion, Core class, DSA structure, or Python translation and verify against:
   1. **Broken Invariants (OOP):** reflexive setters, invalid states allowed by constructors, partial state on exception.
   2. **Hidden Ownership (OOP):** raw owning `new`/`delete` in `src/domain/`, unnecessary `shared_ptr`, dangling observer refs.
   3. **Dispatch Errors (OOP):** missing `virtual`/`override`, missing `virtual` base destructor, object slicing, `switch`/`dynamic_cast`.
   4. **Translation Semantic Drift (Python):** `==` vs `is`, missing `__hash__`, mutable vs frozen value objects, GC vs RAII `with`.
   5. **Algorithmic / Edge-Case Assumptions (DSA):** bad load factor/rehash, integer overflow, Rule of Five self-assignment bug, empty/duplicate edge cases, hidden $O(N^2)$ degradation.
3. **Record Audit Outcome:** Document (a) what was inspected, (b) bugs/hidden assumptions found (or why confirmed clean), and (c) exact changes made after verification.
4. **Verify D7 Personal Readiness:** Confirm each member can trace and modify their own code without AI or notes before defense.
