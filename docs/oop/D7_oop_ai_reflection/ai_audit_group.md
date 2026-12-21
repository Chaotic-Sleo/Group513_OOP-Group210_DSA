# AI-Audit Nhóm — Học phần OOP (`OOPR230279`)

> **Điều phối:** Hân · **Nguồn kiểm chứng:** [D7_Hao.md](D7_Hao.md), [D7_Han.md](D7_Han.md), [D7_Long.md](D7_Long.md), [D7_Dat.md](D7_Dat.md), `D5_draft_*`, `tests/oop/*`, và `domain_boundary_guard.py`.  
> **Lưu ý liêm chính:** Nhật ký cá nhân `D7_Duoc.md` hiện **chờ Được bổ sung**; các mục liên quan tới `MC1`/`SR2` dưới đây chỉ trích dẫn bằng chứng công khai đã có trong `src/` và `docs/dsa/D5_draft_duoc_mc1.md`.

---

## 1. Bảng Rà soát 4 Nhóm Lỗi Bắt buộc của AI trong Phần OOP

| Nhóm lỗi OOP (`ai-audit-and-log`) | Thành phần AI hỗ trợ đã kiểm toán | Lỗi / Giả định ẩn phát hiện được | Hành động khắc phục & Bằng chứng kiểm chứng |
| :--- | :--- | :--- | :--- |
| **1. Cam kết bị phá (*Broken Invariants*)** | `PolicyFactory.cpp` (Đạt), `OrderService` + `DualStackCommandHistory` (Hào), `PricingPolicies.cpp` (Hân), `Money`/`Product` (Được) | • Bản nháp `PolicyFactory` dễ dùng `std::istringstream` (vi phạm boundary) và `stoll` lỏng chấp nhận `"15abc"`.<br>• Pop lệnh khỏi Undo stack **trước** khi gọi `cmd->undo()` làm mất lệnh nếu `availableStock < qty`.<br>• Phép tính phần trăm `subtotal * percent / 100` có thể tràn `int64_t` gần `INT64_MAX`.<br>• `LowStockAlertObserver` / `OrderLogObserver` nếu tăng bộ đếm trước `send()` sẽ làm sai trạng thái khi kênh gửi ném lỗi. | • Tự parse trên `std::string` + check `processed == trimmed.size()` (`domain_boundary_guard.py`: **0 violations**).<br>• Gọi `topUndo()->undo()` **trước**, chỉ `popUndoToRedo()` khi thành công (`test_lifecycle_mc2` PASS).<br>• Tính `q * p + (r * p) / 100` chống tràn (`test_mc3_policies`: **77/77 PASS**).<br>• Đảo thứ tự `send()` trước khi tăng bộ đếm (`test_observers`: **64/64 PASS**). |
| **2. Sở hữu bị ẩn (*Hidden Ownership*)** | `StockReservation` (Hào), `EventDispatcher` (Long), `FileAuditLogger` & `CsvStorage` (Đạt), `test_lifecycle_mc2.cpp` (Hào) | • Nếu cho phép copy/move `StockReservation`, cùng 1 giữ chỗ có thể gọi `release()` 2 lần.<br>• Bản nháp dễ dùng `std::shared_ptr` tràn lan cho `EventDispatcher` gây sở hữu mập mờ.<br>• File CSV bị lỗi định dạng giữa lúc đọc có thể giữ OS file lock trên Windows nếu không đóng bằng RAII.<br>• Các test của Hào ban đầu dùng `<cassert>` khiến Release `-O2 -DNDEBUG` vô hiệu hóa kiểm tra và phát cảnh báo `-Wunused-but-set-variable`. | • Khóa `= delete` copy/move trên `StockReservation`, `OrderService` giữ độc quyền qua `std::unique_ptr` và ghi log `DESTROYED` trong destructor (`try/catch`).<br>• Dùng non-owning pointers ở `EventDispatcher` (Rule of Zero).<br>• Bọc `ScopedInputFile`/`ScopedOutputFile` (`activeOpenHandles() == 0`).<br>• Thay `<cassert>` bằng macro `CHECK()` chạy cả Debug & Release (**0 warnings `-Werror`**). |
| **3. Lỗi Dispatch (*Dispatch Errors*)** | `IPromotionPolicy`, `IShippingFeePolicy`, `ReportExporter` (Hân), `Order` (Hào), `PolicyFactory` (Đạt) | • Nguy cơ tách 2 interface khuyến mãi/phí ship không tương thích `ports::IPricingPolicy`, buộc sửa `Order` & `PolicyFactory`.<br>• Nguy cơ subclass `ReportExporter` ghi đè đổi thứ tự 3 bước xuất báo cáo. | • Cho `IPromotionPolicy` & `IShippingFeePolicy` kế thừa `IPricingPolicy` và khóa `category() const final` + `calculateAmountCents(...) final`.<br>• `ReportExporter::exportReport()` để **non-virtual** (Template Method), kiểm chứng thứ tự `1 -> 2 -> 3` qua `StepRecordingExporter`. |
| **4. Sai lệch ngữ nghĩa khi dịch Python (*Translation Semantic Drift*)** | `translation_python/{money,policies,test_contracts}.py` (Hân) | • Trong Python, `isinstance(True, int)` trả về `True` (khác C++17), có thể để lọt `Money(True, "VND")` nếu chỉ kiểm tra `isinstance(x, int)`.<br>• `Protocol` (structural typing) không tự kiểm tra lúc runtime nếu thiếu `mypy --strict`.<br>• Class thường cho phép gán lại thuộc tính và không tự có `__hash__`. | • Chặn tường minh `if isinstance(value, bool)` trong `_require_strict_int`.<br>• Dùng `@dataclass(frozen=True, slots=True)` để đảm bảo immutability + `__eq__`/`__hash__` đồng bộ.<br>• CI chạy bắt buộc `mypy --strict` (`Success: no issues found`) + `unittest`/`pytest` (**11/11 OK**). |

---

## 2. Kết luận Kiểm toán Nhóm & Trạng thái Cá nhân `D7`

- **Nhận định chung:** Mọi gợi ý từ AI ở tầng `src/domain/`, `src/infrastructure/`, `src/presentation/`, và `translation_python/` đều đã được rà soát bằng kiểm tra tự động (`domain_boundary_guard.py`, `-Wall -Wextra -Wpedantic -Werror`, CTest 14/14, `unittest`/`mypy --strict`) và đọc hiểu mã nguồn thủ công.
- **Trạng thái 5 bản nhật ký cá nhân `docs/oop/D7_oop_ai_reflection/`:**
  - [x] [D7_Hao.md](D7_Hao.md)
  - [x] [D7_Han.md](D7_Han.md)
  - [x] [D7_Long.md](D7_Long.md)
  - [x] [D7_Dat.md](D7_Dat.md)
  - [ ] `D7_Duoc.md` *(Chờ Được nộp cá nhân)*
