# D5_draft_hao — Bằng chứng Kiểm thử & Nhật ký Debug OOP (Hào)

> **Nhánh kiểm chứng:** `feat/hao_pre` · **Compiler:** `g++ 15.2.0` (`-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror`) · **Trạng thái Domain Guard:** `0 violations`.

---

## 1. Kết quả Chạy Kiểm thử Đơn vị (Thực nghiệm thật trên CTest)

| Test Target | Phạm vi kiểm chứng | Lệnh chạy | Kết quả |
| :--- | :--- | :--- | :--- |
| `test_lifecycle_mc2` | Tách Promo/Shipping, atomic rollback 2 pha, TTL 900s (`FakeClock`), `sweepExpiredReservations`, trừ vật lý khi `Shipped`, hoàn tồn giao lỗi, `StockReservation` chống double-release + log `DESTROYED`, `SR1` Undo/Redo từ chối an toàn | `ctest --preset win-dev --output-on-failure` | **PASSED** (`1.02 sec`, exit `0`) |
| `core_smoke_tests` | Smoke assertions nền tảng | `ctest --preset win-dev --output-on-failure` | **PASSED** (`1.03 sec`, exit `0`) |
| `domain_boundary_guard` | Quét `<iostream>`, `<fstream>`, `<chrono>`, `<random>`, `dynamic_cast`, `new`/`delete` trong `src/domain/` | `python .agents/hooks/domain_boundary_guard.py --scan-all` | **0 violations** (exit `0`) |
| Demo End-to-End | Luồng đặt đơn + giữ chỗ + thanh toán + nâng ưu tiên + điều phối + xuất kho + giao thành công | `.\build\win-dev\ecommerce_app.exe` | **PASSED** (`Final Total: 29980000`, `LAPTOP-01 Stock: 13`, `Audit Entries: 11`, `Order Events: 4`) |

> **Lưu ý về ASan/UBSan:** Bộ compiler MSYS2 Windows (`g++ 15.2.0`) không kèm sẵn thư viện runtime `libasan`/`libubsan`. Kiểm thử `-fsanitize=address,undefined` theo preset `oop-sanitize` được thực thi trên GitHub Actions CI (`ubuntu-latest`) / môi trường Ubuntu ngay sau khi push nhánh.

---

## 2. Nhật ký Debug Thực tế (`Debug Log — OOP`)

1. **Bug: Hoàn tác lệnh quản trị sai trạng thái làm mất lệnh khỏi Undo Stack (Strong Exception Safety):**
   - *Hiện tượng ban đầu:* Nếu `popUndoToRedo()` trước rồi mới gọi `cmd->undo()`, khi `StockIntakeCommand::undo()` ném `std::logic_error` (vì hàng đã bị khách đặt giữ chỗ), lệnh quản trị vô tình biến mất khỏi ngăn xếp Undo.
   - *Khắc phục:* Trong `DualStackCommandHistory::undo()`, bắt buộc gọi `stacks_.topUndo()->undo()` kiểm tra và thực thi trên Domain thật **trước**; chỉ khi thành công không ném ngoại lệ mới gọi `stacks_.popUndoToRedo()`.
2. **Bug: Quyền hủy đơn & hoàn tác đổi ưu tiên sau khi đơn đã `Shipped`:**
   - *Ràng buộc đã khóa:* `Order::canModifyBeforeShipment()` chỉ trả về `true` ở 3 trạng thái `{Draft, Confirmed, Packed}`. Cả `OrderPriorityChangeCommand::undo()` và `OrderService::cancelOrder()` đều kiểm tra lại điều kiện sống trước khi chỉnh sửa trạng thái hoặc đụng vào `IOrderDispatchIndex`.
