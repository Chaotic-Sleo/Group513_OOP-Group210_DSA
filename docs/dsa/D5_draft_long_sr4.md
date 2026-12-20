# D5_draft_long_sr4 — Bằng chứng Kiểm thử, Sanitizer, Benchmark & Debug DSA (Long)

> **Chủ sở hữu:** Long · **Phạm vi:** `dsa::Trie` (`src/dsa/Trie.hpp/.cpp`), `tests/dsa/test_trie_ro5.cpp`, `benchmarks/bench_trie.cpp`.

---

## 1. Bằng chứng Biên dịch Sạch, Unit Test `Rule of Five` & Ubuntu ASan/UBSan

- **Kiểm chứng trên Windows (`g++ 16.1.0`, `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror`):**
  - Exit code `0` — **0 errors, 0 warnings**; **`[Long DSA Trie Tests] Passed: 1594, Failed: 0`**.
- **Kiểm chứng trên Ubuntu 26.04.1 LTS (`g++ 15.2.0`, `cmake 4.2.3`) với `oop-sanitize` (`-fsanitize=address,undefined -Werror`):**
  ```bash
  cmake --preset oop-sanitize && cmake --build --preset oop-sanitize
  ctest --preset oop-sanitize --output-on-failure
  ASAN_OPTIONS=detect_leaks=1 ./build/oop-sanitize/test_trie_ro5
  ```
- **Log thực tế trên Ubuntu:**
  ```text
  1/3 Test #1: core_smoke_tests .................   Passed    0.03 sec
  2/3 Test #2: test_observers ...................   Passed    0.02 sec
  3/3 Test #3: test_trie_ro5 ....................   Passed    0.03 sec
  100% tests passed, 0 tests failed out of 3
  [Long DSA Trie Tests] Passed: 1594, Failed: 0
  ```
- **Kết luận ASan/UBSan cho `Trie` (Rule of Five với `new`/`delete` thủ công):** **0 memory leaks, 0 double-free, 0 use-after-free, 0 undefined behavior.**

![Kết quả chạy ASan/UBSan trên Ubuntu](images/ubuntu_asan_screenshot.png)

- **5 nhóm ca kiểm thử đã bao phủ (1594 assertions):**
  1. `testInsertAndValidation()`: Chuẩn hóa chữ thường $\rightarrow$ hoa, từ chối chèn trùng (`false` không tăng `size()`), từ chối chuỗi rỗng và ký tự không hợp lệ (`std::invalid_argument`).
  2. `testPrefixSuggestionsAndEdgeCases()`: `Trie` rỗng, tiền tố rỗng `""`, `k = 0`, `k < 0`, `k` lớn hơn số lượng khớp, tiền tố không tồn tại, đúng thứ tự từ điển (`LAP`, `LAP-01`, `LAP-02`, `LAPTOP_PRO`).
  3. `testSafeRemoveAndNodeReclamation()`: Xóa `"AB"` giữ nguyên `"ABC"` và `"ABD"`, xóa `"ABC"` thu hồi đúng 1 node, xóa `"ABD"` thu hồi về đúng `nodeCount() == 1`.
  4. `testRuleOfFiveLifecycle()`: Copy Constructor (độc lập vùng nhớ), Copy Assignment (ghi đè + tự gán `t = t`), Move Constructor (nguồn về rỗng an toàn và chèn mới tái sử dụng được), Move Assignment, và `clear()`.
  5. `testStress1000Words()`: Chèn 1.000 mã SKU, kiểm tra `countWithPrefix("PRD-12") == 100`, `suggestTopK("PRD-12", 5)`, xóa 500 mã và xác minh `verifyIntegrity()` toàn vẹn 100%.

---

## 2. Bằng chứng Hiệu năng Benchmark `10k` / `50k` / `100k` (`bench_trie.cpp`)

- **Cấu hình đo:** Biên dịch Release `-O2 -DNDEBUG`, `seed = 42`, `1,000` truy vấn tiền tố/mốc, `K = 10`, đối chiếu checksum giữa `dsa::Trie::suggestTopK` và **Linear Prefix Scan** (`std::vector` + `std::partial_sort`).

### 2.1 Kết quả đo trên Windows (`g++ 16.1.0`, lưu tại `artifacts/benchmarks/sr4_trie_results.json`)

| Quy mô ($N$ SKU) | Số Node Trie | Dựng Trie (ms) | `Trie` Top-10 (ms) | `Linear Scan` Top-10 (ms) | Tốc độ nhanh hơn (`Speedup`) | Checksum đối chiếu |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **10,000** | 21,157 | 2.4265 | **0.7712** | 27.7744 | **36.01x** | `4678799628369611906` (MATCH) |
| **50,000** | 105,597 | 12.3282 | **1.4335** | 122.5722 | **85.51x** | `2736664308240204488` (MATCH) |
| **100,000** | 211,147 | 24.4260 | **1.4431** | 249.3508 | **172.79x** | `10817649301382334958` (MATCH) |

### 2.2 Kết quả đối chứng trên Ubuntu 26.04.1 LTS (`cmake --preset dsa-benchmark`, `g++ 15.2.0`)
- `N = 10,000`: `Trie = 0.5974 ms` vs `Linear = 20.4183 ms` (**34.18x**, Checksum MATCH)
- `N = 50,000`: `Trie = 0.9386 ms` vs `Linear = 99.8906 ms` (**106.43x**, Checksum MATCH)
- `N = 100,000`: `Trie = 1.2925 ms` vs `Linear = 199.5934 ms` (**154.43x**, Checksum MATCH)

- **Phân tích định lượng:** Khi $N$ tăng gấp **10 lần** ($10{,}000 \rightarrow 100{,}000$), thời gian truy vấn của **Linear Prefix Scan** tăng tuyến tính ~9–10 lần, trong khi **`dsa::Trie`** giữ thời gian ổn định (~1.3–1.4 ms ở mốc 100k), đạt tốc độ vượt trội **154x–172x** đúng với lý thuyết $O(L + K)$.

### 2.3 Xác nhận Tích hợp Sau Hợp nhất (`32bfd61`) & Đối chứng Checksum
- Trên nhánh chính đã hợp nhất 4/5 thành viên (`CMakeLists.txt` dùng `dsa_core STATIC` chứa `src/dsa/Trie.cpp`), toàn bộ `test_trie_ro5` (`1594/1594 PASS`) và số liệu `sr4_trie_results.json` (`36.01x / 85.51x / 172.79x`) được tích hợp nguyên vẹn vào `artifacts/benchmarks/results.json` bên cạnh `mc1_hashtable`, `mc2a_indexed_heap` (`56.31x / 138.62x / 199.16x`) và `sr5_circular_buffer`.
- Lần chạy kiểm chứng lại trên Windows (`g++ 16.1.0 -O2 -DNDEBUG`, không thay đổi số liệu JSON gốc) khớp 100% số lượng node (`21,157 / 105,597 / 211,147`) và 3/3 checksum (`4678799628369611906`, `2736664308240204488`, `10817649301382334958`), đạt `41.11x / 85.82x / 137.46x`.

---

## 3. Nhật ký Debug DSA (3 Lỗi/Bẫy Thực tế Đã Kiểm soát)

1. **Bẫy 1 — `passCount` bị tăng kép khi chèn trùng mã (`insert` duplicate):**
   - *Nguyên nhân:* Nếu không kiểm tra `containsNormalized(key)` trước khi tăng `passCount` dọc đường đi từ `root_`, mỗi lần chèn trùng sẽ làm `countWithPrefix` tăng sai và `remove` sau đó không thu hồi được node.
   - *Khắc phục & kiểm chứng:* Kiểm tra `containsNormalized(key)` ở đầu `insert()`, trả về `false` ngay nếu đã có (`testInsertAndValidation()`).
2. **Bẫy 2 — Rò rỉ node mồ côi khi `remove()` hoặc xóa nhầm nhánh của từ dài hơn:**
   - *Nguyên nhân:* Không thu hồi nhánh khi `passCount == 0` sẽ rò rỉ node; xóa khi `passCount > 0` lại làm hỏng từ dài hơn chung tiền tố.
   - *Khắc phục & kiểm chứng:* Chỉ cắt `curr->children[idx] = nullptr` và gọi `destroySubtree(next)` khi `next->passCount == 0` (`testSafeRemoveAndNodeReclamation()`, sạch 0 leak dưới ASan).
3. **Bẫy 3 — Bẫy Debug $O(N^2)$ khi quét toàn cây trong `keepsPromise()` & Trạng thái sau Move:**
   - *Nguyên nhân:* Nếu `assert(keepsPromise())` ở cuối mỗi `insert()` duyệt toàn cây, build ASan Debug nạp 100k dòng sẽ chậm $O(N^2)$; ngoài ra biến `Trie` sau `std::move` có `root_ == nullptr`.
   - *Khắc phục & kiểm chứng:* Tách `keepsPromise()` $O(1)$ khỏi `verifyIntegrity()` và bổ sung `ensureRoot()` trong `insert()` (`testRuleOfFiveLifecycle()`).
