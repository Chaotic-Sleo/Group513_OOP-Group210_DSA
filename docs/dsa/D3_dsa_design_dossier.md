# D3 — Hồ sơ Thiết kế & Biện minh Chính thức (DSA — `DASA230179`)

> **Chủ trì tổng hợp:** Hào (Team Lead) · **Nguồn ký tên cá nhân:** [D3_draft_duoc.md](D3_draft_duoc.md) · [D3_draft_hao.md](D3_draft_hao.md) · [D3_draft_han.md](D3_draft_han.md) · [D3_draft_long.md](D3_draft_long.md) · [D3_draft_dat.md](D3_draft_dat.md)  
> **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử *(C++17 — Scope DSA Chương 1–16; 0 Graph/DP/Backtracking)*  
> **Trực quan hóa Offline:** [viz/index.html](../../viz/index.html) (đủ 6 bộ số liệu thực đo của cả 5/5 thành viên).

---

## 1. Kiến trúc Phân tầng & Tách biệt Tầng Lưu trữ (`Persistence`)

- **`src/infrastructure/CsvStorage.{hpp,cpp}`** chỉ thực hiện nạp/ghi hàng loạt (`loadProducts`/`saveProducts`, `loadOrders`/`saveOrders`, `loadPolicyConfigs`/`savePolicyConfigs`) qua RAII. **Tuyệt đối không** thực hiện `find`, `filter`, `sort`, hay SQL query thay thế tầng `src/dsa/`.
- Toàn bộ thuật toán và cấu trúc dữ liệu lõi nằm trong `src/dsa/` và kết nối vào `src/domain/` thông qua Pure Abstract Ports (`src/domain/ports/*.hpp`) và Adapters (`src/dsa/adapters/*.hpp`), **không** dùng `std::unordered_map`, `std::priority_queue`, `std::sort`, `std::lower_bound`, `std::upper_bound`, `std::partial_sum` cho các động cơ lõi.

---

## 2. Bản đồ Ánh xạ Toàn bộ Yêu cầu DSA (`MC1`, `MC2`, Xung đột 5.4, `SR1`–`SR5`)

| Yêu cầu | Chủ sở hữu | CTDL / Giải thuật tự cài từ đầu | Port / Adapter | Độ phức tạp chính | Speedup @ 100k (`results.json`) |
| :-: | :---: | :--- | :--- | :--- | :---: |
| **MC1 + SR2** | **Được** | `dsa::HashTable<K, V, Hasher>` (Linear Probing + Tombstone + Smart Rehash $\alpha = 0.5$) | `ProductHashIndex`, `HashSkuFrequencyCounter` | Lookup / Insert / Delete: $O(1)$ avg | **4,226.00×** vs Linear Scan |
| **MC2a + Conflict 5.4** | **Hào** | `dsa::IndexedHeap<K, V, Comp, Hash>` (Binary Heap + Hash Table đồng bộ 2 chiều) | `OrderDispatchHeapAdapter` | `peekTop` $O(1)$; `push`/`update`/`remove`/`popTop` $O(\log N)$ avg | **199.16×** vs Naive Vector |
| **SR1** | **Hào** | `dsa::DualStack<T>` (2 mảng động tự giãn $\times 2$) | `DualStackCommandHistory` | `push`/`popUndoToRedo`/`popRedoToUndo`: Amortized $O(1)$ | — (LIFO chuẩn) |
| **MC2b** | **Hân** | `dsa::mergeSort` (ổn định, `ScratchBuffer` RAII) + `dsa::BinarySearchRange` | `SortedProductPriceIndex`, `SortedOrderTimeIndex` | Bulk sort $O(N \log N)$; Range query $O(\log N + M)$ | **1,212.98×** vs Linear Scan |
| **SR3** | **Hân** | `dsa::PrefixSum` (3 mảng động phẳng liền kề, gộp ngày trùng) | `PrefixSumRevenueAdapter` | Build $O(N \log N)$; Index range **$O(1)$**; Key range $O(\log K)$ | **13,283.72×** vs Linear Sum |
| **SR4** | **Long** | `dsa::Trie` (bảng chuẩn hóa 38 ký tự + `passCount` + thu hồi nhánh) | Trực tiếp trong `src/dsa/Trie.{hpp,cpp}` | `insert`/`contains`/`remove`/`countWithPrefix`: $O(L)$ | **172.79×** vs Linear Prefix Scan |
| **SR5** | **Đạt** | `dsa::CircularBuffer<T>` (mảng vòng cố định `(head_, count_, capacity_)`) | Trực tiếp trong `src/dsa/CircularBuffer.hpp` | `pushOverwrite`/`popOldest`/`oldest`/`latest`/`at(i)`: $O(1)$ worst-case | **167.66×** vs `vector::erase(begin)` |

---

## 3. Bảng So sánh Tổng hợp 7 Tiêu chí (DSA Chương 16)

| Tiêu chí | Dynamic Array chưa sắp | Sorted Array + Binary Search | Balanced BST *(khái niệm)* | `HashTable` (`MC1`/`SR2`) | `IndexedHeap` (`MC2a`/5.4) | `MergeSort + Range + PrefixSum` (`MC2b`/`SR3`) | `Trie` (`SR4`) | `CircularBuffer` (`SR5`) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1. `find-by-key`** | $O(N)$ | $O(\log N)$ | $O(\log N)$ | **$O(1)$ avg** | $O(1)$ avg (`contains`) | $O(\log N)$ | **$O(L)$** | $O(K)$ |
| **2. `find-by-position`** | $O(1)$ | $O(1)$ | $O(\log N)$ | N/A | N/A | $O(1)$ | N/A | **$O(1)$** |
| **3. `insert / delete`** | End $O(1)$, Del $O(N)$ | $O(N)$ | $O(\log N)$ | **$O(1)$ avg** | **$O(\log N)$ avg** | Build $O(N \log N)$ | **$O(L)$** | **$O(1)$** |
| **4. `ordered traversal`** | $O(N \log N)$ | $O(N)$ | $O(N)$ | $O(N \log N)$ | $O(N \log N)$ | **$O(N)$** | **$O(\text{nodes})$ ASCII** | **$O(K)$ FIFO** |
| **5. `range / prefix`** | $O(N)$ | $O(\log N + M)$ | $O(\log N + M)$ | N/A | N/A | **$O(\log N + M)$ / $O(1)$** | **$O(L + \text{visited})$** | $O(K)$ |
| **6. `extremes`** | $O(N)$ | $O(1)$ | $O(\log N)$ | $O(N)$ | **$O(1)$ peek / $O(\log N)$ pop** | $O(1)$ | $O(L)$ | **$O(1)$** |
| **7. `worst vs avg`** | Chậm đều $O(N)$ | Tìm nhanh, sửa chậm | Cứng $O(\log N)$ | TB $O(1)$, xấu $O(N)$ | TB $O(\log N)$, xấu $O(N)$ | **Cứng $O(N \log N)$ / $O(\log N)$ / $O(1)$** | **Cứng $O(L)$** | **Cứng $O(1)$** |

---

## 4. Tóm tắt Phân tích `Q1–Q4` Theo Từng Thành viên

- **Được (`MC1` & `SR2` — `HashTable<K, V>`):** Q1 không cần thứ tự (chỉ khớp bằng `==`). Q2 key `Sku` chuẩn hóa `[A-Z0-9_-]`, đọc/đếm tần suất cực dày. Q3 kiểm soát collision & tombstone degradation bằng $\alpha = 0.5$ + `nextCapacityForRehash()` (chỉ gấp đôi khi sống $\ge 25\%$, còn lại dọn rác tại chỗ). Q4 mảng `Slot` liên tiếp thân thiện CPU cache; giữ `unique_ptr<Entry>` để không phá bất biến constructor của `Sku`/`Product`.
- **Hào (`MC2a` — `IndexedHeap<K, V>` & `SR1` — `DualStack<T>`):** Q1 cần đồng thời cực trị ưu tiên và hủy/đổi ưu tiên ngẫu nhiên theo `orderId`. Q2 tải hỗn hợp `update`/`remove`/`popTop` trên `10k..100k+`. Q3 giải quyết cặp xung đột thật DSA 5.4 (xem Mục 5). Q4 mảng liền kề `Entry*` & `TableSlot*`; template hóa `HigherPriorityComp` để sẵn sàng cho Change Request Tuần 11. Với `SR1`, thao tác thuần LIFO nên `DualStack<T>` (2 mảng động liền kề) đạt amortized $O(1)$ vượt trội LinkedList về cache locality.
- **Hân (`MC2b` — `MergeSort + BinarySearchRange` & `SR3` — `PrefixSum`):** Q1 cần biên đóng `[min, max]` có giữ thứ tự ổn định (stability) và tổng đoạn `[t1, t2]` lặp lại dày đặc. Q2 dữ liệu bulk load ít đổi từng dòng lẻ. Q3 chi phí hoàn vốn: ở `N = 100,000`, `bulkSort` chỉ mất `16.72 ms` so với `436.08 ms` cho 1,000 lượt Linear Scan (hoàn vốn sau vài chục truy vấn). Q4 `ScratchBuffer` RAII cấp phát đúng 1 lần; 3 mảng phẳng liên tiếp của `PrefixSum` tối ưu L1/L2 cache.
- **Long (`SR4` — `Trie`):** Q1 cần gợi ý top-$K$ theo tiền tố xếp thứ tự từ điển + `countWithPrefix`. Q2 mã SKU ngắn `[A-Z0-9_-]`, cập nhật thêm/xóa thường xuyên. Q3 mọi thao tác tra cứu/thêm/xóa cứng $O(L)$, không phụ thuộc $N$. Q4 thu gọn bảng chữ cái từ 128 xuống **`kAlphabetSize = 38`** (`-`, `0-9`, `A-Z`, `_`), giảm **~3.37×** RAM mỗi node tại 100k SKU (`211,147` node).
- **Đạt (`SR5` — `CircularBuffer<T>`):** Q1 giữ chặt thứ tự thời gian FIFO giới hạn dung lượng $K$. Q2 ghi cực dày ($N \gg K$), đọc kiểm toán không đổi thứ tự. Q3 cứng $O(1)$ worst-case, không rehash hay cấp phát lại. Q4 chỉ cấp phát 1 mảng `new T[K]` liên tục thay vì node heap rời rạc như Doubly Linked List.

---

## 5. Giải pháp Cặp Yêu cầu Xung đột Thật (DSA Mục 5.4 — Khác Hẳn *LRU Cache*)

- **Bài toán xung đột (Hào — `MC2a`):** Nhân viên đóng gói vừa cần **rút ngay đơn gấp nhất** (cực trị ưu tiên), vừa cần **hủy hoặc nâng cấp ưu tiên cho một `orderId` bất kỳ** đang nằm giữa 100.000 đơn. Heap thuần tìm ID mất $O(N)$; Hash Table thuần tìm cực trị mất $O(N)$.
- **Giải pháp Composition Đồng bộ 2 chiều (`dsa::IndexedHeap`):**
  - Duy trì đồng bộ song ánh giữa mảng nhị phân `Entry* heap_` và bảng băm dò tuyến tính `TableSlot* table_` (`orderId -> heapIndex`).
  - Mọi phép hoán đổi trong `siftUp()` / `siftDown()` đều cập nhật ngược `table_[slot].heapIndex` trong $O(1)$.
  - Rút cực trị `popTopEntry()` **phải tra cứu `topSlot = findOccupiedSlot(heap_[0].key)` TRƯỚC khi `std::move(heap_[0])`** để tránh lỗi moved-from key desync.
  - Dọn rác thông minh tại load `0.7`: chỉ nhân đôi khi `occupiedCount_ * 2 >= tableCap_`, ngược lại rehash tại chỗ quét sạch `Tombstone`.
- **Khác biệt tuyệt đối với *LRU Cache* (Ch.16):**
  - `IndexedHeap` duy trì **thứ tự ưu tiên nghiệp vụ tùy biến động** trên kích thước không giới hạn, cho phép cập nhật/xóa khóa bất kỳ — không phải cơ chế đẩy mục vừa truy cập lên đầu với dung lượng cố định.
  - `CircularBuffer<T>` (`SR5` — Đạt) là **nhật ký kiểm toán FIFO thuần thời gian**: thao tác đọc `at(i)`/`snapshot()` **tuyệt đối không được phép đảo vị trí** phần tử như LRU Cache.

---

## 6. Giải thuật Nạp Hàng loạt (`Bulk Load` — DSA 6.3) & Ma trận Rule of Five

- **Bulk Load (Hân — `MC2b`/`SR3`):** Sử dụng `dsa::mergeSort` ($O(N \log N)$ mọi trường hợp, ổn định) kết hợp `dsa::BinarySearchRange` (`lowerBound` / `upperBound` dùng `mid = lo + (hi - lo) / 2` chống tràn) và `dsa::PrefixSum` (`buildFromUnsorted` gộp ngày trùng).
- **Quản lý Bộ nhớ Thủ công (`Rule of Five` — đặc cách giảng viên T-Bao cho `src/dsa/`):**

| Cấu trúc | Tài nguyên cấp phát thủ công | Đủ 5 hàm Rule of Five | Cơ chế an toàn nổi bật | Test vòng đời |
| :--- | :--- | :---: | :--- | :--- |
| `HashTable<K, V>` (Được) | `new Slot[capacity_]` / `delete[]` | Có | Deep-copy `cloneSlots()`, self-assign guard, move về `nullptr/0` | `test_hashtable_ro5` (61,321 assertions) |
| `IndexedHeap<K, V>` (Hào) | `Entry* heap_` + `TableSlot* table_` | Có | Smart rehash, `verifyIntegrity()`, self-copy/self-move helper | `test_indexed_heap_ro5` (5,000-op STL Oracle) |
| `DualStack<T>` (Hào) | `T* undoData_` + `T* redoData_` | Có | Copy-and-Swap, tái sử dụng sau move | `test_dual_stack_ro5` |
| `PrefixSum` (Hân) | `keys_`, `values_`, `prefix_` | Có | Copy-and-Swap, strong exception safety via temp + `swap()` | `test_sort_range` (80 assertions) |
| `Trie` (Long) | `TrieNode* root_` (`new`/`delete`) | Có | Copy-and-Swap, `passCount` cắt nhánh chết, `ensureRoot()` sau move | `test_trie_ro5` (1,594 assertions) |
| `CircularBuffer<T>` (Đạt) | `new T[capacity_]` / `delete[]` | Có | `try/catch` trong copy ctor, Copy-and-Swap, `ensureAllocated()` | `test_circular_buffer_ro5` (10,204 assertions) |
| `ScratchBuffer<T>` (Hân) | `new T[count]` (nội bộ `mergeSort`) | RAII (`= delete` copy/move) | Cấp phát 1 lần, tự giải phóng khi thoát scope | `test_sort_range` |

---

## 7. Đánh đổi, Điều kiện Mất hiệu lực & Lý giải Visualization (`DSA Mục 8`)

- **Khi nào lựa chọn không còn đúng nữa:** (1) `HashTable` cần lọc dải SKU hoặc SLA real-time cấm `rehash` đột biến $\rightarrow$ Balanced BST / Incremental Rehash. (2) `IndexedHeap` cần lọc theo khoảng ưu tiên `[p1, p2]` $\rightarrow$ Balanced BST / B-Tree. (3) `MergeSort + BinarySearchRange + PrefixSum` gặp ghi điểm liên tục xen kẽ đọc $\rightarrow$ Fenwick Tree / Segment Tree / B-Tree. (4) `Trie` gặp khóa ngẫu nhiên siêu dài hoặc toàn Unicode UTF-8 $\rightarrow$ Compressed Radix Tree / Hash Table. (5) `CircularBuffer<T>` cần giữ toàn bộ lịch sử không giới hạn hoặc đẩy mục vừa đọc lên đầu $\rightarrow$ Dynamic Array / File log / LRU Cache.
- **Visualization ([viz/index.html](../../viz/index.html)) — Long tiếp quản duy trì & đóng gói `D9_DSA` · khởi tạo bởi Đạt:** Chạy 100% offline (Chart.js + SVG fallback), nhúng sẵn **6 bộ dữ liệu thực đo của cả 5/5 thành viên** ở đủ 3 mốc `10k / 50k / 100k`, kèm trình mô phỏng vòng tròn `CircularBuffer<T>` tương tác từng bước phục vụ trực quan hóa bảo vệ `D8`.
