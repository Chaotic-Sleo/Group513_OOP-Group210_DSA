# Context Index — Bản đồ Repo & Phân công 5 Thành viên

> Đọc file này khi cần tìm nhanh file hoặc xác định chủ sở hữu mà không cần duyệt toàn repo.

## Phân công 5 Thành viên & Vòng tròn Review (`D6` / `D8`)

| Thành viên | Branch Prefix | SR | OOP Sở hữu | DSA Sở hữu | Review chéo (`D6`) |
| :--- | :--- | :-: | :--- | :--- | :--- |
| **Hào** *(Lead)* | `feat/hao-*` | SR1 | `Order`, `StockReservation`, `OrderService`, `UndoCommand` | `IndexedHeap<K,V,Cmp>`, `DualStack`, `domain/ports/` | Review **Được** |
| **Được** | `feat/duoc-*` | SR2 | `Product`, `Inventory`, `Money`, `Sku`, `Quantity` | `HashTable<K,V>` (MC1 + batch dedup) | Review **Hân** |
| **Hân** | `feat/han-*` | SR3 | `IPromotionPolicy`, `IShippingFeePolicy`, `ReportExporter`, `translation_python/` | `MergeSort`, `BinarySearchRange`, `PrefixSum` | Review **Long** |
| **Long** | `feat/long-*` | SR4 | `IInventoryObserver`, `IOrderEventListener`, `FakeNotifier` | `Trie` (Rule of Five + prefix top-K) | Review **Đạt** |
| **Đạt** | `feat/dat-*` | SR5 | `IClock`/`FakeClock`, `CsvStorage`, `FileAuditLogger`, `PolicyFactory`, CLI | `CircularBuffer<T>`, `DataGenerator`, `viz/` | Review **Hào** |

## Đường dẫn chính
- Yêu cầu hợp nhất: `PROJECT_REQUIREMENTS.md` | Kế hoạch tuần: `TEAM_PLAN.md` | Công cụ: `Needed.md`
- Trạng thái: `docs/state/PROGRESS.md` | Quyết định: `docs/state/DECISIONS.md`
- Báo cáo riêng: `docs/oop/` (OOPR230279) & `docs/dsa/` (DASA230179)
- Mã nguồn: `src/main.cpp`, `src/presentation/`, `src/domain/`, `src/dsa/`, `src/infrastructure/`
- Kiểm thử & Đo: `tests/fakes/`, `tests/oop/`, `tests/dsa/`, `benchmarks/`, `translation_python/`, `viz/`
