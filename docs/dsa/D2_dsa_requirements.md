# D2 — Tài liệu Yêu cầu & Mô hình hóa Bài toán (DSA)

> **Học phần:** Cấu trúc Dữ liệu & Giải thuật (`DASA230179`)  
> **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử *(Đã được giảng viên Bao Vu Dinh phê duyệt)*  
> **Biên tập chính:** Đặng Thành Được (`itsD4C`) — tổng hợp từ 5 bản D1 cá nhân và thống nhất nhóm (**Hào, Được, Hân, Long, Đạt**).  
> **Lưu ý:** Tài liệu này chỉ mô tả bài toán, Input/Output, ràng buộc, trường hợp biên, quy mô dữ liệu và xung đột hiệu năng bằng ngôn ngữ nghiệp vụ; **tuyệt đối không** nêu tên cấu trúc dữ liệu hay giải thuật trước bước phân tích D3.

---

## 1. Bối cảnh & Ràng buộc Phạm vi

### 1.1 Bài toán Records-and-Decision Engine
Hệ thống lưu trữ và cập nhật liên tục tập bản ghi sản phẩm (SKU, tên, giá, tồn kho, lượng giữ chỗ) và tập bản ghi đơn hàng (mã đơn, thời điểm tạo, hạn giao, mức độ ưu tiên, tổng tiền, trạng thái) tăng trưởng theo thời gian, nhằm trả lời nhanh các câu hỏi vận hành phục vụ ra quyết định trong kho hàng thương mại điện tử.

### 1.2 Quy mô Thực nghiệm & Tách tầng Lưu trữ
- **Quy mô dữ liệu:** Mặc định thử nghiệm trên dữ liệu giả lập ở ít nhất 2 mốc quy mô cách nhau tối thiểu $10\times$, dự kiến **10.000** và **100.000** bản ghi sản phẩm/đơn hàng *(sẽ xác nhận chính thức với giảng viên tại mốc Ngày 12)*.
- **Ranh giới tầng lưu trữ:** Bộ đọc/ghi tệp bên ngoài chỉ nạp toàn bộ bản ghi lúc khởi động và ghi ra tệp khi lưu; **cấm** dùng cơ chế truy vấn của cơ sở dữ liệu hay quét tệp trực tiếp để lọc, tìm kiếm hay sắp xếp thay cho bộ xử lý trung tâm.
- **Giới hạn kiến thức (Chương 1–16):** Toàn bộ yêu cầu chỉ xoay quanh quản lý bản ghi, tìm kiếm, sắp xếp, ưu tiên, lọc khoảng và thống kê tại một kho. **Cấm tuyệt đối** bổ sung bài toán mạng lưới, tìm đường đi giao hàng ngắn nhất, lập lịch tối ưu hay phân cụm đồ thị.

---

## 2. Hai Yêu cầu Bắt buộc Chung (`MC1` & `MC2`)

| Mã | Tên yêu cầu | Input | Output kỳ vọng | Ràng buộc & Trường hợp biên |
| :-: | :--- | :--- | :--- | :--- |
| **MC1** | **Tra cứu chính xác ở quy mô lớn** *(Được)* | Mã SKU sản phẩm (hoặc mã `OrderId` đơn hàng) cần tìm trong tập 10.000 → 100.000+ bản ghi. | Bản ghi đầy đủ tương ứng (tồn kho, giá, trạng thái) hoặc thông báo không tồn tại. | Phải nhanh hơn rõ rệt so với việc duyệt lần lượt từng bản ghi; xử lý đúng khi kho rỗng, khóa không tồn tại, khóa bị xóa rồi chèn lại, hoặc chuẩn hóa chữ hoa/thường trước khi tra. |
| **MC2a** | **Điều phối đơn hàng theo mức ưu tiên cực trị** *(Hào)* | Luồng đơn hàng đến liên tục có mức độ khẩn cấp/hạn giao khác nhau, kèm lệnh lấy đơn cần xử lý tiếp theo. | Đơn hàng có độ ưu tiên cao nhất hiện hành (loại khỏi hàng chờ sau khi lấy đi). | Xử lý đúng khi hàng chờ rỗng, chỉ có 1 đơn, hoặc nhiều đơn có cùng mức ưu tiên. |
| **MC2b** | **Truy xuất theo thứ tự & lọc theo khoảng giá trị** *(Hân)* | Khoảng giá `[min_price, max_price]` đối với sản phẩm hoặc khoảng thời gian `[t1, t2]` đối với đơn hàng; hỗ trợ sắp xếp hàng loạt khi nạp dữ liệu. | Danh sách các bản ghi có giá trị rơi vào trong khoảng yêu cầu theo đúng thứ tự. | Xử lý đúng khi `min > max` (trả về rỗng), khoảng không chứa bản ghi nào, biên đóng trùng nhiều phần tử bằng nhau, hoặc toàn bộ tập dữ liệu đều thỏa. |

---

## 3. Năm Yêu cầu Tự lựa chọn (`SR1`–`SR5`) & Chủ sở hữu

*(Khác biệt hoàn toàn với MC1/MC2 và có chủ sở hữu rõ ràng cho từng thành viên.)*

| Mã | Chủ sở hữu | Mô tả bài toán & Input / Output | Lý do người dùng cần & Khác biệt với MC1–MC2 |
| :-: | :---: | :--- | :--- |
| **SR1** | **Hào** | **Hoàn tác / làm lại lịch sử thao tác quản trị:**<br>• *Input:* Chuỗi thao tác điều chỉnh kho/giá và các lệnh Hoàn tác (Undo) / Làm lại (Redo).<br>• *Output:* Khôi phục trạng thái trước đó (hoặc áp dụng lại thao tác vừa hoàn tác) nếu không vi phạm ràng buộc tồn kho hiện tại; xóa nhánh làm lại cũ khi có thao tác mới xen vào. | Nhân viên kho dễ nhầm lẫn khi chỉnh sửa số lượng/giá số lượng lớn. Khác MC1/MC2 ở chỗ thao tác theo thứ tự đảo ngược gần nhất chứ không theo khóa định danh hay mức ưu tiên. |
| **SR2** | **Được** | **Đối soát chống trùng lặp & đếm tần suất lô nhập hàng quy mô lớn (chế độ Skip-and-Report):**<br>• *Input:* Lô dữ liệu nhập hàng chứa 10.000 đến 100.000+ dòng sản phẩm đối tác gửi lên.<br>• *Output:* Nạp các dòng hợp lệ lần đầu xuất hiện vào kho hiện có; bỏ qua riêng lẻ từng dòng sai dữ liệu hoặc trùng mã SKU (trùng ngay trong lô hoặc trùng sản phẩm đã có sẵn trong kho); xuất báo cáo gồm số dòng nạp thành công, số dòng trùng/lỗi và danh sách các mã SKU bị lặp lại kèm số lần xuất hiện để kiểm tra bất thường. | Trong thực tế nhập lô lớn, chỉ 1 dòng trùng không nên làm mất công nạp cả tệp, nhưng cần cô lập và đếm tần suất trùng ở quy mô 100k dòng trong tích tắc mà không thể quét đối chiếu từng cặp. |
| **SR3** | **Hân** | **Truy vấn nhanh tổng doanh thu trong bất kỳ khoảng ngày nào:**<br>• *Input:* Chuỗi các mốc ngày đã tổng hợp doanh thu hợp lệ và nhiều truy vấn `[t1, t2]` liên tiếp.<br>• *Output:* Tổng doanh thu chính xác trong đoạn `[t1, t2]` cho từng báo cáo vận hành. | Quản lý liên tục kiểm tra doanh thu nhiều cửa sổ thời gian khác nhau (7 ngày, 30 ngày, quý) mà không muốn cộng lại từ đầu toàn bộ đơn hàng mỗi lần hỏi. |
| **SR4** | **Long** | **Tìm kiếm gợi ý tức thời theo tiền tố tên/mã sản phẩm:**<br>• *Input:* Chuỗi ký tự tiền tố `prefix` và giới hạn số lượng $K$ gợi ý.<br>• *Output:* Tối đa $K$ sản phẩm có tên/mã bắt đầu bằng `prefix` xếp theo thứ tự từ điển; hỗ trợ thêm/xóa sản phẩm an toàn. | Khác hoàn toàn tra cứu khớp chính xác `MC1`: nhân viên không nhớ hết mã dài chỉ gõ vài ký tự đầu. Cần xử lý trường hợp `prefix` rỗng, không có kết quả, hoặc xóa một mã nhưng giữ nguyên các mã có chung phần đầu. |
| **SR5** | **Đạt** | **Lưu vết cửa sổ cố định $K$ biến động kho gần nhất:**<br>• *Input:* Dòng sự kiện nhập/xuất kho liên tục và tham số sức chứa cố định $K$.<br>• *Output:* Danh sách đúng $K$ biến động gần nhất theo trình tự thời gian; khi đầy $K$ mục, biến động mới nhất tự động thay thế biến động cũ nhất. | Giúp kiểm toán nhanh các biến động mới nhất với bộ nhớ giới hạn hằng số. *Khác hoàn toàn bài toán bộ nhớ đệm ưu tiên mục vừa truy cập lại* (vì ở đây chỉ ghi nhận theo thời gian phát sinh, không đảo vị trí khi đọc lại). |

---

## 4. Cặp Yêu cầu Xung đột Thật (DSA Mục 5.4)

- **Mô tả xung đột trong lĩnh vực Kho & Đơn hàng TMĐT:**
  - **Vế A (Điều phối theo cực trị ưu tiên):** Nhân viên đóng gói liên tục yêu cầu *"Lấy ra ngay đơn hàng có mức ưu tiên xử lý cao nhất hiện tại"*.
  - **Vế B (Cập nhật / Hủy ngẫu nhiên theo mã định danh):** Bộ phận chăm sóc khách hàng thường xuyên yêu cầu *"Hủy ngay đơn hàng có mã `ORD-XXXXX` đang nằm chờ"* hoặc *"Nâng đơn `ORD-XXXXX` lên giao hỏa tốc"* ngay giữa hàng chục nghìn đơn đang chờ trong hàng đợi.
- **Tại sao hai vế xung đột nhau:**
  - Cách tổ chức dữ liệu cho phép lấy cực trị nhanh (theo thứ tự ưu tiên) lại không biết vị trí hiện tại của một mã đơn bất kỳ nên phải rà soát toàn bộ khi muốn hủy hoặc đổi độ ưu tiên.
  - Ngược lại, cách tổ chức dữ liệu cho phép tìm ngay theo mã đơn lại không duy trì được trật tự để rút ra phần tử lớn nhất/nhỏ nhất liên tục.
- **Cam kết giải pháp (sẽ phân tích chi tiết ở D3):** Không dùng lại ví dụ bộ nhớ đệm của Chương 16; nhóm sẽ thiết kế giải pháp giữ đồng bộ giữa khả năng tra cứu vị trí theo mã đơn và khả năng duy trì cực trị ưu tiên (do **Hào** chủ trì thiết kế & cài đặt, phối hợp cùng cơ chế tra cứu khóa của **Được**).

---

## 5. Xác nhận Thống nhất Nhóm (5 Thành viên)

> *(Ghi chú cộng tác: Hào và Hân dùng chung tài khoản GitHub khi thao tác repo, nhưng mọi yêu cầu đều có chủ sở hữu cá nhân độc lập.)*

- [x] **Hào** *(MC2a, SR1, Cặp xung đột)*: Đã đối chiếu phạm vi và yêu cầu xung đột.
- [x] **Được** *(Biên tập chính D2 — MC1, SR2)*: Đã mô hình hóa Input/Output/Ràng buộc và rà soát không nhắc tên CTDL.
- [ ] **Hân** *(MC2b, SR3)*: Đã đối chiếu phần lọc khoảng, sắp xếp nạp hàng loạt và tổng doanh thu đoạn.
- [x] **Long** *(SR4)*: Đã đối chiếu phần gợi ý tiền tố và edge cases.
- [x] **Đạt** *(SR5)*: Đã đối chiếu phần cửa sổ $K$ biến động gần nhất và quy mô dữ liệu giả lập.
