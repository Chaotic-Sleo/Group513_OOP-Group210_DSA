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

- **Phạm vi đã đọc (`origin/main`, commit `8e023e2`):** `src/dsa/IndexedHeap.hpp`, `src/dsa/DualStack.hpp`, `src/dsa/adapters/{OrderDispatchHeapAdapter,DualStackCommandHistory}.hpp`, `tests/dsa/{test_indexed_heap_ro5,test_dual_stack_ro5}.cpp`, `benchmarks/bench_heap.cpp`.
- **Đánh giá theo 4 tiêu chí DSA:**
  1. **Đồng bộ `HashTable ↔ BinaryHeap` (Giải xung đột DSA 5.4):** `IndexedHeap<K, V, HigherPriorityComp, Hash>` kết hợp mảng `Entry* heap_` và bảng băm địa chỉ mở tuyến tính `TableSlot* table_` (kích thước lũy thừa của 2, dùng mặt nạ `& (tableCap_ - 1)`). Mọi phép hoán đổi đều qua `swapNodes(i, j)` cập nhật đồng thời `table_[slotI].heapIndex = j` và `table_[slotJ].heapIndex = i`; `popTopEntry()` tra `topSlot` **trước** khi `std::move(heap_[0])` để không làm mất khóa; `remove(key)` xử lý đủ hai nhánh `idx != last` (`!siftUp(idx)` rồi `siftDown(idx)`) và `idx == last`. Smart rehash tại load `(occupied + tombstones + 1) / tableCap >= 0.7` chỉ nhân đôi khi `occupied * 2 >= tableCap_`, ngược lại dọn Tombstone tại chỗ.
  2. **Rule of Five & Tách Comparator (`Q4`):** Cả `IndexedHeap` và `DualStack` tự quản lý mảng động `new[]`/`delete[]` với đủ 5 hàm đặc biệt, Copy-and-Swap cho Copy Assignment và chặn self-assignment. `DualStack<T>` hỗ trợ payload move-only (`std::unique_ptr<IAdminCommand>`) và tự xóa sạch `Redo` khi `pushUndo()`. `IndexedHeap` tham số hóa `HigherPriorityComp`/`Hash` sau `OrderDispatchHeapAdapter` (`hasHigherDispatchPriority`), sẵn sàng đổi tiêu chí ở Change Request Tuần 11 mà không sửa lõi CTDL.
  3. **Kiểm chứng thực nghiệm độc lập (`g++ 15.2.0`, `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror`, 0 warnings):**
     - `test_indexed_heap_ro5`: **6,514/6,514 assertions PASS** (gồm 5,000 phép ngẫu nhiên đối chiếu Oracle STL `seed = 42` + `verifyIntegrity()`).
     - `test_dual_stack_ro5`: **38/38 assertions PASS**.
     - Release `-O2 -DNDEBUG` `bench_heap` (`seed = 42`, `1,000 updatePriority + 500 removeByOrderId + 500 popTop`): đạt **58.66x** (`N = 10k`, `0.5112` vs `29.9893 ms`), **157.86x** (`N = 50k`, `0.9413` vs `148.5911 ms`), **198.49x** (`N = 100k`, `1.6451` vs `326.5329 ms`), Checksum `uint64` **khớp 100%** với `mc2a_indexed_heap_results.json` (`56.31x / 138.62x / 199.16x`).
- **Đề xuất cải tiến cụ thể:**
  1. **Tránh gọi `new[]` bên trong hàm Move `noexcept`:** Cả `IndexedHeap(IndexedHeap&&) noexcept` / `operator=(IndexedHeap&&) noexcept` và `DualStack(DualStack&&) noexcept` / `operator=(DualStack&&) noexcept` đều gọi `new[]` để cấp mảng tối thiểu cho `other`. Nếu hết bộ nhớ (`std::bad_alloc`), từ khóa `noexcept` sẽ kích hoạt `std::terminate()`. Nên đặt trạng thái moved-from về `nullptr` + `capacity == 0` và cấp phát lười khi đối tượng được tái sử dụng.
  2. **Exception Safety trong Copy Constructor có 2 mảng động:** Cả `IndexedHeap(const IndexedHeap&)` và `DualStack(const DualStack&)` cấp phát đồng thời 2 mảng trong *member initializer list* (`heap_`/`table_` và `undoData_`/`redoData_`). Nếu lệnh `new[]` thứ hai ném `std::bad_alloc`, khối `try/catch` trong thân hàm chưa chạy và destructor không được gọi → rò rỉ mảng thứ nhất. Nên khởi tạo `nullptr` trước rồi cấp phát cả hai bên trong `try/catch`.
  3. **Giảm hằng số ẩn của `swapNodes(i, j)`:** Hiện mỗi bước `siftUp`/`siftDown` gọi `findOccupiedSlot()` 2 lần (băm lại khóa `std::string` ở mỗi tầng cây). Lưu thêm chỉ số `tableSlot` trong `Entry` sẽ loại bỏ hoàn toàn bước băm lặp khi hoán đổi, đồng thời `DualStack::grow*Buffer()` nên kiểm tra tràn nhân đôi trước `cap * 2`.
