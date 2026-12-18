# D1 Cá nhân (DSA) — Bài Đọc-hiểu Đề bài Độc lập

- **Thành viên:** Đạt
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Bài toán Lưu trữ & Truy vấn Cốt lõi (Records-and-Decision Engine)
- Hệ thống quản lý danh mục sản phẩm, đơn hàng và luồng sự kiện biến động kho liên tục phát sinh ở quy mô lớn từ **10.000** đến **100.000+ bản ghi** theo thời gian vận hành.
- Các câu hỏi vận hành chính mà hệ thống phải trả lời nhanh trong bộ nhớ chính (không đẩy sang tệp lưu trữ ngoài):
  - Tra cứu tức thời một sản phẩm hoặc đơn hàng theo mã định danh chính xác.
  - Luôn rút nhanh được đơn hàng có mức ưu tiên cao nhất để xử lý, đồng thời cho phép hủy hoặc thay đổi mức ưu tiên theo mã đơn bất kỳ.
  - Lọc danh sách sản phẩm theo khoảng giá hoặc đơn hàng theo khoảng thời gian và tính nhanh tổng doanh thu trong đoạn thời gian bất kỳ.
  - Gợi ý tức thời tối đa $K$ mã sản phẩm khớp vài ký tự đầu người dùng đang gõ.
  - Ghi nhận liên tục hàng chục nghìn đến hàng trăm nghìn lượt biến động kho nhưng chỉ cần giữ lại đúng **$K$ biến động gần nhất** trong vùng nhớ cố định để kiểm toán tức thời theo thứ tự thời gian (từ cũ nhất đến mới nhất hoặc ngược lại).

## 2. Mô hình hóa Input / Output / Ràng buộc & Trường hợp biên (Edge Cases)
- **Input:**
  - Bộ dữ liệu giả lập có thể tái lập (cùng hạt giống) ở các mốc 10.000, 50.000 và 100.000+ bản ghi sản phẩm, đơn hàng và luồng sự kiện biến động kho (`mã sự kiện`, `dấu thời gian`, `mã SKU`, `số lượng thay đổi`, `lý do`).
  - Tham số dung lượng tối đa $K \ge 1$ của cửa sổ nhật ký biến động kho gần nhất.
- **Output:**
  - Ghi nhận mỗi biến động mới với chi phí hằng số bất chấp tổng số sự kiện tích lũy lên tới 100.000+.
  - Truy xuất ngay biến động cũ nhất hiện còn trong cửa sổ, biến động mới nhất, biến động ở vị trí logic thứ $i$, hoặc trích xuất toàn bộ danh sách tối đa $K$ biến động gần nhất theo đúng trình tự thời gian.
- **Ràng buộc:**
  - Dung lượng bộ nhớ của cửa sổ nhật ký phải bị chặn cứng theo $K$, không được phình to vô hạn theo tổng số sự kiện $N$ đã đi qua.
  - Tệp lưu trữ chỉ dùng để nạp dữ liệu khi khởi động và ghi xuống khi kết thúc; không được thực hiện quét tệp hay lọc trên đĩa để trả lời truy vấn.
  - Mọi thành phần quản lý bộ nhớ động thủ công phải tự sao chép sâu, di chuyển an toàn và thu hồi sạch bộ nhớ khi hủy.
- **Trường hợp biên ($\ge 5$):**
  1. Khởi tạo cửa sổ với dung lượng $K = 0$ (phải từ chối ngay lập tức).
  2. Khởi tạo cửa sổ với dung lượng $K = 1$ (mỗi phần tử mới từ lượt thứ 2 trở đi ghi đè ngay phần tử duy nhất đang có).
  3. Đọc phần tử cũ nhất, mới nhất hoặc lấy phần tử ra khi cửa sổ đang rỗng (phải từ chối an toàn, không truy cập bộ nhớ ngoài biên).
  4. Truy cập theo chỉ số logic vượt quá số phần tử hiện có trong cửa sổ (kể cả khi chỉ số nhỏ hơn $K$).
  5. Dòng sự kiện vượt xa $K$ (ví dụ 100.000 sự kiện đi qua cửa sổ $K = 500$): số lượng phần tử giữ lại phải luôn bằng đúng $K$, phần tử cũ nhất và mới nhất phải khớp chính xác sau hàng trăm vòng quay.

## 3. Các Thao tác Thường xuyên & Xung đột Hiệu năng Tiềm ẩn
- **Thao tác thường xuyên:** Ghi liên tục các sự kiện biến động kho vào cửa sổ $K$ lượt gần nhất (ghi rất nhiều, đọc kiểm toán theo nhu cầu), tra cứu sản phẩm/đơn theo mã, rút đơn ưu tiên cao nhất và gợi ý mã sản phẩm.
- **Xung đột hiệu năng tiềm ẩn:**
  - Nếu dùng danh sách tuần tự thông thường để giữ $K$ phần tử gần nhất và mỗi lần đầy lại xóa phần tử ở đầu để dồn toàn bộ các phần tử còn lại sang trái, thì mỗi lượt ghi tốn thời gian tỷ lệ với $K$ — khi chạy 100.000 sự kiện với $K = 500$, tổng chi phí dịch chuyển phình lên hàng chục triệu thao tác sao chép.
  - Trong điều phối đơn hàng, vừa cần rút đơn có độ ưu tiên cực trị vừa cần tìm và cập nhật ưu tiên theo một mã đơn bất kỳ tạo ra xung đột truy cập trực tiếp giữa thứ tự ưu tiên và tra cứu ngẫu nhiên theo mã.
