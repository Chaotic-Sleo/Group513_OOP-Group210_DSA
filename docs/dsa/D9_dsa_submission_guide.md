# D9_dsa_submission_guide — Hướng dẫn Chạy, Kiểm chứng & Đóng gói Gói Nộp DSA (`DASA230179`)

> **Chủ sở hữu đóng gói `D9_DSA`:** Được *(tiếp quản từ Đạt · khởi tạo bởi Đạt)* · **Nhóm 5 thành viên:** Hào (Lead), Được, Hân, Long, Đạt  
> **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử *(C++17 — Scope DSA Chương 1–16)*

---

## 1. Cấu trúc Gói Nộp & Đường dẫn Tài liệu DSA (`docs/dsa/`)

| Hạng mục | Đường dẫn trong Repository | Chủ sở hữu chính |
| :--- | :--- | :--- |
| **D1 (5 bản độc lập $\le 1$ trang)** | `docs/dsa/D1_individual/D1_{Hao,Duoc,Han,Long,Dat}.md` | Cả 5 thành viên |
| **D2 (Đặc tả bài toán & Xung đột)** | `docs/dsa/D2_dsa_requirements.md` (+ `D2_gop_SR*.md`) | Được biên tập, cả 5 đóng góp |
| **D3 (7 tiêu chí, Q1–Q4 & Giải pháp xung đột)** | `docs/dsa/D3_dsa_design_dossier.md` (+ 5 `D3_draft_*.md`) | Hào tổng hợp, 5 phần ký tên |
| **D4 (Mã nguồn CTDL tự cài từ đầu)** | `src/dsa/` (`HashTable`, `IndexedHeap`, `DualStack`, `MergeSort`, `BinarySearchRange`, `PrefixSum`, `Trie`, `CircularBuffer`) | 5 thành viên (Rule of Five) |
| **D5 (Unit Test Ro5, Benchmark 10k/50k/100k & Debug Log)** | `docs/dsa/D5_dsa_evidence.md` + `artifacts/benchmarks/*.json` | Được tổng hợp Debug/Viz *(tiếp quản từ Đạt)* + các chủ sở hữu |
| **D6 (5 Peer Technical Reviews $\le 0.5$ trang)** | `docs/dsa/D6_dsa_peer_review.md` (+ `D6_draft_*.md`) | Vòng tròn review 5 thành viên |
| **D7 (AI-Audit DSA + 5 Nhật ký cá nhân)** | `docs/dsa/D7_dsa_ai_reflection/` | Long điều phối *(tiếp quản từ Hân)* + 5 bản cá nhân |
| **D8 (Bảo vệ vấn đáp không AI)** | Trình bày trực tiếp + mở `viz/index.html` offline | 5 thành viên độc lập |
| **D9 (Hướng dẫn tái lập & chạy demo)** | `docs/dsa/D9_dsa_submission_guide.md` (tệp này) | Được *(tiếp quản từ Đạt)* |

---

## 2. Hướng dẫn Tái lập 1-Click: Biên dịch, Unit Test ASan/UBSan & Đủ 5 Benchmark

### 2.1 Trên Ubuntu / Linux (Khuyến nghị chấm điểm chính thức)
```bash
# 1. Kiểm tra ranh giới OOP/DSA (0 vi phạm)
python3 .agents/hooks/domain_boundary_guard.py --scan-all

# 2. Build & chạy toàn bộ 14/14 Unit Tests dưới ASan + UBSan + Werror (0 warning, 0 leak)
cmake --preset oop-sanitize
cmake --build --preset oop-sanitize
ctest --preset oop-sanitize --output-on-failure

# 3. Build Release Benchmark (-O2 -DNDEBUG, TẮT Sanitizer!)
cmake --preset dsa-benchmark -DENABLE_WERROR=ON
cmake --build --preset dsa-benchmark

# 4. Chạy lại toàn bộ 5 Benchmark 10k / 50k / 100k và xuất JSON thật
./build/dsa-benchmark/bench_lookup artifacts/benchmarks/mc1_results.json
./build/dsa-benchmark/bench_heap artifacts/benchmarks/mc2a_indexed_heap_results.json
./build/dsa-benchmark/bench_range_query artifacts/benchmarks/mc2b_sr3_results.json
./build/dsa-benchmark/bench_trie artifacts/benchmarks/sr4_trie_results.json
./build/dsa-benchmark/bench_circular_buffer artifacts/benchmarks/sr5_circular_buffer_results.json
```

### 2.2 Trên Windows (MSYS2 UCRT64 `g++`)
```powershell
# 1. Build Debug & chạy đủ 14/14 Unit Tests (-Werror)
cmake --preset win-dev -DENABLE_WERROR=ON
cmake --build --preset win-dev
ctest --preset win-dev --output-on-failure

# 2. Build Release Benchmark (-O2 -DNDEBUG, -Werror)
cmake --preset win-benchmark -DENABLE_WERROR=ON
cmake --build --preset win-benchmark

# 3. Chạy lại đủ 5 Benchmark độc lập
.\build\win-benchmark\bench_lookup.exe artifacts/benchmarks/mc1_results.json
.\build\win-benchmark\bench_heap.exe artifacts/benchmarks/mc2a_indexed_heap_results.json
.\build\win-benchmark\bench_range_query.exe artifacts/benchmarks/mc2b_sr3_results.json
.\build\win-benchmark\bench_trie.exe artifacts/benchmarks/sr4_trie_results.json
.\build\win-benchmark\bench_circular_buffer.exe artifacts/benchmarks/sr5_circular_buffer_results.json
```

---

## 3. Hướng dẫn Trình chiếu Visualization (`viz/index.html` — Offline 100%)

1. Mở trực tiếp tệp **[viz/index.html](../../viz/index.html)** bằng bất kỳ trình duyệt hiện đại nào (Chrome, Edge, Firefox) — **không cần chạy web server, không cần kết nối Internet**.
2. Trang đã **nhúng sẵn toàn bộ 6 bộ số liệu thực đo của cả 5/5 thành viên** từ `artifacts/benchmarks/results.json`:
   - `mc1_hashtable` (Được — **4,226.00x** @ 100k)
   - `mc2a_indexed_heap` (Hào — **199.16x** @ 100k)
   - `mc2b_range_query` (Hân — **1,212.98x** @ 100k)
   - `sr3_prefix_sum` (Hân — **13,283.72x** @ 100k)
   - `sr4_trie` (Long — **172.79x** @ 100k)
   - `sr5_circular_buffer` (Đạt — **167.66x** @ 100k)
   Đồng thời hỗ trợ nút **"Nạp thêm file JSON"** để mở cả file đơn lẫn `results.json` tổng hợp.
3. **Tab 2 (`CircularBuffer<T> Ring Simulator`)** cho phép nhấn `+ Push` / `+ Burst 5` / `Pop Oldest` trực tiếp trong phòng bảo vệ để chứng minh công thức `(head_ + count_) % capacity_` và hành vi ghi đè FIFO $O(1)$.

---

## 4. Kịch bản Demo 3 Phút cho Buổi Bảo vệ DSA (`D8`)

| Mốc thời gian | Nội dung trình bày trực tiếp | Công cụ / Màn hình hiển thị |
| :---: | :--- | :--- |
| **0:00 – 0:45** | Giới thiệu kiến trúc 3 tầng (tách `CsvStorage` chỉ nạp/lưu, không truy vấn) và 5 cụm CTDL tự cài từ đầu của cả 5 thành viên (`HashTable`, `IndexedHeap`+`DualStack`, `MergeSort`+`BinarySearchRange`+`PrefixSum`, `Trie`, `CircularBuffer`). | `viz/index.html` — Tab 3 + `src/dsa/` |
| **0:45 – 1:45** | Trình chiếu đủ 6 đường cong Benchmark 10k → 50k → 100k: chứng minh tốc độ vượt trội từ **167x đến 13,283x** so với Linear Scan & Checksum MATCH 100%. | `viz/index.html` — Tab 1 |
| **1:45 – 2:30** | Demo trực tiếp cơ chế đồng bộ `IndexedHeap` (xung đột DSA 5.4 — khác LRU Cache) qua CLI `--interactive` & mô phỏng quay vòng `CircularBuffer<T>` (SR5). | `ecommerce_app --interactive` + `viz/index.html` Tab 2 |
| **2:30 – 3:00** | Trình bày bằng chứng Unit Test Rule of Five (sạch 0 warning cả Debug & Release `-Werror`) và sẵn sàng vấn đáp cá nhân không AI. | `docs/dsa/D5_dsa_evidence.md` |

---

## 5. Checklist Kiểm định Trước Khi Nộp Cuối (Tuần 15)

- [x] `src/dsa/` hoàn tất cả 5/5 thành viên: `HashTable`, `IndexedHeap`, `DualStack`, `MergeSort`, `BinarySearchRange`, `PrefixSum`, `Trie`, `CircularBuffer` (đầy đủ Complexity Header + Rule of Five + 0 forbidden STL shortcuts).
- [x] `benchmarks/DataGenerator.*` sinh dữ liệu chuẩn 10k / 50k / 100k+ có hạt giống cố định (`seed = 42`).
- [x] Hợp nhất đủ **6/6 bộ số liệu thực đo** (`mc1`, `mc2a`, `mc2b`, `sr3`, `sr4`, `sr5`) vào `artifacts/benchmarks/results.json`, `viz/index.html`, và `D5_dsa_evidence.md` (checksum MATCH 100%).
- [x] `viz/index.html` mở offline trực tiếp hiển thị đủ 6 biểu đồ, Tab 3 `badge ok` cho cả 5 thành viên và trình mô phỏng vòng tròn.
- [x] `D3_dsa_design_dossier.md`, `D6_dsa_peer_review.md`, `D7_dsa_ai_reflection/ai_audit_group.md` đã tổng hợp từ hồ sơ thật.
- [x] **Được** hoàn tất cá nhân: `D6_draft_duoc.md` & `D7_Duoc.md`.
- [x] **Đạt** hoàn tất review chéo Hào (Phần 2 `D6_draft_dat.md`, `D6_dsa_peer_review.md`) và tick xác nhận `[x]` tại `D2_dsa_requirements.md`.
- [x] **CI Ubuntu 14/14:** Đã lưu ảnh chụp GitHub Actions `ubuntu-latest` ASan/UBSan `14/14` + Release Benchmark Build xanh (Run #18, `main` `8e023e2`) tại `docs/dsa/images/ubuntu_ci_14_of_14.png` và nhúng vào `D5_dsa_evidence.md`.
- [x] Đã chốt cả **3 mốc benchmark `10k / 50k / 100k`**. *(Change Request đã được lược bỏ khỏi phạm vi bắt buộc.)*
- [ ] **Được** mở PR xác minh tiếp quản `benchmarks/DataGenerator.*` & `viz/index.html` (tiếp quản từ Đạt).
