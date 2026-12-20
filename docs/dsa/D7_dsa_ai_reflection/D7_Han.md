# D7 Cá nhân (DSA) — Nhật ký Sử dụng AI & Bài Phản tư (Hân)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`MC2b` & `SR3`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách Hân tự kiểm chứng & sửa lỗi |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Thiết kế từ đầu `MergeSort`, `BinarySearchRange` và `PrefixSum` (Rule of Five) theo chuẩn Q1–Q4 | `src/dsa/{MergeSort,BinarySearchRange,PrefixSum}.hpp`, `src/dsa/adapters/SortedRangeAdapters.hpp` | Kiểm tra không dùng `std::sort` / `std::lower_bound` / `std::upper_bound` / `std::partial_sum`; kiểm chứng độ phức tạp và bất biến từng file. |
| 2 | Antigravity AI | Viết unit test kiểm tra stability, biên đóng, so khớp Linear Scan và Rule of Five cho `PrefixSum` | `tests/dsa/test_sort_range.cpp` | Biên dịch `-std=c++17 -Wall -Wextra -Wpedantic -Werror` (0 warnings); chạy đạt **80/80 assertions PASS**. |
| 3 | Antigravity AI | Viết benchmark thực đo 10k/50k/100k và cập nhật `results.json` + `viz/index.html` | `benchmarks/bench_range_query.cpp`, `artifacts/benchmarks/mc2b_sr3_results.json` | Phát hiện ở lần chạy đầu đồng hồ Windows quá thô trả về `0.0000 ms` cho phần truy vấn nhanh → sửa thêm vòng lặp 200 lần + `volatile sink` để đo chính xác thời gian thật (**255× → 1,213×** cho MC2b và **2,016× → 13,284×** cho SR3, Checksum MATCH 100%). |
| 4 | Antigravity AI | Rà soát chéo `dsa::Trie` của Long cho `D6_draft_han.md` | `docs/dsa/D6_draft_han.md` | Đọc hết toàn bộ `Trie.cpp` (tránh nhận định nhầm về `totalNodes_` vì `destroySubtree()` đã trừ biến này) và chỉ ra đúng rủi ro exception safety trong `cloneSubtree()`. |

---

## 2. Bài Phản tư Cá nhân (Góc nhìn DSA)

1. **Lỗi thực tế đã tự phát hiện & sửa khi đo Benchmark:** Lần chạy đầu `bench_range_query`, `dsa::PrefixSum` và `BinarySearchRange` chạy dưới 1 ms nên `steady_clock` Windows ghi `0.0000 ms` (không thể tính speedup thực!). Việc lặp lại `200` vòng + dùng `volatile` sink giúp tránh dead-code elimination và thu được số liệu khớp đúng quy luật tiệm cận $O(\log N)$ và $O(1)$.
2. **Hiểu rõ Rule of Five & Exception Safety:** Trong `PrefixSum`, cả copy constructor lẫn `buildFromUnsorted()` đều phải đảm bảo nếu `new[]` ném lỗi hoặc `checkedAdd()` tràn số thì trạng thái cũ vẫn nguyên vẹn (Strong Exception Safety via temporary + `swap()`).
3. **Nhận thức ranh giới bài toán:** `MergeSort + BinarySearchRange + PrefixSum` cực mạnh khi **bulk load ít đổi, đọc lặp lại dày đặc**. Nếu đề bài đổi sang cập nhật điểm liên tục xen kẽ truy vấn tổng đoạn, `PrefixSum` không còn phù hợp (cần Fenwick Tree / Segment Tree).
4. **Khả năng tự bảo vệ D8 không cần AI:** Tự trace được từng bước trộn ổn định của `mergeRanges` (`comp(data[j], data[i])`), chứng minh công thức `mid = lo + (hi - lo) / 2` chống tràn số, và phân biệt chính xác `lowerBound` (`>=`) vs `upperBound` (`>`) + từng hàm Rule of Five (tổng hợp chi tiết trong `rememberDSA`).
