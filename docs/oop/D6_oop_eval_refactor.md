# D6 — Hồ sơ Đánh giá, Peer Review & Refactor (OOP — `OOPR230279`)

> **Phạm vi:** Tổng hợp 5 lượt Peer Technical Review ($\le 0.5$ trang/người), các ca Refactor đã kiểm chứng giữ nguyên hành vi, và ghi nhận khả năng mở rộng DIP/OCP.  
> **Nguyên tắc liêm chính:** Tài liệu đã tổng hợp đầy đủ **5/5** bản đánh giá thực tế đã nộp của cả nhóm.

---

## 1. Ma trận Peer Review & Refactor Cá nhân (5 Thành viên)

| Thành viên | Đối tượng Review OOP | Nguồn chi tiết | Trạng thái Review | Refactor kiểm chứng |
| :---: | :---: | :--- | :---: | :--- |
| **Hào** | **Được** (`MC1`, `SR2`) | [D6_draft_hao.md](D6_draft_hao.md) | **Hoàn tất** | 2-Pass Atomic Validation & Rollback trong `OrderService::createDraftOrder` (`test_lifecycle_mc2` PASS) |
| **Hân** | **Long** (`SR4` Observer) | [D6_draft_han.md](D6_draft_han.md) | **Hoàn tất** | `IPromotionPolicy`/`IShippingFeePolicy` kế thừa `IPricingPolicy` (`final`) + Template Method 3 bước `ReportExporter` (`77/77` PASS) |
| **Long** | **Đạt** (`SR5`, `MC2` RAII/Fakes) | [D6_draft_long.md](D6_draft_long.md) | **Hoàn tất** | Tách `isImportantOrderStatus()` + Strong Exception Safety (gọi `send()` trước khi đếm, `64/64` PASS) |
| **Đạt** | **Hào** (`MC2`, `SR1`) | [D6_draft_dat.md](D6_draft_dat.md) | **Hoàn tất** | `ScopedInputFile`/`ScopedOutputFile` + Registry Map `PolicyFactory` (`75/75` + `42/42` PASS) |
| **Được** | **Hân** (`MC3`, `SR3`) | [D6_draft_duoc.md](D6_draft_duoc.md) | **Hoàn tất** | Tách `.hpp`/`.cpp` cho `Money`/`Sku`/`Quantity`, chuẩn hóa `keepsPromise()` + Strong Exception Safety (`90/90` PASS, `0` boundary violations) |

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

### 2.5 Được → Hân (`D6_draft_duoc.md`)
- **Điểm mạnh:** `IPromotionPolicy`/`IShippingFeePolicy` kế thừa `IPricingPolicy` khóa `category()` & `calculateAmountCents()` (`final`) đạt LSP/OCP không sửa code cũ; tính phần trăm chống tràn `int64_t`; `ReportExporter::exportReport()` non-virtual khóa 3 bước Template Method (`0` boundary violations); `translation_python/money.py` khớp hợp đồng `Money` C++ (`@dataclass(frozen=True, slots=True)`, chặn `bool`, **11/11** PASS).
- **Đề xuất cải tiến:** (1) Trong `ReportExporter::collectSnapshot()`, khi `revenueIndex != nullptr` nhánh kiểm tra `order.revenueCents < 0` trong `request.orders` bị bỏ qua trước khi in dòng đơn — nên kiểm tra mọi đơn trước khi rẽ nhánh; (2) Constructor policy nên chặn thêm `policyId` toàn khoảng trắng (`"   "`) và có thể gộp helper parse số nguyên trùng lặp với `PolicyFactory.cpp`.

---

## 3. Đánh giá Khả năng Mở rộng DIP/OCP *(Đã lược bỏ Change Request Tuần 11)*

> **Trạng thái phạm vi:** **Change Request đã được lược bỏ** theo phạm vi chốt mới nhất của nhóm (không còn là hạng mục chờ chặn). Khung đánh giá bên dưới được giữ làm bằng chứng khả năng mở rộng DIP/OCP phục vụ vấn đáp `D8`.

### Bảng Kiểm chứng Khả năng Mở rộng DIP/OCP Thực tế của Hệ thống

| Kịch bản mở rộng giả định | Thành phần thêm mới / cập nhật | Thành phần lõi GIỮ NGUYÊN (0 dòng sửa) | Cơ chế OOP & Bằng chứng kiểm chứng |
| :--- | :--- | :--- | :--- |
| **1. Thêm khuyến mãi hoặc phí giao hàng mới (`MC3`)** | Thêm 1 lớp cài đặt `IPromotionPolicy` hoặc `IShippingFeePolicy` + đăng ký qua `PolicyFactory::registerPolicyType()` | `Order`, `OrderService`, `Product`, `Inventory` | **Strategy + Registry Factory** (`test_mc3_policies` **77/77 PASS**, `translation_python/` `_WeekendFlashPromo`) |
| **2. Thêm định dạng xuất báo cáo mới (`SR3`)** | Thêm 1 lớp con kế thừa `ReportExporter` (ghi đè hook định dạng/phong bì) | `ReportExporter::exportReport()`, `OrderService`, `Inventory` | **Template Method non-virtual** khóa trình tự 3 bước (`test_mc3_policies` **77/77 PASS**) |
| **3. Thêm kênh cảnh báo tồn kho/đơn hàng mới (`SR4`)** | Thêm 1 lớp cài đặt `INotifier` hoặc `IInventoryObserver` / `IOrderEventListener` rồi gắn vào `EventDispatcher` | `Order`, `OrderService`, `Product`, `Inventory` | **Observer + DI** non-owning pointers (`test_observers` **64/64 PASS**) |
| **4. Thêm thao tác quản trị có thể hoàn tác (`SR1`)** | Thêm 1 lớp cài đặt `ports::IAdminCommand` | `DualStack`, `DualStackCommandHistory`, `OrderService` | **Command Pattern + Adapter** (`test_dual_stack_ro5` **38/38 PASS**, `test_lifecycle_mc2` **64/64 PASS**) |
| **5. Thay đổi đồng hồ / lưu trữ / nhật ký khi kiểm thử** | Truyền `FakeClock`, `InMemoryStorage`, `SpyLogger` qua constructor | Toàn bộ `src/domain/` (`0` `#include <fstream|chrono|random>`) | **Dependency Inversion + Fakes thật** (`test_reservation_expiry_fake` **42/42 PASS**) |
