# D7 Cá nhân (DSA) - Nhật ký Sử dụng AI & Bài Phản tư (Hào)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`IndexedHeap`, `DualStack`, Adapters, Benchmark)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Chuẩn hóa `D1_Hao.md` (DSA) và phân tích `Q1`-`Q4`, cặp xung đột 5.4 khác LRU Cache | `docs/dsa/D1_individual/D1_Hao.md`, `D3_draft_hao.md` | Quét xác nhận 0 từ khóa cấu trúc dữ liệu trong `D1_Hao.md`. |
| 2 | Antigravity AI | Dựng khung `DualStack<T>` và `IndexedHeap<K, V, Comp, Hash>` bằng mảng động `new[]`/`delete[]` + Rule of Five | `src/dsa/DualStack.hpp`, `src/dsa/IndexedHeap.hpp`, `src/dsa/adapters/*.hpp` | **Lỗi bắt được khi kiểm toán:** `popTopEntry()` bản đầu gọi `std::move(heap_[0])` trước lúc tìm slot bảng băm khiến khóa bị rỗng và lệch song ánh `table_ <-> heap_`. Đã sửa lấy `topSlot` trước khi move, thêm `verifyIntegrity()` và test đối chiếu 5,000 thao tác với Oracle STL. |
| 3 | Antigravity AI | Viết test Rule of Five tương thích `-Werror` trên GCC 15 | `tests/dsa/test_dual_stack_ro5.cpp`, `tests/dsa/test_indexed_heap_ro5.cpp` | GCC 15 báo `-Werror=self-move` khi viết `s = std::move(s)`; đã đổi sang helper template `assignSelfCopy`/`assignSelfMove` để vẫn phủ nhánh `if (this == &other)`. |
| 4 | Antigravity AI | Xây dựng benchmark 10k / 50k / 100k (`seed = 42`) cho `MC2a` | `benchmarks/bench_heap.cpp`, `artifacts/benchmarks/mc2a_indexed_heap_results.json` | Chạy `-O2 -DNDEBUG`, kiểm tra `checksum_match: true` ở cả 3 mốc (`0.4725`, `0.9604`, `1.4265 ms` so với Naive `26.6066`, `133.1292`, `284.1035 ms`). |

---

## 2. Bài Phản tư Cá nhân

1. **Lý do không dùng `std::priority_queue`:** Hàng đợi ưu tiên chuẩn không tra cứu hay xóa/đổi hạng một đơn bất kỳ nằm giữa heap theo `orderId`. Ghép mảng nhị phân với bảng băm dò tuyến tính giữ chỉ số `heapIndex` cho phép mọi phép `swapNodes` cập nhật ngược trong $O(1)$, kéo thao tác hủy/nâng hạng từ $O(N)$ xuống $O(\log N)$ (nhanh hơn **199.16x** ở 100k bản ghi).
2. **Bài học thực tế với Rule of Five:** Sao chép sâu hai mảng rời (`DualStack`, `IndexedHeap`) khác hoàn toàn chuyển con trỏ $O(1)$ (`move`). Điểm dễ quên nhất là sau `move` vẫn phải đưa nguồn về trạng thái hợp lệ (`keepsPromise() == true`) để destructor hay lệnh đẩy lại không gây lỗi.
3. **Nắm chắc thuật toán cốt lõi:** Tôi tự viết lại được trên giấy cấu trúc `Entry` + `TableSlot(Empty/Occupied/Tombstone)`, điều kiện dọn rác tại chỗ khi `occupiedCount_ * 2 < tableCap_`, và từng bước cập nhật song ánh trong `popTopEntry()` / `update()`.
