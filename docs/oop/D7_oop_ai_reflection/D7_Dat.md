# D7 Cá nhân (OOP) — Nhật ký Sử dụng AI & Bài Phản tư (Đạt)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`SR5` & `MC2` RAII / Fakes)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách Đạt tự kiểm chứng & sửa lỗi |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Rà soát ranh giới Domain Core và thiết kế 4 Pure Abstract Ports (`IClock`, `IPersistence`, `IAuditLogger`, `IPricingPolicy`) | `src/domain/ports/*.hpp`, `D1_Dat.md`, `D2_gop_SR5_dat.md` | Tự kiểm tra loại bỏ hoàn toàn tên class/pattern khỏi `D1`/`D2`; đối chiếu cấu trúc `ProductRecord` với nhánh `feat/duoc-core-sr2` để đồng bộ schema CSV. |
| 2 | Antigravity AI | Thiết kế `PolicyFactory` theo Registry Map tránh `switch`/`dynamic_cast` và viết bộ tách dòng thuần không dùng `<sstream>` | `src/domain/PolicyFactory.hpp/.cpp` | Chạy `python .agents/hooks/domain_boundary_guard.py --scan-all` đạt **0 violations**; biên dịch `-Wall -Wextra -Wpedantic -Wshadow -Werror` đạt 0 cảnh báo. |
| 3 | Antigravity AI | Cài đặt `CsvStorage` (RAII RFC-4180), `FileAuditLogger` (RAII non-copyable/movable), `SystemClock` và bộ 3 Fake viết tay | `src/infrastructure/*`, `tests/fakes/{FakeClock,InMemoryStorage,SpyLogger}.hpp` | Viết `test_raii_storage.cpp` (75 assertions) và `test_reservation_expiry_fake.cpp` (42 assertions); tự xác minh `activeOpenHandles() == 0` và `std::remove()` xóa ngay tệp sau exception trên Windows. |
| 4 | Antigravity AI | Vẽ Mermaid Focused Class Diagram, Thẻ CRC, phân tích `P1–P5` và tổng hợp khung Nhật ký Debug OOP | `docs/oop/D3_draft_dat.md`, `docs/oop/D5_oop_evidence.md`, `docs/meetings/week_04.md` | Đối chiếu từng tên phương thức/kiểu trả về trên sơ đồ Mermaid khớp 100% mã nguồn `.hpp`. |

---

## 2. Bài Phản tư Cá nhân (Góc nhìn OOP)

1. **Khó khăn kỹ thuật thực tế đã gặp:**
   - Giữ `src/domain/PolicyFactory.cpp` hoàn toàn sạch khỏi `<sstream>` và `<fstream>` trong khi vẫn cần parse chặt chuỗi số nguyên cấu hình mà không chấp nhận ký tự rác phía sau (như `"15abc"`). Giải pháp là dùng `std::stoll(trimmed, &processed)` kết hợp kiểm tra `processed == trimmed.size()`.
   - Với `FileAuditLogger`, phải quyết định rõ quyền sở hữu OS file handle: cấm copy (`= delete`) để tránh 2 đối tượng cùng đóng 1 stream, nhưng vẫn cài `noexcept` move constructor/assignment chuyển cờ `ownsHandle_` về `false` ở đối tượng nguồn.
2. **Giá trị thật sự của Dependency Injection và Fakes viết tay:**
   - Khi kiểm thử phiếu giữ chỗ hết hạn sau 15 phút (`900` giây), thay vì chờ thật 15 phút hay gọi `sleep()`, `FakeClock` giúp kiểm chứng chính xác từng giây ranh giới (`t = 1899` chưa hết hạn, `t = 1900` giải phóng ngay lập tức, `t = 2500` không giải phóng trùng) trong chưa đầy 1 mili-giây.
3. **Khả năng tự bảo vệ không cần AI (`D8`):**
   - Đạt tự giải thích và vẽ tay được luồng stack unwinding của `ScopedInputFile` và `FileAuditLogger` khi có ngoại lệ, giải thích tại sao `CsvStorage` tuyệt đối không chứa hàm tìm kiếm/lọc, và trace được một lời gọi `factory.createFromLine(...)` $\rightarrow$ `std::unique_ptr<IPricingPolicy>` $\rightarrow$ virtual dispatch `calculateAmountCents(...)`.
