# D1 Cá nhân (OOP) — Bài Diễn giải Đề bài Độc lập
- Thành viên: Long
- Lĩnh vực: Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Ai sử dụng hệ thống và họ cần làm gì?
- Nhân viên kho: Nhập hàng, kiểm tra số lượng hàng thực tế trong kho, giữ hàng cho các đơn mới xác nhận, xuất kho khi đóng gói và nhận cảnh báo ngay khi mặt hàng nào đó sắp hết để kịp nhập bổ sung.
- Nhân viên xử lý đơn hàng / Vận hành: Tạo đơn hàng cho khách, cập nhật tiến trình đơn từ lúc mới tạo đến khi xác nhận, đóng gói, bàn giao vận chuyển, hoàn tất giao hàng hoặc hủy đơn; cần nắm tức thời các mốc thay đổi quan trọng của đơn hàng.
- Quản lý vận hành / Bộ phận thu mua: Theo dõi danh sách hàng chạm ngưỡng an toàn, kiểm soát khuyến mãi/phí giao hàng đang áp dụng và kiểm tra nhật ký các thay đổi tồn kho hoặc trạng thái đơn hàng.

## 2. Những điều "Không bao giờ được phép sai" (Ràng buộc & Bất biến nghiệp vụ)
1. Không bao giờ bán âm tồn kho: Tổng lượng hàng khả dụng và lượng hàng đang giữ chỗ cho đơn không được âm; lượng giữ chỗ không được vượt quá tồn kho vật lý thực có.
2. Đơn hàng chỉ đi đúng trình tự hợp lệ: Đơn đã giao cho khách hoặc đã hủy thì khóa cứng, không thể quay ngược trạng thái hay chỉnh sửa danh sách hàng bên trong.
3. Tiền tệ và số lượng phải nhất quán: Giá trị tiền, số lượng hàng và mã sản phẩm không được rỗng hay âm; chỉ cộng trừ các khoản tiền có cùng đơn vị tiền tệ.
4. Không bỏ sót hoặc báo sai cảnh báo vận hành: Không phát cảnh báo cho dữ liệu sai (số lượng âm, mã hàng rỗng, ngưỡng bằng 0); một thay đổi trạng thái giả (từ trạng thái A sang chính A) không được tính là sự kiện hợp lệ; khi hệ thống gửi thông báo gặp sự cố thì số lượt thông báo ghi nhận thành công không được tăng khống.

## 3. Các tình huống biên (Edge cases) & Chuyển giao/Biến thiên đáng chú ý
- Trường hợp biên: Tồn kho giảm xuống đúng bằng 0 hoặc đúng bằng ngưỡng an toàn (phải cảnh báo), tồn kho vẫn lớn hơn ngưỡng đúng 1 đơn vị (không được cảnh báo gây nhiễu); hủy đơn khi hàng vừa giữ chỗ xong; thời gian giữ chỗ hết hạn phải trả lại hàng về kho khả dụng.
- Chuyển giao / Vòng đời: Khi đơn hàng chuyển từ nháp sang xác nhận, quyền kiểm soát phần hàng đặt mua chuyển từ trạng thái khả dụng chung sang phần giữ chỗ riêng của đơn; khi đơn hủy hoặc quá hạn, phần giữ chỗ này chấm dứt và trả về kho.
- Điểm quy định hay biến đổi: Chính sách giảm giá, phí vận chuyển, cũng như các bộ phận/kênh nhận thông báo khi chạm ngưỡng tồn kho hoặc đổi trạng thái đơn có thể được bổ sung hoặc thay đổi mà không làm gián đoạn luồng bán hàng cốt lõi.

## 4. Tập trách nhiệm ứng viên (Candidate Responsibilities)
- Quản lý thông tin, định danh và tính nhất quán của từng mặt hàng cùng tồn kho khả dụng / giữ chỗ.
- Quản lý đơn hàng, quy tắc chuyển trạng thái hợp lệ và vòng đời phiếu giữ chỗ.
- Áp dụng các quy tắc tính giá, khuyến mãi, phí vận chuyển linh hoạt theo từng thời điểm.
- Theo dõi sự kiện biến động kho và tiến trình đơn hàng để phát thông báo tự động đúng người, đúng ngưỡng, không trùng lặp.
- Lưu trữ/nạp dữ liệu và ghi nhận nhật ký kiểm toán an toàn khi gặp lỗi.
