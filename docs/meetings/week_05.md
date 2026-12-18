# Biên bản Họp nhóm Tuần 5 (Chốt D2_DSA, Xung đột DSA 5.4 & Interface Biên)

- **Thời gian:** Tuần 5 (Họp online 45 phút)
- **Thư ký ghi biên bản:** Đạt
- **Thành viên tham dự:** Hào (Lead), Được, Hân, Long, Đạt (đủ 5/5)

## 1. Chốt đặc tả bài toán `D2_DSA` (Thuần Input/Output/Ràng buộc — 0 tên CTDL)
1. **Quy mô thực nghiệm thống nhất:** Nạp và kiểm chứng ở ít nhất **2 mốc cách nhau $\ge 10\times$** (**10.000** và **100.000** bản ghi; bổ sung mốc trung gian **50.000** để vẽ đường cong mượt trên `viz/index.html`).
2. **Xác nhận cặp yêu cầu xung đột thật (DSA Mục 5.4 — KHÔNG dùng LRU Cache):**
   - Trong hàng đợi xử lý đơn quy mô 100.000 đơn, vận hành vừa cần rút ngay đơn có mức ưu tiên cao nhất, vừa phải hủy hoặc nâng cấp hỏa tốc theo một mã đơn bất kỳ đang nằm giữa hàng đợi (Hào phụ trách biện minh & cài đặt giải pháp kết hợp ở Tuần 6–9).
3. **Kiểm tra chéo phạm vi DSA Ch.1–16 (Long & Đạt rà soát):**
   - Xác nhận 0 yêu cầu nào trượt sang Graph, Shortest Path, MST, DP hay Backtracking.
   - Xác nhận `SR5` (nhật ký $K$ biến động kho gần nhất của Đạt) là cửa sổ FIFO cố định theo thứ tự thời gian nhập/xuất thuần túy, hoàn toàn khác *LRU Cache* trong Chương 16.
   - Xác nhận tệp lưu trữ CSV chỉ làm nhiệm vụ nạp hàng loạt lúc mở và ghi lúc lưu — tuyệt đối không thực thi truy vấn tìm kiếm/lọc/sắp xếp.

## 2. Khóa hợp đồng Interface Biên (`src/domain/ports/`)
- **Hào & Được:** Khóa nhóm interface chỉ mục & điều phối giữa `Domain Core` và `DSA Core` (`IProductIndex`, `ISkuFrequencyCounter`, `IOrderDispatchIndex`).
- **Long:** Khóa nhóm interface sự kiện (`INotifier`, `IInventoryObserver`, `IOrderEventListener`).
- **Đạt:** Khóa nhóm interface hạ tầng & cấu hình chính sách (`IClock`, `IPersistence`, `IAuditLogger`, `IPricingPolicy`) với cấu trúc dữ liệu trao đổi phẳng (`ProductRecord`, `OrderRecord`, `PolicyConfigRecord`, `AuditEntry`) để các nhánh làm song song không xung đột.

## 3. Phân công bước sang giai đoạn Design (Tuần 6)
- Cả 5 thành viên viết bản nháp biện minh thiết kế `D3_draft_<ten>.md` cho cả OOP (khung `P1–P5` + 7 tiêu chí) và DSA (bảng 7 tiêu chí + khung `Q1–Q4`).
- **Đạt:** Thiết kế schema CSV chuẩn (`data/sample_schema.csv`, `data/sample_policies.csv`), cài đặt `CsvStorage` (RAII), `FileAuditLogger` (RAII), `PolicyFactory`, bộ Fakes (`FakeClock`, `InMemoryStorage`, `SpyLogger`), `CircularBuffer<T>` (Rule of Five), `DataGenerator` 10k/50k/100k và khung `viz/index.html`.
