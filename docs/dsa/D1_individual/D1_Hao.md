# D1 Cá nhân (DSA) - Bài Đọc-hiểu Đề bài Độc lập

- **Thành viên:** Hào
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Bài toán lưu trữ & truy vấn cốt lõi (Records-and-Decision Engine)
Hệ thống lưu trữ hai tập bản ghi tăng trưởng liên tục từ mức chục nghìn đến hàng trăm nghìn dòng: **danh mục mặt hàng** (mã định danh, tên, đơn giá, tồn thực tế, lượng giữ chỗ) và **dòng đơn hàng** (mã đơn, khách hàng, trạng thái, tổng tiền, mức độ ưu tiên, mốc thời gian tạo). Vận hành kho cần trả lời tức thời các quyết định cốt lõi: kiểm tra đủ tồn và giữ chỗ chính xác, chọn ngay đơn cần giao gấp nhất để đóng gói, tra cứu/cập nhật/hủy một mã đơn bất kỳ khi tổng đài báo thay đổi, lọc đơn theo khoảng tiền hoặc thời gian, gợi ý mặt hàng theo vài ký tự đầu, và hoàn tác thao tác quản trị nhầm mà không sai lệch tồn kho.

## 2. Mô hình hóa Input / Output / Ràng buộc & Trường hợp biên (Edge Cases)
- **Input:** Dữ liệu nạp lô ban đầu (10.000 đến 100.000+ mặt hàng và đơn hàng), luồng yêu cầu đặt/thanh toán/hủy/nâng độ ưu tiên theo mã đơn, thao tác nhập kho/sửa giá và yêu cầu hoàn tác/làm lại.
- **Output:** Mã đơn có độ ưu tiên cao nhất kế tiếp để xuất kho, trạng thái cập nhật/hủy hợp lệ, danh sách khớp tiền tố hoặc khoảng giá trị, và phản hồi từ chối an toàn khi vi phạm ràng buộc.
- **Ràng buộc:** Không bán vượt tồn khả dụng (`Tồn thực tế - Giữ chỗ >= 0`), chi phí phản hồi không được tăng tuyến tính khi dữ liệu lên tới 100.000 bản ghi, tệp lưu trữ chỉ đọc/ghi dữ liệu chứ không tự quét thay cho bộ máy xử lý.
- **Trường hợp biên:**
  1. Kho chỉ còn 1–5 món khả dụng nhưng nhiều đơn đặt dồn dập trong cùng một giây.
  2. Hủy hoặc nâng cấp độ ưu tiên cho một mã đơn không tồn tại, đã xuất kho, hoặc vừa bị hủy trước đó.
  3. Nhiều đơn hàng có cùng mức độ ưu tiên (cần ưu tiên đơn tạo sớm hơn) khi nâng/hạ hạng liên tục.
  4. Nhân viên hoàn tác thao tác quản trị nhiều lần rồi thực hiện thao tác mới (phần làm lại cũ phải bị xóa bỏ).
  5. Nạp dữ liệu quy mô 100.000 bản ghi bị trùng mã hoặc có thao tác xóa xen kẽ dày đặc.

## 3. Các thao tác thường xuyên & Xung đột hiệu năng tiềm ẩn
- **Thao tác dày đặc:** Đưa đơn mới đã thanh toán vào hàng chờ xử lý, rút liên tiếp đơn gấp nhất, đồng thời nhận cuộc gọi yêu cầu hủy hoặc nâng gấp ưu tiên theo mã đơn cụ thể, cộng thêm ghi/rút lịch sử thao tác quản trị gần nhất.
- **Xung đột hiệu năng cốt lõi:** Điều phối kho vừa cần **rút ngay đơn có độ ưu tiên cao nhất** vừa cần **tìm đích danh một mã đơn bất kỳ** để đổi mức ưu tiên hoặc hủy bỏ ngay lập tức. Nếu chỉ giữ đơn theo thứ tự ưu tiên thì việc tìm mã đơn bất kỳ phải dò tuần tự qua hàng trăm nghìn đơn; ngược lại nếu chỉ tối ưu tìm theo mã đơn thì mỗi lần chọn đơn gấp nhất lại phải quét toàn bộ danh sách đang chờ.
