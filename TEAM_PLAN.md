# TEAM_PLAN.md — Kế hoạch Phân công 5 Thành viên & Lịch nộp Theo Tuần (OOP + DSA)

> **Dự án:** Hệ thống Quản lý Kho hàng & Xử lý Đơn hàng Thương mại điện tử *(Unified OOPR230279 + DASA230179)*  
> **Nhóm 5 thành viên:** **Hào** (Leader) · **Được** · **Hân** · **Long** · **Đạt**  
> **Giảng viên:** Bao Vu Dinh (T-Bao)  
> **Mục tiêu:** Hoàn thành lõi sớm ở **Tuần 10**, làm chủ 100% mã nguồn không cần AI, đạt **4/4 (Xuất sắc)** ở mọi tiêu chí Rubric của **cả hai học phần**.

---

## Mục lục

1. [6 Quyết định Đã Chốt với Giảng viên (Tuần 3)](#1-6-quyết-định-đã-chốt-với-giảng-viên-tuần-3)
2. [Chốt 5 Yêu cầu Tự lựa chọn (`SR1`–`SR5`) & Ánh xạ Kép](#2-chốt-5-yêu-cầu-tự-lựa-chọn-sr1sr5--ánh-xạ-kép)
3. [Ma trận Phân công Đồng đều 5 Thành viên](#3-ma-trận-phân-công-đồng-đều-5-thành-viên)
4. [Kiến trúc Phòng thủ Mở rộng (DIP/OCP — đã lược bỏ Change Request Tuần 11)](#4-kiến-trúc-phòng-thủ-mở-rộng-dipocp--đã-lược-bỏ-change-request-tuần-11)
5. [Cấu trúc 2 Bộ Báo cáo Riêng (`docs/oop/` & `docs/dsa/`) & Nhịp Git](#5-cấu-trúc-2-bộ-báo-cáo-riêng-docsoop--docsdsa--nhịp-git)
6. [Lịch trình & Thời gian Nộp Nội dung Chi tiết Theo Từng Tuần (Tuần 3 → Tuần 15)](#6-lịch-trình--thời-gian-nộp-nội-dung-chi-tiết-theo-từng-tuần-tuần-3--tuần-15)

---

## 1. 6 Quyết định Đã Chốt với Giảng viên (Tuần 3)

| # | Quyết định đã được thầy T-Bao phê duyệt | Tác động trực tiếp tới Kiến trúc, Code & Báo cáo |
| :-: | :--- | :--- |
| **1** | **Lĩnh vực:** *"Kho hàng & Xử lý Đơn hàng Thương mại điện tử"* | Khóa hoàn toàn phạm vi nghiệp vụ. Tuyệt đối **không** thêm tính năng Graph/Định tuyến giao hàng/DP/GUI framework/Database ORM. |
| **2** | **Mở rộng lên 5 yêu cầu tự lựa chọn (`SR1`–`SR5`)** | Mỗi thành viên (**Hào, Được, Hân, Long, Đạt**) sở hữu trọn vẹn **1 yêu cầu tự chọn** (từ phân tích nghiệp vụ D2 → biện minh D3 → cài đặt → test → bảo vệ D8). |
| **3** | **Cho phép `new`/`delete` thủ công với Rule of Five + Unit Test vòng đời riêng** | Áp dụng cho các CTDL tự cài ở `src/dsa/` (`HashTable`, `IndexedHeap`, `Trie`, `CircularBuffer`...): viết đủ Destructor, Copy Constructor, Copy Assignment, Move Constructor, Move Assignment + bộ test copy/move/self-assignment chạy sạch **ASan/UBSan**. Riêng `src/domain/` (OOP) vẫn giữ mặc định **Rule of Zero** & `std::unique_ptr`/value members. |
| **4** | **Cho phép `template<typename K, typename V>` (và `template<typename T>`) ở `src/dsa/`** | Các CTDL cốt lõi (`HashTable<K, V>`, `IndexedHeap<K, V, Compare>`, `CircularBuffer<T>`, `MergeSort<T, Comp>`) viết dạng template sạch sẽ; tầng `src/domain/` vẫn giữ class cụ thể, không biến Domain Core thành thư viện generic. |
| **5** | **Nộp báo cáo riêng theo đúng yêu cầu từng môn** | Tách 2 bộ hồ sơ độc lập: `docs/oop/` (theo rubric & khung P1–P5 OOP) và `docs/dsa/` (theo rubric & khung Q1–Q4 DSA), cùng trỏ về một repo mã nguồn chung. |
| **6** | **Phạm vi mở rộng & quy mô benchmark (Cập nhật mới nhất)** | Đã **lược bỏ Change Request** khỏi danh sách yêu cầu/blocker hiện hành; vẫn giữ nguyên thiết kế `Domain ↔ DSA` qua **Pure Abstract Interfaces** và template hóa `HashTable`/`IndexedHeap` làm điểm mạnh mở rộng DIP/OCP khi bảo vệ `D8`. Quy mô benchmark chính thức chốt cả **3 mốc `10k / 50k / 100k`**. |

---

## 2. Chốt 5 Yêu cầu Tự lựa chọn (`SR1`–`SR5`) & Ánh xạ Kép

> ⚠️ **NGUYÊN TẮC VÀNG KHI VIẾT D1 & D2:** Trong tài liệu `D1` và `D2` (cả OOP lẫn DSA), **CHỈ dùng cột "Diễn đạt nghiệp vụ thuần"**. Tuyệt đối **KHÔNG** ghi tên class, pattern (`Strategy`, `Observer`, `Factory`...) hay tên CTDL (`HashTable`, `Heap`, `Trie`, `Stack`, `CircularBuffer`) vào D1/D2 — chỉ được giới thiệu chúng sau khi phân tích P1–P5 và Q1–Q4 trong **D3**!

| Mã | Chủ sở hữu | Diễn đạt nghiệp vụ thuần (Dùng cho D2_OOP & D2_DSA) | Ánh xạ kỹ thuật nội bộ (Dùng cho D3 & Code) | Khác biệt với MC1–MC3 (OOP) & MC1–MC2 (DSA) |
| :-: | :---: | :--- | :--- | :--- |
| **SR1** | **Hào** | **Hoàn tác (Undo) và làm lại (Redo) thao tác quản trị kho/đơn hàng:** Nhân viên có thể hoàn tác hoặc khôi phục các thao tác điều chỉnh tồn kho/giá hoặc cập nhật đơn gần nhất, nhưng hệ thống phải từ chối hoàn tác nếu thao tác đó phá vỡ tính hợp lệ hiện tại của kho/đơn. | • **OOP:** Command/Snapshot bảo toàn invariant khi rollback; phối hợp `Order`/`StockReservation` (MC2).<br>• **DSA:** `DualStack` tự cài + đồng bộ với `IndexedHeap<K, V, Compare>` (giải quyết cặp xung đột *DSA 5.4*: hủy/đổi ưu tiên đơn theo `OrderId` bất kỳ trong hàng đợi ưu tiên). | Không lặp MC1/MC2: tập trung vào lịch sử thao tác quản trị có thể quay lui an toàn và giải quyết xung đột truy cập ngẫu nhiên + cực trị. |
| **SR2** | **Được** | **Chuẩn hóa giá trị nghiệp vụ & đối soát chống trùng lặp lô nhập hàng quy mô lớn:** Mọi giá trị tiền tệ có đơn vị, mã định danh SKU và số lượng phải so sánh/cộng trừ nhất quán theo quy tắc; khi nhập lô hàng nghìn dòng từ đối tác, hệ thống tự động phát hiện và từ chối dòng trùng mã hoặc đếm tần suất biến động bất thường trong tích tắc. | • **OOP:** Value Objects bất biến (`Money`, `Sku`, `Quantity`) với `operator==`/`!=` và kiểm soát đơn vị tiền tệ.<br>• **Tái cân bằng tối ưu (tiếp quản từ Hân — khớp `D6_draft_duoc.md` & tác giả `Money`):** Duy trì & bảo vệ bản dịch **Python 3.12+** (`translation_python/` + `pytest`/`mypy --strict` + bảng ngữ nghĩa `D3_OOP`) & điều phối **AI-Audit (`D7`)**.<br>• **DSA:** `HashTable<K, V>` tự cài từ đầu (Linear Probing + Tombstone, **Rule of Five**) phục vụ `DSA-MC1` tra cứu 100k bản ghi & đối soát lô nhập $O(1)$ trung bình. | Mở rộng từ đơn giá trị bất biến và kiểm tra tính duy nhất theo lô quy mô lớn, tách bạch với máy trạng thái đơn hàng. |
| **SR3** | **Hân** | **Xuất báo cáo vận hành theo khung chuẩn đa định dạng & truy vấn nhanh tổng doanh thu theo khoảng thời gian:** Quản lý có thể xuất báo cáo tồn kho/đơn hàng theo nhiều định dạng khác nhau với quy trình 3 bước cố định (thu thập → định dạng → kết xuất), đồng thời xem ngay tổng giá trị đơn hàng hợp lệ trong bất kỳ khoảng ngày `[t1, t2]` nào. | • **OOP:** `ReportExporter` (Template Method) + hệ thống `IPromotionPolicy` / `IShippingFeePolicy` (`OOP-MC3`). *(Bản dịch Python 3.12+ & điều phối AI-Audit do Hân khởi tạo, đã chuyển giao Được tiếp quản duy trì & bảo vệ.)*<br>• **DSA:** `MergeSort<T, Comp>` + `BinarySearchRange` (`DSA-MC2b`: lọc sản phẩm theo khoảng giá / đơn theo khoảng thời gian + bulk load) + `PrefixSum` $O(1)$ cho báo cáo doanh thu. | Không lặp MC2 cực trị: giải bài toán tổng hợp báo cáo đa định dạng và truy vấn khoảng/tổng đoạn liên tục. |
| **SR4** | **Long** | **Gợi ý tìm kiếm sản phẩm tức thời theo tiền tố & thông báo tự động khi chạm ngưỡng nghiệp vụ:** Khi nhân viên gõ vài ký tự đầu của tên/mã SKU, hệ thống trả về ngay tối đa $K$ sản phẩm khớp theo thứ tự chữ cái; đồng thời tự động phát thông báo tới các bộ phận liên quan ngay khi tồn kho xuống dưới ngưỡng an toàn hoặc đơn chuyển trạng thái quan trọng. | • **OOP:** `IInventoryObserver` / `IOrderEventListener` (Observer pattern) + `FakeNotifier` trong unit test.<br>• **DSA:** `Trie` tự cài từ đầu (node con trỏ thô + **Rule of Five** + `pass_count` + xóa từ an toàn) trả lời truy vấn tiền tố trong $O(L + K)$.<br>• **Tái cân bằng tối ưu (tiếp quản từ Đạt — khớp `D6_draft_long.md` & `kCategoryPrefixes` cho `Trie`):** `DataGenerator` (`10k/50k/100k`) + `viz/index.html` Visualization + `D9_DSA` + điều phối Debug Log (`D5`). | Khác hoàn toàn tra cứu chính xác `MC1`: xử lý khớp tiền tố (*prefix matching*) và cơ chế thông báo sự kiện bất đồng bộ về mặt tách lớp (*decoupled events*). |
| **SR5** | **Đạt** | **Theo dõi nhật ký $K$ biến động kho gần nhất có giới hạn dung lượng & khởi tạo chính sách từ file cấu hình:** Hệ thống luôn giữ danh sách đúng $K$ lượt nhập/xuất gần nhất (lượt mới nhất tự động thay thế lượt cũ nhất khi đầy) để kiểm toán nhanh; các quy tắc tính phí/khuyến mãi được nạp từ file cấu hình mà phần xử lý đơn không cần biết chi tiết loại quy tắc. | • **OOP:** `PolicyFactory` (Factory nạp từ config) + `CsvStorage` & `FileAuditLogger` (RAII mở/đóng file) + `SystemClock` + Fakes.<br>• **DSA:** `CircularBuffer<T>` tự cài (mảng động vòng + **Rule of Five** — *không phải LRU Cache!*). *(Bộ `DataGenerator` & `viz/index.html` do Đạt khởi tạo, đã chuyển giao Long tiếp quản duy trì & bảo vệ.)* | Khác LRU Cache (DSA Mục 18): đây là cửa sổ FIFO cố định theo thứ tự thời gian nhập/xuất thuần túy, không có thao tác truy cập ngẫu nhiên để đẩy lên đầu. |

---

## 3. Ma trận Phân công Đồng đều 5 Thành viên

> **Cam kết công bằng tuyệt đối:** Mỗi người trong 5 thành viên đều có: **(1)** 1 yêu cầu tự chọn (`SR1`–`SR5`), **(2)** 1–2 class OOP có invariant/lifecycle không tầm thường, **(3)** 1 CTDL tự cài từ đầu với Rule of Five + unit test riêng, **(4)** phần biện minh đứng tên trong cả `D3_OOP` và `D3_DSA`, **(5)** bài Critique/Review chéo `D6`, và **(6)** câu trả lời cá nhân độc lập ở `D8`.
>
> **Cập nhật Tái cân bằng Tối ưu — Khớp Liên kết Code & Review `D6` (Giữ nguyên lịch sử Git trung thực):**
> - **Hân → Được** (`+442` dòng mã + 1 ngữ cảnh ngôn ngữ + điều phối AI-Audit): Chuyển giao **tiếp quản duy trì & bảo vệ** `translation_python/` (`money.py`, `policies.py`, `test_contracts.py` — 442 dòng), bảng so sánh ngữ nghĩa C++17 ↔ Python 3.12+ (`D3_OOP` Mục 7), `pytest`/`mypy --strict`, và điều phối **AI-Audit (`D7`)** cho cả OOP & DSA. *(Lý do tối ưu: Được là tác giả `Money.cpp` và đã review trọn gói `MC3`/Python của Hân trong `D6_draft_duoc.md`! Khởi tạo ban đầu bởi Hân.)*
> - **Đạt → Long** (`+970` dòng mã + đóng gói `D9_DSA` + điều phối Debug Log): Chuyển giao **tiếp quản duy trì & bảo vệ** `benchmarks/DataGenerator.{hpp,cpp}` (206 dòng), `viz/index.html` (764 dòng), đóng gói **`D9_DSA`**, và điều phối **Nhật ký Debug (`D5`)**. *(Lý do tối ưu: Long đã review trọn gói code & benchmark của Đạt trong `D6_draft_long.md`, và `DataGenerator` sinh trực tiếp `kCategoryPrefixes` cho `Trie` của Long! Khởi tạo ban đầu bởi Đạt.)*
> - **Khối lượng & độ khó ước tính Trước → Sau (tổng prod + test/bench):** **Hào** `3,732` (`9.5/10`, Lead/tích hợp) · **Đạt** `3,914 → ~2,944` (`8.0/10`) · **Được** `2,355 → ~2,797` (`8.2/10`) · **Long** `1,499 → ~2,469` (`8.1/10`) · **Hân** `2,842 → ~2,400` (`8.2/10`). *(Chênh lệch độ khó 4 bạn chỉ **0.2 điểm**!)*
> - **Quy tắc liêm chính Git:** Không xóa/giả mạo tác giả commit ban đầu của Hân hay Đạt; **Được** (`feat/duoc-takeover-python`) và **Long** (`feat/long-takeover-viz`) mỗi bạn mở 1 PR xác minh tiếp quản sạch để `git log` phản ánh đúng trách nhiệm bảo vệ.
> - **Hướng dẫn thao tác từng bước cho cả nhóm:** Xem [docs/meetings/HANDOFF_GUIDE_REBALANCE.md](docs/meetings/HANDOFF_GUIDE_REBALANCE.md).

| Thành viên | Vai trò chính | SR sở hữu | Phần OOP (`src/domain/`, `infrastructure/`, `translation_python/`) | Phần DSA (`src/dsa/`, `benchmarks/`, `viz/`) | Nhiệm vụ Thiết kế (`D3_OOP` & `D3_DSA`) | Báo cáo & Trách nhiệm riêng |
| :--- | :--- | :---: | :--- | :--- | :--- | :--- |
| **Hào** *(Nhóm trưởng)* | Kiến trúc sư Hệ thống, Tích hợp 3 tầng & Điều phối Đơn hàng | **SR1** | `Order` (State machine bất biến sau khi giao/hủy), `StockReservation` (vòng đời giữ chỗ MC2, `std::unique_ptr` vs observer), `OrderService`, `UndoCommand` (SR1) | • `src/dsa/IndexedHeap.hpp` (`template<typename K, typename V, typename Compare>`, **Rule of Five**, giải quyết **DSA-Conflict** bằng đồng bộ `HashTable` + `BinaryHeap`)<br>• `src/dsa/DualStack.hpp` (SR1)<br>• Bộ interface kết nối `Domain ↔ DSA` | • **OOP:** P1–P5 cho `Order`, `StockReservation`, `OrderService`; **Ownership Map MC2**; Quyết định cạnh tranh #1 (*Sở hữu riêng + observer vs `shared_ptr` cho Reservation*)<br>• **DSA:** Q1–Q4 cho `MC2a` (Ưu tiên đơn gấp) & **Xung đột Mục 5.4** | • Chủ trì `README.md`, `CMakePresets.json`, GitHub CI, `src/main.cpp` (Composition Root)<br>• Viết **Lifetime Log MC2** (`D5_OOP`)<br>• Soát tổng thể `D9_OOP` |
| **Được** | Chuyên gia Thực thể Tồn kho, Value Objects, Python 3.12+ & Tra cứu MC1 | **SR2** | `Product`, `Inventory` (`physical >= reserved >= 0`), Value Objects (`Money`, `Sku`, `Quantity`) + bộ test vi phạm biên/âm tiền<br>• **Tiếp quản từ Hân:** **Bản dịch Python 3.12+** (`translation_python/{money,policies,test_contracts}.py` + `pytest` + `mypy --strict`, *khởi tạo bởi Hân*) | • `src/dsa/HashTable.hpp` (`template<typename K, typename V>`, Open Addressing Linear Probing + Tombstone, **Rule of Five**, load factor rehash)<br>• Đối soát trùng lặp lô nhập 100k bản ghi (SR2)<br>• Benchmark **MC1: `HashTable` vs Linear Scan** (10k / 50k / 100k) | • **OOP:** P1–P5 cho `Product`, `Inventory`, `Money`, `Sku`; Quyết định cạnh tranh #2 (*Value Object vs Entity cho `Money`/`Sku`*); **Bảng so sánh ngữ nghĩa C++17 ↔ Python 3.12+** *(tiếp quản từ Hân)*<br>• **DSA:** Q1–Q4 cho `MC1` (Tra cứu chính xác SKU/OrderId) & phân tích Tombstone degradation | • Chủ trì `D2_OOP` & `D2_DSA` (gộp biên tập sau khi cả 5 xong D1)<br>• Viết Benchmark Report MC1 (`D5_DSA`)<br>• **Tiếp quản từ Hân:** Điều phối biên bản **AI-Audit (`D7`)** cho OOP & DSA |
| **Hân** | Chuyên gia Đa hình MC3, Báo cáo SR3 & Giải thuật Khoảng/Bulk Load | **SR3** | `IPromotionPolicy`, `IShippingFeePolicy` + các lớp chiến lược cụ thể (`CappedPercentagePromo`, `VipTierPromo`, `ExpressShipping`, `TieredItemShipping`), `ReportExporter` (Template Method — SR3) | • `src/dsa/MergeSort.hpp` (`template<typename T, typename Comp>`)<br>• `src/dsa/BinarySearchRange.hpp` (truy vấn khoảng giá / khoảng ngày **MC2b**)<br>• `src/dsa/PrefixSum.hpp` (doanh thu đoạn $O(1)$)<br>• Benchmark **Bulk Load + Range Query + PrefixSum vs Linear Scan** (10k / 50k / 100k) | • **OOP:** P1–P5 cho hệ thống `Policy` & `ReportExporter`; Quyết định cạnh tranh #3 (*Composition + Strategy vs Kế thừa cho MC3*)<br>• **DSA:** Q1–Q4 cho `MC2b` (Range Query) & Giải thuật Bulk Load (Mục 6.3) | • Kiểm thử tính thay thế (Liskov) cho MC3<br>• Bảo vệ sâu 3 động cơ DSA (`MergeSort`, `BinarySearchRange`, `PrefixSum`)<br>• *(Đã bàn giao `translation_python/` & điều phối `AI-Audit` cho Được)* |
| **Long** | Chuyên gia Sự kiện Observer, Tìm kiếm Tiền tố, Visualization & Sanitizer | **SR4** | `IInventoryObserver`, `IOrderEventListener`, `LowStockAlertObserver`, `OrderLogObserver` + `FakeNotifier` (dùng thật trong test) | • `src/dsa/Trie.hpp` & `.cpp` (cây tiền tố động dùng `new`/`delete` cho `TrieNode`, **Rule of Five đầy đủ**, `pass_count`, xóa từ an toàn, DFS thu thập top-$K$ gợi ý từ điển)<br>• Unit test vòng đời `Trie` (copy/move/delete/ASan) + Benchmark Trie vs quét tiền tố tuyến tính (10k / 50k / 100k)<br>• **Tiếp quản từ Đạt:** `benchmarks/DataGenerator.{hpp,cpp}` & `viz/index.html` *(khởi tạo bởi Đạt)* | • **OOP:** P1–P5 cho hệ thống `Observer` & chứng minh khi nào không nên lạm dụng Observer; **Focused Class Diagram**<br>• **DSA:** Q1–Q4 cho `SR4` (Prefix Search: Trie vs Hash Table vs Sorted Array) + lý giải Visualization Mục 8 *(tiếp quản từ Đạt)* | • Chủ trì kiểm tra chéo **UBUNTU ASan/UBSan** hàng tuần cho toàn bộ test C++ (`D5_OOP`)<br>• Quản lý **Thẻ CRC** & đồng bộ sơ đồ khớp 100% code (`D3_OOP`)<br>• **Tiếp quản từ Đạt:** Điều phối **Nhật ký Debug (`D5`)** & đóng gói **`D9_DSA`** |
| **Đạt** | Chuyên gia Persistence RAII, PolicyFactory, Fakes & CircularBuffer | **SR5** | `IClock` (`SystemClock` & `FakeClock`), `IPersistence` (`CsvStorage` mở/đóng RAII), `IAuditLogger` (`FileAuditLogger` RAII), `PolicyFactory` (Registry Map — SR5), bộ Fakes (`InMemoryStorage`, `SpyLogger`) | • `src/dsa/CircularBuffer.hpp` (`template<typename T>`, mảng động **Rule of Five**, ghi đè FIFO dung lượng $K$, SR5)<br>• Benchmark `CircularBuffer` vs `vector::erase(begin)` (10k / 50k / 100k) | • **OOP:** P1–P5 cho `CsvStorage`, `FileAuditLogger`, `PolicyFactory`, `IClock` (DI & RAII kể cả khi có ngoại lệ)<br>• **DSA:** Q1–Q4 cho `SR5` (Cửa sổ nhật ký cố định: CircularBuffer vs LinkedList vs Dynamic Array) | • Chủ trì biên bản họp nhóm hàng tuần (`docs/meetings/`)<br>• Bảo vệ sâu RAII, `PolicyFactory` Registry, Fakes & `CircularBuffer<T>`<br>• *(Đã bàn giao `DataGenerator`, `viz/index.html`, Debug Log `D5` & `D9_DSA` cho Long)* |

### Vòng tròn Đánh giá chéo (`D6`) & Hiểu chéo (`D8`)
Để bảo đảm mọi người đều nắm vững thành phần của bạn cùng nhóm trước khi vấn đáp *(khớp 100% với các bản `D6_draft_*.md` đã nộp và cặp tiếp quản mới!)*:
- **Hào** review & nắm sâu phần của **Được** (`Product`/`Inventory`/`Money` + `HashTable<K, V>`)
- **Được** review & nắm sâu phần của **Hân** (`IPromotionPolicy`/`ReportExporter` + `translation_python/` tiếp quản + `MergeSort`/`RangeQuery`/`PrefixSum`)
- **Hân** review & nắm sâu phần của **Long** (`Observer` + `Trie`)
- **Long** review & nắm sâu phần của **Đạt** (`RAII CsvStorage`/`FakeClock`/`PolicyFactory` + `CircularBuffer<T>` + `DataGenerator`/`viz` tiếp quản)
- **Đạt** review & nắm sâu phần của **Hào** (`Order`/`StockReservation` + `IndexedHeap<K, V, Compare>`)

---

## 4. Kiến trúc Phòng thủ Mở rộng (DIP/OCP — đã lược bỏ Change Request Tuần 11)

> **Cập nhật phạm vi:** Theo xác nhận mới nhất, nhóm đã **lược bỏ Change Request** khỏi các mốc công việc bắt buộc. Tuy vậy, 3 lớp đệm kiến trúc DIP/OCP dưới đây vẫn được giữ nguyên làm **bằng chứng thiết kế mở** khi bảo vệ vấn đáp `D8` (ví dụ câu hỏi *"nếu đổi công thức ưu tiên hoặc thêm chính sách khuyến mãi thì sửa file nào?"*):

1. **Interface ngăn cách `Domain Core` ↔ `DSA Core` (`src/domain/ports/`):**
   - `OrderService` và `Inventory` chỉ gọi qua `IProductIndex`, `IOrderDispatchIndex`, `IOrderRangeQuery`, `IRevenueRangeQuery`.
   - Nếu cần thêm kiểu truy vấn mới trong tương lai (ví dụ: *"Tra cứu nhanh đơn theo `CustomerId`"*), nhóm **không sửa logic `Order`/`Product`** mà chỉ mở rộng thêm một Secondary Index dùng ngay template `HashTable<K, V>` hoặc `IndexedHeap<K, V, Compare>` có sẵn và nối trong `main.cpp`.
2. **Tách tiêu chí so sánh khỏi `IndexedHeap<K, V, Compare>`:**
   - Độ ưu tiên xử lý đơn được đóng gói qua Comparator/Policy truyền vào — đổi công thức xếp hạng ưu tiên không phải viết lại lõi Heap.
3. **Đa hình thuần cho chính sách tính toán (`IPromotionPolicy`, `IShippingFeePolicy`):**
   - Thêm loại khuyến mãi/phí ship mới chỉ là thêm 1 class mới cài đặt interface + đăng ký vào `PolicyFactory`, không sửa `Order::recalculateTotals()`.

---

## 5. Cấu trúc 2 Bộ Báo cáo Riêng (`docs/oop/` & `docs/dsa/`) & Nhịp Git

### 5.1 Tổ chức thư mục hồ sơ tách riêng theo yêu cầu thầy T-Bao
Cùng một repository mã nguồn C++17 & Python, nhưng thư mục `docs/` tách thành 2 nhánh báo cáo chuyên biệt theo đúng rubric của mỗi môn:

```text
docs/
├── state/                      # Bộ nhớ ngoài giữ context gọn (CONTEXT_INDEX, DECISIONS, PROGRESS)
├── meetings/                   # Biên bản họp ngắn hàng tuần (bằng chứng Mục 10)
├── oop/                        # BỘ BÁO CÁO RIÊNG CHO MÔN OOP (OOPR230279)
│   ├── D1_individual/          # D1_Hao.md, D1_Duoc.md, D1_Han.md, D1_Long.md, D1_Dat.md (<= 1 trang/người)
│   ├── D2_oop_requirements.md  # MC1–MC3, SR1–SR5 (bằng ngôn ngữ nghiệp vụ), biên bản hợp nhất
│   ├── D3_oop_design_dossier.md# Thẻ CRC, Invariants, Class Diagram, Ownership Map, P1–P5, 3 Quyết định cạnh tranh, Python semantic table
│   ├── D5_oop_evidence.md      # Kết quả test vi phạm/fake, log biên dịch -Wall -Wextra, log ASan/UBSan, Lifetime Log MC2, Debug Log OOP
│   ├── D6_oop_eval_refactor.md # 5 Critique (<=0.5 trang), 5 Refactor có test, Báo cáo tác động CR Tuần 11
│   ├── D7_oop_ai_reflection/   # AI-Audit OOP (4 nhóm lỗi OOP) + 5 file D7 cá nhân góc nhìn OOP
│   └── D9_oop_submission_guide.md
└── dsa/                        # BỘ BÁO CÁO RIÊNG CHO MÔN DSA (DASA230179)
    ├── D1_individual/          # D1_Hao.md, D1_Duoc.md, D1_Han.md, D1_Long.md, D1_Dat.md (<= 1 trang/người)
    ├── D2_dsa_requirements.md  # MC1–MC2, SR1–SR5 (mô hình Input/Output/Constraint/Edge-case), cặp xung đột
    ├── D3_dsa_design_dossier.md# Bảng 7 tiêu chí & Q1–Q4 cho từng yêu cầu, giải pháp IndexedHeap cho xung đột, Phương án bị loại, Kiến trúc 3 tầng & Visualization
    ├── D5_dsa_evidence.md      # Unit test Rule of Five & edge cases, Debug Log DSA, Benchmark 10k vs 100k+ vs Linear Scan
    ├── D6_dsa_peer_review.md   # 5 Peer Technical Review (<= 0.5 trang/người) về code CTDL của bạn
    ├── D7_dsa_ai_reflection/   # AI-Audit DSA (giả định ẩn/Big-O/edge case) + 5 file D7 cá nhân góc nhìn DSA
    └── D9_dsa_submission_guide.md
```

### 5.2 Nhịp làm việc hàng tuần chuẩn cho 5 người
- **Thứ 2 – Thứ 5:** Code/viết tài liệu trên nhánh cá nhân (`feat/hao-*`, `feat/duoc-*`, `feat/han-*`, `feat/long-*`, `feat/dat-*`).
- **Thứ 6 (trước 22:00) — Hạn nội bộ:** Tất cả mở Pull Request vào `main` kèm unit test.
- **Thứ 7:** Vòng tròn review chéo PR (`Hào → Được → Hân → Long → Đạt → Hào`), chạy CI Ubuntu ASan/UBSan; họp nhóm online 30 phút (ghi biên bản ngắn vào `docs/meetings/week_XX.md`).
- **Chủ nhật (trước 20:00) — Hạn chốt tuần:** Merge sạch vào `main`, cập nhật `docs/state/PROGRESS.md` và sẵn sàng nộp thầy nếu tuần đó có mốc chính thức.

---

## 6. Lịch trình & Thời gian Nộp Nội dung Chi tiết Theo Từng Tuần (Tuần 3 → Tuần 15)

> **Chiến lược Hoàn thành sớm:** Hoàn tất phần lõi code + test + benchmark thử nghiệm ngay tại **Tuần 10** (sớm 2 tuần so với mốc Implement Tuần 12) để dành **Tuần 11–13** xử lý trọn vẹn Change Request, tối ưu và **Tuần 14–15** tập trung luyện bảo vệ vấn đáp không AI.

---

### TUẦN 3 (Tuần hiện tại): Khởi động, Hạ tầng & Bắt đầu Conceive
- **Mốc thầy T-Bao:** Thành lập nhóm 5 người; duyệt lĩnh vực *Kho hàng & Xử lý Đơn hàng TMĐT* (**Đã xong**).
- **Hạn nội bộ:** Chủ nhật cuối Tuần 3 (20:00) — Xong hạ tầng Git/Ubuntu & bản nháp D1 cá nhân.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 3 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Khởi tạo Git repo, `.gitignore` (loại PDF 174MB & `build/`), `CMakeLists.txt`, `CMakePresets.json`, root `GEMINI.md`, `.agents/`, CI `ubuntu-latest`; tự viết nháp `D1` cá nhân | Repo skeleton + `docs/*/D1_individual/D1_Hao.md` | CI chạy pass trên GitHub; 4 bạn clone và build thử thành công |
| **Được** | Cài đặt môi trường Windows + Ubuntu ASan; tự viết độc lập bài đọc-hiểu `D1_OOP` & `D1_DSA` (không bàn bạc thiết kế trước!) | `D1_Duoc.md` (OOP & DSA) <= 1 trang/bản | Không nhắc tên class/pattern/CTDL; nêu >= 3 edge cases & bất biến |
| **Hân** | Cài `Python 3.12+`, `pytest`, `mypy`; tự viết độc lập `D1_OOP` & `D1_DSA`; tạo template chuẩn cho `docs/oop/` & `docs/dsa/` | `D1_Han.md` (OOP & DSA) <= 1 trang/bản | Nêu rõ ràng buộc nghiệp vụ & biến thể chính sách bằng lời khách hàng |
| **Long** | Kiểm thử cài `g++` + `-fsanitize=address,undefined` trên Ubuntu xác nhận chạy sạch; tự viết độc lập `D1_OOP` & `D1_DSA` | `D1_Long.md` (OOP & DSA) <= 1 trang/bản | Nêu được bài toán tìm kiếm gợi ý & cảnh báo sự kiện bằng ngôn ngữ khách hàng |
| **Đạt** | Cài `pymupdf` chạy script trích mục lục `GiaoTrinhDSA.pdf` -> `docs/references/dsa_chapters_index.md`; tạo `docs/meetings/week_03.md`; tự viết độc lập `D1_OOP` & `D1_DSA` | `D1_Dat.md` (OOP & DSA) + `dsa_chapters_index.md` | File mục lục < 150 dòng; tuyệt đối không ai đọc D1 của nhau trước khi nộp |

---

### TUẦN 4: Kết thúc Conceive OOP — Nộp `D1_OOP` & `D2_OOP`
- **Mốc thầy T-Bao:** **Hạn chính thức nộp `D1_OOP` và `D2_OOP`** (OOP Tuần 4 — có đủ 5 yêu cầu tự chọn kèm lý do & chủ sở hữu).
- **Hạn nội bộ:** Thứ 6 Tuần 4 (22:00) chốt `D2_OOP` và nháp `D2_DSA`.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 4 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Nộp chính thức `D1_OOP` trước buổi họp đầu tiên; chủ trì họp nhóm thống nhất ranh giới domain; viết phần `MC2` & `SR1` trong `D2_OOP` & nháp `D2_DSA` | `docs/oop/D1_individual/D1_Hao.md`, `D2_oop_requirements.md` | `D1` nộp trước timestamp họp nhóm; `D2` mô tả thuần nghiệp vụ |
| **Được** | Nộp `D1_OOP`; biên tập chính toàn bộ **`D2_oop_requirements.md`** (người dùng, kịch bản, điều "không bao giờ được sai", ánh xạ `MC1` & `SR2`) | `docs/oop/D2_oop_requirements.md` | Đạt Rubric A 4/4: edge case tìm ra trước khi bàn đến bất kỳ class nào |
| **Hân** | Nộp `D1_OOP`; hoàn thiện phần `MC3` & `SR3` trong `D2_OOP`; kiểm tra đối chiếu 5 `SR` đảm bảo không lặp `MC1–MC3` | Mục `MC3`, `SR3` trong `D2_oop_requirements.md` | 5 `SR` khác biệt rõ ràng, có tên 5 chủ sở hữu tương ứng |
| **Long** | Nộp `D1_OOP`; viết phần `SR4` và kiểm tra chéo danh sách điều "không bao giờ được sai" / kịch bản biên cho `D2_OOP` | Mục `SR4` + Bảng Edge Cases trong `D2_OOP` | Toàn bộ 5 thành viên review & ký tên thống nhất trước khi nộp thầy |
| **Đạt** | Nộp `D1_OOP`; viết phần `SR5` & liệt kê phụ thuộc bên ngoài (đồng hồ, file lưu trữ, log) bằng ngôn ngữ nghiệp vụ trong `D2_OOP`; ghi biên bản họp Tuần 4 | Mục `SR5` trong `D2_OOP` + `docs/meetings/week_04.md` | Gói `D1_OOP` + `D2_OOP` nộp đúng hạn Tuần 4 |

---

### TUẦN 5: Kết thúc Conceive DSA — Nộp `D1_DSA` & `D2_DSA` + Thiết kế Interface Biên
- **Mốc thầy T-Bao:** **Hạn chính thức nộp `D1_DSA` & `D2_DSA`** (DSA Ngày 5 — xác nhận `MC1`, `MC2`, 5 `SR` và cặp xung đột thật).
- **Hạn nội bộ:** Thứ 6 Tuần 5 (22:00) chốt `D2_DSA` & bộ Pure Abstract Interfaces (`src/domain/ports/`).

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 5 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Nộp `D1_DSA`; mô tả cặp yêu cầu xung đột thật (*ưu tiên đơn gấp + hủy/đổi ưu tiên theo ID bất kỳ*) trong `D2_DSA`; thiết kế interface biên `Domain ↔ DSA` (`IProductIndex`, `IOrderDispatchIndex`...) | `src/domain/ports/*.hpp` + Mục Xung đột `D2_DSA` | Interface compile sạch `-Wall -Wextra`; không lộ chi tiết CTDL vào domain |
| **Được** | Nộp `D1_DSA`; biên tập chính **`D2_dsa_requirements.md`** (Input/Output/Ràng buộc/Edge case cho `MC1`, `SR2`, quy mô dự kiến 10k–100k bản ghi) | `docs/dsa/D2_dsa_requirements.md` | Đạt Rubric A 4/4 DSA: 0 tên CTDL, 0 dính Graph/DP/Shortest Path |
| **Hân** | Nộp `D1_DSA`; viết đặc tả nghiệp vụ `MC2b` & `SR3` trong `D2_DSA`; phác thảo hợp đồng 3–4 class chuẩn bị dịch Python | Mục `MC2b`, `SR3` trong `D2_DSA` | Rõ Input/Output & tiêu chí đúng đắn cho truy vấn khoảng & doanh thu |
| **Long** | Nộp `D1_DSA`; viết đặc tả `SR4` trong `D2_DSA`; kiểm tra chéo đảm bảo `D2_DSA` không trùng ý hay chép từ ví dụ LRU Cache | Mục `SR4` trong `D2_DSA` | Đạt đủ 3 điều kiện hợp lệ ở DSA Mục 5.2 |
| **Đạt** | Nộp `D1_DSA`; viết đặc tả `SR5` trong `D2_DSA`; thiết kế interface `IPersistence`, `IClock`, `IAuditLogger`; ghi biên bản Tuần 5 | `src/domain/ports/` (infra ports) + `D2_DSA` + `week_05.md` | Nộp `D1_DSA` + `D2_DSA` đúng hạn Ngày 5 |

---

### TUẦN 6: Thiết kế Sâu P1–P5 (OOP) & Q1–Q4 (DSA) + Skeleton Code
- **Mốc thầy T-Bao:** Giai đoạn Design liên tục theo tiến độ chương (DSA Ngày 5 → 12).
- **Hạn nội bộ:** Thứ 7 Tuần 6 — Mọi thành viên nộp xong phân tích P1–P5 & Q1–Q4 cho phần của mình để ghép vào nháp `D3`.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 6 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Viết P1–P5 cho `Order`, `StockReservation`, `OrderService`; vẽ nháp **Ownership Map MC2**; viết Q1–Q4 + bảng 7 tiêu chí cho `IndexedHeap<K, V, Compare>` & `DualStack` | `docs/oop/D3_draft_hao.md`, `docs/dsa/D3_draft_hao.md` | Nêu rõ invariant từng trạng thái đơn, trade-off & điều kiện sai đi |
| **Được** | Viết P1–P5 cho `Product`, `Inventory`, `Money`, `Sku`; viết Q1–Q4 + bảng 7 tiêu chí cho `HashTable<K, V>` (so sánh Linear Probing vs Chaining vs Balanced BST) & cài skeleton `Money`/`Sku` | `docs/oop/D3_draft_duoc.md`, `docs/dsa/D3_draft_duoc.md`, `src/domain/Money.hpp` | Value Object `Money`/`Sku` có `==`/`!=` đúng ngữ nghĩa & test cơ bản |
| **Hân** | Viết P1–P5 cho `IPromotionPolicy`, `IShippingFeePolicy`, `ReportExporter`; viết Q1–Q4 cho `MergeSort` + `BinarySearchRange` + `PrefixSum`; thiết lập khung `translation_python/` | `docs/oop/D3_draft_han.md`, `docs/dsa/D3_draft_han.md`, `translation_python/` | Có bảng so sánh phương án Composition+Strategy vs Inheritance |
| **Long** | Viết P1–P5 cho hệ thống `Observer`; viết Q1–Q4 cho `Trie` (so sánh Trie vs HashTable vs SortedArray cho prefix); khởi tạo file Mermaid **Focused Class Diagram** | `docs/oop/D3_draft_long.md`, `docs/dsa/D3_draft_long.md`, `docs/oop/diagrams/` | Phân tích rõ vấn đề trước khi gọi tên `Observer` & `Trie` |
| **Đạt** | Viết P1–P5 cho `CsvStorage`, `FileAuditLogger`, `PolicyFactory`, `IClock`; viết Q1–Q4 cho `CircularBuffer<T>` (chứng minh không phải LRU Cache); thiết kế format file CSV/JSON chuẩn | `docs/oop/D3_draft_dat.md`, `docs/dsa/D3_draft_dat.md`, `data/sample_schema.csv` | Rõ cơ chế RAII đóng file khi ngoại lệ và ranh giới Persistence |

---

### TUẦN 7: Nộp Nháp `D3_OOP` (Cam kết & Sở hữu) + Cột mốc Implement DSA Ngày 7
- **Mốc thầy T-Bao:**
  - **OOP Tuần 7:** Nộp bản nháp phần cam kết (invariants) & sở hữu của `D3_OOP` (Ownership Map MC2).
  - **DSA Ngày 7:** MC1 & MC2 chạy được + đã có khung tầng Persistence.
- **Hạn nội bộ:** Thứ 6 Tuần 7 (22:00) — Cả 2 mục OOP & DSA chạy pass CI.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 7 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Tổng hợp bản nháp **`D3_oop_design_dossier.md`** (phần Invariant + Ownership Map MC2) để nộp; cài `Order`, `StockReservation` (với `unique_ptr`/observer) & lõi `IndexedHeap` (MC2a) chạy được | `docs/oop/D3_oop_design_dossier.md`, `src/domain/Order.*`, `src/dsa/IndexedHeap.hpp` | `Order` chặn toàn bộ chuyển trạng thái sai; `IndexedHeap` push/pop đúng |
| **Được** | Cài xong **`HashTable<K, V>`** (`template`, Linear Probing + Tombstone + Rehash + **Rule of Five**) & `Product`/`Inventory` chạy được **DSA MC1** | `src/dsa/HashTable.hpp`, `src/domain/Product.*`, `Inventory.*` | Tra cứu chính xác 10.000+ SKU chạy mượt; compile 0 warning |
| **Hân** | Cài xong **`MergeSort<T, Comp>`** & **`BinarySearchRange`** phục vụ **DSA MC2b** (lọc khoảng giá/thời gian) + triển khai `IPromotionPolicy` cơ bản | `src/dsa/MergeSort.hpp`, `BinarySearchRange.hpp`, `src/domain/Policy.*` | Sắp xếp ổn định, lọc khoảng chính xác các biên đóng/mở |
| **Long** | Tổng hợp **Thẻ CRC** cho toàn bộ class quan trọng trong nháp `D3_OOP`; bắt đầu cài `TrieNode` + `Trie` (constructor/destructor/insert/search) | `docs/oop/crc_cards.md`, `src/dsa/Trie.*` | Mỗi class trong CRC có invariant ở đầu file `.hpp` |
| **Đạt** | Cài xong **khung Persistence `CsvStorage` (RAII)** nạp/lưu dữ liệu + `FileAuditLogger` (RAII) đạt mốc **DSA Ngày 7**; cài skeleton `CircularBuffer<T>` | `src/infrastructure/CsvStorage.*`, `FileAuditLogger.*`, `src/dsa/CircularBuffer.hpp` | Mở/đóng file bằng RAII, Persistence 0 chứa logic truy vấn |

---

### TUẦN 8: Design Review OOP (Mốc Object-Based) & Unit Test Rule of Five
- **Mốc thầy T-Bao:** **OOP Tuần 8 (Design Review & Mốc "Object-Based")** — Thẻ CRC, Focused Class Diagram, review chéo trên lớp (hệ thống thiết kế được trước khi dùng kế thừa/đa hình).
- **Hạn nội bộ:** Thứ 6 Tuần 8 (22:00) — Sơ đồ khớp code + bộ test Rule of Five chạy sạch ASan.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 8 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Hoàn thiện tài liệu review chéo cho mốc **Object-Based**; viết bộ **Unit Test Rule of Five** (copy ctor, copy assign, move ctor, move assign, self-assign, destruction) cho `IndexedHeap` & `DualStack` | `tests/dsa/test_indexed_heap_ro5.cpp`, `test_dual_stack.cpp` | Test chạy sạch `-fsanitize=address,undefined` trên Ubuntu (0 leak) |
| **Được** | Viết bộ **Unit Test Invariant & Vi phạm** cho `Product`, `Inventory`, `Money`, `Sku` + **Unit Test Rule of Five & Tombstone** cho `HashTable<K, V>` | `tests/oop/test_inventory_invariants.cpp`, `tests/dsa/test_hashtable_ro5.cpp` | Test đủ case hợp lệ, biên (= 0), cố tình vi phạm (âm tiền, xuất quá tồn) |
| **Hân** | Cập nhật mục Thiết kế Cạnh tranh vào nháp `D3_OOP`; viết Unit Test cho `MergeSort` (tính ổn định, mảng rỗng/1 phần tử/đã sort ngược) & `BinarySearchRange` | `tests/dsa/test_sort_range.cpp` | Độ phủ 100% edge cases khoảng rỗng, trùng khóa |
| **Long** | Hoàn thiện **Focused Class Diagram** & **Thẻ CRC** bản Review Tuần 8 khớp 100% với code Object-Based hiện tại; viết test Rule of Five cho `Trie` | `docs/oop/diagrams/class_diagram.mmd`, `tests/dsa/test_trie_ro5.cpp` | Sơ đồ khớp từng tên class & quan hệ trong `src/` |
| **Đạt** | Viết Unit Test **RAII kể cả khi ném ngoại lệ** cho `CsvStorage` & `FileAuditLogger` + Unit Test **Rule of Five** cho `CircularBuffer<T>` (wrap-around, đầy ghi đè) | `tests/oop/test_raii_storage.cpp`, `tests/dsa/test_circular_buffer_ro5.cpp` | Chứng minh file handle tự đóng khi có exception; 0 leak trên Ubuntu |

---

### TUẦN 9: Vertical Slice OOP & Hoàn thiện Bộ CTDL Trọng tâm DSA
- **Mốc thầy T-Bao:** **OOP Tuần 9 (Vertical Slice)** — 1 kịch bản chạy trọn 3 tầng; MC1 & MC2 chạy được và có test; có >= 1 fake viết tay.
- **Hạn nội bộ:** Thứ 6 Tuần 9 (22:00) — Vertical Slice chạy mượt + trọn vẹn `IndexedHeap` (DSA-Conflict) & `Trie`.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 9 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Nối trọn luồng **Vertical Slice** qua `Presentation -> OrderService/Inventory -> IndexedHeap/HashTable -> CsvStorage`; hoàn thiện đồng bộ `HashTable` bên trong `IndexedHeap` (`updatePriority` / `removeByKey` trong $O(\log N)$) + test **Lifetime Log MC2** | `src/main.cpp`, `src/presentation/`, `tests/oop/test_lifecycle_mc2.cpp` | Kịch bản tạo đơn → giữ chỗ → hết hạn/hủy chạy xuyên 3 tầng & in Lifetime Log |
| **Được** | Hoàn thiện Adapter `ProductHashIndex : public IProductIndex` nối `HashTable<K, V>` vào Domain Core; viết test đối soát trùng lặp lô hàng (SR2) | `src/dsa/adapters/ProductHashIndex.hpp`, `tests/dsa/test_batch_dedup.cpp` | `Domain` gọi qua `IProductIndex`, chạy test với In-Memory Fake được |
| **Hân** | Hoàn thiện `PrefixSum` (SR3) & `ReportExporter` (Template Method); bắt đầu triển khai đầy đủ họ đa hình `IPromotionPolicy` & `IShippingFeePolicy` (MC3) | `src/dsa/PrefixSum.hpp`, `src/domain/ReportExporter.*`, `tests/oop/test_mc3_policies.cpp` | Thêm policy mới không sửa `Order`; không dùng `switch`/`dynamic_cast` |
| **Long** | Hoàn thiện **`Trie`** (hỗ trợ `pass_count`, `remove` an toàn, gợi ý top-$K$ từ điển SR4) + cài xong hệ thống `Observer` (SR4) + `FakeNotifier` | `src/dsa/Trie.*`, `src/domain/Observers.*`, `tests/fakes/FakeNotifier.hpp` | Test chứng minh Observer nhận thông báo qua fake mà không đụng I/O thật |
| **Đạt** | Hoàn thiện **`FakeClock`**, **`InMemoryStorage`**, **`SpyLogger`** và kết nối dùng thật trong test kịch bản giữ chỗ quá hạn 15 phút (MC2) & `PolicyFactory` (SR5) | `tests/fakes/*`, `tests/oop/test_reservation_expiry_fake.cpp`, `src/domain/PolicyFactory.*` | Chứng minh fake chạy thật trong test, không phải "fake để trưng" |

---

### TUẦN 10 (Cột mốc Sớm — Early Core Freeze): Hoàn thành Toàn bộ Lõi, Python & Benchmark Thử nghiệm
- **Mốc chiến lược nội bộ:** **Đóng băng toàn bộ tính năng lõi (sớm hơn hạn Implement của thầy 2 tuần!)** để Tuần 11–13 rảnh tay xử lý Change Request, Refactor và tối ưu.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 10 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Rà soát tổng thể 3 tầng (0 `new`/`delete` ở `domain/`, 0 `#include` I/O ở `domain/`); hoàn thiện CLI demo đầy đủ MC1–MC3 + SR1–SR5; chạy Benchmark thử `IndexedHeap` (update/pop 100k đơn) | `src/presentation/CliApp.*`, `benchmarks/bench_heap.cpp` | Toàn bộ test suite C++ xanh trên cả Windows & Ubuntu ASan/UBSan |
| **Được** | Chạy Benchmark thử lần 1 cho **MC1 (`HashTable` vs Linear Scan)** ở mốc **10k / 50k / 100k** bản ghi; *(tiếp quản từ Hân)* duy trì **Bản dịch Python 3.12+** (`pytest` + `mypy --strict` + Bảng so sánh ngữ nghĩa) | `benchmarks/bench_lookup.cpp`, `translation_python/*`, `docs/oop/D3_oop_design_dossier.md` (Mục 7), `artifacts/benchmarks/mc1_results.json` | Tỉ lệ tăng thời gian 10k → 50k → 100k khớp lý thuyết $O(1)$ vs $O(N)$; `pytest`/`unittest` & `mypy --strict` pass 100% |
| **Hân** | Chốt `MC3` (`IPromotionPolicy`/`IShippingFeePolicy`), `ReportExporter` (`SR3`) & 3 engine `MergeSort`/`BinarySearchRange`/`PrefixSum`; bàn giao khung `translation_python/` cho Được tiếp quản | `src/domain/PricingPolicies.*`, `ReportExporter.*`, `src/dsa/{MergeSort,BinarySearchRange,PrefixSum}.hpp` | CTest `MC3`/`MC2b`/`SR3` xanh 100% |
| **Long** | Chạy Benchmark thử `Trie` (10k / 50k / 100k SKU tiền tố) vs quét tuyến tính; kiểm toán chéo bằng Ubuntu ASan/UBSan; *(tiếp quản từ Đạt)* kiểm chứng `DataGenerator` & bản nháp **`viz/index.html`**; ghi nhận bug/bottleneck cho **Nhật ký Debug** | `benchmarks/bench_trie.cpp`, `benchmarks/DataGenerator.*`, `viz/index.html`, `artifacts/logs/asan_week10.txt` | 0 cảnh báo `-Wall -Wextra`, 0 leak/UB trên Ubuntu; `viz/index.html` mở offline mượt |
| **Đạt** | Chốt `CsvStorage`/`FileAuditLogger` (RAII), `PolicyFactory` Registry (`SR5`), bộ 3 Fakes & `CircularBuffer<T>` Ro5 + Benchmark `10k / 50k / 100k`; bàn giao `DataGenerator` & `viz/index.html` cho Long tiếp quản | `src/infrastructure/*`, `src/domain/PolicyFactory.*`, `src/dsa/CircularBuffer.hpp`, `benchmarks/bench_circular_buffer.cpp` | `activeOpenHandles() == 0`; `test_circular_buffer_ro5` xanh 100% |

---

### TUẦN 11: Bàn giao Tái cân bằng & Kiểm chứng Đủ 3 Mốc Benchmark (`10k / 50k / 100k`)
- **Cập nhật phạm vi:** Đã **lược bỏ Change Request** khỏi công việc bắt buộc của nhóm. Trọng tâm Tuần 11 chuyển sang hoàn tất **bàn giao PR tái cân bằng tối ưu (`Hân → Được`, `Đạt → Long`)** và đối soát đủ **3 mốc `10k / 50k / 100k`**.
- **Hạn nội bộ:** Thứ 6 Tuần 11 (22:00) — Hai PR bàn giao được review & merge sạch.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 11 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Rà soát tích hợp 3 tầng sau tái cân bằng; xác nhận `domain_boundary_guard.py` (`0 violations`) & 14/14 CTest xanh trên `main` | `docs/state/PROGRESS.md` + CI `ubuntu-latest` | Toàn bộ build Debug & Release `-Werror` 0 warning |
| **Được** | **PR bàn giao (`Hân → Được`):** Xác minh tiếp quản `translation_python/` (`pytest`/`mypy --strict`) & tiếp quản điều phối `AI-Audit` (`D7`) *(đã hoàn tất `D6_draft_duoc.md`, `D7_Duoc.md`, `DBG-OOP-05`)* | `translation_python/*`, `docs/*/D7_*_ai_reflection/ai_audit_group.md` | PR có commit xác minh của Được; `pytest` & `mypy --strict` pass 100% |
| **Hân** | Hỗ trợ chuyển giao kiến thức `translation_python/` & `AI-Audit` cho Được; rà soát lại `MC2b` / `SR3` benchmark `10k / 50k / 100k` | `docs/dsa/D5_dsa_evidence.md` (phần `MC2b`/`SR3`) | Được nắm chắc hợp đồng Python trước buổi bảo vệ |
| **Long** | **PR bàn giao (`Đạt → Long`):** Rà soát/xác minh tiếp quản `benchmarks/DataGenerator.*` & `viz/index.html` cho đủ 3 mốc **`10k / 50k / 100k`** | `benchmarks/DataGenerator.*`, `viz/index.html` | PR có commit xác minh của Long; `viz/index.html` mở offline hiển thị đủ 6 datasets |
| **Đạt** | Hỗ trợ chuyển giao `DataGenerator` / `viz/index.html` / `D9_DSA` cho Long *(đã hoàn tất `D6_draft_dat.md`, tick `[x]` `D2` đủ `5/5` & lưu ảnh CI Ubuntu 14/14)* | `docs/{oop,dsa}/images/ubuntu_ci_14_of_14.png` | Hoàn tất toàn bộ phần cá nhân trên `main` |

---

### TUẦN 12: Implement Cuối, Xác nhận Quy mô Benchmark (`10k / 50k / 100k`) & Đông băng Mã nguồn
- **Mốc thầy T-Bao:**
  - **OOP Tuần 12:** Hoàn tất toàn bộ cài đặt (MC1–MC3, SR1–SR5, bản dịch Python); test chạy sạch dưới Sanitizer.
  - **DSA Ngày 12:** Hoàn tất code + giải pháp xung đột + **xác nhận mục tiêu quy mô benchmark (`10k / 50k / 100k`)**.
- **Hạn nội bộ:** Thứ 6 Tuần 12 (22:00) — **Feature Freeze tuyệt đối** mã nguồn C++ & Python.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 12 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Chốt bản cuối **Lifetime Log MC2** (tạo, chuyển giao, hủy đối tượng khớp Ownership Map); phối hợp thầy T-Bao xác nhận mốc quy mô benchmark **`10k / 50k / 100k`** | `docs/oop/D5_draft_hao.md`, `D5_oop_evidence.md` | Log khớp từng dòng với sơ đồ sở hữu |
| **Được** | Chốt số liệu Benchmark **`-O2 -DNDEBUG`** cho `MC1` (`HashTable` vs Linear Scan) ở **`10k / 50k / 100k`**; *(tiếp quản từ Hân)* chốt bản dịch **Python 3.12+** (`pytest` + `mypy --strict`) | `docs/dsa/D5_dsa_evidence.md`, `translation_python/` | Số liệu chạy thật 100%, checksum MATCH; Python đồng nhất 100% hợp đồng C++ |
| **Hân** | Chốt số liệu Benchmark `MC2b` (`MergeSort` + `BinarySearchRange`) & `SR3` (`PrefixSum`) ở **`10k / 50k / 100k`** | `docs/dsa/D5_dsa_evidence.md` (phần `MC2b`/`SR3`) | Số liệu thực đo khớp Big-O, checksum MATCH 100% |
| **Long** | Chốt log cuối cùng: build `-std=c++17 -Wall -Wextra -Werror` & chạy toàn bộ 14/14 test trên **Ubuntu `-fsanitize=address,undefined`**; *(tiếp quản từ Đạt)* tổng hợp **Nhật ký Debug (`D5`)** toàn nhóm & hoàn thiện bản cuối `viz/index.html` | `docs/oop/D5_oop_evidence.md`, `docs/dsa/D5_dsa_evidence.md`, `viz/index.html` | 0 warning, 0 leak, 0 UAF, 0 UB; `viz/` offline hiển thị đủ 6 datasets |
| **Đạt** | Chốt bằng chứng RAII `CsvStorage`/`FileAuditLogger`, Fakes (`test_reservation_expiry_fake`) & Benchmark `SR5` (`CircularBuffer<T>`) ở **`10k / 50k / 100k`**; tổng hợp biên bản họp nhóm | `docs/oop/D5_oop_evidence.md`, `docs/dsa/D5_dsa_evidence.md`, `docs/meetings/` | `activeOpenHandles() == 0`; `10,204/10,204` PASS |

---

### TUẦN 13: Evaluate / Refactor — Nộp Chính thức `D3` & `D6` (Cả 2 Môn) + AI-Audit
- **Mốc thầy T-Bao:**
  - **OOP Tuần 13:** Bản Release Candidate; nộp **`D3_OOP` chính thức** & **`D6_OOP`** (Critique + Refactor).
  - **DSA Ngày 13:** Nộp **`D3_DSA` chính thức** (áp dụng đủ khung Chương 16) & **`D6_DSA`** (Peer Technical Review).
- **Hạn nội bộ:** Thứ 6 Tuần 13 (22:00) — Đủ 5 phần ký tên cá nhân trong `D3` & 5 cặp review `D6`.

| Thành viên | Công việc & Sản phẩm cần nộp trong Tuần 13 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Hoàn chỉnh **`D3_oop_design_dossier.md`** & **`D3_dsa_design_dossier.md`** (phần của mình + tổng hợp); viết **Critique/Peer Review (<= 0.5 trang) cho Được**; thực hiện 1 **Refactor kiểm chứng** (giữ nguyên hành vi + test chứng minh) | `docs/oop/D3_*`, `docs/dsa/D3_*`, `docs/oop/D6_*`, `docs/dsa/D6_*` | Đủ 7 tiêu chí, P1–P5, Q1–Q4, Phương án bị loại, Sơ đồ khớp 100% code |
| **Được** | Hoàn chỉnh phần mình trong `D3_OOP` *(kèm bảng ngữ nghĩa Python tiếp quản từ Hân)* & `D3_DSA`; viết **Critique/Peer Review (<= 0.5 trang) cho Hân**; thực hiện 1 **Refactor kiểm chứng** cho `Inventory`/`HashTable`; *(tiếp quản từ Hân)* tổng hợp **AI-Audit** cho cả OOP & DSA | `docs/oop/D3_*`, `docs/oop/D7_oop_ai_reflection/ai_audit_group.md`, `docs/dsa/D7_dsa_ai_reflection/ai_audit_group.md` | Refactor test pass hoàn toàn; AI-Audit soát đủ các nhóm lỗi bắt buộc |
| **Hân** | Hoàn chỉnh phần mình trong `D3_OOP` & `D3_DSA`; viết **Critique/Peer Review (<= 0.5 trang) cho Long**; thực hiện 1 **Refactor kiểm chứng** cho `MC3`/`ReportExporter` | `docs/oop/D6_*`, `docs/dsa/D6_*` | Review rõ ràng, kèm bằng chứng test |
| **Long** | Hoàn chỉnh sơ đồ khớp code cuối trong `D3_OOP` & lý giải Visualization Mục 8 trong `D3_DSA` *(tiếp quản từ Đạt)*; viết **Critique/Peer Review (<= 0.5 trang) cho Đạt**; thực hiện 1 **Refactor kiểm chứng** cho `Observer`/`Trie` | `docs/oop/D3_*`, `docs/dsa/D3_*`, `docs/oop/D6_*`, `docs/dsa/D6_*` | `Class Diagram` khớp code; lý giải Visualization đầy đủ |
| **Đạt** | Hoàn chỉnh phần mình trong `D3_OOP` & `D3_DSA`; viết **Critique/Peer Review (<= 0.5 trang) cho Hào**; thực hiện 1 **Refactor kiểm chứng** cho `CsvStorage`/`CircularBuffer` | Đóng góp trong `D3_*` & `D6_*` (ký tên rõ) | Nộp đủ 2 bộ hồ sơ `D3` & `D6` riêng biệt cho OOP & DSA đúng hạn Tuần 13 |

---

### TUẦN 14: Operate, Nộp `D7`, Mock Defense (Không AI) & Bảo vệ Phần 1
- **Mốc thầy T-Bao:** **Tuần 14 (Defense Part 1 / Operate)** — Nộp `D7` (Nhật ký AI & Reflection cá nhân), Đánh giá đóng góp chéo bảo mật (Peer Rating), bắt đầu lịch Demo & Bảo vệ (tùy phân công lịch của thầy).
- **Hạn nội bộ:** Thứ 4 Tuần 14 chốt `D7` (5x2 bản); Thứ 6 & Thứ 7 tổ chức **2 buổi Mock Defense nội bộ không AI**.

| Thành viên | Công việc & Chuẩn bị trong Tuần 14 | Đầu ra / Hoạt động | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Cả 5 thành viên** *(Hào, Được, Hân, Long, Đạt)* | 1. Tự viết **Nhật ký sử dụng AI + Bài phản tư cá nhân (`D7_OOP` & `D7_DSA`)** dựa trên `.agents/logs/ai_usage_raw.jsonl` và khó khăn thực tế đã vượt qua.<br>2. Nộp **Peer Rating bảo mật** cho thầy.<br>3. Tham gia **Mock Defense 1 (góc nhìn OOP — 4p demo + 3p/người + 2p nhóm)** & **Mock Defense 2 (góc nhìn DSA — 3p demo + 2.5p/người + 2p nhóm)** — đóng vai thầy T-Bao hỏi chéo cặp (`Hào ↔ Được ↔ Hân ↔ Long ↔ Đạt ↔ Hào`). | • 5 file `D7_OOP` + 5 file `D7_DSA`<br>• Kịch bản Demo 4p OOP & 3p DSA khớp từng giây | Mỗi người tự trace tay được code của mình (lifecycle + vtable dispatch + Big-O/Rule of Five) & giải thích được khái niệm module của bạn cặp review mà **không nhìn tài liệu/AI** |

---

### TUẦN 15: Bảo vệ Chính thức (Part 2) & Nộp Gói Cuối cùng (`D9_OOP` + `D9_DSA`)
- **Mốc thầy T-Bao:** **Tuần 15 (Defense Part 2 & Final Submission)** — Hoàn tất Demo + Vấn đáp cá nhân & cả nhóm cho OOP và DSA; nộp gói bài cuối cùng `D9`.

| Thành viên | Nhiệm vụ chốt hạ trong Tuần 15 | Đường dẫn / Đầu ra | Tiêu chí hoàn thành (DoD) |
| :--- | :--- | :--- | :--- |
| **Hào** | Kiểm tra toàn bộ Checklist Mục 11 của `PROJECT_REQUIREMENTS.md`; xuất tag release `v1.0-final` trên Git; đóng gói & kiểm tra `D9_oop_submission_guide.md` + demo trực tiếp phần `Order`/`IndexedHeap` | Gói nộp **`D9_OOP`** | Link tải, code, log ASan, Python test chạy lại được 1-click trên máy chấm |
| **Được** | Kiểm tra lại toàn bộ mục `D1–D7` trong gói `D9_OOP` & `D9_DSA`; *(tiếp quản từ Hân)* kiểm tra lại bản dịch Python 3.12+ (`pytest` & `mypy --strict`) và `AI-Audit`; bảo vệ phần `Product`/`Inventory`/`HashTable`/`Python` | Kiểm định chất lượng 2 gói `D9` + `translation_python/` kiểm chứng cuối | 100% file đúng tên quy ước; Python test pass 100% |
| **Hân** | Kiểm tra lại `MC3`, `ReportExporter`, `MC2b`/`SR3` trong gói nộp; bảo vệ sâu `Policies`/`ReportExporter`/`MergeSort`-`BinarySearchRange`-`PrefixSum` | Kiểm chứng `test_mc3_policies` & `test_sort_range` trên bản đóng gói | Không có lỗi đường dẫn tương đối khi giải nén ở máy mới |
| **Long** | Chạy lần cuối toàn bộ C++ test dưới **Ubuntu ASan/UBSan** trên commit `v1.0-final`; *(tiếp quản từ Đạt)* đóng gói hoàn chỉnh **`D9_DSA`** (benchmark CSV/JSON `10k/50k/100k`, `viz/index.html`, script chạy demo); bảo vệ phần `Observer`/`Trie` + `DataGenerator`/`viz` | Snapshot log test cuối + Gói nộp **`D9_DSA`** | 0 lỗi, 0 warning; mở `viz/index.html` offline trình chiếu ngay trong phòng bảo vệ |
| **Đạt** | Rà soát cuối RAII `CsvStorage`/`FileAuditLogger`, `PolicyFactory`, Fakes & `CircularBuffer<T>`; bảo vệ phần `RAII`/`FakeClock`/`PolicyFactory`/`CircularBuffer` | Kiểm chứng `test_raii_storage`, `test_reservation_expiry_fake`, `test_circular_buffer_ro5` | `activeOpenHandles() == 0`; `10,204/10,204` PASS |

---

> **Ghi chú cuối cùng:** Trước mọi buổi nộp mốc tuần, trưởng nhóm (**Hào**) chỉ cần đối chiếu trực tiếp với **Danh sách Đỏ (Mục 10 của `PROJECT_REQUIREMENTS.md`)** để chắc chắn không thành viên nào vô tình mắc các lỗi "đi tắt" (như lộ logic nghiệp vụ ra Presentation/Persistence, thêm setter hàng loạt, dùng `dynamic_cast`, hoặc thiếu bằng chứng chạy thật).
