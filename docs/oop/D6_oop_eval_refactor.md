# D6 — Hồ sơ Đánh giá, Peer Review & Refactor (OOP — `OOPR230279`)

> **Phạm vi:** Tổng hợp 5 lượt Peer Technical Review ($\le 0.5$ trang/người), các ca Refactor đã kiểm chứng giữ nguyên hành vi, và khung **Báo cáo Tác động Change Request Tuần 11**.  
> **Nguyên tắc liêm chính:** Tài liệu chỉ tổng hợp các bản đánh giá thực tế đã nộp; phần cá nhân chưa gửi của **Được** được ghi rõ trạng thái chờ, không tự viết thay.

---

## 1. Ma trận Peer Review & Refactor Cá nhân (5 Thành viên)

| Thành viên | Đối tượng Review OOP | Nguồn chi tiết | Trạng thái Review | Refactor kiểm chứng |
| :---: | :---: | :--- | :---: | :--- |
| **Hào** | **Được** (`MC1`, `SR2`) | [D6_draft_hao.md](D6_draft_hao.md) | **Hoàn tất** | 2-Pass Atomic Validation & Rollback trong `OrderService::createDraftOrder` (`test_lifecycle_mc2` PASS) |
| **Hân** | **Long** (`SR4` Observer) | [D6_draft_han.md](D6_draft_han.md) | **Hoàn tất** | `IPromotionPolicy`/`IShippingFeePolicy` kế thừa `IPricingPolicy` (`final`) + Template Method 3 bước `ReportExporter` (`77/77` PASS) |
| **Long** | **Đạt** (`SR5`, `MC2` RAII/Fakes) | [D6_draft_long.md](D6_draft_long.md) | **Hoàn tất** | Tách `isImportantOrderStatus()` + Strong Exception Safety (gọi `send()` trước khi đếm, `64/64` PASS) |
| **Đạt** | **Hào** (`MC2`, `SR1`) | [D6_draft_dat.md](D6_draft_dat.md) | **Hoàn tất** | `ScopedInputFile`/`ScopedOutputFile` + Registry Map `PolicyFactory` (`75/75` + `42/42` PASS) |
| **Được** | **Hân** (`MC3`, `SR3`, Python) | `D6_draft_duoc.md` | **Chờ Được nộp** | **Chờ Được nộp** *(lưu ý: `D5_draft_duoc_mc1.md` đã ghi nhận refactor `std::unique_ptr<Entry>` & `nextCapacityForRehash()`)* |

---

## 2. Tổng hợp Các Nhận xét Kỹ thuật Chính Đã Nộp

### 2.1 Hào → Được (`D6_draft_hao.md`)
- **Điểm mạnh:** `Sku`/`Money`/`Quantity` bất biến chặt (`P1`); `Product` bảo vệ `physicalStock_ >= reservedStock_ >= 0` theo *Tell-Don't-Ask* (`P2`); `Inventory` dùng `unique_ptr<IProductIndex>` (`DIP`).
- **Phát hiện tích hợp & đã xử lý tương thích ngược:** Đề xuất và đã bổ sung `deductAvailableStock(Quantity)` cho `Product`/`Inventory` để `StockIntakeCommand::undo()` (`SR1`) hoàn tác lượng nhập kho chưa bị khách giữ chỗ mà không phá API cũ.

### 2.2 Hân → Long (`D6_draft_han.md`)
- **Điểm mạnh:** Non-owning pointers đúng Rule of Zero (không lạm dụng `shared_ptr`); Strong Exception Safety gọi `notifier_->send(...)` trước khi tăng bộ đếm (`64/64` PASS); không chứa I/O trực tiếp trong `src/domain/`.
- **Đề xuất cải tiến:** Lưu ý rủi ro re-entrancy nếu observer tự gọi `removeInventoryObserver()` ngay trong callback `notify*`, và ghi chú chi phí `O(K)` chống trùng khi số listener lớn.

### 2.3 Long → Đạt (`D6_draft_long.md`)
- **Điểm mạnh:** RAII `CsvStorage` (`activeOpenHandles() == 0`) và `FileAuditLogger` (`activeOpenLoggers() == 0`); `PolicyFactory` parse thuần không dùng `<sstream>`; bộ 3 Fakes kiểm chứng giữ chỗ 15 phút (`75/75` + `42/42` PASS).
- **Đề xuất cải tiến:** `PolicyConfigRecord::isValid()` và `PolicyFactory` nên kiểm tra thêm `paramName`; phần cầu nối `IPricingPolicy ↔ IPromotionPolicy/IShippingFeePolicy` sau đó đã được Hân triển khai hoàn chỉnh trong `MC3`.

### 2.4 Đạt → Hào (`D6_draft_dat.md`)
- **Điểm mạnh:** `Order` khóa cứng FSM 7 trạng thái qua hàm mang ý định nghiệp vụ và tách riêng `Promotion`/`Shipping`; `StockReservation` cấm copy/move (`= delete`) chống double-release; `OrderService` tuân thủ Rule of Zero + 2-Pass Atomic Validation & Rollback và DI qua Ports (`domain_boundary_guard`: **0 violations**, `test_lifecycle_mc2`: **64/64 PASS**).
- **Đề xuất cải tiến:** (1) Bảo đảm Strong Exception Safety khi `dispatchIndex_.enqueue()`/`commitReservation()` lỗi sau `markConfirmed()`/`markShipped()`; (2) Chặn tràn `int64` cho `nowEpoch + holdTtlSeconds_` và ghi chú chi phí quét tuyến tính trên `orders_`/`reservations_`; (3) Ghi rõ yêu cầu thứ tự khai báo `clock`/`auditLogger` trước `orderService` trong Ownership Map `MC2` để bảo vệ destructor `StockReservation`.

### 2.5 Được → Hân *(Chờ Được nộp)*
- *(Chờ Được nộp tệp `docs/oop/D6_draft_duoc.md`).*

---

## 3. Báo cáo Tác động Change Request Tuần 11 (`Hân` điều phối)

> **Trạng thái:** *(Chờ giảng viên Bao Vu Dinh công bố Change Request chính thức vào Tuần 11 — chưa thể điền trước để đảm bảo tính trung thực).*

### Khung bảng dự báo & tác động sẵn sàng cập nhật ở Tuần 11

| Hạng mục | Nội dung cần ghi nhận ngay khi nhận đề Tuần 11 |
| :--- | :--- |
| **Mô tả Change Request** | *(Trích nguyên văn ngôn ngữ khách hàng từ giảng viên)* |
| **File / Class PHẢI sửa** | *(Liệt kê chính xác kèm lý do)* |
| **File / Class GIỮ NGUYÊN (không sửa)** | *(Chứng minh lợi ích của Strategy / Registry Factory / DIP Ports)* |
| **Điểm yếu thiết kế lộ ra (nếu phải sửa nhiều chỗ)** | *(Phân tích nguyên nhân & refactor khắc phục + test hồi quy)* |
