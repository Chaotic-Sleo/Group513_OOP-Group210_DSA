# D7 Cá nhân (DSA) - Nhật ký Sử dụng AI & Bài Phản tư (Được)

## 1. Nhật ký Sử dụng AI cho Phần DSA (`HashTable<K, V>`, Adapters, `SR2` Batch Dedup, Benchmark `MC1`)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Chuẩn hóa `D1_Duoc.md`, biên tập `D2_dsa_requirements.md` và lập bảng 7 tiêu chí + `Q1`-`Q4` | `docs/dsa/D1_individual/D1_Duoc.md`, `docs/dsa/D2_dsa_requirements.md`, `docs/dsa/D3_draft_duoc.md` | Tách rõ phạm vi: `HashTable` lo khớp bằng `==` (`MC1`/`SR2`), lọc khoảng `[min, max]` và sắp xếp để `MergeSort` + `BinarySearchRange` của Hân xử lý. |
| 2 | Antigravity AI | Cài đặt `dsa::HashTable<K, V, Hasher>` (Linear Probing + Tombstone + Rule of Five) và 3 Adapter | `src/dsa/HashTable.hpp`, `src/dsa/adapters/{SkuHasher,ProductHashIndex,HashSkuFrequencyCounter}.hpp` | Bản nháp dùng `std::optional` + SFINAE ngoài phạm vi giáo trình và luôn nhân đôi dung lượng khi chạm load `0.5`. Đã refactor sang `std::unique_ptr<Entry>` (không cần constructor rỗng cho `Sku`/`Product`), băm đa thức cơ số `31`, và `nextCapacityForRehash()` dọn rác tại chỗ khi sống `< 25%`. |
| 3 | Antigravity AI | Viết `test_hashtable_ro5`, `test_batch_dedup` và `bench_lookup` (`10k/50k/100k`) | `tests/dsa/{test_hashtable_ro5,test_batch_dedup}.cpp`, `benchmarks/bench_lookup.cpp`, `artifacts/benchmarks/mc1_results.json` | Chạy sạch trên Windows MSYS2 (`-Werror`) và Ubuntu WSL ASan/UBSan: **61,321/61,321** + **31/31** assertions PASS (**0 warning, 0 leak, 0 UB**); benchmark đạt `checksum_match: true` (**213.71x -> 781.19x -> 4,226.00x**). |
| 4 | Antigravity AI | Review chéo cụm DSA của Hân (`MergeSort`, `BinarySearchRange`, `PrefixSum`) | `docs/dsa/D6_draft_duoc.md` | Đọc từng header, ghi nhận điểm mạnh `ScratchBuffer` / `PrefixSum` Ro5 và đề xuất nhánh thoát sớm `!comp(data[mid], data[mid - 1])` cùng `tmp` + `swap` cho `bulkLoad()`. |

---

## 2. Bài Phản tư Cá nhân

1. **Hai bẫy của Open Addressing đã xử lý dứt điểm:** Nếu xóa bằng `EMPTY` sẽ làm đứt chuỗi dò, nhưng nếu giữ `DELETED` mà lần nào chạm load `0.50` cũng gấp đôi `capacity_` thì bộ nhớ phình dù số phần tử sống ít. Chuyển sang `std::unique_ptr<Entry>` và `nextCapacityForRehash()` (chỉ gấp đôi khi `(size_ + 1) * 4 >= capacity_`) giữ được `capacity <= 64` sau 50 vòng thêm/xóa trong test.
2. **An toàn ngoại lệ trong Rule of Five:** `cloneSlots()` cấp phát và chép sâu toàn bộ mảng mới (bọc `try/catch` tự `delete[]` nếu lỗi) rồi mới thả mảng cũ; move constructor/assignment đưa bảng nguồn về `(nullptr, 0, 0, 0)` để tái sử dụng an toàn nếu gọi `insert()` lại.
3. **Nhìn số liệu benchmark thực tế:** Khi $N$ tăng gấp 10 lần (`10k -> 100k`), 5,000 truy vấn của `HashTable` gần như đi ngang (`0.4608 -> 0.6686 ms`), còn Linear Scan vọt từ `98.47` lên `2,825.42 ms` (**4,226.00x**); đối soát lô `SR2` 100,500 dòng mất `231.80 ms`. Nếu bài toán đổi sang lọc khoảng SKU hoặc cấm độ trễ đột biến khi `rehash`, mình sẽ chuyển sang Balanced BST hoặc Incremental Rehashing.
4. **Điểm nắm chắc nhất khi trả lời câu hỏi:** Cơ chế nhớ `firstTombstone` trong `probeKey()`, 3 trạng thái ô `EMPTY / OCCUPIED / DELETED`, lý do tách `const domain::Sku key = product.sku();` trước khi `std::move(product)`, và luồng hoạt động của cả 5 hàm Rule of Five.
