# D5_dsa_evidence — Bằng chứng Kiểm thử Rule of Five, Benchmark 10k vs 100k & Nhật ký Debug DSA

> **Điều phối tổng hợp Nhật ký Debug & Visualization:** Long *(tiếp quản từ Đạt)* · **Quy mô thực nghiệm chuẩn:** `10,000` / `50,000` / `100,000` bản ghi (`seed = 42`, Release `-O2 -DNDEBUG`, tắt Sanitizer).  
> **Trực quan hóa tương tác:** Mở [viz/index.html](../../viz/index.html) (hoạt động 100% offline, nhúng đủ **6 bộ dữ liệu của cả 5/5 thành viên** từ `artifacts/benchmarks/results.json`).

---

## 1. Bảng Tổng hợp Unit Test Rule of Five & Edge Cases (`src/dsa/`)

| CTDL tự cài & Chủ sở hữu | Target Test | Số Assertions & Kết quả | Kiểm tra Rule of Five & An toàn |
| :--- | :--- | :--- | :--- |
| **`dsa::HashTable<K, V>` (Được — MC1/SR2)** | `test_hashtable_ro5`, `test_batch_dedup` | **61,321/61,321 PASS** + **31/31 PASS** ([D5_draft_duoc_mc1.md](D5_draft_duoc_mc1.md)) | Đủ 5 hàm Rule of Five + tombstone cleanup + Ubuntu WSL ASan 0 leak |
| **`dsa::IndexedHeap` (Hào — MC2a / Conflict 5.4)** | `test_indexed_heap_ro5` | **6,514/6,514 PASS** (gồm **5,000** phép đối chiếu STL Oracle, `CHECK()` chạy cả `-DNDEBUG`) | Đủ 5 hàm + self-copy/self-move helper + `verifyIntegrity()` + smart rehash |
| **`dsa::DualStack<T>` (Hào — SR1)** | `test_dual_stack_ro5` | **38/38 PASS** (`CHECK()` chạy cả `-DNDEBUG`) | Đủ 5 hàm + Copy-and-Swap + tái sử dụng sau `std::move` |
| **`dsa::MergeSort`, `BinarySearchRange`, `PrefixSum` (Hân — MC2b/SR3)** | `test_sort_range` | **80/80 PASS** ([D5_draft_han.md](D5_draft_han.md)) | Strict stability (5,000 bản ghi trùng khóa), biên đóng, `PrefixSum` Rule of Five |
| **`dsa::Trie` (Long — SR4)** | `test_trie_ro5` | **1,594/1,594 PASS** ([D5_draft_long_sr4.md](D5_draft_long_sr4.md)) | Đủ 5 hàm + `passCount` + Ubuntu ASan/UBSan 0 leak |
| **`dsa::CircularBuffer<T>` (Đạt — SR5)** | `test_circular_buffer_ro5` | **10,204/10,204 PASS** (`-Wshadow -Werror`) | Đủ 5 hàm + `StockMovement::liveInstances == 0` |

> Toàn bộ 14/14 CTest build sạch **0 errors, 0 warnings** với `-DENABLE_WERROR=ON` trên cả Debug (`win-dev`) và Release (`win-benchmark`), đồng thời vượt qua **14/14 (100%)** dưới `-fsanitize=address,undefined -Werror` + build sạch toàn bộ Release benchmark trên GitHub Actions `ubuntu-latest` (Run #18, `main` `8e023e2`, `Total Test time = 1.07 sec`, **0 leaks, 0 UB** — xem ảnh chụp [images/ubuntu_ci_14_of_14.png](images/ubuntu_ci_14_of_14.png) và ảnh lịch sử [images/ubuntu_asan_screenshot.png](images/ubuntu_asan_screenshot.png)).

![GitHub Actions Ubuntu ASan/UBSan 14/14 PASS](images/ubuntu_ci_14_of_14.png)

---

## 2. Bằng chứng Hiệu năng Benchmark Thực nghiệm (`-O2 -DNDEBUG`, 10k → 50k → 100k — Đủ 5/5 Thành viên)

### 2.1 Bảng Tổng hợp Toàn hệ thống ([artifacts/benchmarks/results.json](../../artifacts/benchmarks/results.json))

| Mã & CTDL (Chủ sở hữu) | Quy mô `N = 10k` (DSA vs Naive) | Quy mô `N = 50k` (DSA vs Naive) | Quy mô `N = 100k` (DSA vs Naive) | Speedup @ 100k | Checksum |
| :--- | :---: | :---: | :---: | :---: | :-: |
| **`MC1` — `HashTable<K,V>`** *(Được)* | `0.4608` vs `98.4721 ms` (**213.71×**) | `0.9679` vs `756.1239 ms` (**781.19×**) | `0.6686` vs `2,825.4224 ms` | **4,226.00×** | MATCH |
| **`MC2a` — `IndexedHeap<K,V>`** *(Hào)* | `0.4725` vs `26.6066 ms` (**56.31×**) | `0.9604` vs `133.1292 ms` (**138.62×**) | `1.4265` vs `284.1035 ms` | **199.16×** | MATCH |
| **`MC2b` — `MergeSort + BinarySearchRange`** *(Hân)* | `0.2404` vs `61.3190 ms` (**255.04×**) | `0.2816` vs `170.1270 ms` (**604.22×**) | `0.3595` vs `436.0770 ms` | **1,212.98×** | MATCH |
| **`SR3` — `PrefixSum` $O(1)$** *(Hân)* | `0.0099` vs `19.9600 ms` (**2,016.16×**) | `0.0150` vs `137.9800 ms` (**9,183.36×**) | `0.0150` vs `199.9200 ms` | **13,283.72×** | MATCH |
| **`SR4` — `Trie` Top-10** *(Long)* | `0.7712` vs `27.7744 ms` (**36.01×**) | `1.4335` vs `122.5722 ms` (**85.51×**) | `1.4431` vs `249.3508 ms` | **172.79×** | MATCH |
| **`SR5` — `CircularBuffer<T>` `K=500`** *(Đạt)* | `0.1535` vs `35.0922 ms` (**228.61×**) | `1.1465` vs `186.3419 ms` (**162.53×**) | `2.2374` vs `375.1263 ms` | **167.66×** | MATCH |

*(Nguồn chi tiết từng bài đo: [mc1_results.json](../../artifacts/benchmarks/mc1_results.json), [mc2a_indexed_heap_results.json](../../artifacts/benchmarks/mc2a_indexed_heap_results.json), [mc2b_sr3_results.json](../../artifacts/benchmarks/mc2b_sr3_results.json), [sr4_trie_results.json](../../artifacts/benchmarks/sr4_trie_results.json), [sr5_circular_buffer_results.json](../../artifacts/benchmarks/sr5_circular_buffer_results.json).)*

### 2.2 Nhận xét Tăng trưởng Khớp Lý thuyết Big-O
- **`HashTable` ($O(1)$ TB) & `PrefixSum` ($O(1)$):** Gần như đi ngang khi $N$ tăng gấp **10 lần** (`10k -> 100k`), trong khi Linear Scan tăng gấp ~10–29 lần.
- **`IndexedHeap` ($O(\log N)$) & `BinarySearchRange` ($O(\log N)$):** Tăng trưởng logarit rất nông (`0.47 -> 1.43 ms` và `0.24 -> 0.36 ms`); chi phí `bulkSort` của `MergeSort` ở 100k chỉ `16.72 ms`.
- **`Trie` ($O(L + K)$):** Phụ thuộc độ dài từ $L$ chứ không phụ thuộc $N$ (`1.43 ms` ở 50k vs `1.44 ms` ở 100k).
- **`CircularBuffer<T>` ($O(1)$/event $\Rightarrow O(N)$ tổng):** ~22 ns/sự kiện ở 100k sự kiện (`2.24 ms`), nhanh hơn **167.66×** so với `std::vector::erase(begin())` ($O(N \cdot K)$ = `375.13 ms`).

---

## 3. Tổng hợp Nhật ký Debug DSA Toàn Nhóm (Long điều phối · tiếp quản từ Đạt)

| ID | Thành viên | CTDL | Triệu chứng / Bẫy thực tế | Nguyên nhân gốc rễ (Root Cause) | Cách khắc phục & Kiểm chứng |
| :---: | :---: | :---: | :--- | :--- | :--- |
| **DBG-DSA-01** | **Đạt** | `CircularBuffer<T>` | Lỗi `-Werror=unused-function` và nguy cơ leak nếu phép gán `T` ném lỗi giữa Copy Constructor. | Định nghĩa `operator==` cục bộ không dùng; thiếu `try/catch` giải phóng `data_`. | Bỏ hàm thừa & bọc `try { ... } catch (...) { delete[] data_; throw; }`. |
| **DBG-DSA-02** | **Đạt** | `CircularBuffer<T>` | Nhầm lẫn trạng thái rỗng/đầy và UB `% 0` nếu gọi `pushOverwrite()` sau `std::move`. | Biểu diễn `(head, tail)` dễ nhập nhằng; đối tượng moved-from có `capacity_ == 0`. | Dùng `(head_, count_, capacity_)` + `ensureAllocated()` (`test_circular_buffer_ro5` **10,204/10,204**). |
| **DBG-DSA-03** | **Long** | `Trie` | `passCount` tăng kép khi chèn trùng, leak node mồ côi khi `remove()`, bẫy Debug $O(N^2)$ nếu `keepsPromise()` duyệt toàn cây. | Thiếu check trùng đầu `insert()`; chưa tách `keepsPromise()` $O(1)$ khỏi `verifyIntegrity()`. | Chặn trùng đầu `insert()`, cắt nhánh khi `passCount == 0`, tách `keepsPromise()` $O(1)$ (`test_trie_ro5` **1,594/1,594**). |
| **DBG-DSA-04** | **Được** | `HashTable<K, V>` | `Sku`/`Product` không có constructor rỗng; thêm/xóa lặp lại làm phình `capacity_` giả do `Tombstone`. *(Nguồn: [D5_draft_duoc_mc1.md](D5_draft_duoc_mc1.md)).* | Dùng `std::optional` ngoài phạm vi giáo trình; rehash luôn gấp đôi dù số sống ít. | Đổi sang `std::unique_ptr<Entry>` + `nextCapacityForRehash()` dọn rác tại chỗ khi số sống `< 25%` (`61,321` assertions PASS). |
| **DBG-DSA-05** | **Hào** | `IndexedHeap` | Desync khóa khi `popTopEntry()` và `-Werror=self-move` GCC 15; cảnh báo `-Wunused-but-set-variable` ở Release `-DNDEBUG`. | `std::move(heap_[0])` trước `findOccupiedSlot()`; `assert(threw)` tắt ở `-DNDEBUG`. | Tra cứu `topSlot` **trước** khi move; helper template self-copy/self-move; thay `<cassert>` bằng `CHECK()` (**6,514/6,514** PASS). |
| **DBG-DSA-06** | **Hân** | `bench_range_query` | Đồng hồ Windows `steady_clock` quá thô trả về **`0.0000 ms`** cho `PrefixSum` / `BinarySearchRange`. | Một lượt đo quá nhanh so với độ phân giải timer nên không tính được speedup thực. | Lặp `200` vòng lấy trung bình + `volatile sink` tránh compiler bỏ vòng lặp (`MC2b` **1,212.98×**, `SR3` **13,283.72×**, `test_sort_range` **80/80**). |
