# D7 Cá nhân (DSA) - Nhật ký Sử dụng AI & Bài Phản tư (Đạt)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`SR5` - `CircularBuffer<T>` & Benchmark `bench_circular_buffer`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Lập bảng 7 tiêu chí và `Q1`-`Q4` so sánh `CircularBuffer<T>` với Dynamic Array, Doubly Linked List và LRU Cache | `D1_Dat.md`, `D2_gop_SR5_dat.md`, `D3_draft_dat.md` | Rà bỏ tên CTDL khỏi `D1`/`D2`; đối chiếu Chương 05, 07 và 16 trong `docs/references/dsa_chapters_index.md`. |
| 2 | Antigravity AI | Cài đặt `dsa::CircularBuffer<T>` với `new[]`/`delete[]`, biểu diễn `(head_, count_, capacity_)` và Rule of Five | `src/dsa/CircularBuffer.hpp`, `tests/dsa/test_circular_buffer_ro5.cpp` | Tự lần tay `(head_ + count_) % capacity_` và `(head_ + i) % capacity_`; bỏ hàm `operator==` thừa gây `-Werror=unused-function`; kiểm chứng **10,204/10,204 PASS** kèm `StockMovement::liveInstances == 0`. |
| 3 | Antigravity AI | Viết và chạy benchmark `bench_circular_buffer` (`10k/50k/100k`) dựa trên `DataGenerator` chung của nhóm (`seed = 42`) | `benchmarks/bench_circular_buffer.cpp`, `artifacts/benchmarks/sr5_circular_buffer_results.json` | Biên dịch `-O2 -DNDEBUG` và chạy thật: xác nhận speedup **167.66x** ở 100k (`2.2374 ms` vs `375.1263 ms`), checksum trùng khớp 100% ở cả 3 mốc. |
| 4 | Antigravity AI | Rà soát chéo `IndexedHeap` và `DualStack` của Hào cho `D6_draft_dat.md` | `docs/dsa/D6_draft_dat.md` | Đọc mã nguồn đồng bộ `table_ <-> heap_`, chạy lại `test_indexed_heap_ro5` (**6,514/6,514 PASS**), `test_dual_stack_ro5` (**38/38 PASS**) và đối chứng checksum `mc2a_indexed_heap_results.json`. |

---

## 2. Bài Phản tư Cá nhân

1. **Tư duy biểu diễn dữ liệu:** Dùng `(head, tail)` rất dễ lẫn giữa rỗng và đầy; chuyển sang `(head_, count_, capacity_)` làm mọi công thức ghi/đọc rõ ràng mà không lãng phí ô trống. Với Rule of Five, ba chốt chặn em phải giữ chặt là giải phóng `data_` trong `try/catch` của copy constructor, dùng Copy-and-Swap cho tự gán, và gọi `ensureAllocated()` để tránh chia 0 (`% 0`) sau khi `std::move`.
2. **Con số thực nghiệm thuyết phục hơn lý thuyết suông:** Giữa $O(1)$ và $O(K)$ ($K = 500$), nhìn trên giấy khá gần, nhưng khi chạy 100,000 sự kiện biến động kho dưới `-O2 -DNDEBUG`, `CircularBuffer<T>` mất **2.24 ms** còn `std::vector::erase(begin())` vọt lên **375.13 ms** (chậm hơn **167.66 lần**) vì dịch gần 50 triệu lượt phần tử.
3. **Phần em chuẩn bị cho vấn đáp:** Vẽ mảng vòng `data_[0..K-1]` với `head_` và `count_`, chạy tay từng bước ghi đè wrap-around, viết lại 5 hàm Rule of Five và chứng minh vì sao nhật ký FIFO này khác hẳn *LRU Cache*.
