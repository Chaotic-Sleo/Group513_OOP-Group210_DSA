# D5_draft_han — Bằng chứng Kiểm thử & Benchmark DSA (Hân)

> **Phạm vi:** `MC2b` (`dsa::mergeSort`, `dsa::BinarySearchRange`) và `SR3` (`dsa::PrefixSum` Rule of Five), kèm 3 Adapter tại `src/dsa/adapters/SortedRangeAdapters.hpp`.

---

## 1. Unit Test Độ đúng, Tính ổn định & Rule of Five (`-std=c++17 -Wall -Wextra -Wpedantic -Werror`)
- **`test_sort_range.cpp`:** **`[Han DSA Tests] Passed: 80, Failed: 0`** (0 warnings với `-Werror`).
  - `dsa::mergeSort`: mảng rỗng, 1 phần tử, đã sort, sort ngược, toàn phần tử bằng nhau, kiểm chứng **Strict Stability** trên 5,000 bản ghi trùng khóa (`TaggedValue{key, originIdx}`).
  - `dsa::BinarySearchRange`: `min > max`, ngoài biên trái/phải, trùng khóa dày đặc tại cả 2 đầu biên đóng `[min, max]`, so khớp 100% với Linear Scan qua 200 truy vấn ngẫu nhiên (`N = 500`).
  - `dsa::PrefixSum` (**Rule of Five**): default empty, `buildFromUnsorted` gộp ngày trùng khóa, Copy Constructor độc lập vùng nhớ, Copy Assignment + tự gán `a = a`, Move Constructor + tái sử dụng đối tượng moved-from, Move Assignment + tự move guard, `keepsPromise()` & `verifyIntegrity()` sau mọi bước.
  - Adapters: `SortedProductPriceIndex`, `SortedOrderTimeIndex`, `PrefixSumRevenueAdapter`.

---

## 2. Kết quả Benchmark Thực đo (`-O2 -DNDEBUG`, `seed = 42`)
Nguồn JSON: [`artifacts/benchmarks/mc2b_sr3_results.json`](../../artifacts/benchmarks/mc2b_sr3_results.json) (đã hợp nhất vào [`artifacts/benchmarks/results.json`](../../artifacts/benchmarks/results.json) cho `viz/index.html`).

### 2.1 `MC2b` — `dsa::MergeSort + BinarySearchRange` vs Linear Scan (`1,000` truy vấn/mốc, trung bình 200 vòng)

| Quy mô $N$ | Bulk Sort (ms) | `dsa::BinarySearchRange` (ms) | Linear Scan (ms) | Tăng tốc | Checksum |
| ---: | ---: | ---: | ---: | ---: | :-: |
| **10,000** | 3.00 | **0.2404** | 61.3190 | **255.04×** | MATCH |
| **50,000** | 11.00 | **0.2816** | 170.1270 | **604.22×** | MATCH |
| **100,000** | 16.72 | **0.3595** | 436.0770 | **1,212.98×** | MATCH |

### 2.2 `SR3` — `dsa::PrefixSum` $O(1)$ vs Linear Range Sum (`10,000` truy vấn/mốc, naive ước tính từ 500 mẫu)

| Quy mô $N$ | `dsa::PrefixSum` $O(1)$ (ms) | Naive Linear Sum (ms, ước tính) | Tăng tốc | Checksum |
| ---: | ---: | ---: | ---: | :-: |
| **10,000** | **0.0099** | 19.9600 | **2,016.16×** | MATCH |
| **50,000** | **0.0150** | 137.9800 | **9,183.36×** | MATCH |
| **100,000** | **0.0150** | 199.9200 | **13,283.72×** | MATCH |

**Nhận xét:** Thời gian truy vấn `BinarySearchRange` tăng rất chậm khi $N$ tăng gấp **10×** (0.24 ms → 0.36 ms, khớp lý thuyết $O(\log N)$), còn `PrefixSum` gần như phẳng ở mức hằng số $O(1)$ (~0.010–0.015 ms). Trong khi đó, cả hai baseline tuyến tính đều tăng gần như tuyến tính theo $N$.
