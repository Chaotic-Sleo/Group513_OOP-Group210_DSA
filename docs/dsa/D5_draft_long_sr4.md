# D5_draft_long_sr4 — Bằng chứng Kiểm thử, Benchmark & Debug DSA (Long)

> **Chủ sở hữu:** Long · **Phạm vi:** `dsa::Trie` (`src/dsa/Trie.hpp/.cpp`), `tests/dsa/test_trie_ro5.cpp`, `benchmarks/bench_trie.cpp`.

---

## 1. Bằng chứng Biên dịch Sạch & Unit Test `Rule of Five` (`test_trie_ro5.cpp`)

- **Lệnh biên dịch nghiêm ngặt:**
  ```bash
  g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror -Isrc src/dsa/Trie.cpp tests/dsa/test_trie_ro5.cpp -o build/test_trie_ro5.exe
  ```
- **Kết quả biên dịch:** Exit code `0` — **0 errors, 0 warnings**.
- **Kết quả chạy Unit Test thực tế:**
  ```text
  [Long DSA Trie Tests] Passed: 1594, Failed: 0
  ```
- **5 nhóm kiểm thử đã chạy qua:**
  1. `testInsertAndValidation()`: Kiểm tra chuẩn hóa chữ thường $\rightarrow$ hoa, từ chối chèn trùng (`false` không tăng `size()`), từ chối chuỗi rỗng và ký tự không hợp lệ (`std::invalid_argument`).
  2. `testPrefixSuggestionsAndEdgeCases()`: Kiểm tra `Trie` rỗng, tiền tố rỗng `""`, `k = 0`, `k < 0`, `k` lớn hơn số lượng khớp, tiền tố không tồn tại, và đúng thứ tự từ điển (`LAP`, `LAP-01`, `LAP-02`, `LAPTOP_PRO`).
  3. `testSafeRemoveAndNodeReclamation()`: Kiểm tra xóa `"AB"` vẫn giữ nguyên `"ABC"` và `"ABD"`, xóa `"ABC"` thu hồi đúng 1 node, xóa `"ABD"` thu hồi toàn bộ nhánh về đúng `nodeCount() == 1`.
  4. `testRuleOfFiveLifecycle()`: Kiểm tra Copy Constructor (độc lập bộ nhớ), Copy Assignment (ghi đè + tự gán `t = t`), Move Constructor (nguồn về rỗng an toàn và chèn mới tái sử dụng được), Move Assignment, và `clear()`.
  5. `testStress1000Words()`: Chèn 1.000 mã SKU, kiểm tra `countWithPrefix("PRD-12") == 100`, `suggestTopK("PRD-12", 5)`, xóa 500 mã và xác minh `verifyIntegrity()` toàn vẹn 100%.

---

## 2. Bằng chứng Hiệu năng Benchmark `10k` / `50k` / `100k` (`bench_trie.cpp`)

- **Môi trường & cấu hình đo:** Windows (`g++ 16.1.0`), biên dịch Release `-std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -Wshadow -Werror`, `seed = 42`, `1,000` truy vấn tiền tố/mốc, `K = 10`, đối chiếu checksum giữa `dsa::Trie::suggestTopK` và **Linear Prefix Scan** (`std::vector` + `std::partial_sort`).
- **Kết quả đo thực tế (`sr4_trie_results.json`):**

| Quy mô ($N$ SKU) | Số Node Trie | Thời gian dựng Trie (ms) | `Trie` Top-10 (ms) | `Linear Scan` Top-10 (ms) | Tốc độ nhanh hơn (`Speedup`) | Checksum đối chiếu |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **10,000** | 21,157 | 2.4265 | **0.7712** | 27.7744 | **36.01x** | `4678799628369611906` (MATCH) |
| **50,000** | 105,597 | 12.3282 | **1.4335** | 122.5722 | **85.51x** | `2736664308240204488` (MATCH) |
| **100,000** | 211,147 | 24.4260 | **1.4431** | 249.3508 | **172.79x** | `10817649301382334958` (MATCH) |

- **Phân tích định lượng:**
  - Khi quy mô tăng gấp **10 lần** ($10{,}000 \rightarrow 100{,}000$), thời gian truy vấn của **Linear Prefix Scan** tăng tuyến tính gần gấp **9 lần** (`27.77 ms` $\rightarrow$ `249.35 ms`).
  - Trong khi đó, thời gian truy vấn của **`dsa::Trie`** gần như **đi ngang** từ 50k lên 100k (`1.4335 ms` $\rightarrow$ `1.4431 ms`), giúp độ vượt trội vọt từ **36.01x** lên **172.79x** đúng với lý thuyết $O(L + K)$ không phụ thuộc $N$.
  - Chi phí bộ nhớ trung bình chỉ $\approx 2.11$ node cho mỗi SKU 10 ký tự nhờ chia sẻ tiền tố và bảng 38 ký tự.

---

## 3. Nhật ký Debug DSA (3 Lỗi/Bẫy Thực tế Đã Kiểm soát)

1. **Bẫy 1 — `passCount` bị tăng kép khi chèn trùng mã (`insert` duplicate):**
   - *Nguyên nhân:* Nếu không kiểm tra `containsNormalized(key)` trước khi tăng `passCount` dọc đường đi từ `root_`, mỗi lần gọi `insert("LAP-01")` lần thứ hai sẽ làm `countWithPrefix("LAP")` tăng vọt sai thực tế và khiến `remove("LAP-01")` sau đó không thu hồi được node.
   - *Cách xử lý & kiểm chứng:* Kiểm tra `containsNormalized(key)` ở đầu `insert()`, trả về `false` ngay nếu đã tồn tại; xác minh qua `testInsertAndValidation()` và `verifyIntegrity()`.
2. **Bẫy 2 — Rò rỉ node mồ côi khi `remove()` hoặc xóa nhầm nhánh của từ dài hơn:**
   - *Nguyên nhân:* Nếu chỉ set `isEndOfWord = false` mà không giảm `passCount` và thu hồi nhánh có `passCount == 0`, hàng nghìn node chết sẽ tích tụ sau các đợt xóa; ngược lại nếu xóa cả node khi `passCount > 0` sẽ mất luôn các từ dài hơn chung tiền tố.
   - *Cách xử lý & kiểm chứng:* Kiểm tra tồn tại trước, sau đó đi từ `root_`, giảm `passCount` từng cạnh; chỉ cắt `curr->children[idx] = nullptr` và gọi `destroySubtree(next)` khi `next->passCount == 0`. `testSafeRemoveAndNodeReclamation()` xác nhận xóa `"AB"` giữ nguyên `"ABC"`/`"ABD"`, và xóa hết trả về đúng `nodeCount() == 1`.
3. **Bẫy 3 — Bẫy Debug $O(N^2)$ khi chạy `verifyTree` bên trong `keepsPromise()` & Trạng thái sau khi Move:**
   - *Nguyên nhân:* Nếu duyệt toàn bộ `totalNodes_` bên trong `assert(keepsPromise())` ở cuối mỗi `insert()`, bản build Debug/ASan (nơi `assert` vẫn bật) nạp 100.000 mã sẽ bị chậm $O(N^2)$. Ngoài ra, đối tượng `Trie` sau khi bị `std::move` có `root_ == nullptr`; nếu hàm `insert()` giả định `root_ != nullptr` sẽ bị dereference null pointer.
   - *Cách xử lý & kiểm chứng:* Tách `keepsPromise()` thành kiểm tra bất biến gốc $O(1)$ và tách `verifyIntegrity()` để quét sâu toàn cây trong unit test; đồng thời bổ sung `ensureRoot()` ở `insert()` và `root_ == nullptr` guard ở các hàm truy vấn (`testRuleOfFiveLifecycle()` kiểm thử chèn tiếp vào đối tượng vừa bị `std::move`).

---

## 4. Trạng thái Sanitizer trên Ubuntu
- Hiện chưa chạy `-fsanitize=address,undefined` trên máy ảo Ubuntu cho module `Trie` mới viết này (máy ảo đang tắt). Khi đưa vào repo nhóm và chạy CI `ubuntu-latest` / Ubuntu VM, chạy:
  ```bash
  cmake -S . -B build-asan -DENABLE_SANITIZERS=ON -DENABLE_WERROR=ON && cmake --build build-asan && ASAN_OPTIONS=detect_leaks=1 ctest --test-dir build-asan --output-on-failure
  ```
