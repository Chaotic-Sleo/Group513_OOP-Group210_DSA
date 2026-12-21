# D6 — Hồ sơ Đánh giá & Peer Technical Review (DSA — `DASA230179`)

> **Phạm vi:** Tổng hợp 5 lượt Peer Technical Review ($\le 0.5$ trang/người) đối với mã nguồn `src/dsa/` và các ca Refactor đã kiểm chứng giữ nguyên độ đúng & Big-O.  
> **Nguyên tắc liêm chính:** Chỉ tổng hợp các bản review đã nộp; phần chưa gửi của **Được** được ghi rõ trạng thái chờ.

---

## 1. Ma trận Peer Review & Refactor DSA (5 Thành viên)

| Thành viên | CTDL được Review | Nguồn chi tiết | Trạng thái Review | Refactor kiểm chứng |
| :---: | :---: | :--- | :---: | :--- |
| **Hào** | **Được** (`HashTable<K, V>`) | [D6_draft_hao.md](D6_draft_hao.md) | **Hoàn tất** | Smart rehash tại load `0.7` (dọn tombstone tại chỗ) + sửa thứ tự `popTopEntry()` (`5,000-op STL Oracle` PASS) |
| **Hân** | **Long** (`Trie`) | [D6_draft_han.md](D6_draft_han.md) | **Hoàn tất** | *(Benchmark `bench_range_query` sửa vòng lặp 200 lần + `volatile sink`, ghi trong `D7_Han.md`)* |
| **Long** | **Đạt** (`CircularBuffer<T>`) | [D6_draft_long.md](D6_draft_long.md) | **Hoàn tất** | Kiểm chứng lại `10,204/10,204` PASS & checksum khớp 100% ở `10k/50k/100k` |
| **Đạt** | **Hào** (`IndexedHeap`, `DualStack`) | [D6_draft_dat.md](D6_draft_dat.md) | **Hoàn tất** | `try/catch` trong Copy Ctor + Copy-and-Swap + `ensureAllocated()` (`10,204/10,204` PASS) |
| **Được** | **Hân** (`MergeSort`, `BinarySearchRange`, `PrefixSum`) | `D6_draft_duoc.md` | **Chờ Được nộp** | **Chờ Được nộp** *(đã có nhật ký tối ưu `nextCapacityForRehash()` trong `D5_draft_duoc_mc1.md`)* |

---

## 2. Tổng hợp Các Nhận xét Kỹ thuật Chính Đã Nộp

### 2.1 Hào → Được (`D6_draft_hao.md`)
- **Điểm mạnh:** Rule of Five đầy đủ cho mảng `Slot*`; Copy Assignment cấp phát bản mới trước khi `delete[]` mảng cũ; giữ tải trọng + tombstone `< 0.50` đạt **4,226.00×** ở 100k (`mc1_results.json`).
- **Góp ý tối ưu (không phá API):** (1) Mỗi `Slot` bọc thêm `std::unique_ptr<Entry>` phát sinh cấp phát heap rời rạc cho từng phần tử; (2) Hàm băm đa thức cơ số 31 trên chuỗi SKU tuần tự có thể cải thiện phân tán nếu bổ sung bước trộn bit cuối (*avalanche*).

### 2.2 Hân → Long (`D6_draft_han.md`)
- **Điểm mạnh:** Bảng chữ cái chuẩn hóa 38 ký tự; `passCount` cho phép `countWithPrefix` đạt $O(L)$ và cắt nhánh chết an toàn (`destroySubtree` đồng bộ `--totalNodes_`); `collectTopK` dừng sớm khi đủ $k$; `ensureRoot()` hỗ trợ tái sử dụng sau `std::move`.
- **Góp ý cải tiến:** (1) Bọc `try/catch` dọn `root_` trong Copy Constructor nếu `new TrieNode()` giữa chừng ném `std::bad_alloc`; (2) Ghi rõ giả định độ dài từ $L$ ngắn để kiểm soát độ sâu đệ quy & kích thước mảng `children[38]`.

### 2.3 Long → Đạt (`D6_draft_long.md`)
- **Điểm mạnh:** `(head_, count_, capacity_)` rõ ràng, thuần FIFO Ring Buffer (không phải LRU Cache); Rule of Five đầy đủ kèm `try/catch`, Copy-and-Swap và `ensureAllocated()`; **10,204/10,204** assertions PASS; đối chứng `bench_circular_buffer` khớp 100% checksum với JSON gốc của Đạt.
- **Góp ý cải tiến:** (1) `new T[capacity_]` và `T{}` đòi hỏi `T` default-constructible; (2) `keepsPromise()` nên kiểm tra thêm `overwrittenCount_ <= totalPushed_`.

### 2.4 Đạt → Hào (`D6_draft_dat.md`)
- **Điểm mạnh:** `IndexedHeap` đồng bộ hai chiều `table_ ↔ heap_` qua `swapNodes(i, j)`, tra `topSlot` trước `std::move(heap_[0])`, smart rehash tại load `0.7` và tách comparator sau `OrderDispatchHeapAdapter`; `DualStack<T>` hỗ trợ payload move-only (`unique_ptr`). Kiểm chứng độc lập đạt **6,514/6,514** (`test_indexed_heap_ro5`), **38/38** (`test_dual_stack_ro5`), và **58.66x / 157.86x / 198.49x** trên `bench_heap` với checksum khớp 100% `mc2a_indexed_heap_results.json`.
- **Góp ý cải tiến:** (1) Không gọi `new[]` trong hàm Move được đánh dấu `noexcept` của cả `IndexedHeap` và `DualStack` (tránh `std::terminate` khi `bad_alloc`); (2) Chuyển cấp phát cặp mảng động trong Copy Constructor từ initializer list vào thân `try/catch` để tránh rò rỉ mảng thứ nhất nếu mảng thứ hai lỗi; (3) Lưu `tableSlot` trong `Entry` để bỏ 2 lần `findOccupiedSlot()` lặp ở mỗi bước `swapNodes(i, j)`.

### 2.5 Được → Hân *(Chờ Được nộp)*
- *(Chờ Được nộp tệp `docs/dsa/D6_draft_duoc.md`).*

---

## 3. Tác động Change Request Tuần 11 (Phần Truy vấn DSA)

> **Trạng thái:** *(Chờ giảng viên công bố đề Change Request Tuần 11 — kiến trúc Adapter `Domain Ports ↔ src/dsa/` đã sẵn sàng thay comparator hoặc thêm index mới mà không sửa `src/domain/`).*
