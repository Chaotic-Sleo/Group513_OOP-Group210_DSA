# D6_draft_hao — Đánh giá Chéo OOP cho Được & Refactor Kiểm chứng (Hào)

> **Phân công Review Chéo (`TEAM_PLAN.md`):** Hào đánh giá cụm OOP của **Được** (`Sku`, `Money`, `Quantity`, `Product`, `Inventory` trên nhánh `origin/feat/duoc-core-sr2`) và trình bày 1 ca Refactor kiểm chứng trên phần của Hào.

---

## Phần 1 — Critique / Review Chéo OOP cho Được ($\le 0.5$ trang)

**Điểm mạnh đã xác minh trực tiếp trên mã nguồn `origin/feat/duoc-core-sr2`:**
1. **Value Objects chặt chẽ (`P1`):** `Sku`, `Money`, `Quantity` đều bất biến (`explicit` 1 tham số, kiểm tra tiền tệ khác loại, chống tràn số nguyên và chuẩn hóa `Sku`), có `keepsPromise()` rõ ràng.
2. **Chống Anemic Model & God Object (`P2`):** `Product` bảo vệ bất biến `physicalStock_ >= reservedStock_ >= 0` ngay bên trong `restock`, `reserve`, `releaseReservation`, `commitReservation` thay vì mở `setPhysicalStock()`. `Inventory` ủy quyền lưu trữ qua `std::unique_ptr<ports::IProductIndex>` (`DIP`) và áp dụng Skip-and-Report sạch ở `importBatch`.

**Lỗ hổng tích hợp phát hiện & đề xuất bổ sung tương thích ngược:**
- **Thiếu phép trừ tồn khả dụng trực tiếp cho `SR1`:** Trong `Product.hpp` và `Inventory.hpp` hiện mới có `commitReservation(qty)` (trừ đồng thời cả `reservedStock_` và `physicalStock_`), chưa có phương thức **`deductAvailableStock(Quantity qty)`** để `StockIntakeCommand::undo()` của Hào hoàn tác thao tác nhập kho nhầm mà không đụng tới hàng khách đã đặt giữ chỗ. Đề xuất bổ sung `deductAvailableStock` với guard `!qty.isZero() && qty <= availableStock()` để giữ nguyên bất biến lõi của Được.

---

## Phần 2 — Refactor Kiểm chứng trên `OrderService` (`MC2` Atomic Rollback)

- **Vấn đề ban đầu (Rủi ro rò rỉ giữ chỗ nửa chừng):** Khi đặt đơn nhiều mặt hàng (`items`), nếu kiểm tra tồn kho và gọi ngay `inventory.reserveStock(...)` tuần tự trên từng dòng, một đơn có dòng #1 đủ hàng nhưng dòng #2 thiếu hàng (hoặc ném lỗi ở bước tạo `StockReservation`) sẽ làm tồn kho bị giữ chỗ treo ở dòng #1.
- **Giải pháp Refactor (2-Pass Atomic Validation & Rollback):**
  1. *Pass 1 (Read-only Validation):* Duyệt toàn bộ `items`, kiểm tra SKU khác rỗng, không trùng lặp trong đơn, tồn tại và `availableStock >= qty` trước khi mutate kho; gom thành `std::vector<OrderLine>`.
  2. *Pass 2 (Atomic Reserve + Rollback Block):* Cấp giữ chỗ từng dòng và ghi nhận vào `reservedSoFar`; nếu có bất kỳ ngoại lệ nào xảy ra giữa chừng, khối `catch (...)` lập tức gọi `releaseReservation` cho toàn bộ các dòng đã giữ trước đó rồi mới ném lại ngoại lệ.
- **Bằng chứng kiểm chứng sau refactor:** Ca kiểm thử `testPricingSplitAndAtomicDraftReservation` trong `test_lifecycle_mc2` chứng minh khi đặt `ORD-FAIL` (`SKU-A` đủ 3, `SKU-B` chỉ còn 2 nhưng đòi 5), ngoại lệ được ném và `availableStock("SKU-A") == 10`, `reservedStock("SKU-A") == 0`, `orderCount() == 0`.
