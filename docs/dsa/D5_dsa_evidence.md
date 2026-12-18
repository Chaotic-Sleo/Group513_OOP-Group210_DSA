# D5_dsa_evidence — Bằng chứng Kiểm thử Rule of Five, Benchmark 10k vs 100k & Nhật ký Debug DSA

> **Điều phối tổng hợp Nhật ký Debug & Visualization:** Đạt · **Quy mô thực nghiệm chuẩn:** `10,000` / `50,000` / `100,000` bản ghi (`seed = 42`, Release `-O2 -DNDEBUG`, tắt Sanitizer).  
> **Trực quan hóa tương tác:** Mở [viz/index.html](../../viz/index.html) (hoạt động 100% offline từ `artifacts/benchmarks/results.json`).

---

## 1. Bảng Tổng hợp Unit Test Rule of Five & Edge Cases (`src/dsa/`)

| CTDL tự cài & Chủ sở hữu | Target Test | Số Assertions & Kết quả | Kiểm tra Rule of Five & ASan/UBSan |
| :--- | :--- | :--- | :--- |
| **`dsa::Trie` (Long — SR4)** | `test_trie_ro5` | **1,594/1,594 PASS** ([D5_draft_long_sr4.md](D5_draft_long_sr4.md)) | Đủ 5 hàm + `passCount` + Ubuntu ASan/UBSan 0 leak |
| **`dsa::CircularBuffer<T>` (Đạt — SR5)** | `test_circular_buffer_ro5` | **10,204/10,204 PASS** (`-Wall -Wextra -Wpedantic -Wshadow -Werror`) | Đủ 5 hàm + bộ đếm `StockMovement::liveInstances == 0` + đã nối CI Ubuntu `oop-sanitize` |
| **`dsa::HashTable<K, V>` (Được — MC1/SR2)** | `test_hashtable_ro5`, `test_batch_dedup` | **PASSED** (`100% PASS` trên bản tích hợp `feat/hao-sr1`) | Đủ 5 hàm Rule of Five + batch dedup 10k |
| **`dsa::IndexedHeap` & `DualStack` (Hào — MC2a/SR1)** | `test_indexed_heap_ro5`, `test_dual_stack_ro5` | **PASSED** (Rule of Five + Self-copy/Self-move + **5,000 phép đối chiếu STL Oracle**) | Đủ 5 hàm + `verifyIntegrity()` + smart tombstone rehash ([D5_draft_hao.md](D5_draft_hao.md)) |
| **`dsa::MergeSort`, `BinarySearchRange`, `PrefixSum` (Hân — MC2b/SR3)** | `test_sort_range` | *(Chờ PR của Hân)* | *(Cập nhật sau PR)* |

### Chi tiết ca kiểm thử `test_circular_buffer_ro5.cpp` (10,204 assertions của Đạt)
1. `testConstructionAndEmptyEdgeCases()`: Chặn `capacity == 0` (`std::invalid_argument`), kiểm tra `capacity == 1`, chặn `oldest()`/`latest()`/`popOldest()` khi rỗng (`std::underflow_error`), chặn `at(0)` (`std::out_of_range`).
2. `testFifoWrapAroundAndOverwrite()`: Xác nhận quay vòng nhiều lần, ghi đè đúng phần tử cũ nhất, truy cập logic `at(0..count-1)`, `snapshotOldestToNewest()`, `snapshotNewestToOldest()`, `popOldest()`, `clear()`.
3. `testRuleOfFiveLifecycle()`: Dùng struct có bộ đếm đối tượng sống `StockMovement::liveInstances` để chứng minh Copy Constructor độc lập vùng nhớ, Copy-and-Swap Assignment, tự gán `assigned = assigned`, Move Constructor, trạng thái moved-from hợp lệ, Move Assignment + tự move `target = std::move(target)`, phục hồi đối tượng sau move, và kết thúc khối đạt `liveInstances == 0`.
4. `testStress10000Events()`: Đẩy liên tục 10.000 sự kiện vào cửa sổ `K = 100`, kiểm chứng `overwrittenCount() == 9900`, `oldest() == 9900`, `latest() == 9999` và khớp từng phần tử trong snapshot.

---

## 2. Bằng chứng Hiệu năng Benchmark Thực nghiệm (`-O2 -DNDEBUG`, 10k → 50k → 100k)

### 2.1 Benchmark `SR5` (Đạt): `dsa::CircularBuffer<T>` vs Naive `std::vector::erase(begin())`
- **Nguồn chạy thật:** `benchmarks/bench_circular_buffer.cpp` + `benchmarks/DataGenerator.cpp` (`seed = 42`, cửa sổ cố định `K = 500`, lấy trung vị 5 lượt đo/mốc, biên dịch `g++ 15.2.0 -std=c++17 -O2 -DNDEBUG`).
- **Tệp dữ liệu JSON:** [sr5_circular_buffer_results.json](../../artifacts/benchmarks/sr5_circular_buffer_results.json)

| Quy mô luồng ($N$ sự kiện) | Cửa sổ $K$ | `dsa::CircularBuffer<T>` (ms) | Naive `vector::erase(begin)` (ms) | Tốc độ nhanh hơn (`Speedup`) | Checksum đối chiếu |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **10,000** | 500 | **0.1535** | 35.0922 | **228.61x** | `4189937446504962649` (MATCH) |
| **50,000** | 500 | **1.1465** | 186.3419 | **162.53x** | `4963161889437435283` (MATCH) |
| **100,000** | 500 | **2.2374** | 375.1263 | **167.66x** | `3014825998261340434` (MATCH) |

- **Phân tích khớp Big-O:**
  - `dsa::CircularBuffer<T>` chạy $O(1)$ cho mỗi sự kiện $\Rightarrow$ tổng $O(N)$ cho $N$ sự kiện (tăng đều tuyến tính theo $N$: ~0.15 ms $\rightarrow$ 2.24 ms ở 100k sự kiện, tức ~22 ns/sự kiện).
  - Naive `std::vector::erase(begin())` phải dịch $K - 1$ phần tử sau mỗi lần đầy $\Rightarrow$ tổng $O(N \cdot K)$ (ở $N = 100{,}000, K = 500$ tốn tới **375.13 ms**, chậm hơn **167.66 lần** và sẽ còn tồi tệ hơn tuyến tính khi $K$ tăng lên $1{,}000$ hoặc $5{,}000$).
  - Checksum của toàn bộ 500 bản ghi cuối cùng giữa 2 cách cài đặt trùng khớp 100% ở cả 3 mốc quy mô.

### 2.2 Benchmark `SR4` (Long): `dsa::Trie` vs Linear Prefix Scan
- **Nguồn chạy thật:** [sr4_trie_results.json](../../artifacts/benchmarks/sr4_trie_results.json) (chi tiết tại [D5_draft_long_sr4.md](D5_draft_long_sr4.md)).
  - `N = 10,000`: `Trie = 0.7712 ms` vs `Linear = 27.7744 ms` (**36.01x**)
  - `N = 50,000`: `Trie = 1.4335 ms` vs `Linear = 122.5722 ms` (**85.51x**)
  - `N = 100,000`: `Trie = 1.4431 ms` vs `Linear = 249.3508 ms` (**172.79x**)

### 2.3 Benchmark `MC1` (Được) & `MC2a` (Hào) đã tích hợp (`results.json`)
- **MC1 (`HashTable` vs Linear Scan — Được):** Đọc từ [mc1_results.json](../../artifacts/benchmarks/mc1_results.json): `10,000`: `0.4608 ms` vs `98.4721 ms` (**213.71x**); `50,000`: `0.9679 ms` vs `756.1239 ms` (**781.19x**); `100,000`: `0.6686 ms` vs `2825.4224 ms` (**4,226.00x**).
- **MC2a (`IndexedHeap` vs Naive Vector — Hào):** Đọc từ [mc2a_indexed_heap_results.json](../../artifacts/benchmarks/mc2a_indexed_heap_results.json) (`1000 updatePriority + 500 remove + 500 popTop`, `seed=42`):
  - `N = 10,000`: `0.4725 ms` vs `26.6066 ms` (**56.31x**, checksum MATCH)
  - `N = 50,000`: `0.9604 ms` vs `133.1292 ms` (**138.62x**, checksum MATCH)
  - `N = 100,000`: `1.4265 ms` vs `284.1035 ms` (**199.16x**, checksum MATCH)
- **MC2b (`MergeSort` + `BinarySearchRange` vs Linear Scan — Hân):** *(Sẽ tích hợp sau PR của Hân)*.

---

## 3. Khung Tổng hợp Nhật ký Debug DSA Toàn Nhóm (Đạt chủ trì)

| ID | Thành viên | CTDL | Triệu chứng / Bẫy thực tế | Nguyên nhân gốc rễ (Root Cause) | Cách khắc phục & Kiểm chứng |
| :---: | :---: | :---: | :--- | :--- | :--- |
| **DBG-DSA-01** | **Đạt** | `CircularBuffer<T>` | Lỗi biên dịch `-Werror=unused-function` trên `operator==` cục bộ trong `test_circular_buffer_ro5.cpp` và nguy cơ rò rỉ bộ nhớ nếu phép gán `T` ném lỗi giữa vòng lặp Copy Constructor. | Định nghĩa toán tử so sánh nhưng quên gọi trực tiếp trong assertion; và cấp phát thô `new T[capacity_]` trước vòng lặp copy nếu thiếu `try/catch` sẽ rò rỉ mảng khi phần tử `T` ném ngoại lệ. | Gọi trực tiếp `ASSERT_EQ(assigned.oldest(), original.oldest())` để kiểm chứng so sánh từng trường, đồng thời bọc vòng lặp copy bằng `try { ... } catch (...) { delete[] data_; throw; }` để đạt Strong Exception Safety. |
| **DBG-DSA-02** | **Đạt** | `CircularBuffer<T>` | Nguy cơ nhầm lẫn trạng thái rỗng/đầy và hành vi không xác định nếu người dùng gọi `pushOverwrite()` trên đối tượng vừa bị `std::move`. | Dùng `(head, tail)` dễ nhập nhằng khi `head == tail`; đối tượng sau move có `data_ == nullptr, capacity_ == 0` sẽ chia cho 0 (`% capacity_`) nếu không chặn. | Chuyển sang bộ ba bất biến `(head_, count_, capacity_)` và thêm hàm bảo vệ `ensureAllocated()` ném `std::logic_error` khi `capacity_ == 0` (kiểm chứng trong `testRuleOfFiveLifecycle()`). |
| **DBG-DSA-03** | **Long** | `Trie` | `passCount` tăng kép khi chèn trùng, nguy cơ rò rỉ node mồ côi khi `remove()`, và bẫy Debug $O(N^2)$ nếu `keepsPromise()` duyệt toàn cây. | Quên check trùng trước khi tăng `passCount`; không tách kiểm tra bất biến $O(1)$ khỏi `verifyIntegrity()`. | Chặn trùng ở đầu `insert()`, cắt nhánh khi `passCount == 0`, tách `keepsPromise()` $O(1)$ ([D5_draft_long_sr4.md](D5_draft_long_sr4.md)). |
| **DBG-DSA-04** | **Được** | `HashTable<K, V>` | *(Sẽ cập nhật từ nhật ký debug Tombstone / Rehash sau khi merge `feat/duoc-core-sr2`)* | *(Chờ merge)* | *(Chờ merge)* |
| **DBG-DSA-05** | **Hào** | `IndexedHeap` | Lỗi desync mất khóa khi gọi `popTopEntry()` (bảng băm báo thiếu khóa `""`) và `-Werror=self-move` trên GCC 15. | `std::move(heap_[0])` chạy trước `findOccupiedSlot(heap_[0].key)` làm chuỗi khóa bị rỗng; self-move trực tiếp vi phạm cảnh báo tĩnh GCC 15. | Tra cứu `topSlot` **trước** khi `std::move(heap_[0])`, thêm `verifyIntegrity()` và dùng helper alias template trong `test_indexed_heap_ro5` / `test_dual_stack_ro5`. |
| **DBG-DSA-06** | **Hân** | `MergeSort` / `Range` | *(Sẽ cập nhật nhật ký debug biên khoảng đóng/mở sau PR của Hân)* | *(Chờ PR)* | *(Chờ PR)* |
