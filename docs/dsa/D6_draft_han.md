# D6_draft_han — Peer Technical Review DSA cho Long (Hân)

> **Phạm vi (`TEAM_PLAN.md` Mục 3):** Hân thực hiện Peer Technical Review ($\le 0.5$ trang) mã nguồn `dsa::Trie` (`SR4`) của Long.

- **Tệp rà soát:** `src/dsa/Trie.hpp`, `src/dsa/Trie.cpp`.
- **Đánh giá kỹ thuật:**
  1. **Thiết kế & Độ phức tạp:** Bảng chữ cái chuẩn hóa 38 ký tự (`'-'`, `'0'-'9'`, `'A'-'Z'`, `'_'`), lưu `passCount` tại từng node giúp `startsWith` / `countWithPrefix` đạt $O(L)$ thật. Hàm `remove()` giảm `passCount` dọc đường đi và cắt tỉa ngay nhánh chết khi `next->passCount == 0` (trong `destroySubtree()` đã có `--totalNodes_` để đồng bộ số node).
  2. **Rule of Five & Invariant:** Cài đặt đủ destructor, copy ctor, copy-and-swap assign, `noexcept` move ctor/assign có chặn tự gán; `ensureRoot()` cho phép tái sử dụng sạch sau `std::move`; `verifyIntegrity()` đối chiếu chéo toàn cây `countedWords == wordCount_`, `countedNodes == totalNodes_` và tổng `passCount` của con.
  3. **Tối ưu đầu ra Top-K:** `collectTopK()` duyệt thứ tự `0..37` theo bảng mã chuẩn hóa và dừng sớm ngay khi `out.size() >= k`, tránh duyệt toàn cây con.
- **Đề xuất cải tiến cụ thể:**
  1. **Exception Safety trong `cloneSubtree()` / Copy Constructor:** Nếu một lệnh `new TrieNode()` giữa chừng trong `Trie(const Trie& other)` ném `std::bad_alloc`, destructor `~Trie()` sẽ không chạy (vì constructor chưa kết thúc) → có thể rò rỉ các node đã cấp phát trước đó. Nên bọc `try/catch` gọi `destroySubtree(root_)` rồi ném lại.
  2. **Giới hạn độ sâu đệ quy & Chi phí bộ nhớ node lá:** `destroySubtree()` / `cloneSubtree()` dùng đệ quy theo độ dài từ $L$, còn mỗi node giữ mảng tĩnh `TrieNode* children[38]` (~304 byte trên 64-bit kể cả node lá). Với SKU ngắn đây là trade-off cache/tốc độ hợp lý, nhưng nên ghi rõ giả định `L` nhỏ (hoặc chặn độ dài tối đa trong `normalizeOrThrow`).
