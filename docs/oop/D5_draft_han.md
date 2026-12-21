# D5_draft_han — Bằng chứng Kiểm thử OOP & Python (Hân)

> **Phạm vi:** `MC3` (`IPromotionPolicy`, `IShippingFeePolicy`, `PricingPolicies`, `PolicyFactory` mở rộng), `SR3` (`ReportExporter` Template Method), và Bản dịch hợp đồng **Python 3.12+** (`translation_python/`).

---

## 1. Kiểm tra Ranh giới Domain Core (`domain_boundary_guard.py`)
```text
$ python .agents/hooks/domain_boundary_guard.py --scan-all
Domain boundary scan passed (0 violations).
```
Xác nhận **0** vi phạm (`<iostream>`, `<fstream>`, `<sstream>`, `<chrono>`, `<random>`, `dynamic_cast`, raw `new`/`delete`) trên toàn bộ `src/domain/`.

---

## 2. Kiểm thử Unit Test C++17 (`-std=c++17 -Wall -Wextra -Wpedantic -Werror`)
- **`test_mc3_policies.cpp`:** **`[Han OOP Tests] Passed: 77, Failed: 0`** (0 warnings với `-Werror`).
  - Bao phủ: bất biến & ngoại lệ cho `CappedPercentagePromotionPolicy`, `VipTierPromotionPolicy`, `ExpressShippingPolicy`, `TieredItemShippingPolicy`; chống tràn số `INT64_MAX`; LSP & OCP với `Order::recalculateTotals(...)` + `WeekendFlashPromo` tùy biến; `registerExtendedPolicies` nạp từ config CSV; thứ tự 3 bước Template Method (`1 -> 2 -> 3`) qua `StepRecordingExporter`; escape RFC-4180 CSV & Markdown `\|`; tích hợp `PrefixSumRevenueAdapter`.
- **Kiểm tra hồi quy toàn nhóm (0 regression):**
  - `test_inventory_invariants` (Được): **Passed: 90, Failed: 0**
  - `test_observers` (Long): **Passed: 64, Failed: 0**
  - `test_raii_storage` (Đạt): **Passed: 75, Failed: 0**
  - `test_lifecycle_mc2` (Hào): **ALL PASSED**
  - `ecommerce_app` (Composition Root 5/5 thành viên): chạy hoàn chỉnh, `ORD-1001` áp `capped_percentage_promo` đúng (`75M - min(7.5M, 3M) = 72,000,000 VND`), xuất báo cáo `PlainText (469 bytes)`.

---

## 3. Kiểm thử Bản dịch Python 3.12+ & Kiểm tra Kiểu Chặt
```text
$ python -m unittest discover -s translation_python -v
Ran 11 tests in 0.001s — OK

$ python -m pytest translation_python
11 passed in 0.12s

$ python -m mypy --strict translation_python
Success: no issues found in 5 source files
```
*(Kết quả Ubuntu CI ASan/UBSan + `-Werror` + `dsa-benchmark` sẽ được gắn trực tiếp trên Pull Request nhánh `feat/han-sr3`.)*
