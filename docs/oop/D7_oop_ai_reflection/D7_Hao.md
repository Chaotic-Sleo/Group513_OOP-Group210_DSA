# D7 Cá nhân (OOP) - Nhật ký Sử dụng AI & Bài Phản tư (Hào)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`MC2`, `SR1`, Tích hợp Kiến trúc)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Chuẩn hóa `D1_Hao.md` (đúng giới hạn <= 1 trang A4, không lộ thuật ngữ OOP/DSA) | `docs/oop/D1_individual/D1_Hao.md`, `D3_draft_hao.md` | Đếm từ, quét từ khóa cấm và tự viết lại các tình huống biên (giữ chỗ 900s, hoàn tác an toàn). |
| 2 | Antigravity AI | Dựng cụm lớp `Order`, `StockReservation`, `OrderService`, `UndoCommand` & các Port biên | `src/domain/Order.*`, `StockReservation.*`, `OrderService.*`, `UndoCommand.*`, `src/domain/ports/*` | Kiểm tra mọi lớp có `keepsPromise()` + `assert(keepsPromise())`; chuẩn hóa namespace về `domain` / `domain::ports`; `domain_boundary_guard.py --scan-all` đạt **0 violations**. |
| 3 | Antigravity AI | Rà soát Strong Exception Safety cho `SR1` & giữ chỗ 2 pha | `OrderService::createDraftOrder`, `DualStackCommandHistory::undo` | Bắt buộc gọi `cmd->undo()` kiểm tra điều kiện sống trên kho/đơn **trước** khi đẩy lệnh sang ngăn xếp Redo; thêm test âm tính (`expectThrows`) để xác minh dữ liệu không biến dạng khi từ chối. |
| 4 | Antigravity AI | Chuẩn bị khung `test_lifecycle_mc2.cpp` kèm Fake viết tay | `tests/oop/test_lifecycle_mc2.cpp`, `tests/fakes/HaoStandaloneFakes.hpp` | Biên dịch với `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` đạt 0 warning và pass `ctest --preset win-dev`. |

---

## 2. Bài Phản tư Cá nhân

1. **Ranh giới sạch giúp kiểm thử thực chất:** Tách `src/domain/` qua các port (`IClock`, `IAuditLogger`, `IPricingPolicy`, `IOrderDispatchIndex`) và kiểm tra bằng `domain_boundary_guard.py` ngay từ đầu giúp toàn bộ kịch bản TTL 15 phút (900 giây) chạy xong dưới 1 ms bằng `FakeClock`, không dính `<chrono>` hay thao tác file thật.
2. **Điểm khó nhất là sở hữu vòng đời `MC2`:** `StockReservation` được khóa copy/move (`= delete`), do `OrderService` sở hữu duy nhất bằng `std::unique_ptr`, chỉ chuyển trạng thái một chiều và ghi `RESERVATION_DESTROYED` trong destructor (`try/catch` không ném ngoại lệ). Nhờ vậy dù khách hủy lặp hay quét hết hạn đồng thời cũng không thể trả kho hai lần.
3. **Sẵn sàng cho phần vấn đáp:** Tôi nắm rõ sơ đồ chuyển 7 trạng thái của `Order`, bản đồ sở hữu `OrderService -> unique_ptr<StockReservation>`, cơ chế 2-pass atomic rollback khi đặt đơn nhiều SKU, và luồng `OrderPriorityChangeCommand::undo()` kiểm tra `canModifyBeforeShipment()` trước khi sửa dữ liệu.
