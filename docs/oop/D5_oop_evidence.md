# D5_oop_evidence — Bằng chứng Kiểm thử, Biên dịch Sạch, Sanitizer & Nhật ký Debug OOP

> **Điều phối tổng hợp Nhật ký Debug:** Đạt · **Điều phối Ubuntu ASan/UBSan:** Long · **Điều phối Lifetime Log MC2:** Hào  
> **Mục tiêu (OOP Mục 5.3):** Tổng hợp đủ 4 loại bằng chứng: (1) Unit test hợp lệ/biên/vi phạm & Fake viết tay, (2) Biên dịch sạch `-std=c++17 -Wall -Wextra -Wpedantic`, (3) Chạy sạch Ubuntu `-fsanitize=address,undefined`, (4) Lifetime Log MC2 & Nhật ký Debug OOP toàn nhóm.

---

## 1. Bảng Tổng hợp Kết quả Biên dịch & Unit Test OOP (Cập nhật theo Tiến độ PR)

| Module / Chủ sở hữu | Target Test | Cờ biên dịch | Kết quả Thực chạy | Trạng thái |
| :--- | :--- | :--- | :--- | :---: |
| **SR4 — Observer (`Long`)** | `test_observers` (`FakeNotifier`) | `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` | **51/51 assertions PASS** + Ubuntu ASan/UBSan sạch ([D5_draft_long.md](D5_draft_long.md)) | Hoàn tất |
| **SR5 / MC2 — RAII Storage & PolicyFactory (`Đạt`)** | `test_raii_storage` (`CsvStorage`, `FileAuditLogger`, `PolicyFactory`) | `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` | **75/75 assertions PASS**, 0 errors, 0 warnings | Hoàn tất (Win) / Chờ CI Ubuntu |
| **SR5 / MC2 — Fakes & 15m Expiry (`Đạt`)** | `test_reservation_expiry_fake` (`FakeClock`, `InMemoryStorage`, `SpyLogger`) | `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` | **42/42 assertions PASS**, 0 errors, 0 warnings | Hoàn tất (Win) / Chờ CI Ubuntu |
| **Kiểm tra Ranh giới Domain Core** | `.agents/hooks/domain_boundary_guard.py --scan-all` | Python 3.13 | **Exit code 0 — 0 violations** | Hoàn tất |
| **MC1 / SR2 — Product, Inventory, Money (`Được`)** | `test_inventory_invariants` | `-std=c++17 -Wall -Wextra -Wpedantic -Werror` | **PASSED** trên bản tích hợp CTest (`feat/hao-sr1`) | Hoàn tất (Win) / Chờ CI Ubuntu |
| **MC2 / SR1 — Order, StockReservation (`Hào`)** | `test_lifecycle_mc2` | `-std=c++17 -Wall -Wextra -Wpedantic -Werror` (`-Wshadow` check riêng 0 warnings) | **PASSED** (kèm Lifetime Log `RESERVATION_CREATED/COMMITTED/RELEASED/EXPIRED/DESTROYED`, chi tiết tại [D5_draft_hao.md](D5_draft_hao.md)) | Hoàn tất (Win) / Chờ CI Ubuntu |
| **MC3 / SR3 — Policies & Python (`Hân`)** | `test_mc3_policies`, `pytest`, `mypy --strict` | Chờ PR của Hân | *(Sẽ cập nhật)* | Chờ PR |

---

## 2. Bằng chứng Thực chạy Chi tiết Phần của Đạt (`SR5` & `MC2` RAII/Fakes)

### 2.1 Lệnh biên dịch nghiêm ngặt & kết quả trên Windows (`MSYS2 g++ 15.2.0`)
```powershell
python .agents/hooks/domain_boundary_guard.py --scan-all
g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror -Isrc -Itests \
    src/domain/PolicyFactory.cpp src/infrastructure/CsvStorage.cpp \
    src/infrastructure/FileAuditLogger.cpp src/infrastructure/SystemClock.cpp \
    tests/oop/test_raii_storage.cpp -o build/win-check/test_raii_storage.exe
g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror -Isrc -Itests \
    src/domain/PolicyFactory.cpp tests/oop/test_reservation_expiry_fake.cpp \
    -o build/win-check/test_reservation_expiry_fake.exe
```

**Kết quả thực tế (0 errors, 0 warnings):**
```text
Domain boundary scan passed (0 violations).
[Dat OOP RAII & PolicyFactory Tests] Passed: 75, Failed: 0
[Dat OOP FakeClock & Fakes Tests] Passed: 42, Failed: 0
```

### 2.2 Các nhóm ca kiểm thử đã bao phủ (117 assertions của Đạt)
1. **RAII `CsvStorage` Round-trip & Exception Safety (`test_raii_storage.cpp`):**
   - Kiểm tra mã hóa/giải mã RFC-4180 CSV cho tên sản phẩm chứa dấu phẩy và dấu ngoặc kép (`"Laptop Pro 16\", Silver, 32GB"`).
   - Tiêm tệp CSV hỏng cột số (`NOT_A_NUMBER`) và hỏng bất biến (`reserved > physical`) $\rightarrow$ xác nhận ném `std::runtime_error`, `CsvStorage::activeOpenHandles() == 0` ngay sau khi bắt ngoại lệ, và trên Windows gọi `std::remove()` xóa ngay được tệp (chứng minh OS file lock đã đóng triệt để!).
2. **RAII `FileAuditLogger` khi có Ngoại lệ & Move Semantics:**
   - Mở logger (`activeOpenLoggers() == 1`), ghi 2 dòng kiểm toán, cố tình `throw std::runtime_error` trước khi thoát khối $\rightarrow$ xác nhận `activeOpenLoggers() == 0` và cả 2 dòng đều đã xả xuống đĩa an toàn.
   - Chuyển quyền sở hữu bằng `std::move`: nguồn chuyển về `!isOpen()`, ném `std::logic_error` nếu cố ghi tiếp, đích tiếp tục ghi và tự đóng duy nhất 1 lần.
3. **Config-driven `PolicyFactory` & Open/Closed Extension:**
   - Nạp đủ 5 loại quy tắc khuyến mãi/ship qua chuỗi CSV mà bên gọi chỉ giữ `std::unique_ptr<ports::IPricingPolicy>`.
   - Từ chối tham số biên/sai (âm tiền, giảm > 90%, loại không tồn tại, chuỗi số dính chữ).
   - Đăng ký động loại mới `"vip_zero_shipping"` qua `registerPolicyType()` không cần sửa `PolicyFactory.cpp`.
4. **Kiểm thử 3 Fakes thật trong kịch bản giữ chỗ hết hạn 15 phút (`test_reservation_expiry_fake.cpp`):**
   - Dùng `FakeClock` tiến từ `t = 1000` $\rightarrow$ `t = 1899` (14m59s: chưa hết hạn) $\rightarrow$ `t = 1900` (đúng 15m00s: tự giải phóng hàng giữ chỗ về kho khả dụng và ghi `RESERVE_EXPIRE` đúng timestamp `1900` vào `SpyLogger`).
   - Tiêm lỗi vào `InMemoryStorage::setFailOnSave(true)` và `SpyLogger::setShouldFail(true)` để chứng minh Strong Exception Safety (trạng thái tồn kho quay lui nguyên vẹn).

### 2.3 Xác nhận Ubuntu ASan / UBSan (`oop-sanitize`)
- Toàn bộ test của Đạt đã được đăng ký vào `CMakeLists.txt` (`test_raii_storage`, `test_reservation_expiry_fake`) để chạy tự động trên GitHub Actions `ubuntu-latest` qua `cmake --preset oop-sanitize && ctest --preset oop-sanitize`.
- *(Sau khi CI chạy trên PR `feat/dat-sr5` và Long kiểm tra chéo trên Ubuntu, log ASan/UBSan đầy đủ sẽ được đính kèm tại đây).*

---

## 3. Khung Nhật ký Vòng đời MC2 (Lifetime Log — Hào chủ trì)

Toàn bộ ca kiểm thử `test_lifecycle_mc2` nối trực tiếp `OrderService` $\rightarrow$ `domain::Inventory` (`Được`) $\rightarrow$ `FakeClock` / `SpyLogger` (`Đạt`) $\rightarrow$ `OrderLogObserver` / `FakeNotifier` (`Long`) đều phát đầy đủ chuỗi sự kiện kiểm toán vòng đời:
- Khởi tạo giữ chỗ $\rightarrow$ `RESERVATION_CREATED` (`order=...,sku=...,qty=...`).
- Xuất kho (`Shipped`) $\rightarrow$ `RESERVATION_COMMITTED` (trừ dứt điểm `physicalStock_` và `reservedStock_`).
- Hủy trước giao (`cancelOrder`) $\rightarrow$ `RESERVATION_RELEASED` (chặn giải phóng lần 2).
- Hết hạn 15 phút (`900s`) khi `confirmPayment()` hoặc `sweepExpiredReservations()` $\rightarrow$ `RESERVATION_EXPIRED`.
- Hủy đối tượng khi thoát scope (`~StockReservation`) $\rightarrow$ `RESERVATION_DESTROYED` (bao bọc `try/catch` không ném ngoại lệ).

Xem bảng chi tiết tại [D5_draft_hao.md](D5_draft_hao.md).

---

## 4. Khung Tổng hợp Nhật ký Debug OOP Toàn Nhóm (Đạt chủ trì)

| ID | Thành viên | Thời điểm | Triệu chứng / Bế tắc thực tế | Nguyên nhân gốc rễ (Root Cause) | Cách khắc phục & Ca test kiểm chứng |
| :---: | :---: | :---: | :--- | :--- | :--- |
| **DBG-OOP-01** | **Đạt** | Tuần 6–8 | Rủi ro vi phạm ranh giới `src/domain/` khi muốn dùng `std::istringstream` để tách dòng cấu hình trong `PolicyFactory.cpp`. | Hook `domain_boundary_guard.py` cấm toàn bộ `<iostream|fstream|sstream|chrono|random>` trong `src/domain/` để giữ Domain Core hoàn toàn thuần khiết. | Tự viết bộ tách chuỗi thuần trên `std::string::find`/`substr` + `parseStrictInt64` dùng `std::stoll` kiểm tra ký tự thừa (`processed == trimmed.size()`); chạy `domain_boundary_guard.py --scan-all` đạt **0 violations**. |
| **DBG-OOP-02** | **Đạt** | Tuần 8 | Trên Windows, nếu tệp CSV bị lỗi định dạng giữa lúc đọc mà stream chưa đóng trước khi ném ngoại lệ hoặc kiểm thử xóa tệp tạm ngay trong khối `catch`, `std::remove()` có thể thất bại do OS vẫn khóa file handle. | Nếu dùng con trỏ tệp thô hoặc đóng thủ công ở cuối hàm, đường đi `throw` sẽ bỏ qua lệnh `close()`. | Đóng gói `ScopedInputFile` / `ScopedOutputFile` (RAII non-copyable) + bộ đếm `activeOpenHandles()`, xác minh bằng `testCsvStorageRaiiOnExceptions()` (`activeOpenHandles() == 0` và `std::remove() == 0` ngay sau `catch`). |
| **DBG-OOP-03** | **Long** | Tuần 8 | Bộ đếm `alertCount_`/`notifiedCount_` tăng sai lệch khi kênh gửi `INotifier::send()` ném `std::runtime_error` giữa chừng. | Tăng bộ đếm trước khi gọi `send()` làm phá Strong Exception Safety. | Đảo thứ tự: gọi `notifier_->send(...)` trước, chỉ tăng bộ đếm sau khi gửi thành công (`testExceptionSafety()` trong `test_observers.cpp`). |
| **DBG-OOP-04** | **Hào** | Tuần 8–10 | Khi từ chối `Undo` thao tác nhập kho vì tồn kho đã bị khách giữ chỗ, nếu pop lệnh trước khi gọi `undo()` thì lệnh bị mất khỏi Undo stack. | Gọi `popUndoToRedo()` trước bước kiểm tra bất biến `availableStock >= qty`. | Thực thi `stacks_.topUndo()->undo()` trước trong `DualStackCommandHistory::undo()`, chỉ dịch sang `Redo` sau khi thành công (`testSr1UndoRedoAndSafeInvariantRejection`). |
| **DBG-OOP-05** | **Được** | *(Chờ cập nhật)* | *(Bế tắc thực tế về Value Object `Money`/`Sku`/`Inventory`)* | *(Sẽ bổ sung khi merge SR2)* | *(Sẽ bổ sung)* |
| **DBG-OOP-06** | **Hân** | *(Chờ cập nhật)* | *(Bế tắc thực tế về đa hình MC3 / dịch Python `mypy --strict`)* | *(Sẽ bổ sung khi merge SR3)* | *(Sẽ bổ sung)* |
