# Phần đóng góp `SR5` & Phụ thuộc Bên ngoài vào `docs/oop/D2_oop_requirements.md` (Đạt)

## 1. Đặc tả Yêu cầu Tự lựa chọn `SR5` (Chủ sở hữu: Đạt)

- **Tên yêu cầu:** Theo dõi nhật ký $K$ biến động kho gần nhất có giới hạn dung lượng & khởi tạo chính sách từ tệp cấu hình.
- **Mô tả bằng ngôn ngữ nghiệp vụ:**
  1. **Nhật ký $K$ biến động kho gần nhất:** Trong quá trình vận hành liên tục, kho phát sinh rất nhiều lượt nhập hàng, giữ chỗ, xuất kho và hoàn trả hàng hết hạn. Nhân viên kho và kiểm toán cần xem nhanh đúng $K$ biến động mới nhất theo đúng thứ tự thời gian mà không làm bộ nhớ phình to vô hạn; khi danh sách đạt đủ $K$ mục, biến động mới nhất tự động thay thế biến động cũ nhất.
  2. **Khởi tạo chính sách từ tệp cấu hình:** Quản lý vận hành có thể khai báo danh sách quy tắc khuyến mãi (giảm phần trăm, giảm tiền cố định theo mức đơn tối thiểu, giảm theo bậc số lượng) và quy tắc phí vận chuyển (phí cố định, miễn phí vận chuyển khi đạt ngưỡng) trong tệp cấu hình. Khi hệ thống khởi động hoặc nạp lại cấu hình, phần xử lý và tính tiền đơn hàng chỉ làm việc với quy tắc đã tạo mà không cần biết chi tiết loại quy tắc cụ thể đó là gì.
- **Lý do thuyết phục & tính khác biệt với `MC1`–`MC3`:**
  - Không trùng `MC1` (bất biến tồn kho/đơn hàng) hay `MC3` (tính giá theo biến thể): `SR5` tập trung vào **khởi tạo động quy tắc từ cấu hình bên ngoài** và **duy trì cửa sổ lịch sử biến động giới hạn dung lượng**, gắn trực tiếp với ranh giới nạp/lưu bền vững và kiểm toán an toàn tài nguyên của `MC2`.

---

## 2. Liệt kê Phụ thuộc Bên ngoài Cần Tách biệt Khỏi Nghiệp vụ Cốt lõi

| Phụ thuộc bên ngoài | Vai trò nghiệp vụ | Yêu cầu khi vận hành thật vs khi kiểm thử tự động |
| :--- | :--- | :--- |
| **Đồng hồ thời gian** | Cấp dấu thời gian cho phiếu giữ chỗ (hết hạn sau 15 phút) và từng dòng nhật ký kiểm toán. | Vận hành thật đọc giờ hệ thống; kiểm thử tự động dùng đồng hồ giả lập điều khiển được từng giây (không chờ đợi thời gian thực). |
| **Bộ lưu trữ dữ liệu tệp** | Nạp toàn bộ danh mục sản phẩm, đơn hàng, cấu hình chính sách lúc khởi động và lưu lại khi cần. | Chỉ đọc/ghi hàng loạt, tuyệt đối không tự lọc hay áp dụng quy tắc nghiệp vụ; tự đóng tệp an toàn khi gặp lỗi; thay được bằng bộ lưu tạm trong bộ nhớ khi kiểm thử. |
| **Bộ ghi nhật ký kiểm toán** | Ghi lại lịch sử thao tác quan trọng (tạo giữ chỗ, hết hạn giữ chỗ, biến động kho) xuống tệp bền vững. | Tự xả đệm và đóng tệp ngay cả khi chương trình ném lỗi giữa chừng; thay được bằng bộ ghi giả lập trong bộ nhớ để kiểm thử xác nhận đúng từng bản ghi. |

---

## 3. Bảng Trường hợp Biên (Edge Cases) cho `SR5` & Tầng Lưu trữ / Thời gian

| STT | Tình huống biên (Edge Case) | Điều kiện đầu vào | Hành vi bắt buộc của hệ thống |
| :-: | :--- | :--- | :--- |
| 1 | Dòng tệp lưu trữ bị hỏng định dạng số hoặc thiếu cột | Giá trị không phải số / sai số cột | Từ chối nạp, báo lỗi rõ số dòng và **đóng sạch tệp đang mở ngay lập tức**. |
| 2 | Tên sản phẩm chứa dấu phẩy hoặc dấu ngoặc kép | Chuỗi đặc biệt trong tệp CSV | Mã hóa khi lưu và giải mã nguyên vẹn khi nạp lại, không làm lệch cột. |
| 3 | Lỗi đột ngột xảy ra khi tệp nhật ký kiểm toán đang mở | Ngoại lệ giữa phiên ghi | Các dòng đã ghi trước đó vẫn được xả xuống đĩa và tệp được đóng tự động. |
| 4 | Hết hạn giữ chỗ đúng mốc 15 phút (900 giây) | 899 giây vs 900 giây vs quét lặp | 899 giây giữ nguyên; 900 giây trả hàng về kho khả dụng và ghi nhật ký; quét lại không trả hàng trùng. |
| 5 | Lỗi lưu trữ hoặc lỗi ghi nhật ký xảy ra giữa chừng | Bộ lưu trữ / ghi log báo lỗi | Giữ nguyên trạng thái kho trước thao tác, không để lệch số liệu dở dang. |
| 6 | Cấu hình quy tắc chứa loại chưa hỗ trợ hoặc tham số sai | Giảm > 90%, phí âm, thiếu trường | Từ chối khởi tạo quy tắc ngay, không tạo quy tắc sai lệch vào hệ thống. |
