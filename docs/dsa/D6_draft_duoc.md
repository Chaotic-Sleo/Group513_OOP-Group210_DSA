# D6_draft_duoc — Đánh giá Chéo DSA cho Hân & Refactor Kiểm chứng (Được)

> **Phân công Review Chéo (`TEAM_PLAN.md`):** Được thực hiện Peer Technical Review ($\le 0.5$ trang) mã nguồn DSA của **Hân** (`MergeSort`, `BinarySearchRange`, `PrefixSum`, `SortedRangeAdapters` trên `main`) và trình bày 1 ca Refactor kiểm chứng trên `dsa::HashTable<K, V, Hasher>`.

---

## Phần 1 — Critique / Peer Technical Review DSA cho Hân ($\le 0.5$ trang)

- **Tệp rà soát trực tiếp trên `main`:** `src/dsa/MergeSort.hpp`, `src/dsa/BinarySearchRange.hpp`, `src/dsa/PrefixSum.hpp`, `src/dsa/adapters/SortedRangeAdapters.hpp`, `tests/dsa/test_sort_range.cpp`, `artifacts/benchmarks/mc2b_sr3_results.json`.
- **Điểm mạnh đã xác minh:**
  1. **`MergeSort.hpp` ổn định chặt & cấp phát 1 lần:** Bọc mảng phụ trong `detail::ScratchBuffer<T>` (RAII, xóa copy/move) cấp phát **duy nhất 1 lần** cho cả lượt sắp xếp ($O(N)$ bộ nhớ phụ, không rò rỉ kể cả khi `comp` ném lỗi). Điều kiện `if (comp(data[j], data[i]))` bảo đảm *strict stability* cho khóa trùng; tính trung điểm `left + (right - left) / 2` chống tràn.
  2. **`BinarySearchRange.hpp` & `PrefixSum.hpp` chuẩn Rule of Five:** `lowerBound`/`upperBound` giữ bất biến nửa khoảng `[0, count]` nhất quán và xử lý sạch khoảng rỗng hoặc `maxKey < minKey`. `PrefixSum` quản lý 3 mảng thô `keys_`, `values_`, `prefix_` với `try/catch` dọn sạch khi `new[]` lỗi, `buildFromUnsorted()` dựng đối tượng tạm `next` rồi `swap(next)` (Strong Exception Safety), có `checkedAdd` chống tràn cả hai chiều và `verifyIntegrity()`. Thực đo `MC2b` đạt **1,212.98×**, `SR3` đạt **13,283.72×** (checksum MATCH 100%).
- **Đề xuất cải tiến cụ thể (phát hiện từ mã nguồn):**
  1. **Nhánh thoát sớm khi đã sắp sẵn trong `mergeSortRange` (`MergeSort.hpp:88-90`):** Hiện `mergeRanges()` luôn chép toàn bộ đoạn sang `buffer` rồi chép ngược lại kể cả khi hai nửa đã đúng thứ tự. Thêm 1 dòng kiểm tra `if (!comp(data[mid], data[mid - 1])) return;` sẽ giúp dữ liệu đã/gần như đã sắp đạt tiệm cận $O(N)$ mà vẫn giữ nguyên *strict stability*. Ngoài ra nên ghi chú rõ `new T[count]` đòi hỏi `T` có default constructor (phù hợp DTO `PriceRangeItem` nhưng không sắp trực tiếp trên `domain::Product`).
  2. **Strong Exception Safety trong `SortedProductPriceIndex::bulkLoad()` & `SortedOrderTimeIndex::bulkLoad()` (`SortedRangeAdapters.hpp:33-39, 59-65`):** Hai hàm hiện gán thẳng `sorted_ = items;` trước khi gọi `mergeSort(sorted_, ...)`; nếu `ScratchBuffer` cấp phát lỗi (`std::bad_alloc`), `sorted_` cũ sẽ bị thay bằng mảng chưa sắp. Nên sắp trên bản tạm cục bộ `tmp` rồi `sorted_.swap(tmp)` tương tự `PrefixSum::buildFromUnsorted()`.

---

## Phần 2 — Refactor Kiểm chứng trên `HashTable<K, V, Hasher>` (`MC1` & `SR2`)

- **Vấn đề ban đầu (2 bẫy thiết kế & bộ nhớ):**
  1. Phiên bản ban đầu dùng `std::optional<K/V>` cùng SFINAE `std::enable_if` (nằm ngoài phạm vi giáo trình MINCLASS Ch.01–14) để giải quyết việc `Sku`/`Product` không có constructor mặc định.
  2. Khi thêm và xóa lặp đi lặp lại trong bảng băm Open Addressing (Linear Probing + Tombstone), nếu hễ `(size_ + tombstones_ + 1) * 2 >= capacity_` là luôn nhân đôi `capacity_`, bảng chỉ chứa 10 phần tử sống vẫn bị phình RAM do tích tụ rác `DELETED`.
- **Giải pháp Refactor (`30d09ca`):**
  1. Chuyển lưu trữ trong mỗi `Slot` sang `struct Entry { K key; V value; }` kết hợp `std::unique_ptr<Entry> entry` (đúng OOP Ch.10–11), giữ nguyên 100% bất biến constructor của `Sku`/`Product` mà không cần tạo constructor rỗng giả tạo; đơn giản hóa `DefaultHash` về chuyên biệt hóa template + băm đa thức cơ số `31`.
  2. Bổ sung `nextCapacityForRehash()`: chỉ nhân đôi `capacity_ * 2` khi số phần tử sống thực sự tăng (`(size_ + 1) * 4 >= capacity_`, tức $\ge 25\%$ sức chứa); ngược lại giữ nguyên `capacity_` và **rehash tại chỗ** (*in-place tombstone reclamation*) để quét sạch toàn bộ ô `DELETED` về `EMPTY`.
- **Bằng chứng kiểm chứng sau refactor:**
  - `test_hashtable_ro5`: **61,321/61,321 assertions PASS** (trong đó `testTombstoneCleanupRehashAndScale()` chạy 50 vòng thêm/xóa 10 phần tử giữ `capacity <= 64`, không phình bộ nhớ).
  - `test_batch_dedup`: **31/31 assertions PASS** (đối soát lô `SR2` 10,000+ dòng).
  - Ubuntu WSL ASan/UBSan (`-fsanitize=address,undefined -Werror`): **0 warning, 0 leak, 0 UB**.
  - Benchmark `bench_lookup` ([mc1_results.json](../../artifacts/benchmarks/mc1_results.json)): `0.6686 ms` vs `2,825.4224 ms` (**4,226.00×**) ở `100,000` SKU (`checksum_match: true`).
