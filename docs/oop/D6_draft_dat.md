# D6_draft_dat — Refactor Kiểm chứng & Critique OOP (Đạt)

## Phần 1 — Refactor Kiểm chứng trên `CsvStorage` & `PolicyFactory` (`SR5` / `MC2`)

### 1.1 Điểm yếu thiết kế ban đầu & Động lực Refactor
- **Vấn đề 1 (Đảm bảo RAII có thể kiểm chứng định lượng ở `CsvStorage`):** Nếu hàm `loadProducts()` / `saveProducts()` mở trực tiếp `std::ifstream` / `std::ofstream`, tuy C++ đã tự đóng khi thoát scope nhưng ca kiểm thử khó chứng minh định lượng rằng **0 file handle còn mở** ngay thời điểm ngoại lệ bị bắt.
- **Vấn đề 2 (Tránh phụ thuộc `<sstream>` và loại bỏ chuỗi `if/else` ở `PolicyFactory`):** Cách parse ban đầu dễ dùng `std::istringstream` (vi phạm ranh giới cấm `<sstream>` trong `src/domain/`) và rẽ nhánh `if (type == ...)` khiến mỗi chính sách mới ở Change Request Tuần 11 phải sửa code cũ.

### 1.2 Thay đổi đã thực hiện (Giữ nguyên 100% hành vi hợp lệ)
1. Bọc toàn bộ thao tác tệp trong `ScopedInputFile` và `ScopedOutputFile` (RAII non-copyable, tự `flush()` + `close()` trong destructor) kết hợp bộ đếm nguyên tử `CsvStorage::activeOpenHandles()`.
2. Tái cấu trúc `PolicyFactory` sang bảng đăng ký `std::unordered_map<std::string, CreatorFn>` + bộ tách chuỗi thuần `std::string` không cần `<sstream>`, hỗ trợ `registerPolicyType(...)` mở rộng không sửa code cũ.

### 1.3 Bằng chứng Kiểm thử Giữ nguyên Hành vi
- `python .agents/hooks/domain_boundary_guard.py --scan-all` $\rightarrow$ **0 violations**.
- `test_raii_storage.exe` $\rightarrow$ **75/75 assertions PASS** (chứng minh `activeOpenHandles() == 0` và `std::remove()` xóa ngay được tệp sau ngoại lệ đọc CSV hỏng trên Windows; đăng ký `"vip_zero_shipping"` không sửa `PolicyFactory.cpp`).
- `test_reservation_expiry_fake.exe` $\rightarrow$ **42/42 assertions PASS**.

---

## Phần 2 — Critique / Review Chéo OOP cho Hào ($\le 0.5$ trang)

- **Phạm vi đã đọc (`origin/main`, commit `8e023e2`):** `src/domain/{Order,StockReservation,OrderService,UndoCommand}.{hpp,cpp}`, `src/domain/ports/{IOrderDispatchIndex,ICommandHistory}.hpp`, `src/dsa/adapters/{OrderDispatchHeapAdapter,DualStackCommandHistory}.hpp`, `tests/oop/test_lifecycle_mc2.cpp`, `src/main.cpp`.
- **Đánh giá theo 4 tiêu chí OOP:**
  1. **State Machine & Immutability (`MC1` / `P1`):** `Order` không có setter phản xạ (`setStatus`); mọi chuyển trạng thái đi qua 7 hàm mang ý định nghiệp vụ (`markConfirmed`, `markPacked`, `markShipped`, `markDelivered`, `cancelBeforeShipment`, `markExpired`, `markReturnedFromShipping`). `canModifyBeforeShipment()` khóa cứng sửa ưu tiên, tính lại giá và hủy đơn sau khi đã `Shipped`/`Delivered`/`Cancelled`/`Expired`. `recalculateTotals()` tách riêng `Promotion` (chặn sàn `>= 0`) trước rồi mới cộng `Shipping` và kiểm tra tràn `int64`.
  2. **Ownership Map & Vòng đời (`MC2` / `P3`–`P4`):** `OrderService` theo Rule of Zero, sở hữu độc quyền `std::vector<std::unique_ptr<Order>>` và `std::vector<std::unique_ptr<StockReservation>>`; `StockReservation` cấm copy và cấm move (`= delete`), chuyển 1 chiều từ `Active -> {Committed, Released, Expired}` chống double-release và ghi `RESERVATION_DESTROYED` trong destructor bọc `try/catch (...)`. `createDraftOrder()` dùng **2-Pass Atomic Validation & Rollback** hoàn tác `releaseReservation()` nếu Pass 2 lỗi; `DualStackCommandHistory::undo()` gọi `topUndo()->undo()` trước khi chuyển sang `Redo` (Strong Exception Safety).
  3. **Dependency Injection & Boundary (`P5`):** `OrderService` và `StockReservation` nhận `Inventory&`, `IOrderDispatchIndex&`, `const IClock&`, `IAuditLogger&`, `IOrderEventListener*` qua constructor; `UndoCommand` (`SR1`) kiểm tra trạng thái sống (`availableStock >= qty`, `canModifyBeforeShipment()`) trước khi hoàn tác.
  4. **Kiểm chứng thực tế (`g++ 15.2.0`, `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror`, 0 warnings):** `python .agents/hooks/domain_boundary_guard.py --scan-all` $\rightarrow$ **0 violations**; `test_lifecycle_mc2` $\rightarrow$ **64/64 assertions PASS**.
- **Đề xuất cải tiến cụ thể:**
  1. **Strong Exception Safety ở `confirmPayment()` / `shipOrder()`:** Hiện `order.markConfirmed()` chạy trước `dispatchIndex_.enqueue(...)` và `order.markShipped()` chạy trước vòng `commitReservation()`; nếu port phía sau ném ngoại lệ, trạng thái `Order` đã đổi nhưng hàng đợi/giữ chỗ chưa đồng bộ. Nên kiểm tra/cập nhật theo thứ tự có rollback hoặc tách bước chuẩn bị trước khi chốt trạng thái `Order`.
  2. **Chống tràn cộng TTL & độ phức tạp lưu trữ nội bộ:** `OrderService::createDraftOrder` tính `nowEpoch + holdTtlSeconds_` chưa kiểm tra tràn `int64` (khác với `Order::computeRawSubtotal` đã kiểm tra chặt); đồng thời lưu phẳng `orders_` / `reservations_` trong `std::vector` khiến `findOrder()` mất $O(M)$ và `sweepExpiredReservations()` mất $O(M \cdot R)$ nếu số đơn lịch sử lớn.
  3. **Ràng buộc thứ tự hủy trong Composition Root (`MC2`):** Vì `StockReservation::~StockReservation()` gọi `clock_` và `auditLogger_` không sở hữu, Ownership Map nên ghi rõ yêu cầu khai báo `clock`/`auditLogger` **trước** `orderService` (hiện `src/main.cpp` đang đúng thứ tự hủy ngược, tránh dangling pointer).
