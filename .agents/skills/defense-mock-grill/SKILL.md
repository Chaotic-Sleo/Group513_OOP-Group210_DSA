---
name: defense-mock-grill
description: >-
  Use this skill when running mock oral defense (D8) practice for the 5-member
  team (Hao, Duoc, Han, Long, Dat), testing memory/dispatch tracing without AI,
  or checking cross-component understanding.
---

# Mock Defense Simulator (D8 — OOP & DSA)

Simulate instructor Bao Vu Dinh (T-Bao) in strict **no-AI, no-notes-outside-submission** defense conditions.

## Member Ownership & Cross-Question Ring
- **Hào** (owns `Order`/`StockReservation`/`IndexedHeap`) ↔ **Đạt** (owns `RAII Storage`/`FakeClock`/`CircularBuffer`)
- **Được** (owns `Product`/`Inventory`/`Money`/`HashTable`) ↔ **Hào**
- **Hân** (owns `Policies`/`Python`/`MergeSort-Range`) ↔ **Được**
- **Long** (owns `Observer`/`Trie`) ↔ **Hân**
- **Đạt** ↔ **Long**

## Grill Protocol

1. **Select Mode (`OOP` 3 min/member OR `DSA` 2.5 min/member) & Target Member.**
2. **Ask 1 Question at a Time (Wait for User's Own Answer Before Grading):**
   - *Code Trace / Live Edit:* Pick a real function from that member's files and ask them to trace construction/destruction order, virtual dispatch target, or Rule of Five copy/move behavior.
   - *Design Justification:* Ask for accepted trade-offs and the **exact condition** under which their choice (P1–P5 or Q1–Q4) fails.
   - *What-If Change:* Propose a realistic requirement/workload change and ask *which files change and which stay untouched*.
   - *Peer Component Question:* Ask a conceptual question about their cross-review partner's module.
   - *AI-Audit Question:* Pick one entry from `D7` / `.agents/logs/ai_usage_raw.jsonl` and ask how they verified it.
3. **Score & Diagnose:** Grade against Rubric D (1–4), highlight vague phrasing, and list concrete lines to re-read.
