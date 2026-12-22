# D7 Cá nhân (DSA) - Nhật ký Sử dụng AI & Bài Phản tư (Hân)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`MC2b` & `SR3`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Thiết kế từ đầu `MergeSort`, `BinarySearchRange` và `PrefixSum` (Rule of Five) theo `Q1`-`Q4` | `src/dsa/{MergeSort,BinarySearchRange,PrefixSum}.hpp`, `src/dsa/adapters/SortedRangeAdapters.hpp` | Rà không dùng `std::sort`, `std::lower_bound`, `std::upper_bound`, `std::partial_sum`; kiểm tra độ phức tạp và bất biến từng file. |
| 2 | Antigravity AI | Viết test stability, biên đóng, đối chiếu Linear Scan và Rule of Five cho `PrefixSum` | `tests/dsa/test_sort_range.cpp` | Biên dịch `-std=c++17 -Wall -Wextra -Wpedantic -Werror` (0 warnings); chạy đạt **80/80 assertions PASS**. |
| 3 | Antigravity AI | Dựng `bench_range_query` (`10k/50k/100k`) xuất cả `mc2b` và `sr3` | `benchmarks/bench_range_query.cpp`, `artifacts/benchmarks/mc2b_sr3_results.json` | Lần chạy đầu `steady_clock` Windows quá thô trả về `0.0000 ms` -> sửa lặp `200` vòng + `volatile sink` để đo chính xác (**255x -> 1,213x** cho `MC2b` và **2,016x -> 13,284x** cho `SR3`, checksum MATCH 100%). |
| 4 | Antigravity AI | Review chéo `dsa::Trie` của Long cho `D6_draft_han.md` | `docs/dsa/D6_draft_han.md` | Đọc trọn `Trie.cpp` (tránh nhận xét nhầm về `totalNodes_` vì `destroySubtree()` đã giảm biến này) và chỉ ra rủi ro exception safety trong `cloneSubtree()`. |

---

## 2. Bài Phản tư Cá nhân

1. **Sự cố thực đo `0.0000 ms` và cách sửa:** Ở lần đo đầu, `PrefixSum` và `BinarySearchRange` hoàn thành dưới độ phân giải `steady_clock` trên Windows nên không tính được speedup. Lặp lại 200 vòng kèm `volatile` sink giúp tránh compiler xóa mã chết và cho đường cong khớp lý thuyết $O(\log N)$ và $O(1)$.
2. **Bảo toàn dữ liệu khi lỗi giữa chừng:** Trong `PrefixSum`, cả copy constructor lẫn `buildFromUnsorted()` đều dựng trên bản tạm rồi mới `swap()` để dữ liệu cũ không bị hỏng nếu `new[]` lỗi hoặc `checkedAdd()` tràn số.
3. **Biết rõ giới hạn cấu trúc:** Bộ ba `MergeSort + BinarySearchRange + PrefixSum` phát huy mạnh khi dữ liệu nạp theo lô, ít sửa lẻ và đọc nhiều. Nếu chuyển sang cập nhật điểm liên tục xen kẽ truy vấn tổng đoạn, Fenwick Tree hoặc Segment Tree sẽ hợp lý hơn.
4. **Trọng tâm ôn kỹ cho vấn đáp:** Em lần tay được từng bước trộn ổn định của `mergeRanges` (`comp(data[j], data[i])`), giải thích công thức `mid = lo + (hi - lo) / 2` chống tràn, phân biệt `lowerBound` (`>=`) với `upperBound` (`>`) và từng hàm Rule of Five của `PrefixSum`.
