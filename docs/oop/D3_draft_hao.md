# D3_draft_hao — Hồ sơ Thiết kế OOP (Phần của Hào)

> **Chủ sở hữu:** Hào (Team Lead) · **Yêu cầu phụ trách:** `MC2` (Vòng đời đối tượng & sở hữu duy nhất `StockReservation`), `MC1` Máy trạng thái `Order` + Giá tách biệt Khuyến mãi/Vận chuyển, `SR1` (Hoàn tác/Làm lại an toàn qua Command Pattern), và Điều phối `OrderService` theo `P1–P5`.  
> **Phạm vi mã nguồn:**
> - Ports (`src/domain/ports/`): [IOrderDispatchIndex.hpp](../../src/domain/ports/IOrderDispatchIndex.hpp), [ICommandHistory.hpp](../../src/domain/ports/ICommandHistory.hpp), [IOrderEventListener.hpp](../../src/domain/ports/IOrderEventListener.hpp)
> - Domain (`src/domain/`): [Order.hpp](../../src/domain/Order.hpp), [Order.cpp](../../src/domain/Order.cpp), [StockReservation.hpp](../../src/domain/StockReservation.hpp), [StockReservation.cpp](../../src/domain/StockReservation.cpp), [OrderService.hpp](../../src/domain/OrderService.hpp), [OrderService.cpp](../../src/domain/OrderService.cpp), [UndoCommand.hpp](../../src/domain/UndoCommand.hpp), [UndoCommand.cpp](../../src/domain/UndoCommand.cpp)

---

## 1. Phân tích `P1–P5` & Thẻ CRC

- **P1 (Invariants — Bất biến luôn giữ qua `keepsPromise()`):**
  - `OrderLine`: `!sku.empty() && quantity > 0 && unitPriceCents >= 0`.
  - `Order`: `!orderId.empty() && !customerId.empty() && priorityScore >= 0`, các dòng hàng không trùng SKU, `0 <= discountCents <= rawSubtotalCents`, `shippingFeeCents >= 0`, `finalTotalCents == (rawSubtotalCents - discountCents) + shippingFeeCents`. Chuyển trạng thái chỉ qua các phương thức mang ý định nghiệp vụ (`markConfirmed()`, `markPacked()`, `markShipped()`, `markDelivered()`, `cancelBeforeShipment()`, `markExpired()`, `markReturnedFromShipping()`).
  - `StockReservation`: chuyển trạng thái đúng 1 chiều duy nhất từ `Active -> {Committed, Released, Expired}`, cấm sao chép và cấm di chuyển (`= delete`) để tuyệt đối không giải phóng tồn kho 2 lần.
- **P2 (Trách nhiệm đúng chỗ — Chống God Object):** Tách `Order` (luật trạng thái & tính tiền), `StockReservation` (token giữ chỗ & nhật ký vòng đời), `OrderService` (điều phối giao dịch liên đối tượng) và `StockIntakeCommand`/`PriceChangeCommand`/`OrderPriorityChangeCommand` (đóng gói hoàn tác an toàn).
- **P3 & P4 (Sở hữu rõ ràng & Rule of Zero):** `OrderService` sở hữu `std::unique_ptr<Order>` và `std::unique_ptr<StockReservation>`; mượn `IInventoryPort` (trên `feat/hao-sr1` gắn thẳng `domain::Inventory`), `IOrderDispatchIndex`, `IClock`, `IAuditLogger`, `IOrderEventListener*` qua Constructor Injection. Tầng `src/domain/` không chứa `new`/`delete` thủ công và tuân thủ Rule of Zero.
- **P5 (DIP — Nghịch đảo phụ thuộc):** `OrderService` không biết gì về `IndexedHeap`, `DualStack`, `SystemClock`, hay `FileAuditLogger`; mọi liên kết đi qua các Pure Abstract Ports trong `src/domain/ports/`.

| Class / Interface | Trách nhiệm chính | Cộng tác viên (Collaborators) |
| :--- | :--- | :--- |
| **`Order`** | Giữ bất biến dòng hàng, tiền hàng (promo tách shipping), FSM 7 trạng thái. | `OrderLine`, `IPricingPolicy`, `OrderStatus` |
| **`StockReservation`** | Giữ token giữ chỗ duy nhất, chuyển 1 chiều chống double-release, log `CREATE/COMMIT/RELEASE/EXPIRE/DESTROY`. | `IClock`, `IAuditLogger` (non-owning) |
| **`OrderService`** | Đặt đơn giữ chỗ 2 pha nguyên tử, kiểm tra TTL 15 phút (900s), trừ vật lý khi `Shipped`, hoàn tồn khi giao lỗi, đồng bộ `IOrderDispatchIndex`. | `Order`, `StockReservation`, `IOrderDispatchIndex`, `IClock`, `IAuditLogger`, `IOrderEventListener` |
| **`StockIntakeCommand` / `PriceChangeCommand` / `OrderPriorityChangeCommand`** | Thực thi & hoàn tác `SR1`, kiểm tra trạng thái sống (`availableStock >= qty`, đơn chưa `Shipped`) trước khi mutate. | `IAdminCommand`, `ICommandHistory`, `OrderService` |

---

## 2. Bản đồ Sở hữu & Vòng đời `MC2` (Ownership Map)

```
OrderService (Rule of Zero, sở hữu độc quyền qua std::unique_ptr)
 ├── std::vector<std::unique_ptr<Order>>              [Độc quyền tạo/sở hữu trong phiên]
 ├── std::vector<std::unique_ptr<StockReservation>>   [Độc quyền vòng đời giữ chỗ; StockReservation = delete copy/move]
 ├── borrow IInventoryPort& / domain::Inventory&      [Mượn để reserve/release/commit/restock]
 ├── borrow IOrderDispatchIndex&                      [Mượn qua Adapter -> IndexedHeap]
 ├── borrow const IClock& + IAuditLogger&             [Mượn đọc thời gian TTL 900s & ghi log]
 └── borrow IOrderEventListener* (optional)           [Quan sát sự kiện chuyển trạng thái]
```

## 3. Quyết định Thiết kế Cạnh tranh (`Design Trade-off #1`)

- **Phương án A (Chọn):** `Order` chỉ chứa trạng thái & quy tắc nội bộ, KHÔNG tự gọi kho hay đồng hồ; `OrderService` điều phối giữ chỗ 2 pha (`StockReservation`) và nhận `IClock`/`IAuditLogger` qua Constructor Injection.
  - *Ưu điểm:* Pure Domain testable trong < 1 ms với `FakeClock`/`SpyAuditLogger`, giao dịch đa mặt hàng hoàn tác sạch nếu 1 SKU thiếu hàng.
- **Phương án B (Loại):** `Order` tự giữ tham chiếu tới kho & đồng hồ để tự trừ kho trong `Order::confirm()`.
  - *Nhược điểm:* Làm `Order` phình trách nhiệm (vi phạm P2), khó rollback nguyên tử nhiều dòng hàng và dễ tạo vòng tham chiếu giữa `Order` và `Inventory`.
