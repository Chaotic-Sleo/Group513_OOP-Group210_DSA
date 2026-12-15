# D6_draft_long — Refactor Kiểm chứng (Long)

## Phần 1 — Refactor Kiểm chứng trên `Observer` (`SR4`)

### 1.1 Điểm yếu thiết kế ban đầu & Động lực Refactor
- **Vấn đề 1 (Độ gắn kết & Trùng lặp kiểm tra trạng thái):** Nếu kiểm tra danh sách trạng thái quan trọng (`Confirmed`, `Shipped`, `Delivered`, `Cancelled`) viết trực tiếp bên trong `OrderLogObserver::onOrderStatusChanged` bằng chuỗi `if/else` dài, khi có thêm listener khác cũng cần lọc mốc quan trọng sẽ bị lặp lại điều kiện.
- **Vấn đề 2 (Exception Safety khi gửi thông báo thất bại):** Nếu `alertCount_` hoặc `notifiedCount_` được tăng trước khi gọi `notifier_->send(...)`, khi kênh gửi gặp lỗi và ném `std::runtime_error`, bộ đếm nội bộ sẽ bị tăng sai lệch dù thông báo chưa hề được gửi.

### 1.2 Thay đổi đã thực hiện (Giữ nguyên 100% hành vi hợp lệ)
1. Tách hàm thuần `domain::ports::isImportantOrderStatus(OrderStatus)` tại `src/domain/ports/IOrderEventListener.hpp` để tái sử dụng thống nhất và giữ thân hàm `OrderLogObserver::onOrderStatusChanged` ngắn gọn, dễ đọc.
2. Đảm bảo **Strong Exception Safety** trong `LowStockAlertObserver::onLowStock` và `OrderLogObserver::onOrderStatusChanged`: gọi `notifier_->send(...)` **trước**, chỉ `++alertCount_` / `++notifiedCount_` sau khi `send()` hoàn tất không ném ngoại lệ.

### 1.3 Bằng chứng Kiểm thử Giữ nguyên Hành vi
- Kiểm chứng qua `testOrderLogObserver()` và `testExceptionSafety()` trong `tests/oop/test_observers.cpp`:
  - Toàn bộ ca hợp lệ và lọc trạng thái giữ nguyên hành vi kỳ vọng.
  - Khi `FakeNotifier::setShouldFail(true)` ném `std::runtime_error`, cả `alertCount()` và `notifiedCount()` đều giữ nguyên `0`; khi khôi phục `setShouldFail(false)`, thông báo tiếp theo tăng bộ đếm lên `1` chính xác.
  - Kết quả thực tế: **`[Long OOP Tests] Passed: 51, Failed: 0`**.

---

## Phần 2 — Peer Technical Review cho Đạt

- **Phạm vi được phân công:** Long đánh giá chéo mã nguồn của **Đạt** (`src/infrastructure/`, `IClock`/`FakeClock`, `CsvStorage`, `FileAuditLogger`, `PolicyFactory`).
- **Tình trạng hiện tại:** Nhánh của Đạt chưa có mã nguồn trên repository; phần đánh giá chi tiết ($\le 0.5$ trang theo 4 tiêu chí RAII, tách tầng Persistence, Dependency Injection `FakeClock`/`SpyLogger`, và `PolicyFactory`) sẽ được Long bổ sung ngay sau khi Đạt mở Pull Request.
