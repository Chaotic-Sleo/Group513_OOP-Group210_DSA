# D6_draft_dat — Refactor Kiểm chứng & Peer Technical Review DSA (Đạt)

## Phần 1 — Refactor Kiểm chứng trên `dsa::CircularBuffer<T>` (`SR5`)

### 1.1 Điểm yếu thiết kế ban đầu & Động lực Refactor
- **Vấn đề 1 (Exception safety trong Copy Constructor):** Khi cấp phát `data_ = new T[other.capacity_]` rồi sao chép từng phần tử `T` (như `StockMovement` chứa `std::string`), nếu phép gán `data_[i] = ...` ném `std::bad_alloc`, mảng `data_` sẽ bị rò rỉ bộ nhớ nếu không có khối dọn dẹp.
- **Vấn đề 2 (Bảo vệ trạng thái sau `std::move`):** Sau khi di chuyển, đối tượng nguồn có `capacity_ == 0` và `data_ == nullptr`; nếu bên gọi vô tình gọi tiếp `pushOverwrite()`, phép toán chia dư `% capacity_` sẽ gây lỗi chia cho 0 (*Undefined Behavior*).

### 1.2 Thay đổi đã thực hiện (Giữ nguyên 100% hành vi & Big-O $O(1)$)
1. Bọc vòng lặp sao chép trong `CircularBuffer(const CircularBuffer&)` bằng `try { ... } catch (...) { delete[] data_; data_ = nullptr; capacity_ = 0; count_ = 0; throw; }` và dùng **Copy-and-Swap** cho Copy Assignment.
2. Bổ sung hàm bảo vệ `ensureAllocated()` ném `std::logic_error` trước khi tính chỉ số modulo trong `pushOverwrite()`, đồng thời giữ nguyên `keepsPromise()` trả `true` cho trạng thái moved-from hợp lệ.

### 1.3 Bằng chứng Kiểm thử Giữ nguyên Hành vi
- `test_circular_buffer_ro5.exe` $\rightarrow$ **10,204/10,204 assertions PASS** (`0` warnings `-Werror`, `StockMovement::liveInstances == 0` cuối phạm vi).
- `bench_circular_buffer.exe` (`-O2 -DNDEBUG`) $\rightarrow$ **167.66x speedup** ở `N = 100,000, K = 500`, Checksum MATCH 100%.

---

## Phần 2 — Peer Technical Review DSA cho Hào ($\le 0.5$ trang)

- **Phạm vi phân công (`TEAM_PLAN.md` Mục 3 & Tuần 13):** Đạt thực hiện Peer Technical Review ($\le 0.5$ trang) đối với `IndexedHeap<K, V, Compare>` (MC2a + giải xung đột DSA 5.4) và `DualStack` (SR1) của **Hào**.
- **Trạng thái hiện tại:** Nhánh mã nguồn `IndexedHeap`/`DualStack` của Hào chưa được mở PR trên `main`. Đạt giữ nguyên tắc không đánh giá giả định khi chưa đọc code thật; khung kiểm định sẵn sàng áp dụng ngay khi Hào mở PR:
  1. **Đồng bộ `HashTable ↔ BinaryHeap` (DSA 5.4):** Kiểm tra mọi phép `swapNodes(i, j)` trong `siftUp`/`siftDown`/`removeByKey` có cập nhật tức thời vị trí `heap_index` trong `HashTable` không.
  2. **Rule of Five & Memory Safety:** Kiểm tra đủ 5 hàm đặc biệt, self-assignment và chạy sạch ASan/UBSan.
  3. **Tách Comparator (`Compare`):** Xác nhận tiêu chí xếp hạng đơn có thể đổi ở Change Request Tuần 11 mà không sửa lõi `IndexedHeap`.
  4. **Độ phức tạp & Benchmark 10k/100k:** Xác nhận `updatePriority` và `removeByKey` đạt $O(\log N)$ thay vì quét tuyến tính $O(N)$.
