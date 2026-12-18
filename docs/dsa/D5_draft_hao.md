# D5_draft_hao — Bằng chứng Thực nghiệm DSA & Benchmark (Hào)

> **Cấu hình đo thật:** Release `-O2 -DNDEBUG` (`cmake --preset win-benchmark`), `seed = 42`, tập tải hỗn hợp **`1,000 updatePriority + 500 removeByOrderId + 500 popTop`** sau khi nạp `N` đơn hàng vào cấu trúc dữ liệu.  
> **Nguồn JSON:** [mc2a_indexed_heap_results.json](../../artifacts/benchmarks/mc2a_indexed_heap_results.json).

---

## 1. Kết quả Benchmark `MC2a` (`IndexedHeap` vs `Naive Vector Linear Scan`)

| Quy mô (`N`) | `dsa::IndexedHeap` (ms) | `Naive Vector Scan` (ms) | Hệ số tăng tốc (`Speedup`) | Khớp Checksum (`uint64`) |
| :---: | :---: | :---: | :---: | :---: |
| **10,000** | `0.4725` ms | `26.6066` ms | **56.31x** | `true` (`6039563806725485906`) |
| **50,000** | `0.9604` ms | `133.1292` ms | **138.62x** | `true` (`7109037267834970678`) |
| **100,000** | `1.4265` ms | `284.1035` ms | **199.16x** | `true` (`15299383947080215799`) |

**Nhận xét tăng trưởng thực nghiệm:** Khi dữ liệu tăng **10 lần** (10k $\rightarrow$ 100k), thời gian của `Naive Vector` tăng gần **10.7 lần** (`26.61 ms` $\rightarrow$ `284.10 ms`, hành vi $\Theta(N)$ trên mỗi thao tác tìm/sửa/xóa), trong khi `IndexedHeap` chỉ tăng từ `0.4725 ms` lên `1.4265 ms` ($\Theta(\log N)$ rất nông nhờ kết hợp `TableSlot*` băm tuyến tính $O(1)$ + binary heap).

---

## 2. Kết quả Unit Test DSA & Rule of Five (`Win-Dev Debug`)

| Test Target | Kịch bản kiểm chứng | Kết quả |
| :--- | :--- | :--- |
| `test_dual_stack_ro5` | Copy ctor, Copy assign, Self-copy alias, Move ctor, Move assign, Self-move alias, tái sử dụng sau move, dãn mảng vượt capacity, đẩy mới xóa sạch `Redo`, biên ngoại lệ rỗng | **PASSED** (`1.02 sec`, exit `0`) |
| `test_indexed_heap_ro5` | Đủ 5 hàm Rule of Five + Self-copy/Self-move, `popTopEntry` sau chuỗi update/remove xen kẽ, kiểm chứng `verifyIntegrity()` qua **5,000 phép ngẫu nhiên đối chiếu với Oracle STL (`seed = 42`)** | **PASSED** (`1.04 sec`, exit `0`) |

---

## 3. Nhật ký Debug Thực tế (`Debug Log — DSA`)

1. **Bug nghiêm trọng: Lệch khóa (Desync) trong `IndexedHeap::popTopEntry()` do `std::move` sớm:**
   - *Nguyên nhân gốc:* Khi rút phần tử đầu `heap_[0]`, nếu thực hiện `Entry top = std::move(heap_[0])` **trước** lúc tìm slot bảng băm theo `heap_[0].key`, chuỗi khóa `heap_[0].key` bị đưa về trạng thái moved-from (rỗng `""`), khiến hàm tìm slot để đặt `Tombstone` báo lỗi mất khóa hoặc làm hỏng song ánh `table_ <-> heap_`.
   - *Khắc phục:* Bắt buộc gọi `const std::size_t topSlot = findOccupiedSlot(heap_[0].key);` **trước** khi `std::move(heap_[0])`, sau đó chép `heap_[last]` lên `heap_[0]`, cập nhật `table_[movedSlot].heapIndex = 0`, đánh dấu `topSlot` thành `Tombstone`, giảm `heapSize_` rồi mới `siftDown(0)`.
2. **Bug cảnh báo trình biên dịch GCC 15 (`-Werror=self-move`):**
   - *Hiện tượng:* Viết trực tiếp `s = std::move(s);` bị GCC 15 chặn ngay ở mức lỗi biên dịch với `-Wall -Werror`.
   - *Khắc phục:* Đóng gói trong hàm template `assignSelfCopy(target, alias)` và `assignSelfMove(target, alias)` ở file test để thực sự chạy nhánh kiểm tra runtime `if (this == &other)` trên vùng nhớ thật mà không vi phạm `-Werror`.
