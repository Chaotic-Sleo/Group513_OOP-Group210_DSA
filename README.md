# Hệ thống Quản lý Kho hàng & Xử lý Đơn hàng Thương mại điện tử

Đồ án cuối kỳ hợp nhất **Lập trình Hướng đối tượng (`OOPR230279`)** và **Cấu trúc Dữ liệu & Giải thuật (`DASA230179`)**.

- **Thành viên nhóm (5 người):** **Hào** (Leader) · **Được** · **Hân** · **Long** · **Đạt**
- **Giảng viên:** Bao Vu Dinh (T-Bao)
- **Tài liệu định hướng:** [PROJECT_REQUIREMENTS.md](PROJECT_REQUIREMENTS.md) · [TEAM_PLAN.md](TEAM_PLAN.md) · [Needed.md](Needed.md)

## Build & Kiểm thử nhanh

### Trên Windows (MSYS2 UCRT64 `g++` + `mingw32-make`)
```powershell
cmake --preset win-dev
cmake --build --preset win-dev
ctest --preset win-dev --output-on-failure
.\build\win-dev\ecommerce_app.exe
```

### Trên Ubuntu / WSL (Khuyên dùng cho ASan/UBSan & Benchmark)
```bash
# Cài công cụ một lần (gồm python-is-python3 để hooks chạy lệnh `python` trực tiếp)
sudo apt update && sudo apt install -y \
  build-essential g++ cmake make python3-pip python-is-python3 \
  python3-pytest python3-mypy python3-matplotlib

# 1. Kiểm tra sạch bộ nhớ & Undefined Behavior (OOP Mục 5.3)
cmake --preset oop-sanitize
cmake --build --preset oop-sanitize
ctest --preset oop-sanitize --output-on-failure

# 2. Build Release để chạy Benchmark DSA 10.000 vs 100.000+ (DSA Mục 5.3)
cmake --preset dsa-benchmark
cmake --build --preset dsa-benchmark
./build/dsa-benchmark/ecommerce_bench
```

### Phần dịch Python 3.12+ (`translation_python/`)
```bash
python -m unittest discover -s translation_python -v
pytest translation_python
mypy --strict translation_python
```

### Tra cứu nhanh giáo trình PDF (Không nạp file 174 MB vào AI context)
```bash
pip install -r requirements-dev.txt
python scripts/search_pdf.py --pdf GiaoTrinhDSA.pdf --query "Hash Table" --max-pages 3
```
