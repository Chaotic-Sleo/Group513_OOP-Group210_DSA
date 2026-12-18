# D1 Cá nhân (OOP) — Bài Diễn giải Đề bài Độc lập

- **Thành viên:** Đặng Thành Được (`itsD4C`)
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Ai sử dụng hệ thống và họ cần làm gì?
- **Nhân viên kho:** Nhập mới sản phẩm (mã định danh, tên, đơn giá kèm đơn vị tiền tệ, số lượng ban đầu), bổ sung tồn kho, nhập lô hàng lớn từ nhà cung cấp, theo dõi lịch sử biến động gần nhất và hoàn tác thao tác nhầm.
- **Nhân viên xử lý đơn / Hệ thống bán hàng:** Tìm nhanh sản phẩm theo mã hoặc gợi ý tên, tạo đơn hàng, tạm giữ số lượng hàng trong kho cho đơn đang xử lý, xác nhận/đóng gói/giao hoặc hủy đơn, và ưu tiên xử lý các đơn giao gấp.
- **Quản lý vận hành:** Cấu hình và áp dụng các chính sách khuyến mãi, phí vận chuyển; xem báo cáo tổng hợp và nhận cảnh báo khi hàng sắp hết hoặc đơn đổi trạng thái quan trọng.

## 2. Những điều "Không bao giờ được phép sai" (Ràng buộc & Bất biến nghiệp vụ)
1. **Tồn kho không âm và giữ chỗ an toàn:** Tổng tồn kho vật lý luôn lớn hơn hoặc bằng tổng số lượng đang tạm giữ cho các đơn hàng, và cả hai giá trị không bao giờ âm. Không được xuất kho vượt quá phần hàng còn khả dụng, cũng không được xóa sản phẩm khi vẫn còn đơn đang giữ chỗ.
2. **Tiền tệ, mã hàng và số lượng nhất quán:** Giá tiền không âm, luôn gắn với đơn vị tiền tệ xác định; không bao giờ cộng trừ trực tiếp hai khoản tiền khác đơn vị. Mã sản phẩm không được rỗng, không chứa khoảng trắng thừa và phải được chuẩn hóa đồng nhất để tránh tạo hai sản phẩm thực chất là một.
3. **Trình tự trạng thái đơn hàng một chiều:** Đơn hàng chỉ chuyển theo đúng quy trình nghiệp vụ; đơn đã giao hoặc đã hủy thì mọi thông tin hàng hóa và số tiền phải được khóa cố định, mọi yêu cầu chỉnh sửa đều phải bị từ chối an toàn.
4. **Hoàn tất hoặc giữ nguyên vẹn khi có lỗi:** Khi một thao tác thất bại (nhập âm tiền, giữ hàng vượt tồn kho, hết hạn giữ chỗ), trạng thái kho và đơn hàng không bị sửa nửa vời; tài liệu/nhật ký lưu trữ ngoài vẫn được đóng an toàn.
5. **Đối soát lô nhập hàng trung thực:** Khi nhập danh sách hàng nghìn dòng từ đối tác, dòng bị trùng mã sản phẩm hoặc sai dữ liệu không được âm thầm ghi đè số liệu kho hiện có.

## 3. Các tình huống biên (Edge cases) & Chuyển giao/Biến thiên đáng chú ý
- **Tình huống biên:** Đặt giữ chỗ đúng bằng toàn bộ lượng khả dụng còn lại; nhập lô có dòng trùng với hàng đã có sẵn hoặc lặp lại nhiều lần ngay trong cùng một tệp; hoàn tác một điều chỉnh tồn kho khi lượng hàng thực tế đã bị đơn khác giữ mất; đồng hồ hệ thống vượt quá thời hạn giữ chỗ 15 phút.
- **Chuyển giao & Biến thiên:** Phiếu giữ chỗ sinh ra theo từng đơn hàng, tồn tại độc lập với vòng đời sản phẩm gốc và phải tự trả lại hàng cho kho khi đơn bị hủy hoặc hết hạn. Chính sách giảm giá, tính phí vận chuyển và định dạng báo cáo sẽ liên tục bổ sung thêm quy tắc mới trong tương lai mà không được làm xáo trộn quy trình tạo đơn.
