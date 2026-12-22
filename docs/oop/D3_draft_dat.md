# D3_draft_dat — Hồ sơ Thiết kế OOP (Phần của Đạt)

> **Chủ sở hữu:** Đạt · **Yêu cầu phụ trách:** `SR5` (Khởi tạo chính sách từ cấu hình), `MC2` (Tài nguyên phi bộ nhớ RAII: `CsvStorage`, `FileAuditLogger`), và Phụ thuộc thay thế được (`IClock`, `IPersistence`, `IAuditLogger` + bộ Fakes).  
> **Phạm vi file mã nguồn:**
> - Ports (`src/domain/ports/`): [IClock.hpp](../../src/domain/ports/IClock.hpp), [IPersistence.hpp](../../src/domain/ports/IPersistence.hpp), [IAuditLogger.hpp](../../src/domain/ports/IAuditLogger.hpp), [IPricingPolicy.hpp](../../src/domain/ports/IPricingPolicy.hpp)
> - Domain (`src/domain/`): [PolicyFactory.hpp](../../src/domain/PolicyFactory.hpp), [PolicyFactory.cpp](../../src/domain/PolicyFactory.cpp)
> - Infrastructure (`src/infrastructure/`): [SystemClock.hpp](../../src/infrastructure/SystemClock.hpp), [CsvStorage.hpp](../../src/infrastructure/CsvStorage.hpp), [FileAuditLogger.hpp](../../src/infrastructure/FileAuditLogger.hpp)
> - Fakes (`tests/fakes/`): [FakeClock.hpp](../../tests/fakes/FakeClock.hpp), [InMemoryStorage.hpp](../../tests/fakes/InMemoryStorage.hpp), [SpyLogger.hpp](../../tests/fakes/SpyLogger.hpp)

---

## 1. Thẻ CRC (Class – Responsibility – Collaborator)

| Class / Interface | Trách nhiệm (Responsibilities) | Cộng tác viên (Collaborators) | File |
| :--- | :--- | :--- | :--- |
| **`IClock`** *(Interface)* | Hợp đồng cung cấp dấu thời gian epoch giây tách biệt khỏi `<chrono>`. | `SystemClock`, `FakeClock`, `ReservationExpiryHarness` | [IClock.hpp](../../src/domain/ports/IClock.hpp) |
| **`IPersistence`** *(Interface)* | Hợp đồng nạp/lưu hàng loạt `ProductRecord`, `OrderRecord`, `PolicyConfigRecord` (cấm truy vấn/lọc). | `CsvStorage`, `InMemoryStorage` | [IPersistence.hpp](../../src/domain/ports/IPersistence.hpp) |
| **`AuditEntry`** *(Value Object)* | Gói bản ghi kiểm toán bất biến (`timestampEpoch >= 0`, `actor`, `action`, `targetId` khác rỗng). | `IAuditLogger`, `FileAuditLogger`, `SpyLogger` | [IAuditLogger.hpp](../../src/domain/ports/IAuditLogger.hpp) |
| **`IAuditLogger`** *(Interface)* | Hợp đồng ghi nhật ký kiểm toán và xả đệm (`record`, `flush`). | `AuditEntry`, `FileAuditLogger`, `SpyLogger` | [IAuditLogger.hpp](../../src/domain/ports/IAuditLogger.hpp) |
| **`IPricingPolicy`** *(Interface)* | Hợp đồng tính toán chiết khấu khuyến mãi hoặc phí vận chuyển không âm. | `PolicyFactory`, 5 lớp Policy cụ thể | [IPricingPolicy.hpp](../../src/domain/ports/IPricingPolicy.hpp) |
| **`PolicyFactory`** | Khởi tạo `std::unique_ptr<IPricingPolicy>` từ `PolicyConfigRecord` / dòng CSV qua bảng đăng ký mở rộng được (không `switch`/`dynamic_cast`). | `IPricingPolicy`, `PolicyConfigRecord`, 5 lớp Policy cụ thể | [PolicyFactory.hpp](../../src/domain/PolicyFactory.hpp) |
| **`CsvStorage`** *(RAII)* | Đọc/ghi CSV chuẩn RFC-4180 bằng `ScopedInputFile`/`ScopedOutputFile` tự đóng tệp kể cả khi ném ngoại lệ; không chứa logic nghiệp vụ hay truy vấn. | `IPersistence`, `ProductRecord`, `OrderRecord`, `PolicyConfigRecord` | [CsvStorage.hpp](../../src/infrastructure/CsvStorage.hpp) |
| **`FileAuditLogger`** *(RAII)* | Sở hữu duy nhất OS file stream (cấm copy, cho phép move), tự xả đệm và đóng tệp trong destructor kể cả khi stack unwind do ngoại lệ. | `IAuditLogger`, `AuditEntry` | [FileAuditLogger.hpp](../../src/infrastructure/FileAuditLogger.hpp) |
| **`SystemClock`** | Triển khai thực của `IClock` đọc từ `std::chrono::system_clock`. | `IClock` | [SystemClock.hpp](../../src/infrastructure/SystemClock.hpp) |
| **`FakeClock` / `InMemoryStorage` / `SpyLogger`** | Bộ 3 Fake viết tay thay thế đồng hồ, đĩa CSV và tệp log trong unit test tự động (kèm cơ chế tiêm lỗi giả lập). | `IClock`, `IPersistence`, `IAuditLogger` | `tests/fakes/` |

---

## 2. Sơ đồ Class Tập trung (Focused Class Diagram — Khớp 100% Mã nguồn)

```mermaid
classDiagram
    direction TB

    namespace domain_ports {
        class IClock {
            <<interface>>
            +nowEpochSeconds() const int64_t*
        }
        class IPersistence {
            <<interface>>
            +loadProducts() vector~ProductRecord~*
            +saveProducts(products) void*
            +loadOrders() vector~OrderRecord~*
            +saveOrders(orders) void*
            +loadPolicyConfigs() vector~PolicyConfigRecord~*
            +savePolicyConfigs(configs) void*
        }
        class AuditEntry {
            <<value_object>>
            -timestampEpoch_: int64_t
            -actor_: string
            -action_: string
            -targetId_: string
            -detail_: string
            +keepsPromise() const bool
        }
        class IAuditLogger {
            <<interface>>
            +record(entry: const AuditEntry&) void*
            +flush() void*
        }
        class IPricingPolicy {
            <<interface>>
            +policyId() const string&*
            +category() const PolicyCategory*
            +describe() const string*
            +calculateAmountCents(subtotalCents, itemCount) const int64_t*
        }
    }

    namespace domain {
        class PolicyFactory {
            -creators_: unordered_map~string, CreatorFn~
            +PolicyFactory()
            +keepsPromise() const bool
            +registerPolicyType(typeKey, creator) void
            +supportsType(typeKey) const bool
            +create(config) const unique_ptr~IPricingPolicy~
            +createFromLine(configLine) const unique_ptr~IPricingPolicy~
            +createAll(configs) const vector~unique_ptr~IPricingPolicy~~
        }
        class PercentageDiscountPolicy
        class FixedAmountDiscountPolicy
        class BulkTierDiscountPolicy
        class FlatShippingPolicy
        class FreeShippingThresholdPolicy
    }

    namespace infrastructure {
        class SystemClock {
            +nowEpochSeconds() const int64_t
        }
        class CsvStorage {
            -productsPath_: string
            -ordersPath_: string
            -policiesPath_: string
            +keepsPromise() const bool
            +activeOpenHandles()$ int
        }
        class FileAuditLogger {
            -filePath_: string
            -stream_: ofstream
            -writtenCount_: size_t
            -ownsHandle_: bool
            +FileAuditLogger(filePath, append)
            +~FileAuditLogger()
            +isOpen() const bool
            +activeOpenLoggers()$ int
        }
    }

    namespace tests_fakes {
        class FakeClock {
            -currentEpochSeconds_: int64_t
            +advanceSeconds(delta) void
            +advanceMinutes(delta) void
        }
        class InMemoryStorage {
            +setFailOnLoad(fail) void
            +setFailOnSave(fail) void
        }
        class SpyLogger {
            +setShouldFail(fail) void
            +containsAction(action) const bool
        }
    }

    IClock <|.. SystemClock
    IClock <|.. FakeClock
    IPersistence <|.. CsvStorage
    IPersistence <|.. InMemoryStorage
    IAuditLogger <|.. FileAuditLogger
    IAuditLogger <|.. SpyLogger
    IAuditLogger ..> AuditEntry : records

    IPricingPolicy <|.. PercentageDiscountPolicy
    IPricingPolicy <|.. FixedAmountDiscountPolicy
    IPricingPolicy <|.. BulkTierDiscountPolicy
    IPricingPolicy <|.. FlatShippingPolicy
    IPricingPolicy <|.. FreeShippingThresholdPolicy
    PolicyFactory ..> IPricingPolicy : creates unique_ptr
```

---

## 3. Phân tích Thiết kế `P1–P5` (Problem-First)

### P1 — Cam kết (`Invariants`)
| Thành phần | Cam kết bất biến (`Invariant`) | Cách Constructor & Interface Bảo vệ |
| :--- | :--- | :--- |
| **`CsvStorage`** | Ba đường dẫn tệp CSV luôn khác rỗng; không rò rỉ OS file handle sau bất kỳ lời gọi nào (`activeOpenHandles() == 0`). | Constructor chặn chuỗi rỗng (`std::invalid_argument`); mọi thao tác I/O bọc trong `ScopedInputFile` / `ScopedOutputFile` tự đóng khi thoát hàm hoặc ném lỗi. |
| **`FileAuditLogger`** | Khi đang sở hữu tài nguyên (`ownsHandle_ == true`), `stream_.is_open() && !filePath_.empty()`. | Constructor mở tệp hoặc ném `std::runtime_error` (không tạo đối tượng nửa vời); cấm copy để tránh 2 đối tượng cùng giữ 1 handle; destructor tự `flush()` + `close()`. |
| **`AuditEntry`** | `timestampEpoch_ >= 0`, `actor_`, `action_`, `targetId_` khác rỗng. | Validate trong constructor, ném `std::invalid_argument`, không có setter. |
| **`PolicyFactory` & Policies** | Bảng đăng ký `creators_` chỉ chứa khóa chuẩn hóa khác rỗng trỏ tới `CreatorFn` hợp lệ; mỗi policy giữ chặt biên tham số (vd: `1 <= discountPercent <= 90`, `feeCents >= 0`). | Constructor từng policy validate chặt; `calculateAmountCents` chặn `subtotalCents < 0` hoặc `itemCount < 0`; `PolicyFactory::create` ném `std::invalid_argument` nếu gặp loại chưa hỗ trợ hoặc số bị sai định dạng. |

### P2 — Trách nhiệm (`Cohesion & Boundary`)
- **`CsvStorage`** chỉ làm đúng 1 việc: chuyển đổi giữa dòng CSV và bản ghi phẳng (`ProductRecord`, `OrderRecord`, `PolicyConfigRecord`). Tuyệt đối **không** chứa hàm `findProductBySku`, `sortOrders` hay quy tắc kiểm tra tồn kho.
- **`PolicyFactory`** chịu trách nhiệm duy nhất: dịch dòng/bản ghi cấu hình thành `std::unique_ptr<IPricingPolicy>` mà bên xử lý đơn hàng không cần biết lớp cụ thể nào được tạo ra.

### P3 — Vòng đời & Sở hữu (`Lifetime & Ownership`)
- **`src/domain/PolicyFactory.*`**: Tuân thủ **Rule of Zero**, trả về quyền sở hữu tường minh bằng `std::unique_ptr<ports::IPricingPolicy>` thông qua `std::make_unique` (**0 `new`/`delete` trần**).
- **`FileAuditLogger`**: Sở hữu độc quyền tài nguyên phi bộ nhớ (OS file descriptor) theo RAII: xóa copy constructor/assignment (`= delete`), hỗ trợ `noexcept` move constructor/assignment chuyển giao quyền sở hữu sạch sẽ (`ownsHandle_` của nguồn chuyển về `false`), destructor tự xả đệm và đóng tệp.
- **`CsvStorage`**: Sở hữu handle cục bộ theo từng lời gọi qua RAII guard `ScopedInputFile` / `ScopedOutputFile` không cho phép copy/move.

### P4 — Quan hệ (`Is-a` vs `Has-a` & Substitutability)
- `CsvStorage` & `InMemoryStorage` **is-a** `IPersistence`; `FileAuditLogger` & `SpyLogger` **is-a** `IAuditLogger`; `SystemClock` & `FakeClock` **is-a** `IClock` — thay thế 100% theo Liskov trong unit test mà không đổi một dòng logic nào của tầng nghiệp vụ.
- 5 lớp Policy cụ thể (`PercentageDiscountPolicy`, `FixedAmountDiscountPolicy`, `BulkTierDiscountPolicy`, `FlatShippingPolicy`, `FreeShippingThresholdPolicy`) gắn `final` (cây kế thừa phẳng đúng 1 tầng từ interface thuần `IPricingPolicy`).

### P5 — Biến thiên & Phụ thuộc
- **Điều biến thiên:** Nguồn thời gian (hệ thống vs giả lập), nơi lưu dữ liệu (CSV vs RAM vs JSON), nơi ghi log (tệp vs SpyLogger), và tập các loại chính sách khuyến mãi/ship mới phát sinh trong thực tế.
- **Điều đứng yên:** Domain Core và các ca kiểm thử tự động phụ thuộc thuần vào `src/domain/ports/`.

---

## 4. Quyết định Thiết kế Cạnh tranh (So sánh theo 7 Tiêu chí OOP)

**Bài toán:** Thiết kế `PolicyFactory` khởi tạo chính sách từ tệp cấu hình (`SR5`) — chọn giữa **Phương án A (Registry Map `unordered_map<string, CreatorFn>` + `unique_ptr`)** vs **Phương án B (Chuỗi `if / else if` cứng theo chuỗi loại chính sách)**.

| Tiêu chí | Phương án A: Registry Map Factory *(Đã chọn)* | Phương án B: Chuỗi `if / else if` cứng *(Bị loại)* |
| :--- | :--- | :--- |
| **1. Responsibility** | `PolicyFactory` chỉ điều phối tra cứu bảng đăng ký; mỗi creator tự parse tham số của mình. | Một hàm `create()` phình to ôm logic parse của mọi loại policy. |
| **2. Cohesion** | Cao: logic tạo từng loại được cô lập gọn trong từng lambda/creator. | Thấp dần mỗi khi thêm chính sách mới. |
| **3. Coupling** | Rất thấp: cho phép đăng ký policy mới từ `main.cpp` (Composition Root) qua `registerPolicyType()`. | Chặt: mọi policy mới đều buộc sửa trực tiếp mã nguồn `PolicyFactory.cpp`. |
| **4. Substitutability** | Đều trả về `std::unique_ptr<ports::IPricingPolicy>`. | Đều trả về `std::unique_ptr<ports::IPricingPolicy>`. |
| **5. Extensibility** | **Xuất sắc (OCP):** Bổ sung loại chính sách mới bằng 1 lệnh `registerPolicyType(...)`, không đụng code cũ. | Kém: phải sửa nhánh `if/else` cũ mỗi khi có loại quy tắc mới. |
| **6. Complexity** | Nhỉnh hơn một chút do dùng `std::unordered_map` & `std::function`. | Đơn giản nhất khi chỉ có 2–3 loại cố định. |
| **7. Lifetime Safety** | An toàn tuyệt đối với `std::unique_ptr` (Rule of Zero, 0 leak). | An toàn tương đương nếu dùng `std::unique_ptr`. |

- **Trade-off đã chấp nhận:** Chấp nhận thêm một tầng gián tiếp nhẹ (`unordered_map` + `std::function`) để đổi lấy khả năng mở rộng Open/Closed (chứng minh trong `testPolicyFactoryAndConfigLoading()` bằng việc đăng ký `"vip_zero_shipping"` không sửa `PolicyFactory.cpp`).
- **Điều kiện lựa chọn không còn đúng:** Nếu hệ thống chỉ tồn tại cố định 2 loại quy tắc không bao giờ thay đổi và yêu cầu nhúng không có cấp phát động (`std::function` heap overhead), phương án hàm factory tĩnh đơn giản sẽ gọn nhẹ hơn.
