# D6_draft_long — Refactor Kiểm chứng (Long)

## Phần 1 — Refactor Kiểm chứng trên `Observer` (`SR4`)

### 1.1 Điểm yếu thiết kế ban đầu & Động lực Refactor
- **Vấn đề 1 (Độ gắn kết & Trùng lặp kiểm tra trạng thái):** Nếu kiểm tra danh sách trạng thái quan trọng (`Confirmed`, `Shipped`, `Delivered`, `Cancelled`, `Expired`) viết trực tiếp bên trong `OrderLogObserver::onOrderStatusChanged` bằng chuỗi `if/else` dài, khi có thêm listener khác cũng cần lọc mốc quan trọng sẽ bị lặp lại điều kiện.
- **Vấn đề 2 (Exception Safety khi gửi thông báo thất bại):** Nếu `alertCount_` hoặc `notifiedCount_` được tăng trước khi gọi `notifier_->send(...)`, khi kênh gửi gặp lỗi và ném `std::runtime_error`, bộ đếm nội bộ sẽ bị tăng sai lệch dù thông báo chưa hề được gửi.

### 1.2 Thay đổi đã thực hiện (Giữ nguyên 100% hành vi hợp lệ)
1. Tách hàm thuần `domain::ports::isImportantOrderStatus(OrderStatus)` tại `src/domain/ports/IOrderEventListener.hpp` để tái sử dụng thống nhất và giữ thân hàm `OrderLogObserver::onOrderStatusChanged` ngắn gọn, dễ đọc.
2. Đảm bảo **Strong Exception Safety** trong `LowStockAlertObserver::onLowStock` và `OrderLogObserver::onOrderStatusChanged`: gọi `notifier_->send(...)` **trước**, chỉ `++alertCount_` / `++notifiedCount_` sau khi `send()` hoàn tất không ném ngoại lệ.

### 1.3 Bằng chứng Kiểm thử Giữ nguyên Hành vi
- Kiểm chứng qua `testOrderLogObserver()` và `testExceptionSafety()` trong `tests/oop/test_observers.cpp`:
  - Toàn bộ ca hợp lệ và lọc trạng thái giữ nguyên hành vi kỳ vọng.
  - Khi `FakeNotifier::setShouldFail(true)` ném `std::runtime_error`, cả `alertCount()` và `notifiedCount()` đều giữ nguyên `0`; khi khôi phục `setShouldFail(false)`, thông báo tiếp theo tăng bộ đếm lên `1` chính xác.
  - Kết quả thực tế: **`[Long OOP Tests] Passed: 64, Failed: 0`**.

---

## Phần 2 — Critique / Peer Technical Review ($\le 0.5$ trang) cho Đạt

- **Phạm vi đã đọc (`feat/dat-sr5`):** `src/domain/ports/{IClock,IPersistence,IAuditLogger,IPricingPolicy}.hpp`, `src/domain/PolicyFactory.{hpp,cpp}`, `src/infrastructure/{CsvStorage,FileAuditLogger,SystemClock}.{hpp,cpp}`, `tests/fakes/{FakeClock,InMemoryStorage,SpyLogger}.hpp`, `tests/oop/{test_raii_storage,test_reservation_expiry_fake}.cpp`.
- **Đánh giá theo tiêu chí OOP:**
  1. **RAII & Exception Safety:** `CsvStorage` dùng `ScopedInputFile`/`ScopedOutputFile` (`activeOpenHandles() == 0` sau lỗi CSV); `FileAuditLogger` cấm copy, hỗ trợ `noexcept` move, đóng file trong destructor (`activeOpenLoggers() == 0`), đạt **75/75 PASS** (`test_raii_storage`).
  2. **Boundary:** `CsvStorage` chỉ load/save phẳng (`ProductRecord`, `OrderRecord`, `PolicyConfigRecord`), không lọc/sắp xếp; `PolicyFactory` parse thuần không dùng `<sstream>` (`domain_boundary_guard.py --scan-all`: **0 violations**).
  3. **DI & Fakes:** `FakeClock`, `InMemoryStorage`, `SpyLogger` kiểm chứng giữ chỗ 15 phút và fault injection (**42/42 PASS**, `test_reservation_expiry_fake`, 0 cảnh báo `-Werror`).
  4. **Đa hình & Sở hữu:** `PolicyFactory` trả `std::unique_ptr<IPricingPolicy>` cho 5 lớp `final` qua registry map và `registerPolicyType()` (Rule of Zero, 0 `dynamic_cast`).
- **Điểm mạnh:** Port tách bạch, `keepsPromise()` chặt, đo giải phóng OS handle định lượng.
- **Đề xuất cải tiến:** (1) `PolicyConfigRecord::isValid()` và `PolicyFactory` chưa kiểm tra `paramName`; (2) Cần cầu nối giữa `IPricingPolicy` (`PolicyCategory`) với `IPromotionPolicy`/`IShippingFeePolicy` trong `TEAM_PLAN`; trên `origin/main` (`32bfd61`), `ReservationExpiryHarness` trong test fake đã được thay thế ở luồng nghiệp vụ thật bằng `OrderService` + `StockReservation` của Hào (`test_lifecycle_mc2`).
