# D3_draft_duoc — Hồ sơ Thiết kế & Biện minh DSA (Phần của Đặng Thành Được)

> **Chủ sở hữu:** Đặng Thành Được (`itsD4C`) · **Yêu cầu phụ trách:** `MC1` (Tra cứu chính xác `Sku -> Product` quy mô 10k–100k bản ghi) & `SR2` (Đối soát chống trùng lặp và đếm tần suất lô nhập hàng)  
> **Phạm vi file mã nguồn:** `src/dsa/HashTable.hpp`, `src/dsa/adapters/SkuHasher.hpp`, `src/dsa/adapters/ProductHashIndex.hpp`, `src/dsa/adapters/HashSkuFrequencyCounter.hpp`  
> **Khung phương pháp:** Bảng 7 tiêu chí & Quy trình Q1–Q4 (MINCLASS DSA Ch.08 & Ch.16).

---

## 1. Bảng So sánh 7 Tiêu chí (MINCLASS DSA Ch.16)

Xét các cấu trúc dữ liệu trong phạm vi Ch.1–16 cho bài toán tra cứu chính xác theo khóa `Sku` (`MC1`) và bảng đếm tần suất kiểm tra trùng lặp từng dòng (`SR2`):

| Tiêu chí | Dynamic Array (Chưa sắp) | Sorted Array + Binary Search | Balanced BST *(ý niệm tự cân bằng)* | Hash Table (Separate Chaining) | Hash Table (Open Addressing + Tombstone) **[ĐƯỢC CHỌN]** |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **1. `find-by-key`** | $O(N)$ | $O(\log N)$ | $O(\log N)$ | $O(1)$ trung bình / $O(N)$ tệ nhất | $O(1)$ trung bình / $O(N)$ tệ nhất |
| **2. `find-by-position`** | $O(1)$ | $O(1)$ | $O(\log N)$ *(nếu lưu subtree size)* | Không hỗ trợ ($O(N)$) | Không hỗ trợ ($O(N)$) |
| **3. `insert / delete`** | Thêm cuối $O(1)$ *(tránh trùng mất $O(N)$)*; Xóa $O(N)$ | Chèn/xóa dịch mảng $O(N)$ | $O(\log N)$ | $O(1)$ trung bình / $O(N)$ tệ nhất | $O(1)$ trung bình *(xóa đánh dấu Tombstone)* / $O(N)$ tệ nhất |
| **4. `ordered traversal`** | $O(N \log N)$ nếu sort lại | $O(N)$ sẵn có | $O(N)$ *(in-order)* | $O(N \log N)$ *(cần sort ngoài)* | $O(N \log N)$ *(cần sort ngoài)* |
| **5. `range / neighbour query`** | $O(N)$ | $O(\log N + K)$ | $O(\log N + K)$ | Không tự nhiên ($O(N)$) | Không tự nhiên ($O(N)$) |
| **6. `extremes` (Min/Max)** | $O(N)$ | $O(1)$ | $O(\log N)$ | $O(N)$ | $O(N)$ |
| **7. `worst-case vs. average-case`** | Chậm đều $O(N)$ ở tra cứu | Nhanh đều $O(\log N)$ tìm, chậm đều $O(N)$ sửa | Đảm bảo cứng $O(\log N)$ | $O(1)$ TB, $O(N)$ khi mọi key chung 1 bucket | $O(1)$ TB, $O(N)$ khi clustering/đụng độ toàn bộ |

---

## 2. Quy trình Quyết định Q1–Q4 (Chương 16) cho `MC1` và `SR2`

### Q1 — Có cần thứ tự (Ordered output / Range query / Min-Max) không?
- **Phân tích:**
  - Ở `MC1`, thao tác cốt lõi là: cho trước một mã `Sku`, trả về đúng sản phẩm tương ứng (hoặc báo không tồn tại) trong kho có 10.000–100.000+ SKU.
  - Ở `SR2`, khi nhập lô hàng nghìn dòng, mỗi dòng cần kiểm tra ngay: *"SKU này đã xuất hiện trong kho hoặc trong lô hiện tại chưa, và xuất hiện bao nhiêu lần?"*.
  - Cả hai bài toán chỉ cần **khớp bằng chính xác (`==`)**, không yêu cầu in tăng dần theo mã SKU hay tìm khoảng `SKU-A .. SKU-M` (nhu cầu sắp xếp/lọc khoảng đã có `MC2b` do Hân xử lý riêng bằng `MergeSort` + `BinarySearchRange`).
- **Kết luận Q1:** **Không cần thứ tự** → Loại Dynamic Array chưa sắp (tra cứu $O(N)$ quá chậm ở 100k), loại Sorted Array (mỗi lần `insert` sản phẩm mới hay `importBatch` tốn $O(N)$ dịch mảng), thu hẹp giữa **Hash Table** và **Balanced BST**.

### Q2 — Loại key là gì và workload ra sao?
- **Loại key:** `domain::Sku` (chuỗi ký tự chuẩn hóa `[A-Z0-9_-]`, độ dài ngắn/cố định vừa phải, có hàm `operator==` và hàm băm `SkuHasher` chuyển thành số nguyên `std::size_t` qua phép băm đa thức `hash = hash * 31 + ch`).
- **Workload:** Đọc & kiểm tra tồn tại cực nhiều (mỗi dòng nhập lô + mọi thao tác bán/giữ chỗ/cập nhật giá của kho đều phải tìm `Sku`), chèn mới thường xuyên theo lô, thỉnh thoảng xóa sản phẩm hết vòng đời. Với `HashSkuFrequencyCounter`, thao tác tăng biến đếm từng dòng diễn ra liên tục $N$ lần trong một lượt `importBatch`.
- **So với Balanced BST:** Hash Table đạt $O(1)$ trung bình thay vì $O(\log N)$ phép so sánh chuỗi ở mỗi bước rẽ nhánh trên cây, đồng thời không phải cài phép xoay cân bằng AVL/Red-Black (nằm ngoài yêu cầu tự cài ở DSA Mục 6.2).

### Q3 — Có chấp nhận được worst-case $O(N)$ không?
- **Đánh giá rủi ro:** Worst-case của Hash Table xảy ra khi toàn bộ key dồn vào 1 vị trí (clustering) hoặc bảng quá đầy ($\alpha \to 1$) hoặc ngập Tombstone không được dọn.
- **Cách kiểm soát trong thiết kế:**
  1. Giữ ngưỡng tái băm theo chuẩn giáo trình MINCLASS Ch.08: **$\alpha = 0.5$** (`(size_ + tombstones_ + 1) * 2 >= capacity_`), bảo đảm ít nhất nửa bảng luôn trống nên chuỗi dò tuyến tính ngắn.
  2. Dùng dung lượng lũy thừa của 2 (tối thiểu `16`) kết hợp hàm băm đa thức cơ số `31` phân tán tốt các mã SKU tuần tự (`SKU-1000000`, `SKU-1000001`, ...).
  3. **Chấp nhận worst-case:** Đây là hệ thống quản lý kho TMĐT nội bộ (không phải hệ thống điều khiển thời gian thực cứng có SLA mili-giây tuyệt đối ở mức từng thao tác đơn lẻ), nên chi phí trung bình $O(1)$ hoàn toàn phù hợp.

### Q4 — Các yếu tố phi tiệm cận (Cache locality, Bộ nhớ phụ, Độ đơn giản)?
- **Chọn Open Addressing (Linear Probing + Tombstone) thay vì Separate Chaining:**
  - Theo MINCLASS DSA Ch.08, Linear Probing lưu toàn bộ `Slot` nằm trên **một mảng liên tiếp (`Slot* slots_`)** nên rất thân thiện với **CPU cache** khi bước dò tăng tuần tự `idx + 1`.
  - Khi bảng dùng mảng `Slot` có trường `int state` (`EMPTY=0`, `OCCUPIED=1`, `DELETED=2`) và `std::unique_ptr<Entry> entry`, mỗi slot rỗng chỉ tốn nhẹ trạng thái + con trỏ null mà không cấp phát đối tượng `Sku`/`Product` rỗng (bảo toàn 100% bất biến constructor của tầng OOP Ch.05 — không cần thêm constructor rỗng giả tạo cho `Product`/`Sku`).
  - *Đánh đổi phi tiệm cận ghi nhận rõ:* Dùng `std::unique_ptr<Entry>` phát sinh 1 lần cấp phát heap cho mỗi phần tử đang sống thay vì nhúng phẳng hoàn toàn (`std::optional`), nhưng đổi lại giữ 100% sự đơn giản theo đúng bài giảng OOP Ch.10–11 (MINCLASS) và trong đo đạc thực tế trên 100.000 bản ghi vẫn nhanh hơn Linear Scan **4,226.00×** ([mc1_results.json](../../artifacts/benchmarks/mc1_results.json)).

---

## 3. Cơ chế Cốt lõi & Quản lý Bộ nhớ trong `HashTable<K, V, Hasher>`

1. **Xóa với Tombstone (`DELETED`) & Tái sử dụng ô:**
   - Không thể gán thẳng ô bị xóa về `EMPTY` vì sẽ làm đứt chuỗi dò (*probe chain*) khiến các phần tử chèn sau nằm phía sau ô vừa xóa không còn tìm thấy được.
   - Đánh dấu `DELETED` (`tombstones_++`) giúp `probeKey()` đi xuyên qua khi tìm kiếm, đồng thời ghi nhớ vị trí `firstTombstone` đầu tiên gặp phải để tái sử dụng lại khi `insert()` nếu không tìm thấy key.
2. **Phân biệt mở rộng dung lượng và dọn rác Tombstone tại chỗ (*Tombstone Degradation*):**
   - Tải hiệu dụng để kích hoạt rehash tính cả rác Tombstone: `(size_ + tombstones_ + 1) * 2 >= capacity_` (ngưỡng $\alpha = 0.50$).
   - Khi kích hoạt rehash, kiểm tra `nextCapacityForRehash()`:
     - Nếu dữ liệu sống thực sự tăng (`(size_ + 1) * 4 >= capacity_`, tức đạt >= 25% sức chứa) → **gấp đôi dung lượng (`capacity_ * 2`)**.
     - Ngược lại (bảng đầy giả do xóa nhiều và chèn nhiều lần, ví dụ 50 vòng thêm/xóa 10 phần tử) → **rehash tại chỗ với cùng `capacity_`** để quét sạch toàn bộ `DELETED` về `EMPTY`, chặn bùng nổ RAM.
3. **Rule of Five đầy đủ cho mảng động thô (`Slot* slots_`):**
   - `~HashTable()`: giải phóng `delete[] slots_`.
   - Copy constructor & Copy assignment: dùng hàm hỗ trợ `cloneSlots()` cấp phát mảng mới và deep-copy từng `Entry` trước khi `delete[]` mảng cũ, tự kiểm tra `this == &other` và tự dọn nếu có ngoại lệ (an toàn như mẫu `CashDrawer` Ch.09 OOP).
   - Move constructor & Move assignment: chuyển quyền sở hữu con trỏ `slots_` trong $O(1)$ và đưa đối tượng nguồn về trạng thái rỗng an toàn (`nullptr, 0, 0, 0`) để đối tượng nguồn hủy an toàn hoặc dùng lại được bình thường.

---

## 4. Kết luận: Đánh đổi & Điều kiện Lựa chọn Không Còn Đúng Nữa

- **Đánh đổi đã chấp nhận (*Trade-off*):**
  1. Hy sinh khả năng duyệt có thứ tự và truy vấn khoảng (*range query*) — giao lại phần đó cho `MergeSort` + `BinarySearchRange` (`MC2b`).
  2. Giữ load factor tối đa `< 0.50` khiến mảng luôn dư ít nhất ~50% số ô trống so với kích thước dữ liệu thực tế để đổi lấy chuỗi dò ngắn.
  3. Dùng `std::unique_ptr<Entry>` bên trong `Slot` để không làm gãy bất biến constructor của `Sku`/`Product`, chấp nhận chậm hơn nhúng phẳng hoàn toàn một chút (vẫn đạt **4,226.00×** speedup ở 100k bản ghi).
- **Điều kiện lựa chọn không còn đúng nữa (*Invalidation Conditions*):**
  1. Khách hàng yêu cầu thêm tính năng **lọc sản phẩm theo dải mã SKU** (vd: từ `SKU-1000` đến `SKU-2000`) hoặc xuất toàn bộ danh mục sắp sẵn theo chữ cái ở mọi lần đọc → nên chuyển sang **Balanced BST** hoặc **Sorted Array**.
  2. Hệ thống chuyển sang môi trường **real-time khắt khe** cấm hoàn toàn bất kỳ độ trễ đột biến $O(N)$ nào (kể cả lúc `rehash` đột ngột mảng 262.144 phần tử) → cần Balanced BST ($O(\log N)$ tệ nhất ổn định) hoặc Incremental Rehashing.
  3. Dữ liệu lên hàng triệu bản ghi và số lượng `new Entry` quá nhiều gây phân mảnh heap → cần chuyển sang nhúng phẳng hoặc thiết kế pool cấp phát khối lớn.
