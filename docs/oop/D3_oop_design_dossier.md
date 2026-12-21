# D3 — Hồ sơ Thiết kế & Biện minh Chính thức (OOP — `OOPR230279`)

> **Chủ trì tổng hợp:** Hào (Team Lead) · **Nguồn ký tên cá nhân:** [D3_draft_duoc.md](D3_draft_duoc.md) · [D3_draft_hao.md](D3_draft_hao.md) · [D3_draft_han.md](D3_draft_han.md) · [D3_draft_long.md](D3_draft_long.md) · [D3_draft_dat.md](D3_draft_dat.md)  
> **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử *(C++17 + Python 3.12+)*  
> **Kiểm tra ranh giới:** `python .agents/hooks/domain_boundary_guard.py --scan-all` $\rightarrow$ **0 violations**.

---

## 1. Kiến trúc 3 Tầng & Ranh giới Phụ thuộc

```text
+-------------------------------------------------------------------------+
| 1. PRESENTATION (src/presentation/ConsoleCli.{hpp,cpp})                 |
|    - --demo (kịch bản 5 thành viên) & --interactive (menu 0..9 cho D8)  |
|    - CHỈ I/O, định dạng & bắt ngoại lệ. KHÔNG bất biến, KHÔNG logic DSA |
+------------------------------------+------------------------------------+
                                     | gọi qua non-owning AppContext
                                     v
+-------------------------------------------------------------------------+
| 2a. DOMAIN CORE (src/domain/ — Trọng tâm bảo vệ OOP)                    |
|     - Value Objects : Money, Sku, Quantity, LowStockEvent, OrderEvent   |
|     - Entities/Srv  : Product, Inventory, Order, StockReservation,      |
|                       OrderService, UndoCommand, PolicyFactory,         |
|                       PricingPolicies, ReportExporter, Observers        |
|     - Pure Ports    : src/domain/ports/*.hpp (14 Pure Abstract Headers) |
|     - Chuẩn         : Rule of Zero, unique_ptr, 0 new/delete trần,      |
|                       0 dynamic_cast, 0 <iostream|fstream|sstream|      |
|                       chrono|random>, keepsPromise() + assert           |
+------------------------+------------------------------+-----------------+
                         | triển khai port              | triển khai port
                         v                              v
+------------------------------------+  +---------------------------------+
| 2b. DSA CORE (src/dsa/)            |  | 3. INFRASTRUCTURE               |
|  - HashTable, IndexedHeap,         |  |  - CsvStorage (RAII RFC-4180)   |
|    DualStack, MergeSort,           |  |  - FileAuditLogger (RAII)       |
|    BinarySearchRange, PrefixSum,   |  |  - SystemClock                  |
|    Trie, CircularBuffer (Ro5)      |  |  - Test Fakes: FakeClock,       |
|  - Adapters trong src/dsa/adapters |  |    FakeNotifier, SpyLogger,     |
|                                    |  |    InMemoryStorage, Fake*Index  |
+------------------------------------+  +---------------------------------+

* Composition Root DUY NHẤT: src/main.cpp (constructor injection).
```

---

## 2. Sơ đồ Class Tập trung Thống nhất (Unified Focused Class Diagram — 5/5 Thành viên)

```mermaid
classDiagram
    direction TB

    class Money { <<value_object>> -amount_: long long; -currency_: string }
    class Sku { <<value_object>> -value_: string }
    class Quantity { <<value_object>> -value_: long long }
    class Product { -sku_: Sku; -unitPrice_: Money; -physicalStock_: Quantity; -reservedStock_: Quantity }
    class Inventory { -index_: unique_ptr~IProductIndex~; +importBatch(rows, counter) BatchImportReport }
    class IProductIndex { <<interface>> }
    class ISkuFrequencyCounter { <<interface>> }

    Product *-- Sku
    Product *-- Money
    Product *-- Quantity
    Inventory *-- IProductIndex
    Inventory ..> Product : manages
    Inventory ..> ISkuFrequencyCounter : uses

    class OrderLine { -sku_: Sku; -quantity_: Quantity; -unitPrice_: Money }
    class Order { -orderId_: string; -status_: OrderStatus; -lines_: vector~OrderLine~; +recalculateTotals(promo, ship) }
    class StockReservation { -state_: ReservationState; +commit(); +release(); +expire() }
    class OrderService {
        -orders_: vector~unique_ptr~Order~~
        -reservations_: vector~unique_ptr~StockReservation~~
        +createDraftOrder(...) Order&
        +confirmPayment(orderId)
        +sweepExpiredReservations() size_t
    }
    class IOrderDispatchIndex { <<interface>> }
    class IAdminCommand { <<interface>> +execute(); +undo() }
    class ICommandHistory { <<interface>> }

    Order *-- OrderLine
    OrderService *-- Order : owns unique_ptr
    OrderService *-- StockReservation : owns unique_ptr
    OrderService --> Inventory : borrows
    OrderService --> IOrderDispatchIndex : borrows
    OrderService --> IClock : borrows
    OrderService --> IAuditLogger : borrows
    OrderService --> IOrderEventListener : optional observe
    IAdminCommand <|.. StockIntakeCommand
    IAdminCommand <|.. PriceChangeCommand
    IAdminCommand <|.. OrderPriorityChangeCommand
    ICommandHistory ..> IAdminCommand : owns unique_ptr

    class IPricingPolicy { <<interface>> +category() PolicyCategory; +calculateAmountCents(subtotal, count) int64 }
    class IPromotionPolicy { <<interface>> +category() final; +calculateDiscountCents(subtotal, count) int64 }
    class IShippingFeePolicy { <<interface>> +category() final; +calculateShippingFeeCents(subtotal, count) int64 }
    class PolicyFactory { -creators_: unordered_map~string, CreatorFn~; +registerPolicyType(); +create(cfg) unique_ptr~IPricingPolicy~ }
    class ReportExporter { <<abstract>> +exportReport(req, revIdx) string }

    IPricingPolicy <|-- IPromotionPolicy
    IPricingPolicy <|-- IShippingFeePolicy
    IPromotionPolicy <|.. CappedPercentagePromotionPolicy
    IPromotionPolicy <|.. VipTierPromotionPolicy
    IShippingFeePolicy <|.. ExpressShippingPolicy
    IShippingFeePolicy <|.. TieredItemShippingPolicy
    PolicyFactory ..> IPricingPolicy : creates
    Order ..> IPricingPolicy : borrows
    ReportExporter <|-- PlainTextReportExporter
    ReportExporter <|-- CsvReportExporter
    ReportExporter <|-- MarkdownReportExporter
    ReportExporter ..> IRevenueRangeQuery : optional borrow

    class IInventoryObserver { <<interface>> }
    class IOrderEventListener { <<interface>> }
    class INotifier { <<interface>> }
    class EventDispatcher { -inventoryObservers_: vector~IInventoryObserver*~; -orderListeners_: vector~IOrderEventListener*~ }
    IInventoryObserver <|.. LowStockAlertObserver
    IOrderEventListener <|.. OrderLogObserver
    EventDispatcher o-- IInventoryObserver : observes
    EventDispatcher o-- IOrderEventListener : observes
    LowStockAlertObserver --> INotifier : uses
    OrderLogObserver --> INotifier : uses

    class IClock { <<interface>> }
    class IPersistence { <<interface>> }
    class IAuditLogger { <<interface>> }
    IClock <|.. SystemClock
    IPersistence <|.. CsvStorage
    IAuditLogger <|.. FileAuditLogger
```

---

## 3. Tổng hợp Thẻ CRC & Bất biến `P1–P5` (Ghi rõ Chủ sở hữu)

| Chủ sở hữu | Lớp / Giao diện | Bất biến cốt lõi (`P1`) | Trách nhiệm (`P2`) | Sở hữu & Vòng đời (`P3–P4`) | Phụ thuộc DI (`P5`) |
| :---: | :--- | :--- | :--- | :--- | :--- |
| **Được** (`MC1`, `SR2`) | `Money`, `Sku`, `Quantity` | `amount_ >= 0`, `currency_ ∈ {"VND","USD"}`; `Sku` trimmed uppercase `[A-Z0-9_-]`; `Quantity >= 0` | Value Objects bất biến tự chuẩn hóa & chặn sai đơn vị/tràn số | Rule of Zero, truyền giá trị/`const&` | Không có |
| **Được** (`MC1`, `SR2`) | `Product`, `Inventory` | `physical >= reserved >= 0`; `index_ != nullptr`; cấm xóa khi `reserved > 0` | Tell-don't-ask tồn kho; `importBatch` Skip-and-Report | `Inventory` sở hữu `unique_ptr<IProductIndex>` | `IProductIndex`, `ISkuFrequencyCounter` |
| **Hào** (`MC2`, `SR1`) | `Order`, `OrderLine` | FSM 7 trạng thái hợp lệ; `finalTotal = (raw - discount) + shipping`; `0 <= discount <= raw` | Luật trạng thái & tách khuyến mãi khỏi phí ship | Rule of Zero, sở hữu `vector<OrderLine>` | `IPricingPolicy*` (non-owning) |
| **Hào** (`MC2`, `SR1`) | `StockReservation` | Chuyển 1 chiều `Active -> {Committed, Released, Expired}` | Token giữ chỗ & audit log `CREATE/COMMIT/RELEASE/EXPIRE/DESTROY` | `= delete` copy/move; do `OrderService` sở hữu `unique_ptr` | `IClock&`, `IAuditLogger&` |
| **Hào** (`MC2`, `SR1`) | `OrderService`, `UndoCommand` | 2-pass atomic hold; `Undo` kiểm tra bất biến sống trước khi mutate | Điều phối liên đối tượng & hoàn tác quản trị an toàn | Rule of Zero; `unique_ptr<Order>` & `unique_ptr<StockReservation>` | `Inventory&`, `IOrderDispatchIndex&`, `IClock&`, `IAuditLogger&`, `IOrderEventListener*` |
| **Hân** (`MC3`, `SR3`) | `IPromotionPolicy`, `IShippingFeePolicy`, 4 chính sách mới | `category() final`, `1 <= % <= 90`, chống tràn `q*p + (r*p)/100`, phí `>= 0` | Chiến lược đa hình khuyến mãi/phí ship + `registerExtendedPolicies` | Rule of Zero, kế thừa 1 tầng từ `IPricingPolicy` | Tương thích ngược `PolicyFactory` |
| **Hân** (`SR3`) | `ReportExporter` + 3 subclass | `ReportSnapshot` hợp lệ; `exportReport()` non-virtual khóa 3 bước | Template Method cố định: Collect $\rightarrow$ Format $\rightarrow$ Envelope | Rule of Zero, không chứa I/O tệp | `IRevenueRangeQuery*` (optional) |
| **Long** (`SR4`) | `LowStockEvent`, `OrderEvent`, `Observers`, `EventDispatcher`, `translation_python/` *(tiếp quản từ Hân)* | `sku/orderId` non-empty, `oldStatus != newStatus`, `threshold >= 1`, không trùng listener; Python chặn `bool` & bất biến `frozen=True` | Lọc ngưỡng & thông báo; Strong Exception Safety (send trước khi đếm); duy trì bản dịch hợp đồng Python 3.12+ | Rule of Zero; non-owning pointers (cấm lạm dụng `shared_ptr`); Python `@dataclass(frozen=True, slots=True)` | `INotifier&` |
| **Đạt** (`SR5`, `MC2`) | `PolicyFactory`, `CsvStorage`, `FileAuditLogger`, `SystemClock` | `PolicyFactory` parse thuần không `<sstream>`; `activeOpenHandles() == 0`; `FileAuditLogger` non-copyable/movable | Registry tạo `unique_ptr<IPricingPolicy>`; RAII đọc/ghi CSV & log | `ScopedInputFile`/`ScopedOutputFile`, destructor `flush()+close()` | `IClock`, `IPersistence`, `IAuditLogger` |

*(Chi tiết CRC đầy đủ từng class xem tại 5 tệp `D3_draft_*.md` liên kết đầu tài liệu).*

---

## 4. Bản đồ Sở hữu & Vòng đời `MC2` (Ownership Map — Khớp Lifetime Log `test_lifecycle_mc2`)

```text
main() [Composition Root]
 ├── owns SystemClock, FileAuditLogger (RAII), CsvStorage (RAII: activeOpenHandles == 0)
 ├── owns PolicyFactory -> unique_ptr<IPricingPolicy> (promoPolicy, shippingPolicy)
 ├── owns Inventory -> unique_ptr<IProductIndex> (ProductHashIndex)
 ├── owns EventDispatcher -> borrows [LowStockAlertObserver*, OrderLogObserver*]
 ├── owns DualStackCommandHistory -> unique_ptr<IAdminCommand> (DualStack)
 └── owns OrderService (Rule of Zero)
      ├── owns std::vector<std::unique_ptr<Order>>
      ├── owns std::vector<std::unique_ptr<StockReservation>>   [= delete copy/move]
      │     ├── create -> logs "RESERVATION_CREATED"
      │     ├── ship   -> logs "RESERVATION_COMMITTED" (trừ physicalStock)
      │     ├── cancel -> logs "RESERVATION_RELEASED"  (cấm double-release)
      │     ├── TTL>=900s -> logs "RESERVATION_EXPIRED" (tự trả availableStock)
      │     └── ~dtor  -> logs "RESERVATION_DESTROYED" (try/catch noexcept)
      ├── borrows Inventory&, IOrderDispatchIndex& (IndexedHeap adapter)
      ├── borrows const IClock&, IAuditLogger&
      └── borrows optional IOrderEventListener* (OrderLogObserver)
```

---

## 5. Các Quyết định Thiết kế Cạnh tranh (OOP Mục 5.4 — Đủ 5 Yếu tố)

| # | Tác giả | Phương án A (ĐƯỢC CHỌN) | Phương án B (BỊ LOẠI) | Đánh đổi (`Trade-off`) & Điều kiện mất hiệu lực |
| :-: | :---: | :--- | :--- | :--- |
| **1** | **Hào** | `OrderService` điều phối giữ chỗ 2 pha nguyên tử; `Order` giữ FSM & tính tiền thuần (`DI` qua constructor) | `Order` tự giữ tham chiếu kho & đồng hồ để tự trừ kho trong `Order::confirm()` | *Trade-off:* Thêm 1 lớp điều phối nhưng đạt atomic rollback đa SKU & test `< 1 ms` bằng `FakeClock`. *Mất hiệu lực:* Nếu hệ thống chỉ còn đơn 1 sản phẩm không giữ chỗ tạm. |
| **2** | **Được** | `Money`, `Sku`, `Quantity` là **Value Objects bất biến** (chuẩn hóa, so sánh theo giá trị, Rule of Zero) | Mutable Entity / `long long` & `std::string` rời rạc | *Trade-off:* Tốn thêm chi phí tạo bản sao mới khi cộng/trừ nhưng chặn triệt để aliasing bug & sửa nhầm key trong `HashTable`. *Mất hiệu lực:* Hot path hàng chục triệu phép tính/giây cần mã tiền 1 byte cố định. |
| **3** | **Hân** | **Composition + Strategy** (`Order::recalculateTotals(promo, shipping)` nhận `IPricingPolicy*`) | Cây kế thừa `VipOrder`, `ExpressVipOrder`, `CappedPromoOrder`... | *Trade-off:* Thêm lớp trừu tượng & virtual call (~1–2 ns) nhưng tránh bùng nổ tổ hợp $O(P \times S)$ class. *Mất hiệu lực:* Khi khuyến mãi cần duyệt chéo từng dòng SKU/voucher chồng nhau (cần context object). |
| **4** | **Đạt** | `PolicyFactory` dùng **Registry Map** (`unordered_map<string, CreatorFn>` + `registerPolicyType()`) | Chuỗi `if / else if` cứng theo `type` trong `PolicyFactory.cpp` | *Trade-off:* Thêm gián tiếp `std::function` nhẹ đổi lấy OCP đón Change Request Tuần 11 không sửa code cũ. *Mất hiệu lực:* Hệ thống nhúng cấm heap allocation và cố định 2 loại policy. |
| **5** | **Long** | `EventDispatcher` giữ **non-owning observer pointers** + `INotifier` DI | `Inventory`/`Order` gọi cứng log/console hoặc dùng `std::shared_ptr` tràn lan | *Trade-off:* Caller phải bảo đảm thứ tự hủy observer sau dispatcher (hoặc `remove*`), đổi lại loại bỏ sở hữu mập mờ & vòng tham chiếu. *Mất hiệu lực:* Khi observer đăng ký động từ nhiều chủ sở hữu có vòng đời không lồng nhau. |

*(Bảng chấm đủ 7 tiêu chí `responsibility`, `cohesion`, `coupling`, `substitutability`, `extensibility`, `complexity`, `lifetime safety` cho từng quyết định xem trong 5 tệp `D3_draft_*.md`).*

---

## 6. Bảng Đối chiếu 11 Cơ chế C++17 Bắt buộc (OOP Mục 6.2)

| # | Cơ chế | Vị trí kiểm chứng trong Code | Test chứng minh |
| :-: | :--- | :--- | :--- |
| 1 | Cam kết viết thành văn (`keepsPromise()`) | Comment invariant đầu mọi header `src/domain/*.hpp` | 14/14 CTest |
| 2 | Constructor thiết lập cam kết (`explicit`, reject) | `Money`, `Sku`, `Quantity`, `Order`, `StockReservation`, `PolicyFactory` | `test_inventory_invariants`, `test_lifecycle_mc2`, `test_mc3_policies` |
| 3 | Đóng gói & `const`-correctness (0 setter phản xạ) | Toàn bộ `src/domain/` (`0` reflexive setters) | `domain_boundary_guard.py` |
| 4 | Value Object (`==`, `!=`) | `Money`, `Sku`, `Quantity`, `LowStockEvent`, `OrderEvent` | `test_inventory_invariants`, `test_observers` |
| 5 | RAII phi bộ nhớ | `CsvStorage` (`ScopedInputFile`/`ScopedOutputFile`), `FileAuditLogger` | `test_raii_storage` (`activeOpenHandles() == 0`) |
| 6 | Sở hữu tường minh (`unique_ptr`, 0 `new`/`delete` domain) | `Inventory`, `OrderService`, `PolicyFactory` | `domain_boundary_guard.py` (`0 violations`) |
| 7 | Rule of Zero (`domain/`) & Rule of Five (`dsa/`) | Domain: Rule of Zero · DSA: Ro5 cho `HashTable`, `IndexedHeap`, `DualStack`, `PrefixSum`, `Trie`, `CircularBuffer` | `test_*_ro5` |
| 8 | Composition & delegation | `Product *-- Sku/Money/Quantity`, `Inventory -> IProductIndex`, `OrderService -> Order/StockReservation` | `test_lifecycle_mc2` |
| 9 | Đa hình (`virtual`/`override`, `virtual ~Base()`, 0 `dynamic_cast`) | `IPricingPolicy`, `IPromotionPolicy`, `IShippingFeePolicy`, `ReportExporter`, `IInventoryObserver`, `IOrderEventListener` | `test_mc3_policies`, `test_observers` |
| 10 | Phụ thuộc thay thế được (DI + Fakes thật) | `tests/fakes/{FakeClock,InMemoryStorage,SpyLogger,FakeNotifier,FakeProductIndex,FakeSkuFrequencyCounter}` | `test_reservation_expiry_fake`, `test_lifecycle_mc2`, `test_observers` |
| 11 | Dịch có giới hạn sang Python 3.12+ | `translation_python/{money,policies,test_contracts}.py` | `unittest` (11/11), `pytest`, `mypy --strict` |

---

## 7. Bảng So sánh Ngữ nghĩa C++17 ↔ Python 3.12+ (Long tiếp quản & bảo vệ · khởi tạo bởi Hân — `translation_python/`)

| Khía cạnh ngữ nghĩa | C++17 (`src/domain/`) | Python 3.12+ (`translation_python/`) | Rủi ro lệch hợp đồng & Cách phòng tránh |
| :--- | :--- | :--- | :--- |
| **Value Object bất biến** | `const` methods + private fields (`Money`) | `@dataclass(frozen=True, slots=True)` | Cấm gán lại thuộc tính (`FrozenInstanceError`), giữ cùng bất biến sau khởi tạo. |
| **So sánh bằng & Băm** | Nạp chồng `operator==`/`!=` (không tự có hash) | Tự sinh `__eq__` và `__hash__` nhờ `frozen=True` | Đảm bảo `a == b => hash(a) == hash(b)`, dùng trực tiếp trong `set`/`dict`. |
| **Đa hình (Polymorphism)** | Nominal typing: `virtual = 0`, `override`, `final` | Structural typing: `typing.Protocol` + `mypy --strict` | Không cần kế thừa tường minh; `mypy --strict` bắt lỗi thiếu phương thức lúc kiểm tra tĩnh. |
| **Quản lý bộ nhớ** | Deterministic RAII / Rule of Zero / `unique_ptr` | Garbage Collection + reference counting | Các class thuần giá trị không giữ file/handle nên ngữ nghĩa hủy không rò rỉ tài nguyên. |
| **Số nguyên & Tràn số** | `std::int64_t` có giới hạn (phải chống tràn `q*p + (r*p)/100`) | `int` độ chính xác tùy ý (không tràn số) | Kết quả trùng khớp trên miền `int64_t`; bản C++ chủ động chặn `std::overflow_error`. |
| **Bẫy kiểu `bool`** | `bool` không phải `int` ở ngữ cảnh overload chặt | `isinstance(True, int)` trả `True`! | Chặn tường minh `if isinstance(value, bool)` trong `_require_strict_int`. |
