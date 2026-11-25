# DSA Engine Rules (`src/dsa/`) — DASA230179

- **Complexity Contract:** Every from-scratch data structure header MUST document its **Access Pattern**, **Time Complexity (Avg / Worst)**, and **Auxiliary Space** at the top of the file.
- **Templates & Rule of Five (Approved Exception):** `template<typename K, typename V>` / `template<typename T>` and manual `new`/`delete` are permitted here ONLY when paired with a complete **Rule of Five** (`~T()`, copy ctor, copy assign, move ctor, move assign with self-assignment guard) AND dedicated lifecycle unit tests verified under `-fsanitize=address,undefined`.
- **No Silent STL Shortcuts:** Do NOT substitute `std::unordered_map`, `std::map`, `std::set`, `std::priority_queue`, or `std::sort` for any core structure/algorithm assigned to the team (`HashTable`, `IndexedHeap`, `Trie`, `CircularBuffer`, `DualStack`, `MergeSort`, `BinarySearchRange`).
- **Strict Scope Boundary (DSA Ch.1–16):** NEVER implement Graphs, BFS/DFS on graphs, Shortest Path, MST, Greedy, Dynamic Programming, or Backtracking.
- **Persistence Boundary:** Never delegate filtering, sorting, or lookup queries to SQLite or file-scan logic.
