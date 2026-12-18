# D1 Cá nhân (DSA) — Bài Đọc-hiểu Đề bài Độc lập

- **Thành viên:** Đặng Thành Được (`itsD4C`)
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Bài toán lưu trữ & truy vấn cốt lõi (Records-and-Decision Engine)
- Hệ thống lưu trữ hai tập bản ghi tăng trưởng liên tục theo thời gian lên tới hàng chục nghìn đến hơn một trăm nghìn dòng: **hồ sơ sản phẩm trong kho** (mã SKU, tên, đơn giá, tồn kho vật lý, lượng giữ chỗ) và **hồ sơ đơn hàng** (mã đơn, danh sách hàng, mức độ ưu tiên, thời điểm tạo, giá trị thanh toán, trạng thái).
- Hệ thống cần trả lời nhanh các câu hỏi vận hành hằng ngày: kiểm tra ngay thông tin một sản phẩm hoặc một đơn hàng theo mã định danh; chọn ra đơn hàng có mức ưu tiên cao nhất để đóng gói tiếp theo; lọc sản phẩm theo khoảng giá hoặc đơn hàng theo khoảng thời gian; gợi ý nhanh các sản phẩm có tên/mã bắt đầu bằng vài ký tự đang gõ; truy vấn tổng doanh thu trong một giai đoạn và xem lại $K$ biến động kho gần nhất.

## 2. Mô hình hóa Input / Output / Ràng buộc & Trường hợp biên (Edge Cases)
- **Input:** Dữ liệu nạp hàng loạt ban đầu (10.000 đến 100.000+ bản ghi sản phẩm/đơn hàng), lô nhập hàng từ đối tác, mã định danh tra cứu chính xác, chuỗi tiền tố tìm kiếm, cặp ngưỡng `[min, max]` của khoảng giá hoặc ngày, yêu cầu cập nhật mức ưu tiên/hủy đơn theo mã, và các lệnh điều chỉnh/hoàn tác.
- **Output:** Bản ghi khớp chính xác (hoặc báo không tồn tại), danh sách top-$K$ gợi ý theo thứ tự chữ cái, đơn ưu tiên cao nhất tiếp theo, danh sách bản ghi trong khoảng yêu cầu, tổng giá trị đoạn thời gian, và báo cáo đối soát lô nhập (số dòng hợp lệ, số dòng trùng/lỗi, tần suất mã trùng).
- **Ràng buộc:** Hệ thống chỉ thực hiện các thao tác trên kho và đơn hàng tại một điểm kho (không giải bài toán định tuyến giao hàng hay tìm đường đi); tệp lưu trữ ngoài chỉ nạp dữ liệu lúc khởi động và lưu xuống khi kết thúc, không được thực hiện lọc/sắp xếp thay cho bộ xử lý chính.
- **Trường hợp biên ($\ge 5$):**
  1. Kho hoặc hàng đợi rỗng khi người dùng tra cứu, xóa hoặc lấy đơn ưu tiên cao nhất.
  2. Tra cứu hoặc hủy một mã sản phẩm / mã đơn hàng không tồn tại, hoặc vừa bị xóa trước đó.
  3. Lô nhập hàng chứa các mã SKU trùng nhau liên tiếp hoặc trùng với kho đã đầy dữ liệu.
  4. Khoảng truy vấn `[min, max]` có `min > max`, nằm ngoài toàn bộ dữ liệu, hoặc có nhiều bản ghi cùng giá trị biên.
  5. Chuỗi tiền tố tìm kiếm rỗng, quá dài không khớp sản phẩm nào, hoặc số lượng khớp nhỏ hơn $K$.
  6. Kho dữ liệu tăng vượt sức chứa dự kiến ban đầu trong quá trình nạp hàng loạt quy mô lớn.

## 3. Các thao tác thường xuyên & Xung đột hiệu năng tiềm ẩn
- **Thao tác thường xuyên:** Kiểm tra tồn tại và đọc thông tin theo mã diễn ra với tần suất rất cao (mỗi lần kiểm tra giỏ hàng, nhập lô, tạo đơn); thao tác xuất đơn cần xử lý lại đòi hỏi lấy phần tử có độ ưu tiên cao nhất liên tục; báo cáo và tìm kiếm cần duyệt theo thứ tự hoặc khoảng giá trị.
- **Xung đột hiệu năng cốt lõi:** Nhân viên điều phối vừa cần **lấy ngay đơn hàng khẩn cấp nhất tiếp theo** (câu hỏi cực trị theo thứ tự ưu tiên), vừa thường xuyên nhận yêu cầu **hủy đơn hoặc nâng cấp hỏa tốc cho một mã đơn bất kỳ** đang nằm chờ trong danh sách. Nếu chỉ tổ chức dữ liệu theo thứ tự ưu tiên thì tìm theo mã đơn bị chậm, còn nếu chỉ tối ưu cho tra cứu mã đơn thì việc tìm đơn khẩn cấp nhất lại phải rà soát toàn bộ danh sách.
