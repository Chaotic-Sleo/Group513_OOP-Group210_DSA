# Project Progress (`PROGRESS.md`)

> **Đọc file này đầu mỗi phiên làm việc.** Cập nhật ngắn gọn sau mỗi mốc tuần.

- **Giai đoạn hiện tại:** **Hoàn tất 5/5 Thành viên (Nhánh `feat/han-sr3` sẵn sàng merge vào `main`)**
- **Mốc sắp tới:**
  1. Merge PR `feat/han-sr3` của **Hân** (`MC3`, `SR3`, `MC2b`, `translation_python/`) vào `main` sau khi CI Ubuntu ASan/UBSan xanh.
  2. Tổng hợp bản cuối `D3`/`D5`/`D6`/`D7`/`D9` cho OOP & DSA, chuẩn bị bảo vệ `D8`.

## Đã hoàn thành
- [x] Tổng hợp yêu cầu hợp nhất & khởi tạo khung dự án, hooks, presets.
- [x] **Được (`feat/duoc-core-sr2`):** Value Objects (`Sku`, `Money`, `Quantity`), `Product`, `Inventory` (SR2 Skip-and-Report), `HashTable<K, V>` Ro5 + Benchmark `MC1`.
- [x] **Long (`feat/long-sr4`):** Observers (`LowStockAlertObserver`, `OrderLogObserver`, `EventDispatcher`), `Trie` Ro5 + Top-K prefix + Benchmark `SR4` + Ubuntu ASan.
- [x] **Đạt (`feat/dat-sr5`):** Ports (`IClock`, `IPersistence`, `IAuditLogger`, `IPricingPolicy`), `PolicyFactory`, `CsvStorage`/`FileAuditLogger` RAII, `CircularBuffer<T>` Ro5, `viz/index.html` + Benchmark `SR5`.
- [x] **Hào (`feat/hao_pre` & `feat/hao-sr1`):** `Order`, `StockReservation` (MC2 unique ownership + lifetime audit), `OrderService` (atomic hold + TTL 900s + ship/return), `UndoCommand` (SR1), `DualStack<T>` Ro5, `IndexedHeap<K,V>` Ro5 + Benchmark `MC2a`, tích hợp `main.cpp` & `results.json` 4 thành viên.
- [x] **Hân (`feat/han-sr3`):** `IPromotionPolicy`, `IShippingFeePolicy`, `IRangeAnalyticsPort`, 4 chính sách `MC3` + `registerExtendedPolicies`, `ReportExporter` (Template Method 3 bước), `MergeSort`, `BinarySearchRange`, `PrefixSum` Ro5 + 3 Adapters + Benchmark `MC2b`/`SR3`, bản dịch `translation_python/` (`unittest`/`pytest`/`mypy --strict`), cập nhật `main.cpp`/`results.json`/`viz/index.html` (5/5 thành viên) & hồ sơ `D1`–`D7`.

## Việc cần làm ngay
- [ ] **Cả nhóm:** Review & merge PR `feat/han-sr3` vào `main`, sau đó tổng hợp bản cuối `D3`/`D5`/`D6`/`D9` chuẩn bị bảo vệ `D8`.
