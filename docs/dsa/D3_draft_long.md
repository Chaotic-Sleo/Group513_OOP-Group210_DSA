# D3_draft_long — Hồ sơ Thiết kế & Biện minh DSA (Phần của Long)

> **Chủ sở hữu:** Long · **Yêu cầu phụ trách:** `SR4` (Tìm kiếm gợi ý tức thời theo tiền tố & đếm mã khớp tiền tố quy mô 10k–100k+)  
> **Phạm vi file mã nguồn:** [Trie.hpp](../../src/dsa/Trie.hpp), [Trie.cpp](../../src/dsa/Trie.cpp), [test_trie_ro5.cpp](../../tests/dsa/test_trie_ro5.cpp), [bench_trie.cpp](../../benchmarks/bench_trie.cpp)  
> **Khung phương pháp:** Bảng 7 tiêu chí & Quy trình `Q1–Q4` (DSA Chương 15 & Chương 16).

---

## 1. Bảng So sánh 7 Tiêu chí (DSA Chương 16)

Xét các cấu trúc dữ liệu trong phạm vi Chương 1–16 cho bài toán gợi ý top-$K$ theo tiền tố (`SR4`) và đếm số lượng mã khớp tiền tố ở quy mô $N = 10{,}000 \rightarrow 100{,}000$ mã SKU có độ dài tối đa $L$:

| Tiêu chí | Dynamic Array (Chưa sắp) | Sorted Array + Binary Search | Hash Table | Balanced BST *(ý niệm cây tìm kiếm cân bằng)* | **Trie (Prefix Tree) [ĐƯỢC CHỌN]** |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **1. `find-by-key`** | $O(N \cdot L)$ | $O(L \log N)$ | $O(L)$ trung bình | $O(L \log N)$ | **$O(L)$ chắc chắn (không phụ thuộc $N$)** |
| **2. `find-by-position`** | $O(1)$ | $O(1)$ | Không hỗ trợ | $O(\log N)$ nếu lưu size | Không hỗ trợ tự nhiên |
| **3. `insert / delete`** | Thêm cuối $O(1)$ *(check trùng $O(N)$)*; xóa $O(N)$ | Chèn/xóa dịch mảng $O(N)$ | $O(L)$ trung bình *(rehash khi đầy)* | $O(L \log N)$ | **$O(L)$ luôn ổn định (kèm thu hồi nhánh khi `passCount == 0`)** |
| **4. `ordered traversal`** | $O(N \log N)$ nếu sort lại | $O(N)$ | Không có thứ tự | $O(N)$ *(in-order)* | **$O(\text{totalNodes})$ theo đúng thứ tự từ điển ASCII** |
| **5. `prefix / range query`** | $O(N \cdot L + M \log M)$ | $O(L \log N + K)$ | Không hỗ trợ ($O(N \cdot L)$) | $O(L \log N + K)$ | **$O(L)$ cho `countWithPrefix`; $O(L + \text{visited})$ cho `suggestTopK`** |
| **6. `extremes` (Min/Max)** | $O(N)$ | $O(1)$ | $O(N)$ | $O(\log N)$ | $O(L)$ đi theo nhánh trái/phải nhỏ nhất |
| **7. `worst-case vs. average-case`** | Chậm đều $O(N)$ ở truy vấn | Tìm $O(\log N)$, sửa chậm $O(N)$ | $O(L)$ TB, tệ nhất $O(N \cdot L)$ | Cứng $O(L \log N)$ | **Cứng $O(L)$ bất kể phân bố dữ liệu $N$** |

---

## 2. Quy trình Quyết định `Q1–Q4` (Chương 16) cho `SR4`

### Q1 — Có cần thứ tự / truy vấn tiền tố không?
- **Phân tích:** `SR4` yêu cầu cho chuỗi tiền tố `prefix`, trả về tối đa $K$ mã bắt đầu bằng `prefix` theo thứ tự từ điển, đồng thời trả về số lượng mã khớp `countWithPrefix(prefix)` và hỗ trợ thêm/xóa linh hoạt.
- **Loại bỏ ngay:** Dynamic Array chưa sắp (mỗi truy vấn gợi ý phải duyệt toàn bộ $N$ phần tử rồi mới sắp xếp lại các phần tử khớp) và Hash Table (chỉ khớp bằng toàn chuỗi `==`, không thể tìm theo tiền tố hay duyệt thứ tự chữ cái).

### Q2 — Loại key và Workload ra sao?
- **Loại key:** Chuỗi mã sản phẩm chuẩn hóa `[A-Z0-9_-]` với độ dài $L$ ngắn ($\approx 8\text{--}20$ ký tự).
- **Workload:** Tần suất gõ từng ký tự tiền tố để gợi ý liên tục và đếm số kết quả khớp tiền tố, xen kẽ thêm sản phẩm mới từ các đợt nhập hàng và xóa sản phẩm ngừng kinh doanh.
- **So sánh 3 ứng viên còn lại (Sorted Array vs Balanced BST vs Trie):**
  - *Sorted Array + Binary Search:* Rất mạnh nếu danh mục đứng yên, nhưng mỗi lần thêm/xóa 1 mã ở giữa mảng 100.000 phần tử phải dịch mảng $O(N)$.
  - *Balanced BST:* Cân bằng được thêm/xóa và tìm tiền tố cận dưới trong $O(L \log N)$, nhưng phải tự cài xoay cây phức tạp (AVL/Red-Black) và so sánh nguyên chuỗi ở mọi node trên đường đi.
  - *Trie:* Chia sẻ tiền tố chung, đi hết `prefix` chỉ tốn đúng $L$ bước rồi rẽ DFS lấy đúng $K$ lá đầu tiên theo thứ tự mảng con `0..37` (được sắp sẵn đúng theo thứ tự ASCII) và đọc `passCount` ngay tại node tiền tố trong $O(L)$.

### Q3 — Đánh giá Worst-case & Độ ổn định
- Với **Trie**, thời gian `insert`, `contains`, `remove`, `startsWith`, `countWithPrefix` luôn là **$O(L)$ trong mọi trường hợp** (không phụ thuộc tổng số bản ghi $N = 10{,}000$ hay $100{,}000$, không bị collision như Hash Table, không có `rehash` đột biến).
- Khi gọi `suggestTopK(prefix, k)`, DFS dừng ngay khi đủ `k` phần tử nên thời gian không tăng theo $N$ mà phụ thuộc $L$ và số lượng nút ghé thăm để gom đủ $k$ kết quả.

### Q4 — Đánh đổi Không gian – Thời gian & Thiết kế `TrieNode`
- **Vấn đề bộ nhớ:** Nếu cấp phát 128 hoặc 256 con trỏ mỗi `TrieNode`, ở 100.000 mã SKU ($\approx 211{,}147$ node) sẽ rất tốn RAM.
- **Giải pháp tối ưu bảng chữ cái (`kAlphabetSize = 38`):** Chỉ cấp phát 38 con trỏ tương ứng `[ '-', '0'..'9', 'A'..'Z', '_' ]` — khớp đúng chuẩn `domain::Sku` và giữ nguyên thứ tự ASCII (`45 < 48..57 < 65..90 < 95`), giảm **~3.37 lần** dung lượng node so với bảng 128 ký tự.
- **Quản lý vòng đời bộ nhớ (`Rule of Five`):** Tự cài đặt Destructor, Copy Constructor, Copy Assignment (Copy-and-Swap), Move Constructor (`noexcept`) và Move Assignment (`noexcept`) với `new`/`delete` thủ công trên `TrieNode`, kèm biến `passCount` ở từng node để giải phóng ngay các nhánh có `passCount == 0` khi `remove()`.

---

## 3. Phương án Bị loại & Khi nào KHÔNG nên dùng Trie

- **Phương án bị loại:**
  1. *Quét tuyến tính + `std::partial_sort`:* Chỉ dùng làm baseline đối chứng trong benchmark ([bench_trie.cpp](../../benchmarks/bench_trie.cpp)). Ở mốc `100,000` bản ghi, quét tuyến tính chậm hơn `Trie` **172.79 lần**.
  2. *Sorted Array + Binary Search:* Bị loại vì thêm/xóa $O(N)$ khi dữ liệu kho cập nhật liên tục.
  3. *Hash Table:* Dùng cho `MC1`/`SR2` (khớp chính xác `Sku`), không dùng được cho `SR4` vì không giữ thứ tự tiền tố.
- **Khi nào KHÔNG nên dùng Trie:**
  1. Dữ liệu chỉ cần khớp bằng chính xác (`==`) trên chuỗi dài hoặc khóa số lớn ngẫu nhiên không có tiền tố chung (dùng Hash Table gọn và ít tốn RAM hơn).
  2. Bộ nhớ RAM cực kỳ hạn hẹp trong khi các chuỗi khóa quá dài và hoàn toàn phân tán (mỗi ký tự tạo thêm 1 `TrieNode` gồm 38 con trỏ).
  3. Bảng chữ cái quá lớn (như toàn bộ Unicode UTF-8) mà không có lớp nén hoặc ánh xạ bảng con.
