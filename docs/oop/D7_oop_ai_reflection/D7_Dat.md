# D7 Cá nhân (OOP) - Nhật ký Sử dụng AI & Bài Phản tư (Đạt)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`SR5` & `MC2` RAII / Fakes)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Thiết kế 4 port (`IClock`, `IPersistence`, `IAuditLogger`, `IPricingPolicy`) và rà soát `D1`/`D2` | `src/domain/ports/*.hpp`, `D1_Dat.md`, `D2_gop_SR5_dat.md` | Lọc bỏ tên class/pattern khỏi `D1`/`D2`; đối chiếu `ProductRecord` với phần kho để thống nhất schema CSV. |
| 2 | Antigravity AI | Cài đặt `PolicyFactory` dùng Registry Map và hàm tách dòng không dùng `<sstream>` | `src/domain/PolicyFactory.{hpp,cpp}` | Chạy `domain_boundary_guard.py --scan-all` (**0 violations**); biên dịch `-Wall -Wextra -Wpedantic -Wshadow -Werror` không còn cảnh báo. |
| 3 | Antigravity AI | Dựng `CsvStorage` (RAII RFC-4180), `FileAuditLogger`, `SystemClock` và bộ 3 Fake viết tay | `src/infrastructure/*`, `tests/fakes/{FakeClock,InMemoryStorage,SpyLogger}.hpp` | Chạy `test_raii_storage` (**75/75 PASS**) và `test_reservation_expiry_fake` (**42/42 PASS**); kiểm tra `activeOpenHandles() == 0` và xóa được ngay file sau exception trên Windows. |
| 4 | Antigravity AI | Hoàn thiện thẻ CRC, phân tích `P1`-`P5` và review chéo `OrderService`/`StockReservation` | `docs/oop/D3_draft_dat.md`, `docs/oop/D6_draft_dat.md` | Đối chiếu tên hàm/kiểu trả về với file `.hpp` thực tế và bổ sung góp ý về thứ tự khai báo `clock`/`auditLogger` trước `orderService`. |

---

## 2. Bài Phản tư Cá nhân

1. **Hai bài toán kỹ thuật đáng nhớ:**
   - Trong `PolicyFactory.cpp`, vừa không được include `<sstream>`/`<fstream>`, vừa phải từ chối chuỗi rác kiểu `"15abc"`. Dùng `std::stoll(trimmed, &processed)` rồi kiểm tra `processed == trimmed.size()` xử lý gọn yêu cầu này.
   - Với `FileAuditLogger`, em cấm copy (`= delete`) để tránh hai đối tượng đóng chung một stream, còn move thì giữ `noexcept` và hạ cờ `ownsHandle_` của đối tượng nguồn về `false`.
2. **Thấy rõ giá trị của DI qua bài test 15 phút:**
   - Thay vì chờ thật 900 giây, `FakeClock` cho phép kiểm chứng chính xác từng giây ranh giới (`t = 1899` chưa hết hạn, `t = 1900` giải phóng ngay, `t = 2500` không giải phóng trùng) trong chưa đầy 1 ms.
3. **Điểm em nắm chắc nhất:**
   - Quá trình stack unwinding của `ScopedInputFile` và `FileAuditLogger` khi gặp ngoại lệ, nguyên tắc `CsvStorage` không chứa query nghiệp vụ, và đường đi dispatch từ `factory.createFromLine(...)` sang `unique_ptr<IPricingPolicy>`.
