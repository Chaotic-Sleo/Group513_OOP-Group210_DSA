# D1 Cá nhân (OOP) — Bài Diễn giải Đề bài Độc lập

- **Thành viên:** Đạt
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Ai sử dụng hệ thống và họ cần làm gì?
- **Nhân viên quản lý kho:** Nhập hàng vào kho, kiểm soát số lượng hàng thực tế và số lượng đang giữ cho các đơn hàng, xem nhanh danh sách một số lượng cố định các lượt biến động kho mới nhất để đối soát nhanh khi có lệch số liệu.
- **Nhân viên xử lý đơn hàng:** Tạo đơn mới, xác nhận giữ hàng cho đơn trong thời hạn quy định, tiến hành đóng gói, giao hàng hoặc hủy đơn; cần hệ thống tự động giải phóng hàng giữ chỗ nếu khách không hoàn tất xác nhận trong thời hạn (ví dụ 15 phút).
- **Quản lý vận hành & kiểm toán:** Cấu hình các chương trình khuyến mãi và mức phí vận chuyển từ tệp cấu hình bên ngoài mà không phải can thiệp vào quy trình tính tiền của đơn hàng; nạp/lưu toàn bộ dữ liệu sản phẩm và đơn hàng giữa các phiên làm việc; tra cứu tệp nhật ký kiểm toán ghi lại mọi thao tác quan trọng kèm dấu thời gian chính xác.

## 2. Những điều "Không bao giờ được phép sai" (Ràng buộc & Bất biến nghiệp vụ)
1. **Không bao giờ bán âm hoặc giữ chỗ vượt tồn kho thực tế:** Lượng hàng đang giữ chỗ không được âm và không bao giờ được lớn hơn lượng hàng vật lý hiện có trong kho.
2. **Đơn hàng chỉ chuyển theo trình tự hợp lệ và bất biến khi đã kết thúc:** Đơn đã giao thành công hoặc đã hủy không được sửa nội dung hay quay lại trạng thái trước đó.
3. **Tệp dữ liệu và tệp nhật ký không bao giờ bị treo hoặc rò rỉ tài nguyên hệ điều hành:** Dù thao tác đọc dữ liệu gặp dòng lỗi định dạng hay thao tác nghiệp vụ gặp sự cố bất ngờ giữa chừng, tệp đang mở vẫn phải được xả đệm và đóng sạch ngay lập tức, không để sót dữ liệu dở dang.
4. **Danh sách biến động kho gần nhất luôn giữ đúng giới hạn dung lượng $K$:** Không bao giờ vượt quá số lượng tối đa $K$ đã đặt; khi có biến động mới lúc danh sách đã đầy, bản ghi cũ nhất phải tự động bị thay thế theo đúng trình tự thời gian.
5. **Quy tắc tính giá nạp từ cấu hình phải hợp lệ ngay từ lúc khởi tạo:** Từ chối mọi dòng cấu hình thiếu trường, sai tên loại quy tắc, tỷ lệ giảm giá vượt ngưỡng an toàn (ví dụ âm hoặc trên 90%) hoặc phí vận chuyển âm.

## 3. Các tình huống biên (Edge cases) & Chuyển giao/Biến thiên đáng chú ý
- **Tình huống biên thời gian:** Phiếu giữ chỗ có thời hạn 15 phút — ở giây thứ 899 (14 phút 59 giây) vẫn còn hiệu lực, nhưng đúng giây thứ 900 (15 phút 00 giây) phải hết hạn và trả hàng về kho khả dụng; quét hết hạn lần thứ hai không được trả hàng trùng lần nữa.
- **Tình huống biên dữ liệu tệp:** Tệp lưu trữ chỉ có dòng tiêu đề (rỗng dữ liệu), tên sản phẩm chứa dấu phẩy hoặc dấu ngoặc kép, dòng thiếu cột, giá trị số bị hỏng chữ hoặc lượng giữ chỗ lớn hơn tồn kho thực tế, đường dẫn thư mục không tồn tại.
- **Tình huống biên nhật ký giới hạn $K$:** Chưa có biến động nào (rỗng), $K = 1$ (mỗi lượt mới ghi đè ngay lượt trước), hoặc $K \le 0$ (phải từ chối ngay khi khởi tạo).
- **Biến thiên & phụ thuộc bên ngoài:** Thời gian hệ thống, nơi lưu dữ liệu, nơi ghi nhật ký kiểm toán và danh sách loại quy tắc khuyến mãi/vận chuyển đều có thể thay đổi hoặc cần thay bằng bộ giả lập khi kiểm thử tự động mà không làm thay đổi quy tắc nghiệp vụ cốt lõi.

## 4. Tập trách nhiệm ứng viên (Candidate Responsibilities)
- Bảo vệ tính toàn vẹn của tồn kho, đơn hàng và phiếu giữ chỗ theo thời hạn.
- Nạp và lưu hàng loạt dữ liệu sản phẩm, đơn hàng và cấu hình quy tắc từ tệp văn bản (chỉ đọc/ghi, không thực hiện tìm kiếm hay quyết định nghiệp vụ).
- Ghi nhận nhật ký kiểm toán bền vững theo dấu thời gian và bảo đảm giải phóng tài nguyên tệp an toàn khi có lỗi.
- Khởi tạo các quy tắc khuyến mãi và phí vận chuyển từ dữ liệu cấu hình mà bên tính tổng đơn hàng không cần biết chi tiết từng loại quy tắc.
- Duy trì cửa sổ lịch sử $K$ biến động kho gần nhất để kiểm toán nhanh và cung cấp nguồn thời gian tách biệt khỏi đồng hồ thật phục vụ kiểm thử.
