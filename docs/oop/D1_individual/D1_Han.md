# D1 Cá nhân (OOP) — Bài Diễn giải Đề bài Độc lập

- **Thành viên:** **Hân**
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Ai sử dụng hệ thống và họ cần làm gì?
- **Quản lý vận hành:** Cấu hình nhiều chương trình khuyến mãi (giảm theo phần trăm có trần giảm tối đa, ưu đãi khách hàng VIP đạt ngưỡng giá trị đơn) và nhiều biểu phí vận chuyển (giao hỏa tốc, phụ phí theo bậc số lượng hàng), đồng thời xuất báo cáo tồn kho/doanh thu theo nhiều định dạng khác nhau mà quy trình tổng hợp luôn thống nhất.
- **Nhân viên xử lý đơn:** Áp dụng đúng chính sách khuyến mãi và phí vận chuyển vào đơn hàng hiện hành mà không phải chỉnh sửa quy trình tính tổng tiền mỗi khi doanh nghiệp tung chương trình mới.

## 2. Những điều "Không bao giờ được phép sai" (Ràng buộc & Bất biến nghiệp vụ)
1. Giá trị giảm giá khuyến mãi luôn không âm và **không bao giờ vượt quá** tổng tiền hàng ban đầu (đơn hàng không được có tiền hàng âm).
2. Phí vận chuyển luôn không âm và luôn được cộng sau khi đã áp dụng khuyến mãi (tách bạch với tiền hàng trước giảm).
3. Mức phần trăm giảm giá phải nằm trong khoảng hợp lệ (1% đến 90%), trần giảm tối đa và ngưỡng đơn hàng VIP phải dương; không chấp nhận mã quy tắc rỗng hoặc số lượng/tổng tiền âm.
4. Quy trình xuất báo cáo vận hành luôn đi đủ 3 bước theo đúng thứ tự cố định: **Thu thập & kiểm tra dữ liệu → Định dạng nội dung → Kết xuất bản báo cáo hoàn chỉnh**; không được xuất báo cáo không có tiêu đề hoặc khoảng thời gian đảo ngược (`từ ngày > đến ngày`).
5. Doanh thu hợp lệ trong báo cáo **không bao giờ** tính cả các đơn đã bị hủy hoặc đã hết hạn giữ chỗ.

## 3. Các tình huống biên (Edge cases) & Chuyển giao/Biến thiên đáng chú ý
- Đơn có giá trị rất lớn khiến phần trăm giảm vượt trần giảm tối đa → phải cắt đúng tại mức trần.
- Đơn đạt sát ngưỡng VIP (`tổng tiền = ngưỡng - 1` so với `tổng tiền = ngưỡng`) hoặc sát bậc số lượng phụ phí vận chuyển (`số món = ngưỡng` so với `số món = ngưỡng + 1`).
- Tên sản phẩm hoặc tiêu đề báo cáo chứa dấu phẩy `,`, dấu ngoặc kép `"` hoặc ký tự `|` → bản xuất dạng bảng không được vỡ cột hay sai định dạng.
- Khi thay đổi ngôn ngữ cài đặt (mô phỏng sang Python), quy tắc tiền tệ khác đơn vị, số tiền âm hoặc kiểu dữ liệu sai (như giá trị đúng/sai truyền vào chỗ số nguyên) vẫn phải bị từ chối giống hệt bản gốc.

## 4. Tập trách nhiệm ứng viên (Candidate Responsibilities)
- **Nhóm tính khuyến mãi có biến thể:** Tính số tiền được giảm hợp lệ theo từng chương trình kinh doanh mà không can thiệp vào dữ liệu đơn hàng.
- **Nhóm tính phí vận chuyển có biến thể:** Tính phí giao hàng dựa trên giá trị đơn sau giảm và tổng số lượng món hàng.
- **Nhóm kết xuất báo cáo vận hành:** Thu thập số liệu tổng hợp tồn kho/doanh thu trong khoảng thời gian yêu cầu và xuất ra nhiều định dạng khác nhau theo cùng một khung chuẩn.
- **Nhóm đối chiếu hợp đồng đa ngôn ngữ:** Đảm bảo các quy tắc giá trị tiền tệ và tính giá đơn hàng giữ nguyên hành vi khi chạy trên môi trường Python.
