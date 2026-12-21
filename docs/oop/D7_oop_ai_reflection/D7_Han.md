# D7 Cá nhân (OOP) — Nhật ký Sử dụng AI & Bài Phản tư (Hân)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`MC3`, `SR3`, `translation_python/`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách Hân tự kiểm chứng & sửa lỗi |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Phân tích tích hợp `IPromotionPolicy` & `IShippingFeePolicy` tương thích `ports::IPricingPolicy` của Đạt & `Order` của Hào | `src/domain/ports/{IPromotionPolicy,IShippingFeePolicy,IRangeAnalyticsPort}.hpp` | Đối chiếu trực tiếp `Order::recalculateTotals()` và `PolicyFactory`; dùng `final` khóa `category()` đảm bảo LSP mà không sửa code đồng đội. |
| 2 | Antigravity AI | Cài đặt 4 lớp chính sách mới & `registerExtendedPolicies` + `ReportExporter` (Template Method 3 bước) | `src/domain/PricingPolicies.{hpp,cpp}`, `src/domain/ReportExporter.{hpp,cpp}` | Chạy `domain_boundary_guard.py --scan-all` (**0 violations**); biên dịch `-std=c++17 -Wall -Wextra -Wpedantic -Werror` (0 warnings); tự kiểm chứng công thức chống tràn `q*p + (r*p)/100`. |
| 3 | Antigravity AI | Dịch `Money` và các chính sách `MC3` sang Python 3.12+ dùng `@dataclass(frozen=True, slots=True)` và `Protocol` | `translation_python/{__init__,money,policies,test_contracts}.py` | Chạy `unittest` (**11/11 OK**), `pytest` (**11 passed**), `mypy --strict` (**0 lỗi**); kiểm tra kỹ bẫy `isinstance(True, int) == True`. |
| 4 | Antigravity AI | Viết test `MC3`/`SR3`, tích hợp `src/main.cpp` (5/5 thành viên) và rà soát chéo `Observers` của Long | `tests/oop/test_mc3_policies.cpp`, `src/main.cpp`, `docs/oop/D6_draft_han.md` | Chạy `test_mc3_policies` (**77/77 PASS**), kiểm tra hồi quy toàn bộ test của Được/Long/Đạt/Hào (0 regression). |

---

## 2. Bài Phản tư Cá nhân (Góc nhìn OOP)

1. **Quyết định thiết kế tâm đắc nhất:** Giữ `Order` không phụ thuộc vào loại chính sách cụ thể mà thông qua `ports::IPricingPolicy` → `IPromotionPolicy`/`IShippingFeePolicy` giúp thêm 4 chính sách mới + `WeekendFlashPromo` trong test mà **0 dòng nào trong `Order` phải sửa** (chứng minh trọn vẹn OCP và LSP).
2. **Hiểu sâu Template Method vs Strategy:** *Strategy* thay đổi **một bước/quy tắc tính toán** (khuyến mãi, phí ship) qua composition; *Template Method* khóa cứng **khung trình tự 3 bước bất biến** (`exportReport()` non-virtual) và chỉ cho lớp con tùy biến từng bước nhỏ.
3. **Bài học khi dịch C++17 ↔ Python 3.12+:** Cùng một hợp đồng `Money`, nhưng Python ẩn bẫy `bool` kế thừa từ `int` và dùng structural typing (`Protocol`) thay vì kế thừa danh nghĩa (`virtual = 0`). Dùng `mypy --strict` giúp bắt sai hợp đồng trước cả khi chạy test.
4. **Khả năng tự bảo vệ D8 không cần AI:** Nắm rõ sơ đồ kế thừa `IPricingPolicy → IPromotionPolicy/IShippingFeePolicy`, thứ tự 3 bước `ReportExporter`, cách escape RFC-4180 CSV, và bảng đối chiếu ngữ nghĩa C++ ↔ Python (đã ghi chép chi tiết trong bộ tài liệu tự học cá nhân `rememberOOP`).
