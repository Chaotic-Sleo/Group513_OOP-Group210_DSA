# D1 Cá nhân (DSA) — Bài Đọc-hiểu Đề bài Độc lập

- **Thành viên:** **Hân**
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Bài toán lưu trữ & truy vấn cốt lõi (Records-and-Decision Engine)
- Hệ thống lưu giữ danh mục lớn sản phẩm (mã, tên, giá, tồn khả dụng) và lịch sử đơn hàng/doanh thu theo thời gian (mã đơn, thời điểm phát sinh, doanh thu hợp lệ, trạng thái) tăng từ **10.000** lên **100.000+** bản ghi.
- Quản lý cần nạp dữ liệu hàng loạt theo đúng thứ tự, **lọc nhanh** toàn bộ sản phẩm trong khoảng giá `[min_price, max_price]` hoặc đơn hàng trong khoảng thời gian `[t1, t2]`, và **trả lời tức thời** tổng doanh thu hợp lệ của bất kỳ đoạn ngày `[t1, t2]` nào qua nhiều lần truy vấn liên tiếp.

## 2. Mô hình hóa Input / Output / Ràng buộc & Trường hợp biên (Edge Cases)
- **Bài toán lọc khoảng (`MC2b`):**
  - *Input:* Tập bản ghi chưa sắp xếp ban đầu, sau đó nhận liên tiếp các cặp biên đóng `[min, max]`.
  - *Output:* Danh sách toàn bộ bản ghi thỏa `min <= giá trị <= max` theo đúng thứ tự không giảm (nếu trùng khóa thì giữ nguyên thứ tự gốc lúc nạp).
  - *Edge cases:* Tập dữ liệu rỗng; chỉ có 1 phần tử; `min > max` (trả rỗng); khoảng nằm hoàn toàn ngoài biên trái/phải; nhiều bản ghi trùng khóa ngay tại biên đóng `[min, max]`; toàn bộ dữ liệu đều nằm trong khoảng.
- **Bài toán tổng doanh thu theo đoạn (`SR3`):**
  - *Input:* Tập các mốc ngày gắn doanh thu (có thể chưa xếp thứ tự và nhiều đơn trùng cùng một ngày) kèm hàng nghìn truy vấn tổng `[t1, t2]`.
  - *Output:* Tổng chính xác doanh thu của các mốc rơi vào `[t1, t2]` (chú ý chống tràn số nguyên 64-bit).
  - *Edge cases:* Danh sách rỗng; nhiều bản ghi trùng cùng mốc thời gian cần cộng gộp; `t1 > t2` (trả `0`); khoảng không chứa mốc nào; truy vấn chỉ số đoạn không hợp lệ (`l > r` hoặc vượt biên) phải báo lỗi rõ ràng.

## 3. Các thao tác thường xuyên & Xung đột hiệu năng tiềm ẩn
- **Tỉ lệ đọc/ghi:** Dữ liệu danh mục & bảng doanh thu theo ngày được nạp theo lô (ít thay đổi liên tục), nhưng phải phục vụ **hàng nghìn đến hàng chục nghìn lượt đọc lọc khoảng và cộng tổng đoạn**.
- **Điểm nghẽn nếu làm ngây thơ:** Nếu cứ giữ nguyên danh sách chưa chuẩn bị và quét lại từ đầu cho mỗi câu hỏi `[min, max]` hoặc `[t1, t2]`, chi phí mỗi lượt tăng tuyến tính theo quy mô 100.000 bản ghi — khi quản lý hỏi liên tiếp 1.000–10.000 báo cáo, tổng thời gian phản hồi trở nên không chấp nhận được.
- **Yêu cầu chuẩn bị trước:** Cần chi phí sắp xếp hàng loạt ổn định và dự đoán được (không bị suy biến chậm đột ngột khi dữ liệu đã gần có thứ tự hoặc đảo ngược) để phục vụ đọc lặp lại cực nhanh sau đó.
