---
name: dsa-design-q1-q4
description: >-
  Use this skill when analyzing data access patterns, choosing or defending
  from-scratch data structures in src/dsa/, solving conflicting requirements,
  or writing D3_DSA under the Chapter 16 Q1-Q4 decision framework.
---

# DSA Design Workflow (Chapter 16: 7 Criteria & Q1–Q4)

Apply this workflow to every DSA requirement (`MC1`, `MC2`, `SR1`–`SR5`, and the conflict pair) BEFORE naming or coding any data structure.

## Steps

1. **Scope Check (DSA Section 6.4):** Verify the requirement does NOT involve Graph traversal (`BFS`/`DFS`), Shortest Path, MST, Greedy, Dynamic Programming, Backtracking, or P/NP. Reject or re-scope immediately if it does.
2. **Build the 7-Criteria Comparison Matrix:** Compare candidate structures across:
   1. `find-by-key`
   2. `find-by-position`
   3. `insert/delete` cost
   4. `ordered traversal`
   5. `range/neighbour query`
   6. `extremes` (min/max priority)
   7. `worst-case vs. average-case`
3. **Walk Through Q1–Q4:**
   - **Q1:** Is ordering required (sorted, range, or extreme)?
   - **Q2:** What are the key types and read/write/delete workload ratios?
   - **Q3:** Can the domain tolerate worst-case degradation (e.g., hash collisions, linear probe clustering)?
   - **Q4:** What non-asymptotic factors matter (cache locality, memory overhead, pointer chasing)?
4. **Resolve Conflicts Without Copying LRU Cache:** Clearly state whether the conflict pair uses **synchronized composition** (e.g., `IndexedHeap` = `HashTable` + `BinaryHeap`) or an **intentional trade-off**, plus rejected alternatives (with specific Big-O/workload reasons) and **conditions that invalidate the choice**.
5. **Enforce Memory & Complexity Headers:** Document `Access Pattern`, `Avg/Worst Time`, and `Space` at the top of each header in `src/dsa/`, and enforce **Rule of Five + dedicated lifecycle tests** if using manual `new`/`delete`.
