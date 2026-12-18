# D3_draft_hao — Hồ sơ Thiết kế DSA (Phần của Hào)

> **Chủ sở hữu:** Hào (Team Lead) · **Phụ trách:** `MC2a` (Điều phối cực trị động + tra cứu/sửa/hủy theo `orderId` — **Cặp Xung đột Hiệu năng Mục 5.4**) và `SR1` (Lịch sử Hoàn tác / Làm lại thao tác quản trị).  
> **Phạm vi mã nguồn:**
> - DSA Core: [IndexedHeap.hpp](../../src/dsa/IndexedHeap.hpp), [DualStack.hpp](../../src/dsa/DualStack.hpp)
> - Adapters: [OrderDispatchHeapAdapter.hpp](../../src/dsa/adapters/OrderDispatchHeapAdapter.hpp), [DualStackCommandHistory.hpp](../../src/dsa/adapters/DualStackCommandHistory.hpp)

---

## 1. Phân tích Khung Quyết định `Q1–Q4` (Chương 16)

1. **Q1 — Mô hình truy cập cốt lõi:**
   - **Điều phối đơn (`MC2a`):** 4 thao tác dày đặc diễn ra xen kẽ trên cùng tập đơn đã thanh toán (`N = 10k..100k+`): (i) `enqueue(order)` có độ ưu tiên + timestamp; (ii) `popTop()` lấy đơn gấp nhất (`priorityScore` cao nhất, hòa lấy `createdAtEpoch` nhỏ nhất); (iii) `updatePriority(orderId, newScore)`; (iv) `remove(orderId)` khi CSKH hủy đơn.
   - **Hoàn tác quản trị (`SR1`):** Truy cập thuần LIFO ở đỉnh lịch sử `Undo` và đỉnh phần vừa hủy `Redo`; khi có lệnh mới, nhánh `Redo` cũ bị xóa sạch ngay.
2. **Q2 — Lựa chọn cấu trúc dữ liệu từ đầu (Cấm dùng `std::priority_queue` / `std::unordered_map`):**
   - **MC2a -> `dsa::IndexedHeap<K, V, HigherPriorityComp, Hash>`:** Kết hợp **Max Binary Heap (`Entry* heap_`)** đồng bộ hai chiều với **Open-Addressing Hash Table (`TableSlot* table_`, linear probing + tombstone + smart rehash tại load 0.7)** ánh xạ `orderId -> heapIndex`.
   - **SR1 -> `dsa::DualStack<T>`:** Hai mảng động tự giãn x2 (`undoData_`, `redoData_`) cấp phát thủ công `new T[]`/`delete[]` kèm **Rule of Five** đầy đủ.
3. **Q3 — Cặp xung đột hiệu năng 5.4 (Giải thích không trùng LRU Cache):**
   - Nếu chỉ dùng Binary Heap thường: rút max $O(\log N)$, nhưng tìm `orderId` để hủy/nâng hạng mất $O(N)$.
   - Nếu chỉ dùng Hash Table / Sorted Array: tìm `orderId` $O(1)$ nhưng rút max mất $O(N)$ hoặc chèn/xóa giữa mảng mất $O(N)$.
   - **LRU Cache** chỉ theo dõi thứ tự *thời gian chạm gần nhất* với dung lượng cố định; còn **IndexedHeap** duy trì **thứ tự ưu tiên tùy biến động** trên kích thước tăng trưởng tự do kèm truy cập ngẫu nhiên theo khóa định danh.
4. **Q4 — Bảo chứng phòng thủ Change Request (CR Tuần 11):**
   - Toàn bộ so sánh thứ tự được tham số hóa qua template `HigherPriorityComp` và bọc sau `IOrderDispatchIndex` via `OrderDispatchHeapAdapter`. Nếu thầy yêu cầu đổi tiêu chí ưu tiên (ví dụ cộng thêm tổng tiền đơn hoặc vùng giao hàng), chỉ cần thay `DispatchTicketHigher` mà không chạm bất biến mảng/bảng băm của `IndexedHeap` hay code `OrderService`.

---

## 2. Đánh giá theo 7 Tiêu chí Chọn Cấu trúc (GiaoTrinhDSA)

| Tiêu chí | `IndexedHeap<K, V>` | `DualStack<T>` |
| :--- | :--- | :--- |
| **1. Time Complexity** | `peekTop` $O(1)$; `contains/get` $O(1)$ avg; `push/update/remove/popTop` $O(\log N)$ avg | `topUndo/topRedo` $O(1)$; `pushUndo/popUndoToRedo/popRedoToUndo` Amortized $O(1)$ |
| **2. Memory Overhead** | $O(N)$ (`heap_` + `table_` tải < 70%) | $O(N + M)$ liền mạch cache-friendly |
| **3. Simpler Alternative Failure** | `Vector` quét $O(N)$ chậm 185x tại 100k | `LinkedList` tốn cấp phát từng node + con trỏ |
| **4. Cache Locality** | Mảng liền kề `Entry*` & `TableSlot*` | Mảng `T*` liền kề |
| **5. Rule of Five Safety** | Đủ 5 hàm đặc biệt + tự kiểm `verifyIntegrity()` | Đủ 5 hàm đặc biệt + Copy-and-Swap |
| **6. Boundary Isolation** | Nằm gọn sau `OrderDispatchHeapAdapter` | Nằm gọn sau `DualStackCommandHistory` |
| **7. Changeability** | Template hóa Key, Value, Comp, Hash | Template hóa Payload `T` (hỗ trợ cả `unique_ptr`) |
