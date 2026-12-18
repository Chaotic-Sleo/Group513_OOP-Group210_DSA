# DSA 16-Chapter Syllabus Index (DASA230179)

> **Biên soạn & duy trì:** Đạt · **Mục đích:** Bảng tra cứu nhanh 16 chương thực hành thay cho việc đọc trực tiếp `GiaoTrinhDSA.pdf` (174 MB) làm tràn ngữ cảnh.
> **Lệnh trích xuất đoạn sách an toàn:**
> ```bash
> python scripts/search_pdf.py --pdf GiaoTrinhDSA.pdf --toc
> python scripts/search_pdf.py --pdf GiaoTrinhDSA.pdf --query "<từ khóa>" --max-pages 3
> python scripts/search_pdf.py --pdf GiaoTrinhDSA.pdf --pages 12-14
> ```
> *(Lưu ý: `GiaoTrinhDSA.pdf` bị loại khỏi Git qua `.gitignore`; đặt file PDF ở thư mục gốc cục bộ trước khi chạy script).*

---

## 1. Danh mục 16 Chương & Ánh xạ Trực tiếp vào Đồ án

| Chương | Chủ đề chính | Khái niệm trọng tâm | Ánh xạ vào Module Đồ án (5 Thành viên) |
| :---: | :--- | :--- | :--- |
| **01** | What Is an Algorithm? | Tính đúng đắn, tiền/hậu điều kiện, bất biến vòng lặp (*loop invariant*) | Toàn bộ `src/dsa/` (`keepsPromise()`, kiểm chứng checksum benchmark) |
| **02** | How Fast Is Fast? | Mô hình RAM, đếm bước, không gian phụ (*auxiliary space*), Best/Avg/Worst, đánh đổi Space–Time | Phân tích chi phí thực nghiệm trong `D3_DSA` & `D5_DSA` |
| **03** | Big-O and the Language of Growth | Các lớp tiệm cận, chuỗi trội, **Doubling/10x scaling test** | Benchmark 10k → 50k → 100k (`benchmarks/DataGenerator.*`, `bench_*.cpp`) |
| **04** | Abstract Data Types | Tách Interface khỏi Implementation, hợp đồng ADT, hoán đổi chiến lược | Pure Abstract Ports tại `src/domain/ports/` (`IPersistence`, `IProductIndex`...) |
| **05** | Arrays, Dynamic Arrays & Patterns | Mảng động, Two-pointer, Sliding Window, **Prefix Sum** $O(1)$, phân tích khấu hao | `PrefixSum.hpp` (**Hân — SR3**) & mảng nền cho `CircularBuffer` (**Đạt — SR5**) |
| **06** | Linked Lists | Singly/Doubly linked list, xóa node $O(1)$, chi phí con trỏ & cache miss | Phương án đối chứng bị loại trong phân tích Q4 cho `CircularBuffer` (**Đạt**) |
| **07** | Stacks and Queues | Stack LIFO, **Dual Stack (Undo/Redo)**, **Circular Buffer** (hàng đợi vòng modulo $K$), Deque | `DualStack.hpp` (**Hào — SR1**), **`CircularBuffer.hpp` (Đạt — SR5)** |
| **08** | Hash Tables | Bảng băm $O(1)$ trung bình, đếm tần suất, **Open Addressing Linear Probing + Tombstone**, Rehash | **`HashTable.hpp` (Được — MC1 & SR2)** & bảng vị trí trong `IndexedHeap` (**Hào**) |
| **09** | Searching & Elementary Sorting | Linear scan (baseline), Insertion/Selection sort, tính ổn định, điểm hòa vốn | Baseline Linear Scan trong mọi benchmark (`bench_lookup`, `bench_trie`, `bench_circular_buffer`) |
| **10** | Thinking Recursively | Trường hợp cơ sở/đệ quy, độ sâu ngăn xếp lời gọi | Duyệt cây con `Trie::collectTopK` / `destroySubtree` (**Long — SR4**) & `MergeSort` (**Hân**) |
| **11** | Analyzing Recursive Algorithms | Hệ thức truy hồi, Định lý Thợ (*Master Theorem*) | Chứng minh $O(N \log N)$ cho `MergeSort` (**Hân — MC2b**) |
| **12** | Divide-and-Conquer in Action | **Merge Sort** (ổn định $O(N \log N)$), **Binary Search** (cận đầu/cuối, lọc khoảng), Quicksort | **`MergeSort.hpp` + `BinarySearchRange.hpp` (Hân — MC2b & Bulk Load)** |
| **13** | Trees, BST & Balance | Duyệt cây, tính chất BST, BST cân bằng vs suy biến $O(N)$ | Phương án đối chứng trong bảng 7 tiêu chí `D3_DSA` (MC1, MC2b, SR4) |
| **14** | Heaps and Priority Queues | **Binary Heap** (`sift-up`/`sift-down`), Priority Queue ADT, Top-K | **`IndexedHeap.hpp` (Hào — MC2a & giải xung đột DSA 5.4)** |
| **15** | Specialized Structures | **Trie** (`insert`, `search`, `startsWith`, `passCount`, xóa an toàn, DFS top-K), Union-Find | **`Trie.hpp/.cpp` (Long — SR4)** |
| **16** | Choosing the Right Data Structure | **Bảng 7 tiêu chí + Khung quyết định Q1–Q4**, kết hợp cấu trúc (*Composition*) chống lặp LRU | Toàn bộ `docs/dsa/D3_dsa_design_dossier.md` & `D3_draft_*.md` |

---

## 2. Ranh giới Phạm vi Tuyệt đối (DSA Mục 6.4 & Mục 18)

- **Được phép dùng:** Toàn bộ kiến thức Chương 01–16 trong bảng trên.
- **Cấm tuyệt đối trong Đồ án:** Đồ thị (`Graph`, `BFS`/`DFS` trên đồ thị), Đường đi ngắn nhất (`Dijkstra`, `Bellman-Ford`), Cây khung nhỏ nhất (`Prim`, `Kruskal`), `Greedy`, `Dynamic Programming`, `Backtracking`, `P/NP`.
- **Cấm sao chép ví dụ mẫu:** Tuyệt đối **không** dùng lại ví dụ *LRU Cache* ở Chương 16 cho bài toán xung đột hoặc cho `SR5` (`CircularBuffer<T>` của Đạt chỉ là cửa sổ FIFO cố định theo thứ tự thời gian thuần túy, không có thao tác truy cập ngẫu nhiên để đẩy lên đầu).
