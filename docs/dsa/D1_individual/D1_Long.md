# D1 Cá nhân (DSA) — Bài Đọc-hiểu Đề bài Độc lập

- **Thành viên:** Long
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Bài toán Lưu trữ & Truy vấn Cốt lõi (Records-and-Decision Engine)
- Hệ thống lưu trữ hai tập bản ghi tăng trưởng liên tục lên tới 10.000 đến hơn 100.000 dòng: **danh mục sản phẩm trong kho** (mã SKU, tên, giá, tồn kho) và **danh sách đơn hàng** (mã đơn, mặt hàng, mức độ ưu tiên, thời điểm tạo, giá trị thanh toán, trạng thái).
- Hệ thống phải trả lời nhanh các câu hỏi vận hành hằng ngày:
  - Tra cứu chính xác một sản phẩm hay đơn hàng theo mã định danh.
  - Rút ngay đơn hàng có độ ưu tiên xử lý cao nhất hiện tại để đóng gói.
  - Lọc danh sách sản phẩm theo khoảng giá hoặc đơn hàng theo khoảng ngày, tính tổng doanh thu trong giai đoạn `[t1, t2]`.
  - Gợi ý tức thời tối đa $K$ sản phẩm có mã bắt đầu bằng vài ký tự tiền tố người dùng vừa gõ theo đúng thứ tự từ điển, đồng thời đếm được hiện có bao nhiêu mã khớp tiền tố đó.
  - Ghi nhận và xem lại $K$ biến động kho mới nhất.

## 2. Mô hình hóa Input / Output / Ràng buộc & Trường hợp biên (Edge Cases)
- **Input:**
  - Danh sách mã sản phẩm ban đầu và các mã sản phẩm thêm/xóa liên tục ở quy mô 10.000 đến 100.000+ bản ghi.
  - Chuỗi tiền tố tìm kiếm `prefix` (có thể viết thường hoặc hoa) và số nguyên giới hạn gợi ý `k`.
  - Các truy vấn tra cứu mã đơn, cập nhật mức độ ưu tiên/hủy đơn, lọc khoảng `[min, max]` và dòng sự kiện biến động kho.
- **Output:**
  - Danh sách tối đa `k` mã sản phẩm khớp tiền tố xếp tăng dần theo thứ tự từ điển, số lượng mã khớp tiền tố, hoặc kết quả xác nhận tồn tại / thêm / xóa thành công.
- **Ràng buộc:**
  - Tệp lưu trữ ngoài chỉ làm nhiệm vụ nạp dữ liệu lúc mở hệ thống và lưu xuống khi kết thúc; toàn bộ việc tìm kiếm, gợi ý, lọc và đếm phải xử lý hoàn toàn trên bộ nhớ chính.
  - Mọi bộ phận lưu trữ phải tự quản lý và thu hồi sạch bộ nhớ khi sao chép, di chuyển hoặc hủy, kể cả khi xóa một phần dữ liệu.
- **Trường hợp biên ($\ge 5$):**
  1. Hệ thống rỗng khi người dùng tìm gợi ý, kiểm tra tồn tại hoặc xóa mã sản phẩm.
  2. Tiền tố tìm kiếm rỗng `""` (cần trả về top-$K$ mã nhỏ nhất theo thứ tự từ điển trên toàn kho) hoặc không khớp sản phẩm nào.
  3. Giới hạn `k = 0` (trả danh sách rỗng), `k < 0` (từ chối đầu vào sai), hoặc `k` lớn hơn số lượng mã khớp thực tế.
  4. Chuỗi chứa ký tự không hợp lệ (khoảng trắng giữa chừng, ký tự đặc biệt) hoặc chuỗi rỗng khi thêm mới.
  5. Hai mã có chung phần đầu (ví dụ `LAP` và `LAP-01`): xóa `LAP` không được làm mất `LAP-01`, và thêm trùng một mã đã có không được làm sai lệch số lượng đếm tiền tố.
  6. Số lượng bản ghi tăng gấp 10 lần từ 10.000 lên 100.000 nhưng thời gian gợi ý theo tiền tố không được chậm đi tỷ lệ thuận với tổng số sản phẩm.

## 3. Thao tác Thường xuyên & Xung đột Hiệu năng Tiềm ẩn
- **Thao tác thường xuyên:** Gợi ý tự động theo từng ký tự gõ (prefix search), kiểm tra tồn tại theo mã, thêm mới sản phẩm và cập nhật/xóa đơn hàng.
- **Xung đột hiệu năng tiềm ẩn:**
  - Trong gợi ý tìm kiếm: rà soát từng dòng từ đầu đến cuối danh sách sẽ chậm đi tỷ lệ thuận với tổng số sản phẩm khi kho đạt 100.000 mã; ngược lại, cơ chế chỉ tra cứu khớp chính xác toàn bộ mã lại không thể liệt kê theo thứ tự chữ cái các mã có chung phần đầu.
  - Trong điều phối đơn hàng: lấy đơn gấp nhất liên tục cần tổ chức theo thứ tự ưu tiên, nhưng hủy hoặc nâng độ ưu tiên theo một mã đơn bất kỳ lại đòi hỏi tìm trực tiếp theo mã định danh.
