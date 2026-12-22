# Hệ thống Quản lý Kho hàng & Xử lý Đơn hàng Thương mại điện tử

Đồ án cuối kỳ hợp nhất **Lập trình Hướng đối tượng (`OOPR230279`)** và **Cấu trúc Dữ liệu & Giải thuật (`DASA230179`)**.

- **Thành viên nhóm (5 người):** **Hào** (Leader) · **Được** · **Hân** · **Long** · **Đạt**
- **Giảng viên:** Bao Vu Dinh (T-Bao)
- **Tài liệu định hướng:** [Hồ sơ OOP (D1–D9)](docs/oop/README.md) · [Hồ sơ DSA (D1–D9)](docs/dsa/README.md) · [D9 OOP](docs/oop/D9_oop_submission_guide.md) · [D9 DSA](docs/dsa/D9_dsa_submission_guide.md)

## Build & Kiểm thử nhanh

### Trên Windows (MSYS2 UCRT64 `g++` + `mingw32-make`)
```powershell
# Build Debug nghiêm ngặt (-Werror) & chạy đủ 14/14 unit test
cmake --preset win-dev -DENABLE_WERROR=ON
cmake --build --preset win-dev
ctest --preset win-dev --output-on-failure

# Chạy Demo end-to-end (mặc định) hoặc Menu tương tác cho buổi bảo vệ D8
.\build\win-dev\ecommerce_app.exe
.\build\win-dev\ecommerce_app.exe --interactive

# Build Release Benchmark (-O2 -DNDEBUG, -Werror) & chạy đủ 5 benchmark độc lập
cmake --preset win-benchmark -DENABLE_WERROR=ON
cmake --build --preset win-benchmark
.\build\win-benchmark\bench_lookup.exe artifacts/benchmarks/mc1_results.json
.\build\win-benchmark\bench_heap.exe artifacts/benchmarks/mc2a_indexed_heap_results.json
.\build\win-benchmark\bench_range_query.exe artifacts/benchmarks/mc2b_sr3_results.json
.\build\win-benchmark\bench_trie.exe artifacts/benchmarks/sr4_trie_results.json
.\build\win-benchmark\bench_circular_buffer.exe artifacts/benchmarks/sr5_circular_buffer_results.json
```

### Trên Ubuntu / WSL (ASan/UBSan & Benchmark)
```bash
sudo apt update && sudo apt install -y \
  build-essential g++ cmake make python3-pip python-is-python3 \
  python3-pytest python3-mypy python3-matplotlib

# 1. Quét ranh giới OOP & chạy 14/14 test dưới ASan + UBSan + Werror
python3 .agents/hooks/domain_boundary_guard.py --scan-all
cmake --preset oop-sanitize
cmake --build --preset oop-sanitize
ctest --preset oop-sanitize --output-on-failure

# 2. Build Release để chạy Benchmark DSA 10.000 vs 100.000+
cmake --preset dsa-benchmark -DENABLE_WERROR=ON
cmake --build --preset dsa-benchmark
```

### Trực quan hóa Offline (`viz/index.html`)
Mở trực tiếp [viz/index.html](viz/index.html) bằng trình duyệt (không cần web server / Internet) để xem đủ **6/6 bộ số liệu thực đo** của cả 5 thành viên và trình mô phỏng vòng tròn `CircularBuffer<T>`.

### Phần dịch Python 3.12+ (`translation_python/`)
```bash
python -m unittest discover -s translation_python -v
pytest translation_python
mypy --strict translation_python
```
