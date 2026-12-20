# D6_draft_han — Refactor Kiểm chứng & Peer Review OOP (Hân)

## Phần 1 — Refactor Kiểm chứng trên `MC3` Policies & `ReportExporter` (`SR3`)

### 1.1 Động lực Refactor
- **Khoảng trống tích hợp được Long nêu trong `D6_draft_long.md`:** `TEAM_PLAN.md` phân công `IPromotionPolicy` và `IShippingFeePolicy`, trong khi nhánh của Đạt và Hào đã dùng chung `ports::IPricingPolicy` phân biệt qua `enum PolicyCategory`. Nếu tạo hai interface tách rời hoàn toàn sẽ buộc phải sửa `Order::recalculateTotals()` và `PolicyFactory`.
- **Chống lặp & khóa thứ tự xuất báo cáo:** Nếu mỗi định dạng (`PlainText`, `CSV`, `Markdown`) tự thu thập và cộng dồn doanh thu riêng lẻ, sẽ dễ phát sinh lệch số liệu (ví dụ một định dạng quên loại bỏ đơn `Cancelled`/`Expired`).

### 1.2 Giải pháp Refactor (Giữ nguyên 100% hành vi code cũ)
1. Cho `IPromotionPolicy` và `IShippingFeePolicy` **kế thừa `ports::IPricingPolicy`**, khóa `category() const final` và `calculateAmountCents(...) final` ủy quyền về hàm thuần ảo chuyên biệt (`calculateDiscountCents` / `calculateShippingFeeCents`). Toàn bộ test cũ (`test_raii_storage` **75/75**, `test_lifecycle_mc2` **PASS**) không phải sửa một dòng nào.
2. Đưa quy trình 3 bước vào phương thức **non-virtual** `ReportExporter::exportReport()` (Template Method), chỉ ủy quyền khâu định dạng và khung vỏ qua virtual hooks. Kiểm chứng thứ tự `1 -> 2 -> 3` bằng `StepRecordingExporter` (**`[Han OOP Tests] Passed: 77, Failed: 0`**).

---

## Phần 2 — Critique / Peer Technical Review ($\le 0.5$ trang) cho Long (`SR4` OOP)

- **Phạm vi đã đọc:** `src/domain/Observers.{hpp,cpp}`, `src/domain/ports/{IInventoryObserver,IOrderEventListener,INotifier}.hpp`, `tests/oop/test_observers.cpp`.
- **Đánh giá theo tiêu chí OOP:**
  1. **Sở hữu & Vòng đời:** `EventDispatcher` chỉ lưu con trỏ không sở hữu (`IInventoryObserver*`, `IOrderEventListener*`), `LowStockAlertObserver` và `OrderLogObserver` mượn `INotifier&` qua constructor injection — đúng Rule of Zero, không lạm dụng `std::shared_ptr`.
  2. **Strong Exception Safety:** Cả `onLowStock()` và `onOrderStatusChanged()` đều gọi `notifier_->send(...)` **trước** khi tăng `alertCount_` / `notifiedCount_`, giữ bộ đếm nhất quán khi kênh gửi ném ngoại lệ.
  3. **Bất biến & Boundary:** Kiểm chứng thực tế `test_observers`: **64/64 assertions PASS**; không chứa I/O trực tiếp trong `src/domain/`; hàm `isImportantOrderStatus()` tách sạch tại port.
- **Đề xuất cải tiến cụ thể:**
  1. **Rủi ro re-entrancy khi phát sự kiện:** `notifyLowStock()` / `notifyOrderStatusChanged()` duyệt trực tiếp trên `inventoryObservers_` / `orderListeners_` bằng chỉ số `i`. Nếu một observer tự gọi `removeInventoryObserver()` hoặc `addInventoryObserver()` ngay bên trong callback, có thể gây bỏ sót observer kế tiếp. Có thể sao chép danh sách tạm trước khi lặp (nếu có yêu cầu hủy đăng ký động).
  2. **Chống trùng lặp `O(K)`:** `addInventoryObserver()` duyệt tuyến tính kiểm tra trùng — ổn với số listener nhỏ, nhưng nên ghi chú giới hạn nếu tương lai mở rộng hàng trăm observer.
