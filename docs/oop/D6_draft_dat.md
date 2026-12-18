# D6_draft_dat — Refactor Kiểm chứng & Khung Critique OOP (Đạt)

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

- **Phạm vi phân công (`TEAM_PLAN.md` Mục 3):** Đạt review chéo phần OOP của **Hào** (`Order`, `StockReservation`, `OrderService`, `UndoCommand`, Ownership Map MC2).
- **Trạng thái hiện tại:** Nhánh mã nguồn `Order`/`StockReservation` của Hào chưa được đẩy lên `main`. Tuân thủ nguyên tắc trung thực, Đạt không viết nhận xét giả định trước khi đọc code thật và đã chuẩn bị sẵn 4 tiêu chí rà soát ngay khi Hào mở PR:
  1. **State Machine & Immutability (`MC1`):** Xác nhận đơn `Shipped`/`Delivered`/`Cancelled` khóa cứng hoàn toàn mọi thao tác chỉnh sửa.
  2. **Ownership Map (`MC2`):** Kiểm tra `std::unique_ptr` vs non-owning observer không để dangling pointer khi phiếu giữ chỗ hết hạn qua `IClock`.
  3. **Dependency Injection (`P5`):** Xác nhận `OrderService` nhận `IClock`, `IPersistence`, `IAuditLogger` qua constructor (không gọi thẳng `CsvStorage`/`SystemClock`).
  4. **Rule of Zero & Boundary:** Xác nhận 0 `new`/`delete` và 0 `<iostream>/<chrono>` trong `src/domain/`.
