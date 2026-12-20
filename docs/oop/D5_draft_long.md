# D5_draft_long — Bằng chứng Biên dịch Sạch, Kiểm thử & Sanitizer (Long)

> **Chủ sở hữu:** Long · **Phạm vi:** Module `SR4` Observer (`domain::Observers`, `domain::ports`, `tests/oop/test_observers.cpp`) & ranh giới Domain Core.

---

## 1. Kết quả Biên dịch Nghiêm ngặt & Kiểm thử Đơn vị (Windows `g++ 16.1.0`, sau đồng bộ `OrderStatus::Expired`)

| Hạng mục kiểm chứng | Lệnh thực thi | Kết quả |
| :--- | :--- | :--- |
| **Biên dịch Test OOP nghiêm ngặt** | `g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror -Isrc -Itests src/domain/Observers.cpp tests/oop/test_observers.cpp -o build/test_observers.exe` | **Exit code 0 — 0 errors, 0 warnings** |
| **Chạy Unit Test OOP (`FakeNotifier`)** | `.\build\test_observers.exe` | **Exit code 0 — `[Long OOP Tests] Passed: 64, Failed: 0`** |
| **Kiểm tra Ranh giới Domain Core** | `python .agents/hooks/domain_boundary_guard.py --scan-all` | **Exit code 0 — 0 violations** |
| **Kiểm tra tương thích `origin/main` (`32bfd61`)** | Biên dịch 11 tệp `.cpp` của `domain_core` + `test_lifecycle_mc2` + `test_observers` | **Exit code 0 — `test_lifecycle_mc2` PASS, `test_observers` 64/64 PASS** |

---

## 2. Bằng chứng Kiểm tra Ubuntu ASan / UBSan (`-fsanitize=address,undefined -Werror`)

- **Phạm vi ảnh chụp & log dưới đây:** Đây là kết quả chạy trên **Ubuntu 26.04.1 LTS** (`g++ 15.2.0`, `cmake 4.2.3`) tại nhánh **`feat/long-sr4` (`51/51` assertions) trước đợt bổ sung ca kiểm thử `OrderStatus::Expired` (`64/64` assertions)**.
- **Trạng thái bản cập nhật `OrderStatus::Expired` (`64/64` assertions):** Bản mới giữ nguyên thiết kế Rule of Zero (không `new`/`delete` trần trong `src/domain/`), đã biên dịch và kiểm chứng sạch trên Windows (`g++ 16.1.0 -Wall -Wextra -Wpedantic -Wshadow -Werror`) cùng `origin/main` (`32bfd61`, `12/12 CTest`), và đang trong kế hoạch chạy lại CI Ubuntu ASan/UBSan toàn nhóm khi hợp nhất đủ 5 thành viên.
- **Lệnh thực thi trên nhánh `feat/long-sr4`:**
  ```bash
  python3 .agents/hooks/domain_boundary_guard.py --scan-all
  cmake --preset oop-sanitize && cmake --build --preset oop-sanitize
  ctest --preset oop-sanitize --output-on-failure
  ASAN_OPTIONS=detect_leaks=1 ./build/oop-sanitize/test_observers
  ```
- **Log thực tế (`feat/long-sr4`, 51/51 assertions trước khi thêm `Expired`):**
  ```text
  === BOUNDARY GUARD ===
  Domain boundary scan passed (0 violations).
  === CTEST oop-sanitize ===
  1/3 Test #1: core_smoke_tests .................   Passed    0.03 sec
  2/3 Test #2: test_observers ...................   Passed    0.02 sec
  3/3 Test #3: test_trie_ro5 ....................   Passed    0.03 sec
  100% tests passed, 0 tests failed out of 3
  === DIRECT ASAN RUN ===
  [Long OOP Tests] Passed: 51, Failed: 0
  ```
- **Kết luận ASan/UBSan (`feat/long-sr4`):** **0 compiler warnings (`-Werror`), 0 memory leaks, 0 use-after-free, 0 undefined behavior.**

![Kết quả chạy ASan/UBSan trên Ubuntu (nhánh feat/long-sr4)](images/ubuntu_asan_screenshot.png)

---

## 3. Nhóm ca kiểm thử đã bao phủ (64 assertions sau khi bổ sung `OrderStatus::Expired`)
1. **Bất biến Value Object & toán tử so sánh (`testEventInvariants`):** Kiểm tra `LowStockEvent` và `OrderEvent` giữ `keepsPromise()`, từ chối SKU rỗng, tồn kho âm, ngưỡng `< 1`, mã đơn rỗng, chuyển trạng thái giả sang chính nó (kể cả `Expired -> Expired`); kiểm tra `==`, `!=`, `orderStatusToString(OrderStatus::Expired) == "Expired"`, `isImportantOrderStatus(OrderStatus::Expired) == true`.
2. **Ngưỡng cảnh báo tồn kho (`testLowStockObserver`):** Kiểm tra `availableQty > threshold` (không gửi), `== threshold` (gửi), `== 0` (gửi mức khẩn), và từ chối tên bộ phận rỗng / ngưỡng `< 1`.
3. **Lọc mốc đơn hàng (`testOrderLogObserver`):** Kiểm tra chế độ `onlyImportant = true` bỏ qua `Packed` nhưng nhận `Shipped` và `Expired` (`ORD-11: Draft -> Expired` $\rightarrow$ `"[DON HANG] ORD-11: Draft -> Expired"`), trong khi `onlyImportant = false` nhận tất cả.
4. **An toàn ngoại lệ (`testExceptionSafety`):** Dùng `FakeNotifier::setShouldFail(true)` ném `std::runtime_error`, xác nhận `alertCount()` và `notifiedCount()` không tăng khống.
5. **Đa hình & điều phối (`testDispatcherAndPolymorphism`):** Kiểm tra đăng ký không trùng lặp, phát đa hình tới nhiều observer độc lập và hủy đăng ký qua `removeInventoryObserver`.
