# D7 Cá nhân (OOP) — Nhật ký Sử dụng AI & Bài Phản tư (Hào)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`MC2`, `SR1`, Tích hợp Kiến trúc)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách Hào tự kiểm chứng & sửa sai (AI-Audit) |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Chuẩn hóa `D1_Hao.md` (tuân thủ giới hạn <= 1 trang A4 và 0 từ khóa OOP/DSA) | `docs/oop/D1_individual/D1_Hao.md`, `D3_draft_hao.md` | Chạy script đếm từ/ký tự và kiểm tra từ khóa cấm; viết tay lại các kịch bản edge-case (giữ chỗ 900s, hoàn tác an toàn). |
| 2 | Antigravity AI | Thiết kế cụm lớp `Order`, `StockReservation`, `OrderService`, `UndoCommand` & bộ Port biên | `src/domain/Order.*`, `StockReservation.*`, `OrderService.*`, `UndoCommand.*`, `src/domain/ports/*` | Kiểm tra từng lớp phải có `keepsPromise()` + `assert(keepsPromise())`; chỉnh sửa namespace từ bản nháp riêng sang đúng chuẩn nhóm `domain` / `domain::ports`; chạy `domain_boundary_guard.py --scan-all` đạt **0 violations**. |
| 3 | Antigravity AI | Rà soát Strong Exception Safety cho `SR1` & giao dịch giữ chỗ 2 pha | `OrderService::createDraftOrder`, `DualStackCommandHistory::undo` | Phát hiện và bắt buộc thực thi `cmd->undo()` kiểm tra điều kiện sống trên kho/đơn **trước** khi đẩy lệnh sang ngăn xếp Redo; viết test âm tính (`expectThrows`) chứng minh tồn kho và lịch sử không bị hỏng khi từ chối. |
| 4 | Antigravity AI | Chuẩn bị khung kiểm thử `test_lifecycle_mc2.cpp` với bộ Fake viết tay | `tests/oop/test_lifecycle_mc2.cpp`, `tests/fakes/HaoStandaloneFakes.hpp` | Biên dịch khắt khe `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` đạt 0 warning và pass `ctest --preset win-dev`. |

---

## 2. Bài Phản tư Cá nhân & Cam kết Tự bảo vệ (`D8`)

1. **Bài học thực tế từ kiểm định ranh giới OOP:** Nhờ áp dụng Hook `domain_boundary_guard.py` ngay từ đầu và giao tiếp qua Port (`IClock`, `IAuditLogger`, `IPricingPolicy`, `IOrderDispatchIndex`), toàn bộ ca test TTL 15 phút (900 giây) chạy hết trong chưa đầy 1 mili-giây bằng `FakeClock` mà không đụng `<chrono>` hay file thật.
2. **Sở hữu vòng đời `MC2`:** Mỗi `StockReservation` bị khóa copy/move (`= delete`), chỉ tồn tại duy nhất trong `std::unique_ptr` của `OrderService`, chuyển trạng thái một chiều duy nhất và ghi log `RESERVATION_DESTROYED` trong destructor (`try/catch` không ném ngoại lệ) — đảm bảo không bao giờ giải phóng trùng tồn kho ngay cả khi khách bấm hủy lặp hoặc hệ thống quét hết hạn song song.
3. **Khả năng tự bảo vệ không cần AI:** Hào nắm chắc và có thể vẽ tay tại bảng sơ đồ FSM 7 trạng thái của `Order`, ownership map `OrderService -> unique_ptr<StockReservation>`, cơ chế 2-pass atomic rollback khi đặt đơn nhiều SKU, và trace đầy đủ chuỗi `OrderPriorityChangeCommand::undo()` kiểm tra `canModifyBeforeShipment()` trước khi đụng vào dữ liệu.
