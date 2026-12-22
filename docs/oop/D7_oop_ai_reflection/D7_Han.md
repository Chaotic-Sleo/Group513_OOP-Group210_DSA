# D7 Cá nhân (OOP) - Nhật ký Sử dụng AI & Bài Phản tư (Hân)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`MC3` & `SR3`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Thiết kế kế thừa `IPromotionPolicy` & `IShippingFeePolicy` tương thích `ports::IPricingPolicy` và `Order` | `src/domain/ports/{IPromotionPolicy,IShippingFeePolicy,IRangeAnalyticsPort}.hpp` | Đối chiếu chữ ký `Order::recalculateTotals()` và `PolicyFactory`; dùng `final` khóa `category()` và `calculateAmountCents()` để bảo vệ LSP mà không phải sửa code đồng đội. |
| 2 | Antigravity AI | Cài đặt 4 lớp chính sách mới cùng `registerExtendedPolicies` | `src/domain/PricingPolicies.{hpp,cpp}` | Quét `domain_boundary_guard.py --scan-all` (**0 violations**); biên dịch `-std=c++17 -Wall -Wextra -Wpedantic -Werror` (0 warnings); tự kiểm chứng công thức chống tràn `q * p + (r * p) / 100`. |
| 3 | Antigravity AI | Xây dựng `ReportExporter` (Template Method 3 bước) và 3 định dạng xuất `PlainText`/`Csv`/`Markdown` | `src/domain/ReportExporter.{hpp,cpp}` | Xác minh `exportReport()` non-virtual khóa trình tự `collectSnapshot -> formatBody -> renderEnvelope`; kiểm tra escape RFC-4180 CSV và ký tự `|` trong Markdown. |
| 4 | Antigravity AI | Viết test `MC3`/`SR3`, nối tích hợp `src/main.cpp` và review chéo `Observers` của Long | `tests/oop/test_mc3_policies.cpp`, `src/main.cpp`, `docs/oop/D6_draft_han.md` | Chạy `test_mc3_policies` (**77/77 PASS**), gồm `StepRecordingExporter` kiểm tra thứ tự 3 bước và các ca biên tràn số, không gây hồi quy module khác. |

---

## 2. Bài Phản tư Cá nhân

1. **Giữ `Order` không dính loại chính sách cụ thể:** Đi qua `ports::IPricingPolicy` -> `IPromotionPolicy`/`IShippingFeePolicy` giúp bổ sung thêm 4 chính sách mới và chính sách thử nghiệm `WeekendFlashPromo` mà không sửa một dòng nào trong `Order` (đạt đúng OCP và LSP).
2. **Phân biệt rõ Strategy và Template Method:** *Strategy* hoán đổi một quy tắc tính toán (khuyến mãi hoặc phí giao hàng) qua composition; *Template Method* khóa chặt khung 3 bước cố định trong `ReportExporter::exportReport()` và chỉ cho lớp con tùy biến chi tiết định dạng từng phần.
3. **Chú ý biên số học và dữ liệu xuất:** Các phép tính phần trăm gần `INT64_MAX` rất dễ tràn trung gian nếu viết `subtotal * percent / 100`, nên phải tách thành `q * p + (r * p) / 100` và chặn `std::overflow_error`. Tương tự, khi xuất CSV/Markdown phải xử lý dấu ngoặc kép, dấu phẩy và dấu `|` để dữ liệu không vỡ định dạng.
4. **Chuẩn bị cho buổi bảo vệ:** Em tự trình bày được cây kế thừa `IPricingPolicy -> IPromotionPolicy / IShippingFeePolicy`, thứ tự gọi ảo trong `ReportExporter`, cách thêm một chính sách khuyến mãi mới không đụng `Order`, và các ca biên đã khóa trong `test_mc3_policies`.
