# D3_draft_dat — Hồ sơ Thiết kế & Biện minh DSA (Phần của Đạt)

> **Chủ sở hữu:** Đạt · **Yêu cầu phụ trách:** `SR5` (Nhật ký $K$ biến động kho gần nhất có giới hạn dung lượng, bộ sinh dữ liệu chuẩn 10k/50k/100k & trực quan hóa `viz/index.html`).  
> **Phạm vi file mã nguồn:** [CircularBuffer.hpp](../../src/dsa/CircularBuffer.hpp), [test_circular_buffer_ro5.cpp](../../tests/dsa/test_circular_buffer_ro5.cpp), [DataGenerator.hpp](../../benchmarks/DataGenerator.hpp), [DataGenerator.cpp](../../benchmarks/DataGenerator.cpp), [bench_circular_buffer.cpp](../../benchmarks/bench_circular_buffer.cpp), [viz/index.html](../../viz/index.html).  
> **Khung phương pháp:** Bảng 7 tiêu chí & Quy trình `Q1–Q4` (DSA Chương 05, 07 & Chương 16).

---

## 1. Bảng So sánh 7 Tiêu chí (DSA Chương 16)

Xét các cấu trúc dữ liệu trong phạm vi Chương 1–16 cho bài toán duy trì cửa sổ cố định $K$ biến động kho mới nhất (`SR5`) dưới luồng $N = 10{,}000 \rightarrow 100{,}000+$ sự kiện ghi liên tục:

| Tiêu chí | Dynamic Array dịch trái (`erase(begin)`) | Doubly Linked List (giới hạn $K$ node) | Hash Map + DLL *(LRU Cache — Bị loại)* | **`CircularBuffer<T>` tự cài [ĐƯỢC CHỌN]** |
| :--- | :--- | :--- | :--- | :--- |
| **1. `find-by-key`** | $O(K)$ | $O(K)$ | $O(1)$ *(không cần cho SR5!)* | $O(K)$ *(SR5 không truy vấn theo key)* |
| **2. `find-by-position`** | $O(1)$ | $O(K)$ | $O(K)$ | **$O(1)$ qua `(head_ + i) % capacity_`** |
| **3. `insert / delete` (đầu/cuối khi đầy)** | Chèn cuối $O(1)$, xóa đầu dịch mảng **$O(K)$** | $O(1)$ nhưng **cấp phát/hủy heap mỗi lượt** | $O(1)$ kèm hash + 2 con trỏ + cấp phát node | **$O(1)$ ghi đè tại chỗ, 0 cấp phát heap mới** |
| **4. `ordered traversal`** | $O(K)$ liên tục bộ nhớ | $O(K)$ *(pointer chasing)* | $O(K)$ *(pointer chasing)* | **$O(K)$ liên tục bộ nhớ đệm (cache-friendly)** |
| **5. `range / neighbour query`** | $O(K)$ | $O(K)$ | Không cần | $O(K)$ theo chỉ số tuổi logic `at(i)` |
| **6. `extremes` (Cũ nhất / Mới nhất)** | $O(1)$ (`front`/`back`) | $O(1)$ (`head`/`tail`) | $O(1)$ | **$O(1)$ (`oldest()` tại `head_`, `latest()` tại `(head_+count_-1)%K`)** |
| **7. `worst-case vs. average-case`** | Chậm đều $O(N \cdot K)$ cho luồng $N$ sự kiện | $O(1)$ nhưng allocator jitter cao | $O(1)$ TB, tốn gấp 3–4 lần RAM | **Cứng $O(1)$ Worst-case cho mọi thao tác push/pop/at** |

---

## 2. Quy trình Quyết định `Q1–Q4` (Chương 16) cho `SR5`

### Q1 — Có cần thứ tự không?
- **Phân tích:** `SR5` yêu cầu giữ chặt **thứ tự thời gian nhập/xuất (FIFO chronological order)** để kiểm toán viên có thể duyệt đúng $K$ biến động mới nhất theo chiều cũ $\rightarrow$ mới hoặc mới $\rightarrow$ cũ. Không cần sắp xếp theo giá trị khóa, cũng không cần tra cứu ngẫu nhiên theo SKU (việc đó thuộc `MC1` `HashTable`).
- **Kết luận Q1:** Chỉ cần duy trì thứ tự đến tuần tự (hàng đợi giới hạn kích thước).

### Q2 — Loại key và Workload ra sao?
- **Loại bản ghi:** `StockMovementEvent` (chứa `eventId`, `timestampEpoch`, `sku`, `deltaQty`, `reason`).
- **Workload:** **Ghi cực kỳ thường xuyên** (mỗi thao tác nhập kho, giữ chỗ, xuất kho, hết hạn đều đẩy 1 sự kiện vào cửa sổ; tổng $N \gg K$, ví dụ $N = 100{,}000$ với $K = 500$), xen kẽ đọc kiểm toán `latest()`, `oldest()`, `at(i)` hoặc `snapshotNewestToOldest()`.
- **Loại bỏ ngay Dynamic Array dịch trái:** Khi đầy $K$ phần tử, mỗi `erase(begin())` phải dịch $K - 1$ phần tử về trái mất $O(K)$, khiến $N$ sự kiện tốn $O(N \cdot K)$ (thực nghiệm ở $N = 100{,}000, K = 500$ chậm gấp **167.66 lần** so với `CircularBuffer<T>`!).

### Q3 — Có chấp nhận được Worst-case không?
- Với **`CircularBuffer<T>`**, mọi thao tác `pushOverwrite()`, `popOldest()`, `oldest()`, `latest()`, `at(i)` đều đạt **$O(1)$ tuyệt đối trong cả trường hợp trung bình lẫn tệ nhất**, hoàn toàn không có đột biến `rehash` hay cấp phát mở rộng mảng giữa luồng sự kiện vận hành.

### Q4 — Các yếu tố Phi tiệm cận (Cache Locality, Heap Overhead & Phân biệt với LRU Cache)
- **So với Doubly Linked List (cùng $O(1)$ lý thuyết):**
  - Danh sách liên kết đôi phải gọi `new Node` và `delete Node` liên tục cho 100.000 sự kiện (hoặc phải viết thêm object pool phức tạp), đồng thời tốn thêm 2 con trỏ (`prev`, `next` = 16 byte/node trên 64-bit) và gây *cache miss* khi duyệt snapshot.
  - `CircularBuffer<T>` chỉ cấp phát **đúng 1 mảng liên tiếp `new T[capacity_]` duy nhất lúc khởi tạo**, tái sử dụng lặp lại đúng $K$ ô nhớ vật lý trong suốt vòng đời ứng dụng — tối ưu *spatial locality* trên L1/L2 cache và không phân mảnh heap.
- **Chứng minh `SR5` KHÔNG phải *LRU Cache* (tuân thủ nghiêm ngặt DSA Mục 18):**
  - *LRU Cache* cần 2 cấu trúc kết hợp (`HashMap + DoublyLinkedList`) vì khi **đọc một khóa bất kỳ ở giữa**, phần tử đó bị rút ra và đẩy lên đầu danh sách (*recency promotion*).
  - `CircularBuffer<T>` trong `SR5` là **nhật ký kiểm toán FIFO thuần túy theo dấu thời gian**: việc đọc xem một biến động cũ (`at(i)` hoặc `snapshot`) **tuyệt đối không được phép thay đổi vị trí thời gian** của nó! Do đó chỉ cần 1 mảng vòng cố định, hoàn toàn khác bài toán và cấu trúc của LRU Cache.

---

## 3. Hợp đồng Quản lý Bộ nhớ Thủ công (`Rule of Five`) & Thiết kế `(head_, count_, capacity_)`

- **Tránh nhập nhằng trạng thái rỗng/đầy:** Thay vì dùng cặp `(head, tail)` (phải hy sinh 1 ô trống hoặc đặt cờ rắc rối), `dsa::CircularBuffer<T>` dùng bộ ba `(head_, count_, capacity_)`:
  - Rỗng $\iff$ `count_ == 0`.
  - Đầy $\iff$ `count_ == capacity_`.
  - Vị trí ghi khi chưa đầy: `tail = (head_ + count_) % capacity_`.
  - Khi đầy: ghi đè thẳng vào `data_[head_]` rồi tịnh tiến `head_ = (head_ + 1) % capacity_`.
- **Rule of Five đầy đủ cho `T* data_` (`new T[capacity_]` / `delete[] data_`):**
  1. `~CircularBuffer() noexcept`: giải phóng `delete[] data_`.
  2. `CircularBuffer(const CircularBuffer& other)`: cấp phát mảng độc lập và sao chép sâu theo thứ tự logic `0..count_-1` (kèm `try/catch` giải phóng `data_` nếu phép gán `T` ném lỗi).
  3. `operator=(const CircularBuffer& other)`: dùng **Copy-and-Swap**, đảm bảo Strong Exception Safety và an toàn tự gán (`a = a`).
  4. `CircularBuffer(CircularBuffer&& other) noexcept`: chuyển giao con trỏ `O(1)`, đưa nguồn về trạng thái hợp lệ `data_ = nullptr, capacity_ = 0, head_ = 0, count_ = 0`.
  5. `operator=(CircularBuffer&& other) noexcept`: kiểm tra `this != &other`, giải phóng `data_` cũ rồi nhận quyền sở hữu từ `other`.

---

## 4. Lý giải Trực quan hóa (`viz/index.html` — DSA Mục 8)

- Theo yêu cầu DSA Mục 8, Đạt xây dựng trang web tĩnh **[viz/index.html](../../viz/index.html)** chạy **100% offline** (tích hợp Chart.js kèm cơ chế vẽ biểu đồ SVG dự phòng khi không có Internet) phục vụ trình chiếu bảo vệ 3 phút:
  1. **Tab 1 — Benchmark 10k → 50k → 100k:** Vẽ biểu đồ đối chiếu thời gian thực thi giữa CTDL tự cài và Linear Scan từ JSON thật (`sr5_circular_buffer_results.json`, `sr4_trie_results.json`, và hỗ trợ nạp trực tiếp file `.json` mới như `mc1_results.json`).
  2. **Tab 2 — Trình mô phỏng Vòng tròn `CircularBuffer<T>`:** Cho phép nhấn Push / Burst / Pop từng bước để giám khảo thấy trực quan cách `head_` xoay modulo `(head_ + count_) % K` và ghi đè phần tử cũ nhất trong $O(1)$.
  3. **Tab 3 — Bản đồ 5 CTDL của nhóm:** Tổng hợp trực quan vai trò từng CTDL trong kiến trúc 3 tầng.

---

## 5. Phương án Bị loại, Trade-off & Điều kiện Lựa chọn Không còn Đúng

- **Phương án bị loại:**
  1. *`std::vector` dịch trái (`erase(begin)`):* Chậm $O(N \cdot K)$ (chậm hơn 167.66x ở 100k sự kiện, $K=500$).
  2. *Doubly Linked List:* Tốn 2 con trỏ/node, cache locality kém, cấp phát/hủy heap liên tục và `at(i)` mất $O(K)$.
- **Trade-off đã chấp nhận:** Dung lượng $K$ cố định tại thời điểm khởi tạo (muốn đổi $K$ phải khởi tạo bộ đệm mới và chép $O(K)$), và cấp phát đủ $K$ ô `T` ngay từ đầu kể cả khi mới có ít phần tử.
- **Điều kiện lựa chọn không còn đúng:**
  1. Nếu nghiệp vụ đổi yêu cầu sang *lưu toàn bộ lịch sử không giới hạn* (không ghi đè) $\rightarrow$ phải dùng Dynamic Array tăng trưởng hoặc lưu xuống tệp nhật ký (`FileAuditLogger`).
  2. Nếu nghiệp vụ yêu cầu *truy xuất nhanh theo `SKU` ngay trên cửa sổ $K$ và đẩy phần tử vừa đọc lên đầu* $\rightarrow$ lúc đó bài toán biến thành cache tra cứu theo khóa, `CircularBuffer<T>` đơn lẻ không còn đủ.
