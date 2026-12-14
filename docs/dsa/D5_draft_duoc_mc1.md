# D5_draft_duoc_mc1 — Bằng chứng Kiểm thử, Hiệu năng & Nhật ký Debug (`MC1` & `SR2`)

> **Chủ sở hữu:** Đặng Thành Được (`itsD4C`)  
> **File nguồn liên quan:** `src/dsa/HashTable.hpp`, `src/dsa/adapters/ProductHashIndex.hpp`, `src/dsa/adapters/HashSkuFrequencyCounter.hpp`, `src/domain/*`, `tests/oop/test_inventory_invariants.cpp`, `tests/dsa/test_hashtable_ro5.cpp`, `tests/dsa/test_batch_dedup.cpp`, `benchmarks/bench_lookup.cpp`

---

## 1. Bằng chứng Biên dịch & Kiểm thử Tự động (Sạch Warning & Sanitizer)

Tất cả các kiểm tra dưới đây được chạy trực tiếp sau lần chỉnh sửa mã nguồn cuối cùng:

| Môi trường / Công cụ kiểm tra | Cấu hình / Cờ biên dịch | Kết quả quan sát thực tế |
| :--- | :--- | :--- |
| **Domain Boundary Guard** | `python .agents/hooks/domain_boundary_guard.py --scan-all` | `Domain boundary scan passed (0 violations).` |
| **Windows MSYS2 (`g++ 15.2.0`)** | `cmake --preset win-dev` + `ctest --preset win-dev --output-on-failure` (`-std=c++17 -Wall -Wextra -Wpedantic`) | Build 0 warning; **4/4 test suite PASS** (`core_smoke_tests`, `test_inventory_invariants`, `test_hashtable_ro5`, `test_batch_dedup`) trong `0.88 sec`. |
| **Ubuntu WSL Debug + Sanitizers** | `/usr/bin/g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined` (`ASAN_OPTIONS=detect_leaks=1`) | **0 warning**, **0 memory leak**, **0 UB**:<br>• `core_smoke_tests`: **3/3** assertions pass<br>• `test_inventory_invariants`: **90/90** assertions pass<br>• `test_hashtable_ro5`: **61,321/61,321** assertions pass<br>• `test_batch_dedup`: **31/31** assertions pass |
| **Ubuntu WSL Release (`-DNDEBUG`)** | `/usr/bin/g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -DNDEBUG` | Build **0 warning** (xác nhận `assert(keepsPromise())` sạch tuyệt đối dưới `-DNDEBUG`). |

---

## 2. Kết quả Benchmark Thực nghiệm (`MC1` & `SR2`)

Dữ liệu đo thật từ `benchmarks/bench_lookup.cpp` chạy trên **Ubuntu WSL** ở chế độ **`-O2 -DNDEBUG`** (tắt Sanitizer, hạt giống cố định `seed = 42`, mỗi mốc quy mô thực hiện `5.000` truy vấn hỗn hợp gồm 50% trúng đích `hit` và 50% không tồn tại `miss`, có biến `volatile unsigned long long sink` chặn compiler tối ưu bỏ vòng lặp). Số liệu thô được lưu tại [artifacts/benchmarks/mc1_results.json](../../artifacts/benchmarks/mc1_results.json).

| Quy mô dữ liệu (`N` SKU) | Số truy vấn | Hash Bulk Load (ms) | Dung lượng bảng / Load Factor | `HashTable` Lookup (ms) | `Linear Scan` Lookup (ms) | Tốc độ vượt trội (**Speedup**) | `SR2` Đối soát lô `N + 500` dòng (ms) |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **10.000** | 5.000 | `2.4990` | `32,768` / `0.3052` | **`0.2396`** | `58.3827` | **`243.67x`** | `7.0290` |
| **50.000** | 5.000 | `23.0803` | `131,072` / `0.3815` | **`0.7679`** | `473.7793` | **`616.98x`** | `82.5268` |
| **100.000** | 5.000 | `38.8967` | `262,144` / `0.3815` | **`0.9302`** | `1,658.2731` | **`1,782.78x`** | `140.8709` |

### Đối chiếu với Phân tích Big-O
1. **Linear Scan ($O(N)$ mỗi truy vấn):** Khi $N$ tăng **10 lần** từ `10,000` lên `100,000`, thời gian cho 5.000 truy vấn tăng từ `58.3827 ms` lên `1,658.2731 ms` (**~28.4x** — tăng hơn tuyến tính vì ở 100.000 đối tượng `Product`, tập dữ liệu vượt kích thước CPU cache nên phát sinh cache miss nhiều hơn).
2. **`HashTable` tự cài ($O(1)$ trung bình mỗi truy vấn):** Khi $N$ tăng **10 lần** từ `10,000` lên `100,000`, thời gian 5.000 truy vấn chỉ tăng nhẹ từ `0.2396 ms` lên `0.9302 ms` (**~3.88x**, vẫn dưới 1 mili-giây cho toàn bộ 5.000 lượt tìm!), chủ yếu do bảng 262.144 slot rời khỏi L2/L3 cache khi bước nhảy ngẫu nhiên qua các bucket. Mức chênh lệch tốc độ mở rộng rõ rệt từ **243.67x** lên **1,782.78x**.
3. **Đối soát lô `SR2` (`Inventory::importBatch`):** Toàn bộ quy trình chuẩn hóa `Sku`, dựng `Money`/`Quantity`/`Product`, đếm tần suất và chặn trùng lặp trên **100.500 dòng** chỉ mất **`140.8709 ms`** (~0.14 giây).

---

## 3. Nhật ký Debug Thực tế (Debug & Refactor Audit Log)

1. **Bẫy 1 — `HashTable` chứa kiểu không có constructor rỗng (`Sku`, `Product`):**
   - *Vấn đề gặp phải:* Lớp `Sku` và `Product` ở tầng OOP bắt buộc phải giữ bất biến ngay từ khi tạo (`Sku` không được rỗng, `Product` phải có tên và tiền hợp lệ) nên không thể cấp constructor mặc định `Sku()`. Nhưng mảng động `slots_ = new Slot[capacity_]` của `HashTable` lại đòi hỏi tạo sẵn `capacity_` ô trống ngay khi khởi tạo.
   - *Hướng xử lý ban đầu vs Tối ưu:* Ban đầu dùng `std::optional<K>` và `std::optional<V>` trong `Slot`. Sau khi đối chiếu giáo trình MINCLASS OOP (Ch.01–14 chưa dạy `std::optional`), đã refactor sang `struct Entry { K key; V value; }` và `std::unique_ptr<Entry> entry` (kiến thức **Ch.10 OOP** đã học). Nhờ vậy vừa giữ 100% bất biến constructor của tầng Domain, vừa không cần viết constructor rỗng giả tạo, lại dễ đọc và bảo vệ hơn nhiều khi vấn đáp.
2. **Bẫy 2 — Phình dung lượng ảo do Tombstone khi thêm/xóa lặp lại:**
   - *Vấn đề kiểm tra:* Khi xóa liên tục các phần tử cũ rồi thêm phần tử mới, số lượng `tombstones_` tăng dần. Nếu cứ chạm ngưỡng tải `0.5` là nhân đôi `capacity_`, bảng có 10 phần tử sống vẫn có thể phình lên hàng chục nghìn ô trống.
   - *Cách xử lý & kiểm chứng:* Bổ sung hàm `nextCapacityForRehash()`: chỉ nhân đôi dung lượng khi số phần tử sống `(size_ + 1) * 4 >= capacity_` (>= 25% sức chứa); ngược lại giữ nguyên `capacity_` và `rehash()` tại chỗ để quét sạch toàn bộ `DELETED` thành `EMPTY`. Test `testTombstoneCleanupRehashAndScale()` chạy 50 vòng thêm/xóa 10 phần tử giữ nguyên `capacity <= 64` và sạch 0 leak dưới ASan.
3. **Bẫy 3 — Hằng số nguyên âm khi băm số `int` và khớp chuẩn MINCLASS Ch.04–08:**
   - *Khắc phục:* Bỏ SFINAE (`std::enable_if`) và các hằng số FNV-1a/SplitMix64 khó nhẩm tay, thay bằng chuyên biệt hóa template đơn giản và hàm băm đa thức `hash = hash * 31 + ch`; đổi toàn bộ ngoại lệ về 2 lớp quen thuộc `std::invalid_argument` / `std::runtime_error`; bổ sung hàm `keepsPromise()` + `assert(keepsPromise())` vào toàn bộ các class miền nghiệp vụ và kiểm tra biên dịch sạch dưới cả Debug lẫn `-O2 -DNDEBUG -Werror`.
