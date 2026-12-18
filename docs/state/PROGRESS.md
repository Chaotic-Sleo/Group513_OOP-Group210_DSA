# Project Progress (`PROGRESS.md`)

> **Đọc file này đầu mỗi phiên làm việc.** Cập nhật ngắn gọn sau mỗi mốc tuần.

- **Giai đoạn hiện tại:** **Tích hợp & Kiểm thử Hệ thống (Nhánh `feat/hao-sr1` tổng hợp 4/5 thành viên: Được, Long, Đạt, Hào)**
- **Mốc sắp tới:**
  1. Merge nhánh của **Hân** (`MC3`, `SR3`, `MC2b`, `translation_python/`) vào `feat/hao-sr1` hoặc `main`.
  2. Chạy toàn bộ CI Ubuntu ASan/UBSan (`cmake --preset oop-sanitize && ctest --preset oop-sanitize`) khi mở Pull Request lên `main`.
  3. Tổng hợp bản cuối `D3`/`D5`/`D6`/`D7`/`D9` cho OOP & DSA, chuẩn bị bảo vệ `D8`.

## Đã hoàn thành
- [x] Tổng hợp yêu cầu hợp nhất & khởi tạo khung dự án, hooks, presets.
- [x] **Được (`feat/duoc-core-sr2`):** Value Objects (`Sku`, `Money`, `Quantity`), `Product`, `Inventory` (SR2 Skip-and-Report), `HashTable<K, V>` Ro5 + Benchmark `MC1`.
- [x] **Long (`feat/long-sr4`):** Observers (`LowStockAlertObserver`, `OrderLogObserver`, `EventDispatcher`), `Trie` Ro5 + Top-K prefix + Benchmark `SR4` + Ubuntu ASan.
- [x] **Đạt (`feat/dat-sr5`):** Ports (`IClock`, `IPersistence`, `IAuditLogger`, `IPricingPolicy`), `PolicyFactory`, `CsvStorage`/`FileAuditLogger` RAII, `CircularBuffer<T>` Ro5, `viz/index.html` + Benchmark `SR5`.
- [x] **Hào (`feat/hao_pre` & `feat/hao-sr1`):** `Order`, `StockReservation` (MC2 unique ownership + lifetime audit), `OrderService` (atomic hold + TTL 900s + ship/return), `UndoCommand` (SR1), `DualStack<T>` Ro5, `IndexedHeap<K,V>` Ro5 + Benchmark `MC2a`, tích hợp `main.cpp` & `results.json` 4 thành viên.

## Việc cần làm ngay
- [ ] **Hân:** Hoàn tất & đẩy PR nhánh `feat/han-*` (`MC2b`, `MC3`, `SR3`, `translation_python/`).
- [ ] **Cả nhóm:** Rà soát [integration_changes_hao.md](../meetings/integration_changes_hao.md) và merge PR tuần tự vào `main`.
