# D3_draft_long — Hồ sơ Thiết kế OOP (Phần của Long)

> **Chủ sở hữu:** Long · **Yêu cầu phụ trách:** `SR4` (Thông báo tự động khi chạm ngưỡng tồn kho & chuyển trạng thái đơn hàng)  
> **Phạm vi file mã nguồn:** `src/domain/ports/INotifier.hpp`, `src/domain/ports/IInventoryObserver.hpp`, `src/domain/ports/IOrderEventListener.hpp`, `src/domain/Observers.hpp`, `src/domain/Observers.cpp`, `tests/fakes/FakeNotifier.hpp`  
> **Chuẩn C++ áp dụng:** C++17 (`-std=c++17 -Wall -Wextra -Wpedantic -Wshadow`), bám sát giáo trình Kmin OOP (`keepsPromise()` + `assert(keepsPromise())`, Rule of Zero, toán tử tự do) kết hợp Pure Abstract Interfaces và non-owning observer pointers.

---

## 1. Thẻ CRC (Class – Responsibility – Collaborator)

| Class / Interface | Trách nhiệm (Responsibilities) | Cộng tác viên (Collaborators) | File |
| :--- | :--- | :--- | :--- |
| **`INotifier`** *(Interface)* | Hợp đồng gửi tin nhắn (`recipient`, `message`) ra ngoài Domain Core mà không phụ thuộc I/O. | `LowStockAlertObserver`, `OrderLogObserver`, `FakeNotifier` | [INotifier.hpp](../../src/domain/ports/INotifier.hpp) |
| **`LowStockEvent`** *(Value Object)* | Gói dữ liệu sự kiện tồn kho thấp (`sku`, `availableQty`, `threshold`); kiểm tra bất biến qua `keepsPromise()` và so sánh qua toán tử hàm tự do `==`, `!=`. | `IInventoryObserver`, `LowStockAlertObserver` | [IInventoryObserver.hpp](../../src/domain/ports/IInventoryObserver.hpp) |
| **`IInventoryObserver`** *(Interface)* | Hợp đồng nhận thông báo khi tồn kho thấp. | `LowStockEvent`, `EventDispatcher` | [IInventoryObserver.hpp](../../src/domain/ports/IInventoryObserver.hpp) |
| **`OrderEvent`** *(Value Object)* | Gói dữ liệu chuyển trạng thái đơn hàng (`orderId`, `oldStatus`, `newStatus`); chặn chuyển trạng thái giả sang chính nó. | `OrderStatus`, `IOrderEventListener`, `OrderLogObserver` | [IOrderEventListener.hpp](../../src/domain/ports/IOrderEventListener.hpp) |
| **`IOrderEventListener`** *(Interface)* | Hợp đồng nhận thông báo khi đơn hàng đổi trạng thái. | `OrderEvent`, `EventDispatcher` | [IOrderEventListener.hpp](../../src/domain/ports/IOrderEventListener.hpp) |
| **`LowStockAlertObserver`** | Kiểm tra `availableQty <= threshold_`, gửi cảnh báo qua `INotifier` và chỉ tăng `alertCount_` khi gửi thành công. | `IInventoryObserver`, `INotifier`, `LowStockEvent` | [Observers.hpp](../../src/domain/Observers.hpp) |
| **`OrderLogObserver`** | Lọc theo `onlyImportant_` (`Confirmed`, `Shipped`, `Delivered`, `Cancelled`, `Expired`) qua `isImportantOrderStatus` và gửi thông báo qua `INotifier`. | `IOrderEventListener`, `INotifier`, `OrderEvent` | [Observers.hpp](../../src/domain/Observers.hpp) |
| **`EventDispatcher`** | Quản lý đăng ký / hủy đăng ký không trùng lặp và phát sự kiện tới danh sách observer. | `IInventoryObserver`, `IOrderEventListener` | [Observers.hpp](../../src/domain/Observers.hpp) |
| **`FakeNotifier`** *(Test Fake)* | Lưu lịch sử `SentRecord` trong RAM và giả lập lỗi `setShouldFail` phục vụ unit test tự động. | `INotifier`, `SentRecord` | [FakeNotifier.hpp](../../tests/fakes/FakeNotifier.hpp) |

---

## 2. Sơ đồ Class Tập trung (Focused Class Diagram — `SR4`)

```mermaid
classDiagram
    direction TB

    namespace domain_ports {
        class INotifier {
            <<interface>>
            +send(recipient: const string&, message: const string&) void*
        }

        class LowStockEvent {
            <<value_object>>
            +minThreshold: int$
            -sku_: string
            -availableQty_: int
            -threshold_: int
            +LowStockEvent(sku, availableQty, threshold)
            +keepsPromise() const bool
            +sku() const string&
            +availableQty() int
            +threshold() int
        }

        class IInventoryObserver {
            <<interface>>
            +onLowStock(event: const LowStockEvent&) void*
        }

        class OrderStatus {
            <<enumeration>>
            Draft
            Confirmed
            Packed
            Shipped
            Delivered
            Cancelled
            Expired
        }

        class OrderEvent {
            <<value_object>>
            -orderId_: string
            -oldStatus_: OrderStatus
            -newStatus_: OrderStatus
            +OrderEvent(orderId, oldStatus, newStatus)
            +keepsPromise() const bool
            +orderId() const string&
            +oldStatus() OrderStatus
            +newStatus() OrderStatus
        }

        class IOrderEventListener {
            <<interface>>
            +onOrderStatusChanged(event: const OrderEvent&) void*
        }
    }

    namespace domain {
        class LowStockAlertObserver {
            +minThreshold: int$
            -notifier_: INotifier*
            -department_: string
            -threshold_: int
            -alertCount_: int
            +LowStockAlertObserver(notifier: INotifier&, department: string, threshold: int)
            +keepsPromise() const bool
            +onLowStock(event: const LowStockEvent&) void
            +department() const string&
            +threshold() int
            +alertCount() int
        }

        class OrderLogObserver {
            -notifier_: INotifier*
            -department_: string
            -onlyImportant_: bool
            -notifiedCount_: int
            +OrderLogObserver(notifier: INotifier&, department: string, onlyImportant: bool)
            +keepsPromise() const bool
            +onOrderStatusChanged(event: const OrderEvent&) void
            +department() const string&
            +onlyImportant() bool
            +notifiedCount() int
        }

        class EventDispatcher {
            -inventoryObservers_: vector~IInventoryObserver*~
            -orderListeners_: vector~IOrderEventListener*~
            +keepsPromise() const bool
            +addInventoryObserver(observer: IInventoryObserver&) bool
            +removeInventoryObserver(observer: IInventoryObserver&) bool
            +notifyLowStock(event: const LowStockEvent&) const void
            +addOrderListener(listener: IOrderEventListener&) bool
            +removeOrderListener(listener: IOrderEventListener&) bool
            +notifyOrderStatusChanged(event: const OrderEvent&) const void
            +inventoryObserverCount() int
            +orderListenerCount() int
        }
    }

    namespace tests_fakes {
        class FakeNotifier {
            -records_: vector~SentRecord~
            -shouldFail_: bool
            +send(recipient: const string&, message: const string&) void
            +setShouldFail(fail: bool) void
            +count() int
            +lastRecipient() const string&
            +lastMessage() const string&
            +clear() void
        }
    }

    IInventoryObserver <|.. LowStockAlertObserver : implements
    IOrderEventListener <|.. OrderLogObserver : implements
    INotifier <|.. FakeNotifier : implements

    EventDispatcher o-- "0..*" IInventoryObserver : observes (non-owning)
    EventDispatcher o-- "0..*" IOrderEventListener : observes (non-owning)
    LowStockAlertObserver --> "1" INotifier : uses (non-owning)
    OrderLogObserver --> "1" INotifier : uses (non-owning)

    IInventoryObserver ..> LowStockEvent : receives
    IOrderEventListener ..> OrderEvent : receives
    OrderEvent --> OrderStatus : uses
```

---

## 3. Xác định Vấn đề Thực sự Trước Khi Chọn Pattern (`P5` Problem-First)

Vấn đề nghiệp vụ phát sinh trực tiếp từ `SR4`:
1. Khi tồn kho giảm xuống dưới ngưỡng hoặc đơn hàng đổi trạng thái, **người nhận và ngưỡng cảnh báo thay đổi liên tục**: bộ phận nhập hàng cần cảnh báo khi tồn $\le 5$, quản lý kho chỉ muốn báo khi tồn $\le 3$, bộ phận vận hành chỉ cần các mốc quan trọng (`Confirmed`, `Shipped`, `Delivered`, `Cancelled`, `Expired`), còn kiểm toán cần ghi lại mọi thay đổi.
2. Nếu `Inventory` hoặc `Order` tự in ra `std::cout` hay mở file log trực tiếp, `Domain Core` sẽ vi phạm kiến trúc 3 tầng và không thể unit test tự động bằng fake.

**Giải pháp:** Tách ranh giới bằng 3 Pure Abstract Interfaces (`domain::ports::INotifier`, `IInventoryObserver`, `IOrderEventListener`) và bộ điều phối `domain::EventDispatcher`.

---

## 4. Phân tích `P1–P5`

### P1 — Cam kết (`Invariants`)
| Class | Cam kết bất biến (`Invariant`) | Cách constructor & interface bảo vệ |
| :--- | :--- | :--- |
| `LowStockEvent` | `!sku_.empty() && availableQty_ >= 0 && threshold_ >= minThreshold`. | Validate trong constructor; ném `std::invalid_argument` nếu sai; gọi `assert(keepsPromise())`; chỉ có `const` getter. |
| `OrderEvent` | `!orderId_.empty() && oldStatus_ != newStatus_`. | Validate trong constructor; chặn chuyển trạng thái giả sang chính nó; gọi `assert(keepsPromise())`. |
| `LowStockAlertObserver` | `notifier_ != nullptr`, `!department_.empty()`, `threshold_ >= minThreshold`, `alertCount_ >= 0`. | Nhận `INotifier&` qua constructor; kiểm tra rỗng/âm; tăng `alertCount_` sau khi `send()` không ném lỗi. |
| `OrderLogObserver` | `notifier_ != nullptr`, `!department_.empty()`, `notifiedCount_ >= 0`. | Nhận `INotifier&`; kiểm tra rỗng; tăng `notifiedCount_` sau khi `send()` không ném lỗi. |
| `EventDispatcher` | `inventoryObservers_` và `orderListeners_` không chứa `nullptr` và không trùng phần tử. | `add*` nhận tham chiếu `T&` và kiểm tra trùng trước khi thêm; `assert(keepsPromise())`. |

### P2 — Trách nhiệm (`Cohesion & Tell-Don't-Ask`)
- `LowStockEvent` / `OrderEvent`: Value Objects đóng gói dữ liệu sự kiện bất biến.
- `EventDispatcher`: chỉ giữ danh sách đăng ký không trùng và phát sự kiện tới listener; **không** tự lọc ngưỡng hay định dạng tin nhắn.
- `LowStockAlertObserver` / `OrderLogObserver`: tự giữ quy tắc lọc riêng và tự định dạng nội dung gửi qua `INotifier`.

### P3 — Vòng đời & Sở hữu (`Lifetime & Ownership`)
- Toàn bộ class trong `src/domain/` tuân thủ **Rule of Zero** (không `new`/`delete` trần).
- `LowStockAlertObserver` và `OrderLogObserver` giữ con trỏ **không sở hữu** `ports::INotifier*`.
- `EventDispatcher` giữ `std::vector` con trỏ **không sở hữu** tới các observer. Các đối tượng được khởi tạo trên stack theo thứ tự `Notifier` $\rightarrow$ `Observer` $\rightarrow$ `EventDispatcher` và tự hủy ngược lại. Nếu hủy observer sớm hơn dispatcher, caller phải gọi `remove*`.

### P4 — Quan hệ (`Is-a` vs `Has-a` & Substitutability)
- `LowStockAlertObserver` **is-a** `ports::IInventoryObserver`; `OrderLogObserver` **is-a** `ports::IOrderEventListener`; `tests::fakes::FakeNotifier` **is-a** `ports::INotifier` (`virtual ~Base() = default;`, `override`).
- `LowStockAlertObserver` và `OrderLogObserver` **uses-a** `ports::INotifier` thông qua Dependency Injection.

### P5 — Biến thiên & Phụ thuộc
- **Điều biến thiên:** Kênh gửi thông báo (Console, File, Email, Fake) và các bộ phận đăng ký theo dõi.
- **Điều đứng yên:** Domain Core và `EventDispatcher`.

---

## 5. So sánh 2 Phương án theo 7 Tiêu chí

| Tiêu chí | Phương án A: Observer + `INotifier` DI *(Đã chọn)* | Phương án B: Gọi cứng trong `Inventory`/`Order` *(Bị loại)* |
| :--- | :--- | :--- |
| **1. Responsibility** | Tách rạch ròi nghiệp vụ kho/đơn khỏi logic gửi cảnh báo. | `Inventory`/`Order` ôm đồm thêm logic lọc ngưỡng & định dạng tin. |
| **2. Cohesion** | Cao: mỗi observer chỉ lo 1 loại phản ứng. | Thấp: trộn nhiều trách nhiệm trong một class. |
| **3. Coupling** | Rất thấp: chỉ phụ thuộc pure interface ở `src/domain/ports/`. | Chặt: đổi người nhận phải sửa code `Inventory`/`Order`. |
| **4. Substitutability** | Thay adapter thực bằng `FakeNotifier` tức thì qua `INotifier`. | Khó thay thế kênh thông báo khi unit test. |
| **5. Extensibility** | Thêm kênh/người nhận mới không cần sửa code lõi. | Phải sửa code lõi hoặc chèn thêm `if/else`. |
| **6. Complexity** | Thêm vài interface và bước đăng ký ở tầng composition. | Đơn giản ban đầu, ít file hơn. |
| **7. Lifetime Safety** | Cần hủy observer sau dispatcher hoặc gọi `remove*` trước khi hủy. | Không có danh sách con trỏ non-owning. |

---

## 6. Chi phí, Trade-off & Khi nào KHÔNG nên dùng Observer

- **Trade-off đã chấp nhận:** Dùng non-owning pointer thay vì `std::shared_ptr` để tránh sở hữu mập mờ; đổi lại caller phải bảo đảm observer sống lâu hơn dispatcher hoặc gọi `remove*` trước khi hủy.
- **Khi nào KHÔNG nên dùng Observer:**
  1. Thao tác giao dịch đồng bộ 1-1 cần kết quả trả về hoặc rollback (vd: giữ chỗ `StockReservation` cho `Order`).
  2. Quy trình cần thứ tự thực thi nghiêm ngặt phụ thuộc giá trị trả về của bước trước (nên dùng Strategy/Composition).
