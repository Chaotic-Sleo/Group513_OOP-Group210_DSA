# D9_dsa_submission_guide — Hướng dẫn Chạy, Kiểm chứng & Đóng gói Gói Nộp DSA (`DASA230179`)

> **Chủ sở hữu đóng gói `D9_DSA`:** Đạt · **Nhóm 5 thành viên:** Hào (Lead), Được, Hân, Long, Đạt  
> **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử *(C++17 — Scope DSA Chương 1–16)*

---

## 1. Cấu trúc Gói Nộp & Đường dẫn Tài liệu DSA (`docs/dsa/`)

| Hạng mục | Đường dẫn trong Repository | Chủ sở hữu chính |
| :--- | :--- | :--- |
| **D1 (5 bản độc lập $\le 1$ trang)** | `docs/dsa/D1_individual/D1_{Hao,Duoc,Han,Long,Dat}.md` | Cả 5 thành viên |
| **D2 (Đặc tả bài toán & Xung đột)** | `docs/dsa/D2_dsa_requirements.md` (+ `D2_gop_SR*.md`) | Được biên tập, cả 5 đóng góp |
| **D3 (7 tiêu chí, Q1–Q4 & Giải pháp xung đột)** | `docs/dsa/D3_dsa_design_dossier.md` (+ `D3_draft_*.md`) | Hào tổng hợp, 5 phần ký tên |
| **D4 (Mã nguồn CTDL tự cài từ đầu)** | `src/dsa/` (`HashTable`, `IndexedHeap`, `DualStack`, `MergeSort`, `BinarySearchRange`, `PrefixSum`, `Trie`, `CircularBuffer`) | 5 thành viên (Rule of Five) |
| **D5 (Unit Test Ro5, Benchmark 10k/100k & Debug Log)** | `docs/dsa/D5_dsa_evidence.md` + `artifacts/benchmarks/*.json` | Đạt tổng hợp Debug/Viz + các chủ sở hữu |
| **D6 (5 Peer Technical Reviews $\le 0.5$ trang)** | `docs/dsa/D6_dsa_peer_review.md` (+ `D6_draft_*.md`) | Vòng tròn review 5 thành viên |
| **D7 (AI-Audit DSA + 5 Nhật ký cá nhân)** | `docs/dsa/D7_dsa_ai_reflection/` | Hân điều phối + 5 bản cá nhân |
| **D8 (Bảo vệ vấn đáp không AI)** | Trình bày trực tiếp + mở `viz/index.html` offline | 5 thành viên độc lập |
| **D9 (Hướng dẫn tái lập & chạy demo)** | `docs/dsa/D9_dsa_submission_guide.md` (tệp này) | Đạt |

---

## 2. Hướng dẫn Tái lập 1-Click: Biên dịch, Unit Test ASan/UBSan & Benchmark

### 2.1 Trên Ubuntu / Linux (Khuyến nghị chấm điểm chính thức)
```bash
# 1. Kiểm tra ranh giới OOP/DSA (0 vi phạm)
python3 .agents/hooks/domain_boundary_guard.py --scan-all

# 2. Build & chạy toàn bộ Unit Test dưới ASan + UBSan + Werror (0 warning, 0 leak)
cmake --preset oop-sanitize
cmake --build --preset oop-sanitize
ctest --preset oop-sanitize --output-on-failure

# 3. Build Release Benchmark (-O2 -DNDEBUG, TẮT Sanitizer!)
cmake --preset dsa-benchmark
cmake --build --preset dsa-benchmark

# 4. Chạy lại Benchmark 10k / 50k / 100k và xuất JSON thật
./build/dsa-benchmark/bench_trie artifacts/benchmarks/sr4_trie_results.json
./build/dsa-benchmark/bench_circular_buffer artifacts/benchmarks/sr5_circular_buffer_results.json
```

### 2.2 Trên Windows (MSYS2 UCRT64 `g++`)
```powershell
# Biên dịch và chạy nhanh Unit Test SR5 (CircularBuffer Rule of Five)
g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror -Isrc `
    tests/dsa/test_circular_buffer_ro5.cpp -o build/win-check/test_circular_buffer_ro5.exe
.\build\win-check\test_circular_buffer_ro5.exe

# Chạy Benchmark SR5 chế độ Release (-O2 -DNDEBUG)
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -Wshadow -Werror -I. -Isrc `
    benchmarks/bench_circular_buffer.cpp benchmarks/DataGenerator.cpp `
    -o build/win-bench/bench_circular_buffer.exe
.\build\win-bench\bench_circular_buffer.exe artifacts/benchmarks/sr5_circular_buffer_results.json
```

---

## 3. Hướng dẫn Trình chiếu Visualization (`viz/index.html` — Offline 100%)

1. Mở trực tiếp tệp **[viz/index.html](../../viz/index.html)** bằng bất kỳ trình duyệt hiện đại nào (Chrome, Edge, Firefox) — **không cần chạy web server, không cần kết nối Internet**.
2. Trang đã nhúng sẵn số liệu đo thực tế từ `artifacts/benchmarks/sr5_circular_buffer_results.json` và `artifacts/benchmarks/sr4_trie_results.json`, đồng thời có nút **"Nạp thêm file JSON"** để mở trực tiếp mọi tệp benchmark khác (`mc1_results.json`, `mc2a_heap_results.json`, `mc2b_range_results.json`).
3. **Tab 2 (`CircularBuffer<T> Ring Simulator`)** cho phép nhấn `+ Push` / `+ Burst 5` / `Pop Oldest` trực tiếp trong phòng bảo vệ để chứng minh công thức `(head_ + count_) % capacity_` và hành vi ghi đè FIFO $O(1)$.

---

## 4. Kịch bản Demo 3 Phút cho Buổi Bảo vệ DSA (`D8`)

| Mốc thời gian | Nội dung trình bày trực tiếp | Công cụ / Màn hình hiển thị |
| :---: | :--- | :--- |
| **0:00 – 0:45** | Giới thiệu kiến trúc 3 tầng (tách `CsvStorage` chỉ nạp/lưu, không truy vấn) và 5 CTDL tự cài đặt từ đầu (`HashTable`, `IndexedHeap`, `MergeSort+Range`, `Trie`, `CircularBuffer`). | `viz/index.html` — Tab 3 + `src/dsa/` |
| **0:45 – 1:45** | Trình chiếu đường cong Benchmark 10k → 50k → 100k: chứng minh tốc độ vượt trội hàng trăm lần so với Linear Scan & Checksum MATCH 100%. | `viz/index.html` — Tab 1 + chạy nhanh `bench_circular_buffer` / `bench_trie` |
| **1:45 – 2:30** | Demo trực tiếp cơ chế đồng bộ `IndexedHeap` (xung đột DSA 5.4) & mô phỏng quay vòng `CircularBuffer<T>` (SR5 — không phải LRU Cache). | CLI demo + `viz/index.html` — Tab 2 |
| **2:30 – 3:00** | Trình bày bằng chứng Unit Test Rule of Five sạch 0 leak dưới Ubuntu ASan/UBSan và sẵn sàng bước vào vấn đáp cá nhân không AI. | `docs/dsa/D5_dsa_evidence.md` |

---

## 5. Checklist Kiểm định Trước Khi Nộp Cuối (Tuần 15)

- [x] `src/dsa/CircularBuffer.hpp` có đủ Complexity Header, Rule of Five và 10,204 assertions PASS (`0` warnings `-Werror`).
- [x] `benchmarks/DataGenerator.*` sinh dữ liệu chuẩn 10k / 50k / 100k+ có hạt giống cố định (`seed = 42`).
- [x] `artifacts/benchmarks/sr5_circular_buffer_results.json` & `results.json` chứa số liệu đo thật ở `-O2 -DNDEBUG` có đối chiếu checksum.
- [x] `viz/index.html` mở offline trực tiếp hiển thị đầy đủ biểu đồ và trình mô phỏng vòng tròn.
- [ ] Chốt hợp nhất số liệu `MC1` (Được), `MC2a` (Hào), `MC2b` (Hân) vào `results.json` & `D5_dsa_evidence.md` sau khi merge đủ 5 nhánh.
- [ ] Chạy `ctest --preset oop-sanitize` lần cuối trên tag `v1.0-final` (Ubuntu ASan/UBSan — Long xác nhận).
