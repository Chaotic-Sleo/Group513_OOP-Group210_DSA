---
name: cpp-build-sanitize-test
description: >-
  Use this skill when compiling the C++17 project, running CTest unit tests,
  checking Rule of Five lifecycle safety, or running AddressSanitizer and
  UndefinedBehaviorSanitizer on Ubuntu/CI.
---

# C++17 Build, Unit Test & Sanitizer Verification

Always verify with real runs—never report unexecuted test or sanitizer results.

## Steps

1. **Windows Quick Build & Smoke/Unit Tests (MSYS2 UCRT64):**
   ```powershell
   cmake --preset win-dev
   cmake --build --preset win-dev
   ctest --preset win-dev --output-on-failure
   ```
   Confirm **0 compiler warnings** (`-Wall -Wextra -Wpedantic`). Note: MSYS2 UCRT64 lacks `libasan`/`libubsan`.
2. **Ubuntu Mandatory Sanitizer Build & Run (OOP Section 5.3):**
   ```bash
   cmake --preset oop-sanitize
   cmake --build --preset oop-sanitize
   ctest --preset oop-sanitize --output-on-failure
   ```
   This enables `-std=c++17 -Wall -Wextra -Werror -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined` and `ASAN_OPTIONS=detect_leaks=1`.
3. **Check Coverage for Both Courses:**
   - **OOP:** Valid, boundary, and intentional violation cases; tests using hand-written fakes (`FakeClock`, `InMemoryStorage`, `SpyLogger`); MC2 lifetime log scenario.
   - **DSA:** Edge cases (empty, single, duplicate, missing delete, wrap-around, rehash) + dedicated **Rule of Five** copy/move/self-assign/destruction tests for every manual-memory structure.
4. **Save Evidence:** Store clean terminal output snapshots in `artifacts/logs/` and summarize pass counts concisely instead of dumping raw build logs into chat.
