# D7 Cá nhân (DSA) — Nhật ký Sử dụng AI & Bài Phản tư (Long)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`SR4` — `Trie`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách Long tự kiểm chứng & sửa lỗi |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Phân tích `SR4` và so sánh 7 tiêu chí + quy trình Q1–Q4 (Chương 16) giữa Array, Hash Table, BST và `Trie` | `D1_Long.md`, phần `SR4` trong `D2_dsa_requirements.md`, `D3_draft_long.md` | Tự kiểm tra loại bỏ hoàn toàn tên CTDL khỏi `D1`/`D2`; đối chiếu bảng 7 tiêu chí với nội dung Chương 15 & 16 của giáo trình. |
| 2 | Antigravity AI | Cài đặt `dsa::Trie` từ đầu bằng `new`/`delete` thủ công, Rule of Five đầy đủ, `passCount` và `suggestTopK` | `src/dsa/Trie.hpp`, `src/dsa/Trie.cpp` | Tự trace tay từng bước `insert`, `remove`, `copy-and-swap` và `move`; phát hiện và tách riêng `keepsPromise()` $O(1)$ với `verifyIntegrity()` để không làm chậm Debug/ASan khi nạp 100k dòng. |
| 3 | Antigravity AI | Viết bộ unit test vòng đời Rule of Five & trường hợp biên | `tests/dsa/test_trie_ro5.cpp` | Tự đọc 5 nhóm test và chạy trực tiếp đạt **1594/1594 assertions PASS**, 0 cảnh báo biên dịch với `-Wall -Wextra -Wpedantic -Wshadow -Werror`. |
| 4 | Antigravity AI | Xây dựng benchmark 10k / 50k / 100k so sánh `Trie` vs Linear Scan và xuất JSON | `benchmarks/bench_trie.cpp`, `artifacts/benchmarks/sr4_trie_results.json`, `D5_draft_long_sr4.md` | Tự biên dịch với `-O2 -DNDEBUG` và chạy kiểm chứng checksum trùng khớp 100% ở cả 3 mốc (`speedup` 36.01x $\rightarrow$ 172.79x; chạy lại kiểm chứng hậu tích hợp `32bfd61` khớp 100% checksum). |
| 5 | Antigravity AI | Đối chiếu tích hợp sau hợp nhất `32bfd61` (`dsa_core STATIC`, `results.json`) và hoàn tất review chéo `CircularBuffer<T>` | `D5_draft_long_sr4.md`, `D6_draft_long.md` | Tự đọc trực tiếp `CircularBuffer.hpp` của Đạt và chạy lại `test_trie_ro5` (`1594/1594 PASS`), `test_circular_buffer_ro5` (`10,204/10,204 PASS`). |

---

## 2. Bài Phản tư Cá nhân (Góc nhìn DSA)

1. **Khó khăn kỹ thuật thật sự đã gặp khi cài đặt `Trie` và Rule of Five:**
   - Khi viết `remove(word)`, rất dễ mắc lỗi làm mất các từ dài hơn chung tiền tố (ví dụ xóa `"AB"` làm hỏng `"ABC"` và `"ABD"`) hoặc quên thu hồi các node có `passCount` đã về `0` dẫn đến rò rỉ bộ nhớ dần theo thời gian.
   - Với `Rule of Five`, việc xử lý đúng cả copy assignment tự gán (`t = t` bằng Copy-and-Swap) lẫn trạng thái hợp lệ của đối tượng sau khi bị `std::move` (`root_ == nullptr`, nhưng gọi `insert()` sau đó vẫn tự khôi phục `ensureRoot()` không crash) đòi hỏi phải suy nghĩ kỹ từng dòng quản lý con trỏ.
2. **Điểm tự kiểm tra và tối ưu so với thiết kế ban đầu:**
   - Thay vì cấp phát 128 con trỏ ASCII cho mỗi `TrieNode`, mình thu gọn xuống bảng 38 ký tự chuẩn hóa `[ '-', '0'..'9', 'A'..'Z', '_' ]` giữ nguyên thứ tự ASCII giúp tiết kiệm hơn 3 lần RAM ở mốc 100.000 mã sản phẩm và vẫn khớp 100% chuẩn `Sku` của nhóm.
3. **Bài học lớn nhất về DSA qua phần việc `SR4`:**
   - Chọn cấu trúc dữ liệu phải đi từ access pattern (`Q1–Q4`): Hash Table của `MC1` nhanh $O(1)$ nhưng không hỗ trợ gợi ý tiền tố theo thứ tự từ điển, còn `Trie` giải quyết trọn vẹn bài toán tiền tố trong $O(L + K)$ bất chấp $N$ tăng gấp 10 lần từ 10k lên 100k (thời gian truy vấn đi ngang ~1.44 ms).
4. **Cam kết tự bảo vệ không cần AI (`D8`):**
   - Long tự vẽ tay cây `TrieNode` gồm `passCount` và `isEndOfWord`, trace tay các thao tác `insert`/`remove`/`suggestTopK`, viết lại 5 hàm Rule of Five và giải thích rõ toàn bộ bảng so sánh hiệu năng `bench_trie` khi vấn đáp với giảng viên.
