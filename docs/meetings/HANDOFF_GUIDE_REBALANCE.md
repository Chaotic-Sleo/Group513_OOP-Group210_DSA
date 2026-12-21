# Hướng dẫn Bàn giao & Phân chia Vấn đáp Tối ưu (`Hân → Được` & `Đạt → Long`)

> **Tại sao đổi sang cặp này (`Hân → Được` & `Đạt → Long`)?**  
> Cách này **khớp 100% với vòng tròn review `D6` đã làm** và **liên kết code thật trong repo**:
> - **Được** chính là tác giả `Money.cpp` và **đã review trọn gói `MC3`/Python của Hân** trong `D6_draft_duoc.md` → học lại chưa tới **10 phút**!
> - **Long** **đã review trọn gói code & benchmark của Đạt** trong `D6_draft_long.md`, và `DataGenerator` sinh đúng `kCategoryPrefixes` cho **`Trie` của Long** → tiếp quản cực mượt (~15 phút)!
> - **Độ khó 4 bạn cân gần như tuyệt đối: `8.0 – 8.2 / 10`** (chênh tối đa **0.2 điểm**, LOC `2,400 – 2,944`)!

> **Tình huống thực tế:** Toàn bộ code và hồ sơ cá nhân `D1–D7` & `D9` của cả 5 thành viên **ĐÃ HOÀN THÀNH 100%** trên `main`! **Được** và **Long** **KHÔNG phải viết lại code từ đầu** — chỉ đọc nắm chắc phần tiếp quản để **vấn đáp `D8` không AI theo phần chia mới** và mở 1 PR xác minh nhỏ gọn.

---

## 1. Bối cảnh & Tóm tắt 30 Giây

| Cặp bàn giao | Phần chuyển giao (đã hoàn thiện 100%) | Khối lượng | Khởi tạo ban đầu | Tiếp quản nộp & vấn đáp `D8` |
| :--- | :--- | :---: | :---: | :---: |
| **Cặp 1:** Hân → Được | • `translation_python/{money.py, policies.py, test_contracts.py}`<br>• Bảng so sánh ngữ nghĩa C++17 ↔ Python 3.12+ (`docs/oop/D3_oop_design_dossier.md` Mục 7)<br>• Điều phối **AI-Audit (`D7`)**: `docs/{oop,dsa}/D7_*_ai_reflection/ai_audit_group.md` | `+442` dòng + 1 ngôn ngữ | **Hân** | **Được** |
| **Cặp 2:** Đạt → Long | • `benchmarks/DataGenerator.{hpp,cpp}`<br>• `viz/index.html` (offline 6 datasets `10k / 50k / 100k`)<br>• Điều phối **Nhật ký Debug (`D5`)** & đóng gói **`D9_DSA`** | `+970` dòng + đóng gói | **Đạt** | **Long** |

**Cân bằng Trước → Sau (LOC prod + test/bench & Độ khó `/10`):**
- **Hào** *(Lead)*: `3,732` (**`9.5/10`** — *giữ nguyên*)
- **Đạt**: `3,914` → **`~2,944`** (**`8.0/10`**)
- **Được**: `2,355` → **`~2,797`** (**`8.2/10`**)
- **Long**: `1,499` → **`~2,469`** (**`8.1/10`**)
- **Hân**: `2,842` → **`~2,400`** (**`8.2/10`**)

### 4 Điều CẤM Tuyệt đối
1. **Cấm** dùng `git filter-repo`, `git rebase`, hay `git commit --amend --author` để xóa/giả mạo tác giả commit cũ của Hân hoặc Đạt.
2. **Cấm** sửa `D1_*`, `D2_*` hay đổi chủ sở hữu `SR1–SR5`.
3. **Cấm** đổi vòng tròn review chéo `D6` (`Hào → Được → Hân → Long → Đạt → Hào` — đang khớp hoàn toàn!).
4. **Cấm** push thẳng lên `main` — mở PR xác minh nhỏ qua nhánh riêng sau khi pull `main`.

---

## 2. Cặp 1: **Hân → Được** (`translation_python/` + `AI-Audit D7`) — ~15 phút

*(Được đã là tác giả `Money.cpp` và đã đọc kỹ `translation_python/` khi viết `D6_draft_duoc.md`, nên chỉ cần ôn lại đúng các điểm chốt!)*

### Bước 1 — Hân bàn giao nhanh cho Được (5 phút): Bản đồ đúng từng dòng
- **[translation_python/money.py](../../translation_python/money.py)** *(106 dòng)*:
  - `L18–22`: `_require_strict_int()` chặn bẫy Python `isinstance(True, int) == True`.
  - `L25–37`: `_normalize_currency()` cắt khoảng trắng ASCII, viết hoa, chỉ nhận `{"VND", "USD"}`.
  - `L40–53`: `@dataclass(frozen=True, slots=True)` giữ bất biến + `object.__setattr__(self, "currency", normalized)` trong `__post_init__`.
  - `L54–106`: `is_zero()`, `multiply()`, phép cộng/trừ/so sánh chặn lệch đơn vị tiền và cấm trừ âm.
- **[translation_python/policies.py](../../translation_python/policies.py)** *(190 dòng)*:
  - `L35–55`: `IPromotionPolicy`, `IShippingFeePolicy` dùng `typing.Protocol` (*structural typing*).
  - `L58–164`: 4 lớp cụ thể bất biến (`PercentagePromotionPolicy`, `BulkTierPromotionPolicy`, `CappedPercentagePromotionPolicy`, `ExpressShippingPolicy`).
  - `L166–190`: `calculate_order_total()` khớp đúng hợp đồng `Order::recalculateTotals()` (kẹp giảm giá `<= subtotal` trước khi cộng riêng phí ship).
- **[translation_python/test_contracts.py](../../translation_python/test_contracts.py)** *(146 dòng)*:
  - `L19–33`: `_WeekendFlashPromo` — **bằng chứng vàng** cho *Structural Typing & OCP* (không kế thừa `IPromotionPolicy` nhưng vẫn truyền thẳng vào `calculate_order_total()`!).
  - `L35–143`: **11/11** test case đối chiếu hợp đồng.
- **Tài liệu đi kèm:** `docs/oop/D3_oop_design_dossier.md` *(Mục 7 — Bảng so sánh ngữ nghĩa)* và `docs/{oop,dsa}/D7_*_ai_reflection/ai_audit_group.md` *(đã đủ **5/5** bản `D7` cá nhân)*.

### Bước 2 — Được tự chạy kiểm chứng & bài tập chỉ tay 30 giây (5 phút)
```powershell
python -m unittest discover -s translation_python -v
```
*(Nếu chạy trên Ubuntu/WSL hoặc đã cài sẵn `pytest` + `mypy`:)*
```bash
pytest translation_python
mypy --strict translation_python
```
- **Tập chỉ tay 30 giây trước vấn đáp:**
  1. Thầy hỏi *"nếu muốn chặn giảm quá 90% thì sửa dòng nào?"* → `policies.py` (`L68`, `L95`, `L123`).
  2. Thầy hỏi *"chứng minh OCP bằng 1 class không kế thừa `IPromotionPolicy`?"* → chỉ `_WeekendFlashPromo` tại `test_contracts.py:L19–33`.

### Bước 3 — 1 Commit xác nhận tiếp quản cực gọn (5 phút, KHÔNG viết lại code)
> **Ghi chú:** Được **đã hoàn tất** `D6_draft_duoc.md`, `D7_Duoc.md`, và `DBG-OOP-05` trên `main` — không cần nộp lại!

```powershell
git checkout main
git pull origin main
git checkout -b feat/duoc-takeover-python
# Rà soát thêm 1-2 test biên nhỏ (vd: test bool cho policy) và kiểm chứng tổng hợp 5/5 bản AI-Audit
git status -s
git add translation_python/
git commit -m "chore(duoc): verify takeover of translation_python and AI-Audit"
git push -u origin feat/duoc-takeover-python
```
*(Chỉ `git add` những file thực sự chỉnh sửa. Mở PR tag **@Hân** và **@Hào**.)*

### 7 Câu hỏi Vấn đáp `D8` Tủ Cho Được (Phần Python + AI-Audit)
1. **Tại sao phải có `_require_strict_int()` kiểm tra `isinstance(value, bool)`?** → Vì trong Python `bool` là lớp con của `int` (`isinstance(True, int) == True`); không chặn sẽ lọt `Money(True, "VND")`.
2. **Tại sao `Money` dùng `@dataclass(frozen=True, slots=True)`?** → Cấm gán lại thuộc tính (`FrozenInstanceError`), tự sinh `__eq__` và `__hash__` đồng bộ theo `(amount, currency)` (khớp ngữ nghĩa Value Object `Money.cpp` của chính Được!), giảm overhead bộ nhớ nhờ `slots=True`.
3. **Tại sao `__post_init__` dùng `object.__setattr__` thay vì `self.currency = normalized`?** → Vì `frozen=True` chặn phép gán trực tiếp kể cả bên trong `__post_init__`.
4. **So sánh `typing.Protocol` (Python) vs `virtual = 0` (C++17)?** → Python dùng *structural typing* (không cần kế thừa tường minh, kiểm tĩnh bằng `mypy --strict`); C++17 dùng *nominal typing* (`override` bắt buộc kế thừa).
5. **Bằng chứng nào trong code chứng minh *Protocol + OCP*?** → `_WeekendFlashPromo` trong `test_contracts.py` không kế thừa `IPromotionPolicy` nhưng vẫn chạy mượt với `calculate_order_total()`.
6. **Nếu đơn `10,000 VND`, giảm `99,999 VND`, ship `5,000 VND`, `calculate_order_total()` trả về bao nhiêu?** → `5,000 VND` (kẹp sàn giảm giá ở `subtotal = 10,000` còn `0`, rồi cộng riêng phí ship `5,000`).
7. **4 nhóm lỗi OOP trong `AI-Audit` (`D7`) nhóm đã bắt được là gì?** → *Broken Invariants*, *Hidden Ownership*, *Dispatch Errors*, và *Translation Semantic Drift* (chi tiết ở `ai_audit_group.md`).

---

## 3. Cặp 2: **Đạt → Long** (`DataGenerator` + `viz/index.html` + Debug `D5` + `D9_DSA`) — ~20 phút

*(Long đã review trọn gói code & benchmark của Đạt trong `D6_draft_long.md`, và `DataGenerator` sinh đúng 10 tiền tố `kCategoryPrefixes` phục vụ trực tiếp `Trie` của Long!)*

### Bước 1 — Đạt bàn giao nhanh cho Long (5 phút): Bản đồ đúng từng dòng
- **[benchmarks/DataGenerator.cpp](../../benchmarks/DataGenerator.cpp)** *(162 dòng)*:
  - `L13–25`: 4 bảng hằng dữ liệu mẫu (`kCategoryPrefixes[10]` khớp chuẩn `Trie` của Long, `kCategoryNames[10]`, `kOrderStatuses[6]`, `kMovementReasons[5]`).
  - `L37–61`: `generateProducts(count)` — dùng `std::mt19937_64 rng(seed_)`; luôn giữ bất biến **`reserved <= physical / 3 <= physical`**.
  - `L63–88`: `generateOrders(count)` — dùng `seed_ ^ 0x9E3779B97F4A7C15ULL` tách luồng ngẫu nhiên độc lập; `createdAtEpoch` tăng đơn điệu từ `1735689600` (`2025-01-01T00:00:00Z`).
  - `L90–124`: `generateStockMovements(count, skuPoolSize)` — dùng `seed_ ^ 0xBF58476D1CE4E5B9ULL`; gán dấu `+` cho `RESTOCK`/`RESERVE_EXPIRE`, dấu `-` cho các lý do xuất kho.
  - `L126–160`: `generateSamplePolicies()`, `exportProductsCsv()`, `exportOrdersCsv()`.
- **[viz/index.html](../../viz/index.html)** *(764 dòng)*:
  - `L210–219`: Header (`Maintainer: Long — SR4 · Khởi tạo: Đạt — SR5`).
  - `L229–259`: **Tab 1** — biểu đồ so sánh `10k / 50k / 100k` + nút nạp JSON (hỗ trợ cả file đơn lẫn `results.json`).
  - `L262–300`: **Tab 2** — trình mô phỏng vòng tròn `CircularBuffer<T>` (`SR5`).
  - `L303–337`: **Tab 3** — bản đồ 5 cụm CTDL tự cài (`badge ok` đủ 5/5 thành viên).
  - `L346+`: `EMBEDDED_BENCHMARKS` nhúng sẵn đủ **6/6** bộ số liệu thực đo (mở **offline 100%**, có SVG fallback nếu không có mạng tải Chart.js).
- **Tài liệu đi kèm:** `docs/dsa/D9_dsa_submission_guide.md` và bảng Nhật ký Debug trong `docs/{oop,dsa}/D5_*_evidence.md`.

### Bước 2 — Long tự chạy kiểm chứng & mở thử `viz/index.html` (5 phút)
```powershell
cmake --preset win-benchmark -DENABLE_WERROR=ON
cmake --build --preset win-benchmark
.\build\win-benchmark\bench_trie.exe artifacts/benchmarks/sr4_trie_results.json
```
Mở trực tiếp `viz/index.html` bằng Chrome/Edge/Firefox kiểm tra:
- Cả **6/6 bộ benchmark** hiển thị đủ 3 mốc **`10k / 50k / 100k`**, `Checksum MATCH`.
- Nút nạp file JSON đọc được `artifacts/benchmarks/results.json`.
- **Tab 2** bấm được `+ Push` / `Pop Oldest`, **Tab 3** xanh đủ 5 thẻ.

### Bước 3 — 1 Commit xác nhận tiếp quản cực gọn (5–10 phút)
> **Ghi chú:** Đạt **đã hoàn tất 100%** `D6_draft_dat.md`, tick `[x]` `D2` (`5/5`), và lưu ảnh CI Ubuntu 14/14 (`origin/feat/dat-sr5` đã merge vào `main`).

```powershell
git checkout main
git pull origin main
git checkout -b feat/long-takeover-viz
# Rà soát xác nhận DataGenerator / viz/index.html (vd: kiểm chứng 10k/50k/100k offline)
python .agents/hooks/domain_boundary_guard.py --scan-all
ctest --preset win-dev --output-on-failure
git status -s
git add benchmarks/DataGenerator.hpp benchmarks/DataGenerator.cpp viz/index.html
git commit -m "chore(long): verify takeover of DataGenerator and viz/index.html"
git push -u origin feat/long-takeover-viz
```
*(Chỉ `git add` những file thực sự chỉnh sửa. Mở PR tag **@Đạt** và **@Hào**.)*

### 7 Câu hỏi Vấn đáp `D8` Tủ Cho Long (Phần DataGenerator + Viz + D9_DSA)
1. **Tại sao `DataGenerator` dùng `seed = 42` cố định?** → Để **tái lập được dữ liệu** (*reproducible*): ai chạy lại cũng sinh cùng một bộ `10k / 50k / 100k`.
2. **Tại sao `generateOrders()` và `generateStockMovements()` lại `XOR` `seed_` với các hằng số `0x9E37...` / `0xBF58...`?** → Để mỗi hàm có luồng số ngẫu nhiên độc lập, tránh tương quan trùng chuỗi ngẫu nhiên giữa sản phẩm, đơn hàng và biến động kho.
3. **Bất biến nào của OOP được `generateProducts()` tôn trọng sẵn?** → `reservedStock <= physicalStock / 3 <= physicalStock` (không bao giờ giữ chỗ quá tồn vật lý!).
4. **Tại sao `DataGenerator` nằm ở `benchmarks/` chứ không nằm trong `src/domain/`?** → Vì `src/domain/` cấm `#include <random>` và `<fstream>` để giữ Domain Core thuần C++17 (`domain_boundary_guard.py` kiểm soát tự động).
5. **Tại sao benchmark phải bật `-O2 -DNDEBUG` và TẮT ASan/UBSan?** → ASan làm chậm 2–5× và méo tỉ lệ Big-O; Debug tắt tối ưu và chạy `assert` liên tục làm sai số đo.
6. **`checksum_match = true` trên `viz/index.html` chứng minh gì?** → Chứng minh `Custom DSA` và `Naive Linear Scan` trả về **cùng 1 đáp án đúng**, không phải nhanh do tính sai.
7. **Không có Internet trong phòng bảo vệ thì `viz/index.html` chạy được không?** → Được 100% — 6 datasets đã nhúng sẵn trong `EMBEDDED_BENCHMARKS` và có SVG fallback khi không tải được Chart.js CDN.

---

## 4. Bảng Phân công Trình bày & Vấn đáp `D8` (Theo Cách Chia Tối ưu — Không Dẫm Chân Nhau)

### 4.1 Buổi 1 — Bảo vệ OOP (`OOPR230279`)

| Thành viên | Phần demo trực tiếp & trả lời vấn đáp chính (OOP) |
| :--- | :--- |
| **Hào** *(Lead)* | Kiến trúc 3 tầng sạch (`domain_boundary_guard.py`), `Order`, `StockReservation` (Ownership Map + Lifetime Log `MC2`), `OrderService`, `UndoCommand` (`SR1`), `ConsoleCli` / `main.cpp`, đóng gói `D9_OOP` |
| **Được** | `Money` / `Sku` / `Quantity` (Value Objects), `Product`, `Inventory` (`MC1`/`SR2`) + **`translation_python/` (`Protocol`, `frozen=True`, bẫy `bool`) & Bảng ngữ nghĩa C++17 ↔ Python 3.12+ + AI-Audit OOP (`D7`)** *(tiếp quản từ Hân)* |
| **Hân** | `MC3` (`IPromotionPolicy`, `IShippingFeePolicy`, 4 chính sách mới + chống tràn `int64_t`) & `SR3` (`ReportExporter` Template Method) |
| **Long** | `SR4` (`Observers`, Strong Exception Safety, non-owning pointers) + **Ubuntu ASan/UBSan 14/14 + Class Diagram/CRC + tổng hợp Nhật ký Debug OOP (`D5`)** *(tiếp quản từ Đạt)* |
| **Đạt** | `CsvStorage` & `FileAuditLogger` (RAII `activeOpenHandles == 0`), `SystemClock`, `PolicyFactory` (Registry Map), 3 Fakes (`FakeClock`, `InMemoryStorage`, `SpyLogger`) |

### 4.2 Buổi 2 — Bảo vệ DSA (`DASA230179`)

| Thành viên | Phần demo trực tiếp & trả lời vấn đáp chính (DSA) |
| :--- | :--- |
| **Hào** *(Lead)* | `IndexedHeap<K,V,Comp>` (`MC2a` — Conflict 5.4, `199.16×`), `DualStack<T>` (`SR1`), `bench_heap.cpp` |
| **Được** | `HashTable<K,V>` (`MC1`/`SR2`, `4,226.00×`, `unique_ptr<Entry>`, smart rehash) + **`AI-Audit` DSA (`D7`)** *(tiếp quản từ Hân)* |
| **Hân** | `MergeSort` + `BinarySearchRange` (`MC2b`, `1,212.98×`) + `PrefixSum` (`SR3`, `13,283.72×`, Rule of Five) |
| **Long** | `Trie` (38-char, `passCount`, `172.79×`) + **`DataGenerator` (`10k/50k/100k`) + `viz/index.html` Tab 1/Tab 3 + Debug Log DSA (`D5`) + đóng gói `D9_DSA`** *(tiếp quản từ Đạt)* |
| **Đạt** | `CircularBuffer<T>` (`SR5`, `167.66×`, khác LRU Cache) + demo `viz/index.html` **Tab 2** (Ring Simulator) |

---

## 5. Mẫu Câu Trả lời Thầy T-Bao Khi Thầy Hỏi `git blame` (Liêm chính 100%)

> *"Dạ đúng ạ, ban đầu bạn Hân (hoặc Đạt) khởi tạo phần này. Khi nhóm em rà soát lại khối lượng thấy bị lệch nên đã thống nhất tái cân bằng theo đúng liên kết code và vòng review `D6`: Hân bàn giao `translation_python/` & `AI-Audit` cho Được (tác giả `Money` C++ và người đã review Hân), còn Đạt bàn giao `DataGenerator`, `viz/index.html`, Debug Log & `D9_DSA` cho Long (người đã review Đạt và dùng trực tiếp tiền tố SKU cho `Trie`). Cả 5 người hiện cân nhau từ 8.0–8.2/10, đã mở PR xác minh tiếp quản trên `git log` và sẵn sàng giải thích hoặc sửa trực tiếp ngay tại chỗ ạ."*

---

## 6. Thứ tự Chốt Nhanh Của Nhóm trưởng (**Hào**)

- [ ] **1.** Pull/gửi link file `docs/meetings/HANDOFF_GUIDE_REBALANCE.md` vào nhóm chat.
- [ ] **2.** Merge 2 PR xác minh tiếp quản rất gọn còn lại: `feat/duoc-takeover-python` → `feat/long-takeover-viz`. *(Toàn bộ hồ sơ cá nhân `D1–D7` & `D9` của cả 5 thành viên đều đã xong trên `main`!)*
- [ ] **3.** Tổ chức **1 buổi Mock Defense 30 phút không AI**: hỏi đúng **7 câu tủ của Được** (Mục 2) và **7 câu tủ của Long** (Mục 3) để đảm bảo cả hai trả lời mượt 100% trước giờ G.
