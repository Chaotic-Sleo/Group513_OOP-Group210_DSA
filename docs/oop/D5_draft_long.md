# D5_draft_long — Bằng chứng Biên dịch Sạch, Kiểm thử & Sanitizer (Long)

> **Chủ sở hữu:** Long · **Phạm vi:** Module `SR4` Observer (`domain::Observers`, `domain::ports`, `tests/oop/test_observers.cpp`) & ranh giới Domain Core.

---

## 1. Kết quả Biên dịch Nghiêm ngặt & Kiểm thử Đơn vị (Windows `g++ 16.1.0`)

| Hạng mục kiểm chứng | Lệnh thực thi | Kết quả |
| :--- | :--- | :--- |
| **Biên dịch Test OOP nghiêm ngặt** | `g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror -Isrc -Itests src/domain/Observers.cpp tests/oop/test_observers.cpp -o build/test_observers.exe` | **Exit code 0 — 0 errors, 0 warnings** |
| **Chạy Unit Test OOP (`FakeNotifier`)** | `.\build\test_observers.exe` | **Exit code 0 — `[Long OOP Tests] Passed: 51, Failed: 0`** |
| **Kiểm tra Ranh giới Domain Core** | `python .agents/hooks/domain_boundary_guard.py` quét `src/domain/` | **Exit code 0 — 5 files scanned, 0 violations** |

### Log chạy kiểm thử thực tế
```text
[Long OOP Tests] Passed: 51, Failed: 0
```

### Nhóm ca kiểm thử đã bao phủ (51 assertions)
1. **Bất biến Value Object & toán tử so sánh (`testEventInvariants`):** Kiểm tra `LowStockEvent` và `OrderEvent` giữ `keepsPromise()`, từ chối SKU rỗng, tồn kho âm, ngưỡng `< 1`, mã đơn rỗng, chuyển trạng thái giả sang chính nó; kiểm tra `==`, `!=`, `orderStatusToString`, `isImportantOrderStatus`.
2. **Ngưỡng cảnh báo tồn kho (`testLowStockObserver`):** Kiểm tra `availableQty > threshold` (không gửi), `== threshold` (gửi), `== 0` (gửi mức khẩn), và từ chối tên bộ phận rỗng / ngưỡng `< 1`.
3. **Lọc mốc đơn hàng (`testOrderLogObserver`):** Kiểm tra chế độ `onlyImportant = true` bỏ qua `Packed` nhưng nhận `Shipped`, trong khi `onlyImportant = false` nhận tất cả.
4. **An toàn ngoại lệ (`testExceptionSafety`):** Dùng `FakeNotifier::setShouldFail(true)` ném `std::runtime_error`, xác nhận `alertCount()` và `notifiedCount()` không tăng khống.
5. **Đa hình & điều phối (`testDispatcherAndPolymorphism`):** Kiểm tra đăng ký không trùng lặp, phát đa hình tới nhiều observer độc lập và hủy đăng ký qua `removeInventoryObserver`.

---

## 2. Minh chứng ASan / UBSan trên Ubuntu

- Đã chạy kiểm chứng `-fsanitize=address,undefined` trên **Ubuntu 26.04.1 LTS** (`g++ 15.2.0`, `cmake 4.2.3`) với kết quả `0` memory leak, `0` undefined behavior:

![Kết quả chạy ASan/UBSan trên Ubuntu](images/ubuntu_asan_screenshot.png)

*(Ghi chú đồng bộ: Ảnh trên được chụp trước khi đồng bộ sang `namespace domain`; sau khi gộp PR lên nhánh `feat/long-sr4` và tích hợp `CMakeLists.txt`, cần chạy lại CMake ASan/UBSan trên GitHub CI / Ubuntu để chốt log cho bản hợp nhất cuối cùng:)*

```bash
cmake -S . -B build-asan -DENABLE_SANITIZERS=ON -DENABLE_WERROR=ON
cmake --build build-asan
ASAN_OPTIONS=detect_leaks=1 ctest --test-dir build-asan --output-on-failure
```
