# DSA 16-Chapter Syllabus Index (DASA230179)

> Bảng tra cứu gọn thay cho việc đọc trực tiếp `GiaoTrinhDSA.pdf` (174 MB).
> Nguồn: Danh mục chính thức trên `challenge.kmin.edu.vn`. Để trích đoạn từ sách, chạy:
> `python scripts/search_pdf.py --pdf GiaoTrinhDSA.pdf --query "<từ khóa>" --max-pages 3`

| Chương | Chủ đề chính | Khái niệm trọng tâm phục vụ Đồ án |
| :---: | :--- | :--- |
| **01** | What Is an Algorithm? | Algorithm properties, Loop invariant, Correctness reasoning |
| **02** | How Fast Is Fast? | RAM model, Step counting, Space vs Auxiliary space, Best/Worst/Average, Space–Time tradeoff |
| **03** | Big-O and the Language of Growth | Asymptotic classes, Dominance chain, Logarithmic loops, Doubling test (10k vs 100k!) |
| **04** | Abstract Data Types | Interface vs Implementation, Preconditions, Interface contract, Strategy swapping |
| **05** | Arrays, Dynamic Arrays & Array Patterns | Two-pointer, Sliding window, **Prefix Sum** ($O(1)$ range sum), Dynamic resizing & Amortized analysis |
| **06** | Linked Lists | Singly/Doubly linked list, Fast-and-slow pointers, $O(1)$ node unlinking |
| **07** | Stacks and Queues | Stack LIFO, **Dual Stack (Undo/Redo)**, **Circular Buffer** (FIFO modulo $K$), Deque, Monotonic Stack |
| **08** | Hash Tables | Hash Set/Map $O(1)$ lookup, Frequency counting, **Open Addressing Linear Probing + Tombstone** |
| **09** | Searching and Elementary Sorting | Linear search, Selection/Insertion sort, Stability, Inversion count, Workload break-even |
| **10** | Thinking Recursively | Base/recursive case, Nested recursion, Call stack depth, Tail recursion |
| **11** | Analyzing Recursive Algorithms | Recurrence relations, Divide vs Decrease trees, Master Theorem, Memoization |
| **12** | Divide-and-Conquer in Action | **Merge Sort** (stable $O(N \log N)$), **Binary Search** (first/last occurrence, range), Quicksort |
| **13** | Trees, Binary Search Trees, and Balance | Tree traversals, BST property & validation, Delete (3 cases), Balanced vs Degenerate BST |
| **14** | Heaps and Priority Queues | **Binary Heap** (`sift-up`/`sift-down`), Priority Queue ADT, Heapsort, Top-K bounded heap, Dual heap |
| **15** | Specialized Structures | **Trie** (`insert`, `search`, `startsWith`, DFS top-K, `pass_count`, safe delete), Union-Find |
| **16** | Choosing the Right Data Structure | **7-Criteria Matrix + Decision Framework Q1–Q4**, Combined structures (chống chép nguyên LRU) |

> **Nhắc lại Phạm vi (DSA Mục 6.4):** Chỉ dùng kiến thức Chương 1–16. **Cấm** Graph, BFS/DFS đồ thị, Shortest Path, MST, Greedy, Dynamic Programming, Backtracking, P/NP.
