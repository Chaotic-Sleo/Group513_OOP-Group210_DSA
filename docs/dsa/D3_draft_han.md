# D3_draft_han — Hồ sơ Thiết kế DSA (Phần của Hân)

> **Chủ sở hữu:** Hân · **Phụ trách:** `MC2b` (Bulk load sắp xếp ổn định & lọc theo khoảng giá / khoảng thời gian) và `SR3` (Truy vấn nhanh tổng doanh thu trong mọi khoảng ngày `[t1, t2]`).  
> **Phạm vi mã nguồn:**
> - DSA Core: [MergeSort.hpp](../../src/dsa/MergeSort.hpp), [BinarySearchRange.hpp](../../src/dsa/BinarySearchRange.hpp), [PrefixSum.hpp](../../src/dsa/PrefixSum.hpp)
> - Adapters: [SortedRangeAdapters.hpp](../../src/dsa/adapters/SortedRangeAdapters.hpp)

---

## 1. Phân tích Khung Quyết định `Q1–Q4` (Chương 16)

1. **Q1 — Mô hình truy cập cốt lõi:**
   - **Lọc khoảng (`MC2b`):** Dữ liệu danh mục / đơn hàng được nạp theo lô (bulk load ít đổi liên tục), sau đó phục vụ dày đặc truy vấn biên đóng `[minKey, maxKey]` ở quy mô `N = 10k..100k+`. Kết quả cần giữ nguyên thứ tự tương đối ban đầu khi trùng khóa (*stability*).
   - **Tổng doanh thu đoạn (`SR3`):** Tập mốc ngày + doanh thu có thể lộn xộn và trùng ngày, sau khi dựng bảng sẽ nhận hàng chục nghìn truy vấn tổng `[t1, t2]` hoặc `[l, r]`.
2. **Q2 — Giải pháp tự cài từ đầu (Cấm `std::sort`, `std::lower_bound`, `std::upper_bound`, `std::partial_sum`):**
   - **Bulk Load → `dsa::mergeSort`:** Top-down MergeSort **ổn định**, vùng đệm `ScratchBuffer<T>` cấp phát đúng **1 lần** theo RAII (`new T[count]`/`delete[]`).
   - **Range Filter → `dsa::BinarySearchRange`:** Tự cài `lowerBound` (`>= minKey`) và `upperBound` (`> maxKey`) với `mid = lo + (hi - lo) / 2` chống tràn số.
   - **Range Sum → `dsa::PrefixSum`:** 3 mảng động liền kề (`keys_`, `values_`, `prefix_`) cấp phát thủ công `new[]`/`delete[]` kèm **Rule of Five đầy đủ** (`~PrefixSum`, copy ctor, copy-and-swap assign, `noexcept` move ctor/assign, self-assign guard).
3. **Q3 — Giải thuật Bulk Load (Chương 6.3) & Chi phí hoàn vốn (Amortization):**
   - Thay vì chèn dần từng phần tử vào cây cân bằng hoặc quét tuyến tính $O(N)$ mỗi lần hỏi, ta **bulk load 1 lần** bằng `dsa::mergeSort` ($O(N \log N)$) rồi phục vụ hàng nghìn truy vấn bằng `BinarySearchRange` ($O(\log N)$) và `PrefixSum` ($O(1)$ theo chỉ số / $O(\log K)$ theo mốc ngày).
   - Ở `N = 100,000`, `bulkSort` chỉ mất **`16.72 ms`**, trong khi `1,000` lượt Linear Scan mất **`436.08 ms`** — hoàn vốn chỉ sau vài chục truy vấn!
4. **Q4 - Khả năng mở rộng truy vấn và tách biệt tầng Domain:**
   - `Domain Core` chỉ gọi qua `IProductPriceRangeIndex`, `IOrderTimeRangeIndex`, `IRevenueRangeQuery`. Khi cần mở rộng lọc thêm theo tồn kho hoặc trọng lượng đơn, chỉ cần thêm một adapter dùng lại template `dsa::mergeSort` + `dsa::queryClosedRange` với `KeyExtractor` mới, không chạm code nghiệp vụ.

---

## 2. Đánh giá theo 7 Tiêu chí Chọn Cấu trúc (GiaoTrinhDSA)

| Tiêu chí | `MergeSort<T, Comp>` | `BinarySearchRange` | `PrefixSum` (Rule of Five) |
| :--- | :--- | :--- | :--- |
| **1. Time Complexity** | $O(N \log N)$ mọi trường hợp (tốt/TB/xấu) | `lower/upperBound` $O(\log N)$; `query` $O(\log N + M)$ | Build $O(N \log N)$; `indexRange` **$O(1)$**; `keyRange` $O(\log K)$ |
| **2. Memory Overhead** | $O(N)$ đệm tạm cấp phát 1 lần, giải phóng ngay | $O(1)$ tìm biên; $O(M)$ kết quả | $O(K)$ (`keys_`, `values_`, `prefix_` liền kề) |
| **3. Phương án đơn giản hơn thất bại khi nào** | `InsertionSort` / `BubbleSort` là $O(N^2)$ sập tại 100k; `QuickSort` có worst-case $O(N^2)$ và không ổn định | Linear Scan $O(N)$ chậm **1,212.98×** ở 100k (1,000 truy vấn) | Cộng dồn tuyến tính $O(N)$ chậm **13,283.72×** ở 100k (10,000 truy vấn) |
| **4. Cache Locality** | Tuyệt vời (mảng liền kề) | Rất tốt (truy cập mảng liên tục) | Cực tốt (3 mảng phẳng liền kề) |
| **5. An toàn bộ nhớ** | `ScratchBuffer` RAII, xóa copy/move | Thuần giải thuật không sở hữu bộ nhớ | Đủ **Rule of Five** + Copy-and-Swap + `verifyIntegrity()` |
| **6. Cô lập tầng** | Gọi qua `SortedRangeAdapters` | Gọi qua `SortedRangeAdapters` | Bọc trong `PrefixSumRevenueAdapter` |
| **7. Điều kiện quyết định sai đi** | Dữ liệu thay đổi liên tục từng dòng đơn lẻ giữa các truy vấn → cần cây cân bằng / B-Tree | Mảng chưa được sắp xếp (vi phạm precondition) | Cập nhật điểm liên tục xen kẽ truy vấn tổng đoạn → cần Fenwick Tree / Segment Tree |
