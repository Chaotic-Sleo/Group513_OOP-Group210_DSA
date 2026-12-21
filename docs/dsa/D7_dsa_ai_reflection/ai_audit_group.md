# AI-Audit Nhóm — Học phần DSA (`DASA230179`)

> **Điều phối:** Hân · **Nguồn kiểm chứng:** [D7_Hao.md](D7_Hao.md), [D7_Han.md](D7_Han.md), [D7_Long.md](D7_Long.md), [D7_Dat.md](D7_Dat.md), [D5_draft_duoc_mc1.md](../D5_draft_duoc_mc1.md), `tests/dsa/*`, và `artifacts/benchmarks/*.json`.  
> **Lưu ý liêm chính:** Nhật ký cá nhân `D7_Duoc.md` hiện **chờ Được bổ sung**; mục về `HashTable` trích dẫn từ nhật ký debug công khai đã commit của Được (`D5_draft_duoc_mc1.md`).

---

## 1. Bảng Rà soát Lỗi & Giả định Ẩn Thuật toán / Bộ nhớ trong `src/dsa/`

| CTDL / Benchmark | Lỗi hoặc Giả định ẩn của bản nháp AI | Cách phát hiện | Thay đổi khắc phục & Kiểm chứng |
| :--- | :--- | :--- | :--- |
| **`IndexedHeap<K, V>`** (`Hào` — `MC2a` / 5.4) | • Trong `popTopEntry()`, gọi `std::move(heap_[0])` **trước** `findOccupiedSlot(heap_[0].key)` làm chuỗi khóa bị moved-from rỗng `""`, gây lệch song ánh `table_ <-> heap_`.<br>• Chỉ check `occupiedCount_` khi rehash bỏ sót `tombstoneCount_`; viết `s = std::move(s)` trực tiếp vướng `-Werror=self-move` trên GCC 15. | Đọc trace tay & chạy `test_indexed_heap_ro5` (5,000 phép đối chiếu STL Oracle) + biên dịch `-Werror`. | Tìm `topSlot` **trước** khi move; smart rehash tại load `0.7` (dọn tombstone tại chỗ khi `occupiedCount_ * 2 < tableCap_`); dùng helper template `assignSelfCopy`/`assignSelfMove`. |
| **`HashTable<K, V>`** (`Được` — `MC1`/`SR2`) | • Bản nháp dùng `std::optional<K/V>` không khớp phạm vi giáo trình Ch.01–14; `Sku`/`Product` không có constructor mặc định.<br>• Nếu cứ chạm tải `0.5` là nhân đôi `capacity_`, vòng thêm/xóa liên tục gây phình RAM do rác `DELETED`. | Đối chiếu giáo trình & viết test vòng thêm/xóa `testTombstoneCleanupRehashAndScale()`. | Refactor sang `std::unique_ptr<Entry>` giữ nguyên bất biến constructor Domain; thêm `nextCapacityForRehash()` dọn rác tại chỗ khi số sống `< 25%` (`61,321` assertions PASS). |
| **`Trie`** (`Long` — `SR4`) | • Quên check trùng trước khi tăng `passCount` làm đếm kép và không thu hồi nhánh khi `remove()`.<br>• `assert(keepsPromise())` duyệt toàn cây ở mỗi `insert()` tạo bẫy Debug $O(N^2)$ ở mốc 100k.<br>• Lưu ý review (`D6_draft_han.md`): `cloneSubtree()` cần đề phòng leak nếu `new TrieNode()` ném `std::bad_alloc` giữa chừng. | Trace tay, stress test 1,000 từ & Peer Review Hân → Long. | Check `containsNormalized()` đầu `insert()`, cắt nhánh khi `passCount == 0`, tách `keepsPromise()` $O(1)$ khỏi `verifyIntegrity()`, thu gọn bảng chữ cái 38 ký tự (**1,594** assertions PASS, Ubuntu ASan 0 leak). |
| **`CircularBuffer<T>`** (`Đạt` — `SR5`) | • `(head, tail)` nhập nhằng trạng thái rỗng/đầy.<br>• Thiếu bảo vệ chia dư `% capacity_` trên đối tượng moved-from (`capacity_ == 0`).<br>• Copy constructor thiếu `try/catch` có thể leak nếu phép gán `T` ném lỗi. | Rà soát Rule of Five & `test_circular_buffer_ro5`. | Chuyển sang `(head_, count_, capacity_)`, thêm `ensureAllocated()`, bọc `try/catch` + Copy-and-Swap (`10,204/10,204` PASS, `liveInstances == 0`). |
| **`MergeSort`, `BinarySearchRange`, `PrefixSum` & `bench_range_query`** (`Hân` — `MC2b`/`SR3`) | • Trên Windows, `steady_clock` quá thô trả về **`0.0000 ms`** cho lượt đo quá nhanh của `PrefixSum` và `BinarySearchRange`.<br>• Compiler `-O2` có nguy cơ tối ưu bỏ vòng lặp đo nếu thiếu `volatile sink`. | Chạy thực nghiệm lần đầu phát hiện thời gian `0.0000 ms`. | Lặp lại `200` vòng lấy trung bình + dùng `volatile` sink thu số liệu thật khớp Big-O (**1,212.98×** cho `MC2b`, **13,283.72×** cho `SR3`, checksum MATCH 100%). |
| **Test Release `-DNDEBUG`** (`Hào`) | • `expectThrows` dùng `bool threw = false; ... assert(threw);` khiến Release `-O2 -DNDEBUG` phát cảnh báo `-Wunused-but-set-variable` và tắt mất kiểm tra runtime. | Build `win-benchmark` với `-O2 -DNDEBUG`. | Thay `<cassert>` bằng macro `CHECK()` không bị tắt bởi `-DNDEBUG` trên cả 3 file test của Hào (đạt **0 warnings `-Werror`** ở cả Debug & Release). |

---

## 2. Kết luận Kiểm toán Nhóm & Trạng thái Cá nhân `D7`

- **Nhận định chung:** Không sử dụng các "lối tắt" cấm (`std::unordered_map`, `std::priority_queue`, `std::sort`, `std::lower_bound`, `std::upper_bound`, `std::partial_sum` cho lõi; không dùng ví dụ LRU Cache; không Graph/DP/Backtracking). Tất cả 6 bộ benchmark đều có `checksum_match: true`.
- **Trạng thái 5 bản nhật ký cá nhân `docs/dsa/D7_dsa_ai_reflection/`:**
  - [x] [D7_Hao.md](D7_Hao.md)
  - [x] [D7_Han.md](D7_Han.md)
  - [x] [D7_Long.md](D7_Long.md)
  - [x] [D7_Dat.md](D7_Dat.md)
  - [ ] `D7_Duoc.md` *(Chờ Được nộp cá nhân)*
