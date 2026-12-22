# D7 Cá nhân (OOP) - Nhật ký Sử dụng AI & Bài Phản tư (Long)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`SR4`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Phân tích yêu cầu `SR4` và đối chiếu kiến trúc 3 tầng | Phần `SR4` trong `D2_oop_requirements.md`, `D3_draft_long.md` | Rà lại bảng bất biến và lược bỏ thuật ngữ thiết kế khỏi `D1`/`D2` để giữ thuần ngôn ngữ nghiệp vụ. |
| 2 | Antigravity AI | Xây dựng các port sự kiện và `Observers` | `src/domain/ports/{INotifier,IInventoryObserver,IOrderEventListener}.hpp`, `src/domain/Observers.{hpp,cpp}` | Kiểm tra `keepsPromise()`, xác minh không kéo `<iostream>/<fstream>` vào `src/domain/`, chạy `domain_boundary_guard.py` (0 vi phạm) và biên dịch `-Wall -Wextra -Wpedantic -Wshadow -Werror` (0 cảnh báo). |
| 3 | Antigravity AI | Viết `FakeNotifier` và bộ test biên, ngoại lệ, đa hình | `tests/fakes/FakeNotifier.hpp`, `tests/oop/test_observers.cpp` | Đọc kỹ từng ca test, chạy `test_observers` đạt **64/64 assertions PASS**, gồm cả kịch bản `FakeNotifier` ném lỗi giữa chừng. |
| 4 | Antigravity AI | Đồng bộ namespace, sơ đồ lớp tập trung và thẻ CRC | `D3_draft_long.md`, `docs/oop/D5_oop_evidence.md` | Đối chiếu nhánh tích hợp để thống nhất `namespace domain` / `domain::ports`, thông báo lỗi và cập nhật `OrderStatus::Expired` (`64/64 PASS`). |

---

## 2. Bài Phản tư Cá nhân

1. **Vướng mắc khi thiết kế Observer:**
   - Lúc đầu em dễ chọn `std::shared_ptr` cho observer hoặc đặt luôn logic lọc ngưỡng trong `EventDispatcher`. Sau khi xét kỹ vòng đời stack và Single Responsibility, em sửa `EventDispatcher` chỉ giữ con trỏ không sở hữu (`ports::IInventoryObserver*`, `ports::IOrderEventListener*`) và chỉ làm nhiệm vụ phát tin không trùng lặp; còn việc lọc ngưỡng đặt riêng trong từng observer.
   - Em cũng sửa thứ tự trong `LowStockAlertObserver`/`OrderLogObserver`: gọi `notifier_->send(...)` trước, chỉ tăng `alertCount_` / `notifiedCount_` khi gửi thành công để đảm bảo Strong Exception Safety.

2. **Những chỗ em tự rà và sửa lại sau khi tham khảo AI:**
   - Kiểm tra từng `#include` trong `src/domain/` để chắc chắn không lọt `<iostream>`, `<sstream>`, `<fstream>`, và đồng bộ lại chữ ký sự kiện với `Inventory` và `OrderService`.

3. **Điều rút ra rõ nhất về OOP:**
   - Em phân biệt được khi nào Observer hợp lý (thông báo 1 chiều trả `void`, dễ gắn thêm kênh nhận mới) và khi nào không nên dùng (giao dịch 1-1 cần giá trị trả về hoặc rollback đồng bộ).

4. **Phần em tự kiểm tra trước buổi hỏi đáp:**
   - Em tự lần lại được đường đi của lời gọi `dispatcher.notifyLowStock(event)` -> `IInventoryObserver::onLowStock` -> `LowStockAlertObserver::onLowStock` -> `INotifier::send` -> `FakeNotifier::send`, cùng thứ tự hủy an toàn trên stack giữa `Notifier`, `Observer` và `EventDispatcher`.
