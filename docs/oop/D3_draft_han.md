# D3_draft_han — Hồ sơ Thiết kế OOP (Phần của Hân)

> **Chủ sở hữu:** Hân · **Yêu cầu phụ trách:** `MC3` (Đa hình chính sách khuyến mãi & phí vận chuyển), `SR3` (Xuất báo cáo vận hành đa định dạng theo khung cố định 3 bước — Template Method), Ports `Domain ↔ DSA` cho `MC2b`/`SR3`, và Bản dịch hợp đồng **Python 3.12+**.  
> **Phạm vi mã nguồn:**
> - Ports (`src/domain/ports/`): [IPromotionPolicy.hpp](../../src/domain/ports/IPromotionPolicy.hpp), [IShippingFeePolicy.hpp](../../src/domain/ports/IShippingFeePolicy.hpp), [IRangeAnalyticsPort.hpp](../../src/domain/ports/IRangeAnalyticsPort.hpp)
> - Domain (`src/domain/`): [PricingPolicies.hpp](../../src/domain/PricingPolicies.hpp), [PricingPolicies.cpp](../../src/domain/PricingPolicies.cpp), [ReportExporter.hpp](../../src/domain/ReportExporter.hpp), [ReportExporter.cpp](../../src/domain/ReportExporter.cpp)
> - Python (`translation_python/`): [money.py](../../translation_python/money.py), [policies.py](../../translation_python/policies.py), [test_contracts.py](../../translation_python/test_contracts.py)

---

## 1. Phân tích `P1–P5` & Thẻ CRC

- **P1 (Invariants — Bất biến luôn giữ qua `keepsPromise()`):**
  - `IPromotionPolicy` & `IShippingFeePolicy`: Kế thừa `ports::IPricingPolicy`, khóa cứng `category() const final` để không lớp con nào khai báo sai nhóm chính sách; ép `calculateAmountCents(...) final` ủy quyền về hàm thuần ảo có ngữ nghĩa rõ (`calculateDiscountCents` / `calculateShippingFeeCents`).
  - `CappedPercentagePromotionPolicy`: `!policyId_.empty() && 1 <= discountPercent_ <= 90 && maxDiscountCents_ > 0`. Tính phần trăm chống tràn số `q * p + (r * p) / 100`.
  - `VipTierPromotionPolicy`: `!policyId_.empty() && minSubtotalCents_ > 0 && 1 <= discountPercent_ <= 90`.
  - `ExpressShippingPolicy` & `TieredItemShippingPolicy`: phí luôn `>= 0`, `freeItemThreshold_ >= 1`, kiểm tra tràn số `std::overflow_error`.
  - `ReportSnapshot`: `!reportTitle.empty() && periodStartEpoch <= periodEndEpoch && totalAvailableUnits >= 0 && totalInventoryValueCents >= 0 && periodRevenueCents >= 0`.
- **P2 (Trách nhiệm đúng chỗ):** Tách riêng chính sách giảm giá (`IPromotionPolicy`), chính sách phí giao (`IShippingFeePolicy`), cơ chế đăng ký cấu hình (`registerExtendedPolicies`), và khung xuất báo cáo (`ReportExporter` vs 3 định dạng `PlainText`/`Csv`/`Markdown`).
- **P3 & P4 (Rule of Zero & Không I/O):** 100% lớp trong `src/domain/` tuân thủ Rule of Zero, zero `new`/`delete`, zero `#include <iostream|fstream|sstream|chrono|random>`. `ReportExporter` chỉ dựng chuỗi thuần `std::string`; việc ghi file thuộc tầng Infrastructure.
- **P5 (OCP / LSP / DIP):** Thêm chính sách mới (ví dụ `WeekendFlashPromo` trong test) hoặc thêm định dạng xuất báo cáo mới (ví dụ JSON) **không sửa `Order`, `PolicyFactory` hay `ReportExporter::exportReport()`**.

| Class / Interface | Trách nhiệm chính | Cộng tác viên (Collaborators) |
| :--- | :--- | :--- |
| **`IPromotionPolicy`** | Giao diện thuần ảo khuyến mãi, khóa `PolicyCategory::Promotion` (`final`). | `IPricingPolicy`, `Order` |
| **`IShippingFeePolicy`** | Giao diện thuần ảo phí ship, khóa `PolicyCategory::Shipping` (`final`). | `IPricingPolicy`, `Order` |
| **`CappedPercentagePromotionPolicy`** / **`VipTierPromotionPolicy`** | Chiến lược giảm giá `%` có trần và giảm bậc VIP theo ngưỡng đơn. | `IPromotionPolicy`, `PolicyFactory` |
| **`ExpressShippingPolicy`** / **`TieredItemShippingPolicy`** | Chiến lược phí giao hỏa tốc và phí theo bậc số lượng. | `IShippingFeePolicy`, `PolicyFactory` |
| **`ReportExporter`** | Template Method khóa cứng quy trình 3 bước: `collectSnapshot` → `formatBody` → `renderEnvelope`. | `ReportRequest`, `ReportSnapshot`, `IRevenueRangeQuery` |
| **`PlainTextReportExporter` / `CsvReportExporter` / `MarkdownReportExporter`** | Định dạng từng phần và escape ký tự đặc biệt (RFC-4180 CSV, Markdown `\|`). | `ReportExporter` |

---

## 2. Focused Class Diagram (Đồng bộ 100% với `src/`)

```mermaid
classDiagram
    class IPricingPolicy {
        <<interface>>
        +policyId() string*
        +category() PolicyCategory*
        +describe() string*
        +calculateAmountCents(subtotal, count) int64*
    }
    class IPromotionPolicy {
        <<interface>>
        +category() PolicyCategory final
        +calculateDiscountCents(subtotal, count) int64*
        +calculateAmountCents(subtotal, count) int64 final
    }
    class IShippingFeePolicy {
        <<interface>>
        +category() PolicyCategory final
        +calculateShippingFeeCents(subtotal, count) int64*
        +calculateAmountCents(subtotal, count) int64 final
    }
    IPricingPolicy <|-- IPromotionPolicy
    IPricingPolicy <|-- IShippingFeePolicy
    IPromotionPolicy <|.. CappedPercentagePromotionPolicy
    IPromotionPolicy <|.. VipTierPromotionPolicy
    IShippingFeePolicy <|.. ExpressShippingPolicy
    IShippingFeePolicy <|.. TieredItemShippingPolicy

    class ReportExporter {
        <<abstract>>
        +formatName() string*
        +exportReport(request, revenueIndex) string
        #formatHeader(snapshot) string*
        #formatInventoryRow(item) string*
        #formatOrderRow(order) string*
        #formatSummary(snapshot) string*
        #renderEnvelope(snapshot, body) string*
    }
    ReportExporter <|-- PlainTextReportExporter
    ReportExporter <|-- CsvReportExporter
    ReportExporter <|-- MarkdownReportExporter
    ReportExporter ..> IRevenueRangeQuery : optional borrow
```

---

## 3. Quyết định Thiết kế Cạnh tranh #3 (*Composition + Strategy vs Kế thừa `Order`*)

- **Phương án A (Chọn):** `Order::recalculateTotals(promo, shipping)` nhận con trỏ không sở hữu tới `IPricingPolicy` (`IPromotionPolicy` / `IShippingFeePolicy` — Strategy Pattern).
  - *Ưu điểm:* Tổ hợp tự do $P \times S$ cặp khuyến mãi/phí ship (4 promo × 4 ship = 16 tổ hợp chỉ cần 8 class thay vì 16 subclass), đổi chính sách lúc runtime mà không đổi kiểu `Order`, đáp ứng trọn vẹn OCP & LSP.
  - *Đánh đổi:* Thêm một lớp trừu tượng và lời gọi hàm ảo (chi phí ~1–2 ns, không đáng kể so với nghiệp vụ đơn hàng).
  - *Điều kiện quyết định sai đi:* Khi quy tắc khuyến mãi không còn chỉ phụ thuộc `(subtotal, itemCount)` mà cần duyệt phức tạp theo từng dòng SKU/voucher chồng nhau — khi đó cần nâng cấp chữ ký context object thay vì hai tham số nguyên thủy.
- **Phương án B (Loại):** Tạo cây kế thừa `VipOrder : Order`, `ExpressVipOrder : VipOrder`, `CappedPromoOrder : Order`...
  - *Lý do loại:* Gây **bùng nổ tổ hợp lớp** ($O(P \times S)$), khóa cứng chính sách ngay lúc tạo đối tượng, vi phạm nghiêm trọng OCP mỗi khi Change Request thêm biến thể mới.

---

## 4. Bảng So sánh Ngữ nghĩa C++17 ↔ Python 3.12+ (`translation_python/`)

| Khía cạnh ngữ nghĩa | C++17 (`src/domain/`) | Python 3.12+ (`translation_python/`) | Rủi ro lệch hợp đồng & Cách phòng tránh |
| :--- | :--- | :--- | :--- |
| **Value Object bất biến** | `const` methods + private fields (`Money`) | `@dataclass(frozen=True, slots=True)` | Cấm gán lại thuộc tính (`FrozenInstanceError`), giữ cùng bất biến sau khởi tạo. |
| **So sánh bằng & Băm** | Nạp chồng `operator==`/`!=` (không tự có hash) | Tự sinh `__eq__` và `__hash__` nhờ `frozen=True` | Đảm bảo `a == b => hash(a) == hash(b)`, dùng trực tiếp trong `set`/`dict`. |
| **Đa hình (Polymorphism)** | Nominal typing: `virtual = 0`, `override`, `final` | Structural typing: `typing.Protocol` + `mypy --strict` | Không cần kế thừa tường minh; `mypy --strict` bắt lỗi thiếu phương thức lúc kiểm tra tĩnh. |
| **Quản lý bộ nhớ** | Deterministic RAII / Rule of Zero / `unique_ptr` | Garbage Collection + reference counting | Các class thuần giá trị không giữ file/handle nên ngữ nghĩa hủy không rò rỉ tài nguyên. |
| **Số nguyên & Tràn số** | `std::int64_t` có giới hạn (phải chống tràn `q*p + (r*p)/100`) | `int` độ chính xác tùy ý (không tràn số) | Kết quả trùng khớp trên miền `int64_t`; bản C++ chủ động chặn `std::overflow_error`. |
| **Bẫy kiểu `bool`** | `bool` không phải `int` ở ngữ cảnh overload chặt | `isinstance(True, int)` trả `True`! | Phải chặn tường minh `if isinstance(value, bool)` trong `_require_strict_int`. |
