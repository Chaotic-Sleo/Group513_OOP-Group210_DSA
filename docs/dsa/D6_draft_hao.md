# D6_draft_hao - Đánh giá Chéo DSA cho Được & Refactor Kiểm chứng (Hào)

> **Phân công Review Chéo (`TEAM_PLAN.md`):** Hào đánh giá cấu trúc `dsa::HashTable<K, V, Hasher>` của **Được** (`origin/feat/duoc-core-sr2`) và trình bày 1 ca Refactor kiểm chứng trên `dsa::IndexedHeap`.

---

## Phần 1 - Critique / Review Chéo DSA cho Được ($\le 0.5$ trang)

**Điểm mạnh đã đọc trực tiếp trong `src/dsa/HashTable.hpp`:**
1. Quản lý bộ nhớ `new Slot[capacity_]` / `delete[] slots_` kèm **Rule of Five** đầy đủ; hàm gán sao chép cấp phát bản mới trước khi `delete[]` mảng cũ (Strong Exception Safety) và mọi thao tác `insert`/`find`/`remove` đều phòng vệ an toàn trường hợp `capacity_ == 0` sau khi move.
2. Phân biệt trạng thái `EMPTY / OCCUPIED / DELETED (Tombstone)` rõ ràng, giữ tải trọng + tombstone < `0.50` giúp tra cứu trung bình $O(1)$ và đạt speedup > 4,200x ở 100k bản ghi (`mc1_results.json`).

**Hai điểm góp ý tối ưu bộ nhớ & phân bố băm (không phá API):**
1. **Con trỏ gián tiếp từng `Slot`:** Mỗi `Slot` đang bọc thêm `std::unique_ptr<Entry>`, làm `100,000` mặt hàng phát sinh `100,000` lần cấp phát heap nhỏ rời rạc thay vì nhúng trực tiếp value hoặc tái sử dụng slot nội tuyến khi kích thước phần tử vừa phải.
2. **Hàm băm chuỗi `DefaultHash<std::string>` (hệ số 31):** Với các khóa có tiền tố tuần tự kiểu `"SKU-00001"`, `"SKU-00002"`, hàm băm đa thức không có bước trộn bit cuối (*avalanche*) dễ tạo cụm tuyến tính gần nhau; bổ sung trộn bit kiểu Murmur/SplitMix sẽ giảm số bước dò (*probe length*) khi xóa/thêm dày đặc.

---

## Phần 2 - Refactor Kiểm chứng trên `IndexedHeap` (Smart Rehash & `popTopEntry` Sync)

- **Vấn đề ban đầu (2 lỗi hiệu năng & đúng đắn):**
  1. Nếu chỉ kiểm tra `occupiedCount_` khi rehash mà bỏ qua `tombstoneCount_`, bảng băm sau nhiều lần `remove()`/`popTop()` sẽ đầy `Tombstone`, đẩy chi phí dò tuyến tính từ $O(1)$ lên $O(\text{tableCap})$. Ngược lại nếu cứ thấy vượt tải mà luôn nhân đôi `tableCap_`, bảng sẽ phình bộ nhớ vô ích dù số phần tử sống ít.
  2. Thứ tự `std::move(heap_[0])` trước `findOccupiedSlot(heap_[0].key)` gây desync khóa rỗng ở `popTopEntry()`.
- **Giải pháp Refactor:**
  1. Dùng ngưỡng kết hợp `(occupiedCount_ + tombstoneCount_ + 1) * 10 >= tableCap_ * 7`: nếu `occupiedCount_ * 2 >= tableCap_` mới nhân đôi bảng (`tableCap_ * 2`), ngược lại giữ nguyên `tableCap_` để **dọn sạch tombstone tại chỗ** (*in-place tombstone reclamation*).
  2. Sửa thứ tự `popTopEntry()` lấy `topSlot` trước khi di chuyển `heap_[0]` và thêm hàm `verifyIntegrity()` kiểm tra toàn phần song ánh `table_ <-> heap_` + tính chất heap ở mọi bước stress test.
- **Bằng chứng sau refactor:** `test_indexed_heap_ro5` vượt qua 5,000 phép ngẫu nhiên `push/update/remove/popTop` đối chiếu từng phần tử với Oracle STL và benchmark `bench_heap` (bản tích hợp [mc2a_indexed_heap_results.json](../../artifacts/benchmarks/mc2a_indexed_heap_results.json)) đạt `1.4265 ms` vs `284.1035 ms` (**199.16x**) ở `100,000` bản ghi (`checksum_match: true`).
