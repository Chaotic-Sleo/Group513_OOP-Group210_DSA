# D7 Cá nhân (DSA) — Nhật ký Sử dụng AI & Bài Phản tư (Đạt)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`SR5` — `CircularBuffer<T>`, `DataGenerator` & `viz/`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách Đạt tự kiểm chứng & sửa lỗi |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Lập bảng 7 tiêu chí & quy trình `Q1–Q4` Chương 16 so sánh `CircularBuffer<T>` với Dynamic Array dịch trái, Doubly Linked List và giải thích khác biệt với LRU Cache | `D1_Dat.md`, `D2_gop_SR5_dat.md`, `D3_draft_dat.md` | Tự kiểm tra loại bỏ tên CTDL khỏi `D1`/`D2`; rà soát đối chiếu Chương 05, 07 và 16 trong `docs/references/dsa_chapters_index.md`. |
| 2 | Antigravity AI | Cài đặt `dsa::CircularBuffer<T>` dùng mảng động `new[]`/`delete[]`, biểu diễn `(head_, count_, capacity_)` và đầy đủ **Rule of Five** | `src/dsa/CircularBuffer.hpp`, `tests/dsa/test_circular_buffer_ro5.cpp` | Tự trace tay công thức `(head_ + count_) % capacity_` và `(head_ + i) % capacity_`; sửa cảnh báo `-Werror=unused-function` trong test và kiểm chứng **10,204/10,204 assertions PASS** kèm `StockMovement::liveInstances == 0`. |
| 3 | Antigravity AI | Xây dựng `DataGenerator` có hạt giống cố định (`seed = 42`) sinh 10k/50k/100k bản ghi và chạy benchmark `bench_circular_buffer` chế độ `-O2 -DNDEBUG` | `benchmarks/DataGenerator.*`, `benchmarks/bench_circular_buffer.cpp`, `artifacts/benchmarks/sr5_circular_buffer_results.json` | Tự biên dịch và chạy thật trên máy: xác nhận speedup **167.66x** ở mốc 100k (`2.2374 ms` vs `375.1263 ms`), checksum trùng khớp 100% ở cả 3 mốc. |
| 4 | Antigravity AI | Thiết kế trang trực quan hóa `viz/index.html` chạy 100% offline (Chart.js + SVG fallback + mô phỏng vòng tròn tương tác) và soạn `D9_dsa_submission_guide.md` | `viz/index.html`, `artifacts/benchmarks/results.json`, `docs/dsa/D5_dsa_evidence.md`, `docs/dsa/D9_dsa_submission_guide.md` | Tự kiểm tra dữ liệu nhúng khớp từng chữ số với `sr5_circular_buffer_results.json` và `sr4_trie_results.json`. |

---

## 2. Bài Phản tư Cá nhân (Góc nhìn DSA)

1. **Khó khăn kỹ thuật thật sự đã gặp với `CircularBuffer<T>` và Rule of Five:**
   - Nếu biểu diễn ring buffer bằng `(head, tail)`, trạng thái rỗng (`head == tail`) và trạng thái đầy rất dễ nhập nhằng; chuyển sang `(head_, count_, capacity_)` giúp mọi phép tính vị trí ghi `(head_ + count_) % capacity_` và đọc phần tử mới nhất `(head_ + count_ - 1) % capacity_` trở nên tường minh, không cần hy sinh ô nhớ.
   - Khi viết Rule of Five với `new T[capacity_]`/`delete[]`, phải đảm bảo 3 điểm: (a) Copy Constructor giải phóng `data_` nếu phép gán `T` ném lỗi; (b) Copy Assignment dùng Copy-and-Swap để tự gán `a = a` an toàn; (c) Move Constructor/Assignment đưa nguồn về `capacity_ == 0, data_ == nullptr` và `pushOverwrite()` phải kiểm tra `ensureAllocated()` để không chia cho 0 (`% 0`).
2. **Bài học lớn nhất từ kết quả Benchmark 10k → 100k:**
   - Trên giấy, sự chênh lệch giữa $O(1)$ và $O(K)$ ($K = 500$) nghe có vẻ nhỏ, nhưng khi chạy thực nghiệm trên 100.000 sự kiện biến động kho dưới `-O2 -DNDEBUG`, `CircularBuffer<T>` chỉ mất **2.24 ms** trong khi `std::vector::erase(begin())` mất tới **375.13 ms** (chậm hơn **167.66 lần**) do phải dịch chuyển gần 50 triệu lượt phần tử.
3. **Cam kết tự bảo vệ không cần AI (`D8`):**
   - Đạt có thể vẽ tay mảng `data_[0..K-1]` với các biến `head_`, `count_`, trace từng lượt ghi đè wrap-around, viết lại đầy đủ 5 hàm Rule of Five trên bảng và giải thích rõ tại sao `CircularBuffer<T>` không phải *LRU Cache*.
