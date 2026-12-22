# D7 Cá nhân (DSA) - Nhật ký Sử dụng AI & Bài Phản tư (Long)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`SR4` - `Trie`, `DataGenerator`, `viz/index.html` & `D9_DSA`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Phân tích `SR4`, bảng 7 tiêu chí và `Q1`-`Q4` (Chương 16) giữa Array, Hash Table, BST và `Trie` | `D1_Long.md`, phần `SR4` trong `D2_dsa_requirements.md`, `D3_draft_long.md` | Rà bỏ toàn bộ tên CTDL khỏi `D1`/`D2`; đối chiếu bảng 7 tiêu chí với Chương 15 và 16. |
| 2 | Antigravity AI | Cài đặt `dsa::Trie` bằng `new`/`delete`, Rule of Five, `passCount` và `suggestTopK` | `src/dsa/Trie.{hpp,cpp}`, `tests/dsa/test_trie_ro5.cpp` | Tự lần tay `insert`, `remove`, Copy-and-Swap và `move`; tách `keepsPromise()` $O(1)$ khỏi `verifyIntegrity()` để không làm chậm Debug/ASan ở 100k dòng; đạt **1,594/1,594 PASS** (0 warning `-Werror`). |
| 3 | Antigravity AI | Chạy benchmark `bench_trie` (`10k/50k/100k`) và xuất JSON | `benchmarks/bench_trie.cpp`, `artifacts/benchmarks/sr4_trie_results.json`, `D5_draft_long_sr4.md` | Biên dịch `-O2 -DNDEBUG`, kiểm tra checksum MATCH 100% ở cả 3 mốc (speedup `36.01x -> 172.79x`). |
| 4 | Antigravity AI | Xây dựng `DataGenerator` (`seed = 42`), trang `viz/index.html` (offline 100%) và tổng hợp `D5` Debug / `D9_DSA` | `benchmarks/DataGenerator.*`, `viz/index.html`, `artifacts/benchmarks/results.json`, `docs/dsa/D5_dsa_evidence.md`, `docs/dsa/D9_dsa_submission_guide.md` | Xác nhận `viz/index.html` mở trực tiếp không cần Internet, hiển thị khớp số liệu từ 6 bộ benchmark (`mc1`, `mc2a`, `mc2b`, `sr3`, `sr4`, `sr5`) và trình mô phỏng vòng tròn `CircularBuffer<T>`. |
| 5 | Antigravity AI | Review chéo `CircularBuffer<T>` của Đạt | `docs/dsa/D6_draft_long.md` | Đọc trực tiếp `CircularBuffer.hpp`, kiểm chứng công thức `(head_ + count_) % capacity_` và chạy lại `test_circular_buffer_ro5` (**10,204/10,204 PASS**). |

---

## 2. Bài Phản tư Cá nhân

1. **Những chỗ dễ sai nhất khi cài `Trie`:**
   - Khi viết `remove(word)`, rất dễ cắt nhầm các từ dài hơn có chung tiền tố (như xóa `"AB"` làm hỏng `"ABC"`) hoặc quên thu hồi node có `passCount == 0` gây rò rỉ bộ nhớ.
   - Ở Rule of Five, em phải xử lý kỹ cả tự gán (`t = t` bằng Copy-and-Swap) lẫn trạng thái sau `std::move` (`root_ == nullptr`, nhưng khi gọi `insert()` lại vẫn tự khôi phục bằng `ensureRoot()`).
2. **Tối ưu bộ nhớ em tự quyết định:**
   - Thay vì cấp 128 con trỏ ASCII mỗi `TrieNode`, em thu gọn xuống bảng 38 ký tự chuẩn hóa `['-', '0'..'9', 'A'..'Z', '_']` giữ đúng thứ tự ASCII, giảm hơn 3 lần RAM ở mốc 100,000 SKU mà vẫn khớp chuẩn `Sku` của nhóm.
3. **Điểm rõ nhất về chọn CTDL và trực quan hóa:**
   - Hash Table nhanh $O(1)$ nhưng không gợi ý tiền tố có thứ tự; `Trie` giải quyết tốt trong $O(L + K)$ nên thời gian truy vấn đi ngang quanh `1.44 ms` dù $N$ tăng từ 50k lên 100k. Đóng gói chung `DataGenerator` và `viz/index.html` cũng giúp cả nhóm kiểm chứng trên cùng `seed = 42` khi trình bày.
4. **Tự tin trả lời khi bảo vệ:**
   - Em tự vẽ được cây `TrieNode` với `passCount` và `isEndOfWord`, lần tay `insert`/`remove`/`suggestTopK`, viết lại 5 hàm Rule of Five và đọc ý nghĩa 6 biểu đồ trên `viz/index.html`.
