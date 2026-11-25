---
name: dsa-benchmark-runner
description: >-
  Use this skill when generating 10,000 and 100,000+ synthetic records, running
  Release-mode performance benchmarks comparing custom DSA engines against naive
  linear scans, or producing D5/viz benchmark outputs.
---

# DSA Performance Benchmark Runner (10k vs 100k+ Scale)

## Rules

- **NEVER benchmark with Sanitizers or `-O0`!** Always use `dsa-benchmark` (Ubuntu `-O2 -DNDEBUG`) or `win-benchmark` (`Release`).
- Measure at **at least 2 scales >= 10x apart** (minimum **10,000** and **100,000** records; optionally add 25k/50k/200k for smooth curves).
- Run repeated trials, discard warmup, report median/mean latency, and compare directly against a **naive linear-scan baseline**.

## Steps

1. **Build Release Binary:**
   ```bash
   cmake --preset dsa-benchmark && cmake --build --preset dsa-benchmark
   ```
2. **Execute & Redirect Raw Output:**
   Run `./build/dsa-benchmark/ecommerce_bench` (or `.\build\win-benchmark\ecommerce_bench.exe`) and write structured JSON/CSV metrics to `artifacts/benchmarks/results.json` (redirect verbose stdout to `artifacts/logs/` to keep context clean).
3. **Validate Complexity Growth:** Check that observed scaling ratio (10k -> 100k) aligns with Big-O predictions (e.g., ~1x for $O(1)$, ~1.2x for $O(\log N)$, ~10x for $O(N)$ linear scan). Explain any cache/rehash effects observed.
4. **Update Visualization:** Point `viz/index.html` at `artifacts/benchmarks/results.json` and document findings in `docs/dsa/D5_dsa_evidence.md`.
