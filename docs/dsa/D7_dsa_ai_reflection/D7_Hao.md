# D7 Cá nhân (DSA) - Nhật ký Sử dụng AI & Bài Phản tư (Hào)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`IndexedHeap`, `DualStack`, Adapters, Benchmark)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách Hào tự kiểm chứng & sửa sai (AI-Audit) |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Tổng hợp `D1_Hao.md` (DSA) & phân tích `Q1–Q4`, cặp xung đột 5.4 so với LRU Cache | `docs/dsa/D1_individual/D1_Hao.md`, `D3_draft_hao.md` | Chạy kiểm tra 0 từ khóa cấu trúc dữ liệu trong `D1_Hao.md` (`lines=22, words=597, hits=[]`). |
| 2 | Antigravity AI | Dựng bộ khung `DualStack<T>` và `IndexedHeap<K, V, Comp, Hash>` dùng cấp phát mảng động `new[]`/`delete[]` + Rule of Five | `src/dsa/DualStack.hpp`, `src/dsa/IndexedHeap.hpp`, `src/dsa/adapters/*.hpp` | **Tự bắt lỗi thật (`AI-Audit`):** Phiên bản đầu của `popTopEntry()` thực hiện `std::move(heap_[0])` trước lúc tìm slot bảng băm khiến khóa bị rỗng và làm hỏng song ánh `table_ <-> heap_`. Đã sửa lại bằng cách lấy `topSlot` trước khi move và viết hàm `verifyIntegrity()` + stress test 5,000 thao tác đối chiếu với Oracle STL. |
| 3 | Antigravity AI | Viết test Rule of Five tương thích trình biên dịch chặt GCC 15 | `tests/dsa/test_dual_stack_ro5.cpp`, `tests/dsa/test_indexed_heap_ro5.cpp` | GCC 15 bật `-Werror` báo lỗi `-Werror=self-move` với `s = std::move(s)`. Đã thay bằng cặp hàm alias template `assignSelfCopy` / `assignSelfMove` để kiểm thử thực sự nhánh `if (this == &other)`. |
| 4 | Antigravity AI | Thiết kế benchmark 10k / 50k / 100k (`seed = 42`) cho `MC2a` | `benchmarks/bench_heap.cpp`, `artifacts/benchmarks/mc2a_indexed_heap_results.json` | Chạy ở chế độ `-O2 -DNDEBUG`, kiểm tra `checksum_match: true` ở cả 3 mốc quy mô (`0.4725 ms`, `0.9604 ms`, `1.4265 ms` vs Naive `26.6066 ms`, `133.1292 ms`, `284.1035 ms` - bản tích hợp `main`). |

---

## 2. Bài Phản tư Cá nhân & Cam kết Tự bảo vệ (`D8`)

1. **Tại sao phải tự cài `IndexedHeap` thay vì `std::priority_queue`:** `std::priority_queue` không cung cấp khả năng tìm và xóa/sửa độ ưu tiên của một phần tử nằm giữa heap theo `orderId`. Nhờ ghép mảng heap nhị phân với bảng băm dò tuyến tính giữ chỉ số `heapIndex`, mọi hoán đổi trong `siftUp`/`siftDown` đều cập nhật ngược $O(1)$ vào bảng băm, hạ chi phí hủy/nâng hạng từ $O(N)$ xuống $O(\log N)$ - nhanh hơn **199.16x** tại 100,000 bản ghi thực đo (`mc2a_indexed_heap_results.json`).
2. **Quản lý vòng đời bộ nhớ thủ công (Rule of Five):** Hiểu rõ sự khác biệt giữa sao chép sâu 2 mảng rời (`DualStack`, `IndexedHeap`) và chuyển quyền sở hữu con trỏ $O(1)$ (`move`) nhưng vẫn đưa đối tượng nguồn về trạng thái hợp lệ (`keepsPromise() == true`) để hàm hủy hoặc thao tác đẩy lại sau move không gây `double-free` hay `null dereference`.
3. **Khả năng tự bảo vệ không cần AI:** Có thể tự viết tay trên bảng cấu trúc `Entry` + `TableSlot(Empty/Occupied/Tombstone)`, chứng minh công thức dọn tombstone tại chỗ khi `occupiedCount_ * 2 < tableCap_`, và trace từng bước `popTopEntry()` / `update()` mà không gây desync bảng băm.
