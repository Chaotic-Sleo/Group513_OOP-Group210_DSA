# D5_oop_evidence - Bằng chứng Kiểm thử, Biên dịch Sạch, Sanitizer & Nhật ký Debug OOP

> **Điều phối Nhật ký Debug:** Long · **Điều phối Ubuntu ASan/UBSan:** Long · **Lifetime Log MC2:** Hào  
> **Mục tiêu (OOP Mục 5.3):** Tổng hợp đủ 4 loại bằng chứng: (1) Unit test hợp lệ/biên/vi phạm & Fake viết tay, (2) Biên dịch sạch `-std=c++17 -Wall -Wextra -Wpedantic -Werror`, (3) Chạy sạch Ubuntu `-fsanitize=address,undefined`, (4) Lifetime Log MC2 & Nhật ký Debug OOP toàn nhóm.

---

## 1. Bảng Tổng hợp Kết quả Biên dịch & Unit Test OOP (5/5 Thành viên đã hợp nhất trên `main`)

| Module / Chủ sở hữu | Target Test | Cờ biên dịch | Kết quả Thực chạy | Trạng thái |
| :--- | :--- | :--- | :--- | :---: |
| **Kiểm tra Ranh giới Domain Core** | `.agents/hooks/domain_boundary_guard.py --scan-all` | Python | **Exit code 0 - 0 violations** | Hoàn tất |
| **MC1 / SR2 - Product, Inventory, Money (`Được`)** | `test_inventory_invariants` | `-std=c++17 -Wall -Wextra -Wpedantic -Werror` | **90/90 assertions PASS** (`D5_draft_duoc_mc1.md`, Ubuntu WSL ASan sạch) | Hoàn tất |
| **MC2 / SR1 - Order, StockReservation (`Hào`)** | `test_lifecycle_mc2` | `-std=c++17 -Wall -Wextra -Wpedantic -Werror` (Debug & Release `-O2 -DNDEBUG`) | **64/64 assertions PASS** (`CHECK()` chạy cả `-DNDEBUG`, kèm Lifetime Log MC2 tại [D5_draft_hao.md](D5_draft_hao.md)) | Hoàn tất |
| **MC3 / SR3 - Policies & ReportExporter (`Hân`)** | `test_mc3_policies` | `-std=c++17 -Wall -Wextra -Wpedantic -Werror` | **77/77 assertions PASS** | Hoàn tất |
| **Python 3.12+ - `translation_python/` (`Được`)** | `translation_python/` | `unittest` / `pytest` / `mypy --strict` | Python **11/11 OK** (`unittest` local; CI Ubuntu chạy thêm `pytest` & `mypy --strict`) | Hoàn tất |
| **SR4 - Observer (`Long`)** | `test_observers` (`FakeNotifier`) | `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` | **64/64 assertions PASS** (đồng bộ `OrderStatus::Expired`, [D5_draft_long.md](D5_draft_long.md)) | Hoàn tất |
| **SR5 / MC2 - RAII Storage & PolicyFactory (`Đạt`)** | `test_raii_storage` (`CsvStorage`, `FileAuditLogger`, `PolicyFactory`) | `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` | **75/75 assertions PASS**, 0 errors, 0 warnings | Hoàn tất |
| **SR5 / MC2 - Fakes & 15m Expiry (`Đạt`)** | `test_reservation_expiry_fake` (`FakeClock`, `InMemoryStorage`, `SpyLogger`) | `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` | **42/42 assertions PASS**, 0 errors, 0 warnings | Hoàn tất |
| **Tổng hợp CTest toàn repo** | `ctest --preset win-dev --output-on-failure` | `-DENABLE_WERROR=ON` | **14/14 PASSED (100%)** trong `4.22 sec`, **0 warnings** | Hoàn tất |

---

## 2. Bằng chứng Chạy Ứng dụng Hợp nhất (`ConsoleCli` + RAII `CsvStorage`)

Lệnh thực thi trên Windows (`MSYS2 g++ 15.2.0`):
```powershell
.\build\win-dev\ecommerce_app.exe
```
Kết quả thực tế (exit `0`):
- `Batch Accepted / Duplicates : 3 / 1` (Được `MC1`/`SR2`)
- `Trie Prefix 'LAP' Matches   : 2` (Long `SR4`)
- `Dispatched First (MC2a Heap): ORD-1001 (Total: 72000000 VND)` (Hào `MC2`/`MC2a` + Hân `MC3` `capped_percentage_promo`: `75M - min(7.5M, 3M) = 72M`)
- `LAPTOP-PRO16 Available/Phys : 5 / 5`
- `Recent Movements Window     : 2` (Đạt `SR5` `CircularBuffer`)
- `Admin Undo Stack Depth      : 1` (Hào `SR1` `DualStack`)
- `Price Range [2M..20M] Hits  : 2` & `PrefixSum Period Revenue : 76400000 VND` & `Report Format Exported : PlainText (469 bytes)` (Hân `MC2b`/`SR3`)
- `CSV Snapshot Reloaded       : 3 products / 2 orders / 2 policies` với **`Active Persistence Handles : 0`** (Đạt `MC2` RAII `CsvStorage`)

Chế độ tương tác `.\build\win-dev\ecommerce_app.exe --interactive` đã kiểm chứng menu `[1]` tra cứu SKU, `[2]` autocomplete `LAP`, `[5]` Undo restock (`avail 5 -> 3`), `[9]` cố tình vi phạm bất biến (`Money(-100)` và `reserveStock(99999)` đều `[REJECTED]`, tồn kho giữ nguyên `3/3 -> 3/3`), và `[8]` lưu/nạp lại CSV (`activeOpenHandles=0`).

---

## 3. Bằng chứng Ubuntu ASan / UBSan (`-fsanitize=address,undefined -Werror`)

- **Bằng chứng CI Ubuntu `14/14` mới nhất trên `main` (GitHub Actions `Unified OOP & DSA CI` - Run #18, commit `8e023e2`, `ubuntu-latest`, GCC 15.2.0):**
  - Ảnh chụp lưu tại [images/ubuntu_ci_14_of_14.png](images/ubuntu_ci_14_of_14.png) (workflow [.github/workflows/ci.yml](../../.github/workflows/ci.yml)):
    1. `Check OOP Domain boundary rules`: **0 violations** (`0s`).
    2. `Configure & Build with ASan + UBSan + Werror`: build sạch toàn bộ target, **0 warnings** (`1m 32s`).
    3. `Run C++ Unit Tests under Sanitizers`: **14/14 PASSED (100% tests passed out of 14)** trong `1.07 sec` - **0 memory leaks, 0 UB**.
    4. `Verify Release Benchmark Build (-O2 -DNDEBUG)`: build sạch toàn bộ binary benchmark (`26s`).
    5. `Run Python Translation Tests & Strict Type Check`: `unittest` **11/11 OK**, `pytest` **11 passed**, `mypy --strict` **Success: no issues found in 5 source files** (`2s`).

![GitHub Actions Ubuntu ASan/UBSan 14/14 PASS](images/ubuntu_ci_14_of_14.png)

*Ghi chú: Ảnh CI Run #18 chụp tại commit `8e023e2` (mốc chốt toàn bộ mã nguồn C++/Python và 14/14 unit test); các commit kế tiếp trên nhánh `main` chỉ cập nhật tài liệu báo cáo trong `docs/`, không sửa mã nguồn hay ca kiểm thử.*

- **Ảnh chụp cục bộ lịch sử (Ubuntu VM):** [images/ubuntu_asan_screenshot.png](images/ubuntu_asan_screenshot.png) ghi nhận phiên chạy trên **Ubuntu 26.04.1 LTS** tại nhánh `feat/long-sr4` (`3/3` test khi đó: `core_smoke_tests`, `test_observers` 51/51, `test_trie_ro5` 1,594/1,594 - **0 warnings, 0 leaks, 0 UB**).

---

## 4. Nhật ký Vòng đời MC2 (Lifetime Log - Hào chủ trì)

Ca kiểm thử `test_lifecycle_mc2` (**64/64 PASS** ở cả Debug & Release `-DNDEBUG`) nối trực tiếp `OrderService` $\rightarrow$ `domain::Inventory` (`Được`) $\rightarrow$ `FakeClock` / `SpyLogger` (`Đạt`) $\rightarrow$ `OrderLogObserver` / `FakeNotifier` (`Long`), phát đầy đủ chuỗi sự kiện kiểm toán vòng đời:
- `RESERVATION_CREATED` $\rightarrow$ `RESERVATION_COMMITTED` (`Shipped`) / `RESERVATION_RELEASED` (`cancelOrder`, chặn double-release) / `RESERVATION_EXPIRED` (TTL `900s`) $\rightarrow$ `RESERVATION_DESTROYED` (`~StockReservation`, `try/catch` không ném ngoại lệ).

Xem chi tiết tại [D5_draft_hao.md](D5_draft_hao.md) và [D5_draft_han.md](D5_draft_han.md).

---

## 5. Tổng hợp Nhật ký Debug OOP Toàn Nhóm (Long điều phối)

| ID | Thành viên | Thời điểm | Triệu chứng / Bế tắc thực tế | Nguyên nhân gốc rễ (Root Cause) | Cách khắc phục & Ca test kiểm chứng |
| :---: | :---: | :---: | :--- | :--- | :--- |
| **DBG-OOP-01** | **Đạt** | Tuần 6–8 | Rủi ro vi phạm ranh giới `src/domain/` khi muốn dùng `std::istringstream` trong `PolicyFactory.cpp`. | Hook `domain_boundary_guard.py` cấm `<iostream|fstream|sstream|chrono|random>` trong `src/domain/`. | Tự tách chuỗi thuần trên `std::string::find`/`substr` + `stoll` kiểm tra `processed == trimmed.size()` (`0 violations`). |
| **DBG-OOP-02** | **Đạt** | Tuần 8 | Tệp CSV lỗi định dạng giữa lúc đọc có thể giữ OS file lock trên Windows nếu không đóng trước khi `throw`. | Đường đi ngoại lệ bỏ qua lệnh `close()` thủ công. | Đóng gói `ScopedInputFile`/`ScopedOutputFile` (RAII non-copyable) + `activeOpenHandles() == 0` (`test_raii_storage` **75/75**). |
| **DBG-OOP-03** | **Long** | Tuần 8 | Bộ đếm `alertCount_`/`notifiedCount_` tăng sai khi `INotifier::send()` ném `std::runtime_error`. | Tăng bộ đếm trước khi gọi `send()` phá Strong Exception Safety. | Gọi `notifier_->send(...)` trước, chỉ tăng bộ đếm sau khi gửi thành công (`test_observers` **64/64**). |
| **DBG-OOP-04** | **Hào** | Tuần 8–10 | Hoàn tác `Undo` nhập kho khi hàng đã bị giữ chỗ có thể làm mất lệnh khỏi Undo stack; `<cassert>` trong test bị tắt ở Release `-DNDEBUG`. | Pop lệnh trước khi kiểm tra bất biến `availableStock >= qty`; `assert(threw)` tạo cảnh báo `-Wunused-but-set-variable` khi Release. | Gọi `topUndo()->undo()` trước khi `popUndoToRedo()`; thay `<cassert>` bằng macro `CHECK()` chạy cả Debug & Release (`test_lifecycle_mc2` **64/64**, **0 warnings `-Werror`**). |
| **DBG-OOP-05** | **Được** | Tuần 6–9 | Phiên bản đầu gộp định nghĩa `Money`/`Sku`/`Quantity` trong `.hpp`, thiếu `keepsPromise()` đồng bộ và dùng ngoại lệ hỗn hợp ngoài phạm vi MINCLASS; rủi ro làm lệch trạng thái nếu `Product::commitReservation()` gán biến thành viên trước khi tính xong cả `nextReserved` và `nextPhysical`. | Chưa tách `.hpp`/`.cpp` chuẩn MINCLASS Ch.01–14; cần kiểm soát chuẩn hóa chuỗi SKU (`"  ao-01 "` $\equiv$ `"AO-01"`), chặn trừ/cộng khác đơn vị tiền & tràn `long long`, đồng thời bảo vệ Strong Exception Safety trước khi ghi đè trạng thái. | Tách trọn vẹn `Money`/`Sku`/`Quantity` thành `.hpp`/`.cpp`, bổ sung `keepsPromise()` + `assert(keepsPromise())` (sạch `-O2 -DNDEBUG -Werror`), chuẩn hóa ngoại lệ về `std::invalid_argument`/`std::runtime_error`, tính `nextReserved`/`nextPhysical` trước khi gán (`test_inventory_invariants` **90/90 PASS**, `domain_boundary_guard.py` **0 violations**). Đồng thời chặn bẫy Python `isinstance(True, int) == True` bằng `if isinstance(value, bool)` trong `_require_strict_int` (`translation_python/` **11/11** + `mypy --strict`). |
| **DBG-OOP-06** | **Hân** | Tuần 10–12 | Nguy cơ tràn số nguyên `int64_t` khi tính `%` khuyến mãi gần `INT64_MAX`. | Tính `subtotal * percent / 100` có thể tràn trung gian trước khi chia. | Đổi sang công thức `q * p + (r * p) / 100` và kiểm tra biên tràn `std::overflow_error` (`test_mc3_policies` **77/77 PASS**). |
