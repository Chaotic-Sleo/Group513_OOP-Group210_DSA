# Integration Changes by Hào (`feat/hao-sr1`)

Tài liệu này ghi nhận toàn bộ chỉnh sửa tối thiểu, tương thích ngược trên các tệp của thành viên khác khi hợp nhất nhánh của **Được** (`origin/feat/duoc-core-sr2`), **Long** (`origin/feat/long-sr4`) và **Đạt** (`origin/feat/dat-sr5`) với phần của **Hào** (`MC2`, `MC2a`, `SR1`). Mọi dòng chỉnh sửa trong mã nguồn đều được gắn chú thích `// [Hao integration]: ...`.

---

## 1. Danh sách Tệp Thành viên Được Bổ sung (100% Tương thích ngược)

| Tệp | Chủ sở hữu gốc | Thay đổi đã thực hiện | Lý do tích hợp & Bảo chứng Không phá vỡ Code cũ |
| :--- | :---: | :--- | :--- |
| [IOrderEventListener.hpp](../../src/domain/ports/IOrderEventListener.hpp) | **Long / Đạt** | Thêm giá trị `Expired` vào `enum class OrderStatus`, cập nhật `orderStatusToString()` trả `"Expired"` và `isImportantOrderStatus()` bao gồm `OrderStatus::Expired`. | Đáp ứng trạng thái hết hạn giữ chỗ 15 phút (900s) của `MC2`. Không đổi bất kỳ chữ ký hàm nào; toàn bộ `test_observers` của Long vẫn pass nguyên vẹn. |
| [Product.hpp](../../src/domain/Product.hpp) & [Product.cpp](../../src/domain/Product.cpp) | **Được** | Thêm phương thức `void deductAvailableStock(Quantity qty)`. | `SR1 StockIntakeCommand::undo()` cần hoàn tác lượng hàng đã nhập kho *khi và chỉ khi* lượng đó chưa bị khách giữ chỗ (`!qty.isZero() && qty <= availableStock()`). Không chạm tới `commitReservation` hay các phương thức cũ của Được. |
| [Inventory.hpp](../../src/domain/Inventory.hpp) & [Inventory.cpp](../../src/domain/Inventory.cpp) | **Được** | Thêm phương thức `void deductAvailableStock(const Sku& sku, Quantity qty)`. | Ủy quyền xuống `requireMutableProduct(sku).deductAvailableStock(qty)` kèm `assert(keepsPromise())` để Hào gắn thẳng `OrderService` và `UndoCommand` vào `domain::Inventory` thật thay vì shim giả. |

---

## 2. Hợp nhất Hạ tầng Chia sẻ (Build, Composition Root, Docs & Benchmark JSON)

- **`CMakeLists.txt`:** Hợp nhất toàn bộ thư viện `domain_core`, `dsa_core`, `infrastructure_layer`, toàn bộ 9 unit test của Được/Long/Đạt và 3 unit test mới của Hào (`test_lifecycle_mc2`, `test_dual_stack_ro5`, `test_indexed_heap_ro5`) cùng 4 benchmark độc lập (`bench_lookup`, `bench_trie`, `bench_circular_buffer`, `bench_heap`).
- **`src/main.cpp`:** Dựng Composition Root hợp nhất đầy đủ 4 thành viên (`Được`: `Inventory` + `ProductHashIndex` + `HashSkuFrequencyCounter`; `Long`: `EventDispatcher` + `LowStockAlertObserver` + `OrderLogObserver` + `Trie`; `Đạt`: `SystemClock` + `FileAuditLogger` + `PolicyFactory` + `CircularBuffer`; `Hào`: `OrderService` + `OrderDispatchHeapAdapter`/`IndexedHeap` + `DualStackCommandHistory`/`DualStack`).
- **`artifacts/benchmarks/results.json`:** Bổ sung `mc1_hashtable` (từ `mc1_results.json`) và `mc2a_indexed_heap` (từ `mc2a_indexed_heap_results.json`) bên cạnh `sr4_trie` và `sr5_circular_buffer` để `viz/index.html` hiển thị đầy đủ dữ liệu thực đo của cả 4 thành viên.
- **[D2_oop_requirements.md](../oop/D2_oop_requirements.md) & [D2_dsa_requirements.md](../dsa/D2_dsa_requirements.md):**
  - Xóa dòng ghi chú cộng tác sai thực tế *"Hào và Hân dùng chung tài khoản GitHub"* (vì Hào và Hân dùng tài khoản GitHub riêng biệt).
  - Đánh dấu xác nhận `[x]` phần của **Hào**, giữ nguyên `[x]` của **Được** và giữ `[ ]` cho **Hân, Long, Đạt** để từng thành viên tự xác nhận trực tiếp khi rà soát hợp nhất.
