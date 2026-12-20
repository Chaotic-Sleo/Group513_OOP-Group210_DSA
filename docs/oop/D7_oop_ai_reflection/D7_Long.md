# D7 Cá nhân (OOP) — Nhật ký Sử dụng AI & Bài Phản tư (Long)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`SR4`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách Long tự kiểm chứng & sửa lỗi |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Phân tích yêu cầu `SR4` từ đề bài nhóm và đối chiếu kiến trúc 3 tầng | Phần `SR4` trong `D2_oop_requirements.md`, `D3_draft_long.md` | Tự rà lại bảng bất biến và bỏ các thuật ngữ thiết kế khỏi `D1`/`D2` để giữ thuần ngôn ngữ nghiệp vụ. |
| 2 | Antigravity AI | Xây dựng Pure Abstract Interfaces, Value Objects sự kiện và `Observers` theo chuẩn Kmin OOP | `src/domain/ports/INotifier.hpp`, `IInventoryObserver.hpp`, `IOrderEventListener.hpp`, `src/domain/Observers.hpp/.cpp` | Tự rà bất biến `keepsPromise()`, kiểm tra không chứa `<iostream>/<fstream>` trong `src/domain/`, chạy `domain_boundary_guard.py` (0 vi phạm) và biên dịch `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror` (0 cảnh báo). |
| 3 | Antigravity AI | Viết `FakeNotifier` và bộ unit test kiểm thử biên, ngoại lệ, đa hình | `tests/fakes/FakeNotifier.hpp`, `tests/oop/test_observers.cpp` | Tự đọc từng ca test, chạy `test_observers.exe` đạt **64/64 assertions PASS** và đối chiếu kịch bản `FakeNotifier` ném lỗi giữa chừng. |
| 4 | Antigravity AI | Chuẩn hóa tên gọi, `namespace domain` / `domain::ports`, vẽ Mermaid Focused Class Diagram & Thẻ CRC | `D3_draft_long.md` | Đối chiếu trực tiếp nhánh `feat/duoc-core-sr2` của Được để thống nhất namespace, thông báo lỗi và chữ ký hàm giữa 2 module. |
| 5 | Antigravity AI | Rà soát & đồng bộ tích hợp sau merge của Hào (`feat/hao-sr1` $\rightarrow$ `origin/main` `32bfd61`) | `src/domain/ports/IOrderEventListener.hpp`, `tests/oop/test_observers.cpp`, `D3_draft_long.md`, `D5_draft_long.md`, `D6_draft_long.md` | Đối chiếu `integration_changes_hao.md`, cập nhật `OrderStatus::Expired`, bổ sung assertion kiểm chứng (`64/64 PASS`) và chạy kiểm chứng tương thích cùng `test_lifecycle_mc2`. |

---

## 2. Bài Phản tư Cá nhân (Góc nhìn OOP)

1. **Khó khăn kỹ thuật đã gặp khi thiết kế `Observer`:**
   - Lúc đầu dễ vướng vào việc giữ `std::shared_ptr` cho mọi observer hoặc nhầm lẫn trách nhiệm lọc ngưỡng vào trong `EventDispatcher`. Sau khi phân tích theo vòng đời stack và nguyên tắc Single Responsibility, `EventDispatcher` chỉ lưu danh sách con trỏ không sở hữu (`ports::IInventoryObserver*`, `ports::IOrderEventListener*`) và chỉ làm đúng nhiệm vụ phát tin không trùng lặp; còn quy tắc lọc ngưỡng thuộc về từng observer cụ thể.
   - Khi kênh gửi gặp lỗi giữa chừng (`INotifier::send` ném `std::runtime_error`), bộ đếm `alertCount_` / `notifiedCount_` chỉ được phép tăng **sau** khi lời gọi `send()` thành công để bảo đảm Strong Exception Safety.

2. **Điểm tự kiểm tra và chỉnh sửa lại sau khi dùng AI hỗ trợ:**
   - Phải rà lại các file `.hpp`/`.cpp` trong `src/domain/` để bảo đảm tuyệt đối không kéo thư viện I/O (`<iostream>`, `<sstream>`, `<fstream>`), đồng thời đồng bộ lại `namespace domain` / `namespace domain::ports` cho khớp với module `Inventory` của Được trước khi tích hợp.

3. **Bài học lớn nhất về OOP qua phần việc `SR4`:**
   - Hiểu rõ khi nào **nên dùng Observer** (thông báo sự kiện trả về `void`, tách rời kênh gửi mở rộng được) và khi nào **không nên dùng Observer** (những thao tác giao dịch 1-1 cần trả về kết quả ngay hoặc cần rollback đồng bộ).

4. **Khả năng tự trace luồng thực thi không cần AI:**
   - Nắm chắc đường đi của một lời gọi `dispatcher.notifyLowStock(event)` $\rightarrow$ hàm ảo `IInventoryObserver::onLowStock` $\rightarrow$ `LowStockAlertObserver::onLowStock` $\rightarrow$ hàm ảo `INotifier::send` $\rightarrow$ `FakeNotifier::send` cùng thứ tự khởi tạo/hủy stack của `Notifier`, `Observer`, và `EventDispatcher`.
