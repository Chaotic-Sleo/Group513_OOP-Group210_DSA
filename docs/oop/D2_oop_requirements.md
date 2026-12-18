# D2 — Tài liệu Yêu cầu & Bài toán Hệ thống (OOP)

> **Học phần:** Lập trình Hướng đối tượng (`OOPR230279`)  
> **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử *(Đã được giảng viên Bao Vu Dinh phê duyệt)*  
> **Biên tập chính:** Đặng Thành Được (`itsD4C`) — tổng hợp từ 5 bản D1 cá nhân và thống nhất nhóm (**Hào, Được, Hân, Long, Đạt**).  
> **Lưu ý:** Tài liệu này mô tả thuần túy người dùng, quy trình nghiệp vụ, bất biến và kịch bản sử dụng; chưa đề cập tên lớp, quan hệ thiết kế hay cấu trúc dữ liệu.

---

## 1. Xác nhận Lĩnh vực & Phạm vi Nghiệp vụ

### 1.1 Mục tiêu bài toán
Xây dựng hệ thống lõi quản lý tồn kho sản phẩm và xử lý vòng đời đơn hàng thương mại điện tử, bảo đảm dữ liệu tiền tệ, số lượng tồn kho, giữ chỗ và trạng thái đơn hàng luôn hợp lệ trong mọi tình huống sử dụng — kể cả khi người dùng nhập sai dữ liệu, thao tác sai trình tự, thay đổi chính sách kinh doanh hoặc phát sinh lỗi đọc/ghi tệp.

### 1.2 Giới hạn phạm vi (Ngoài phạm vi)
- **Không** xây dựng giao diện đồ họa (desktop GUI framework hay ứng dụng web tương tác chính); giao diện dòng lệnh rõ ràng là đủ.
- **Không** sử dụng hệ quản trị cơ sở dữ liệu quan hệ hay công cụ ánh xạ cơ sở dữ liệu; chỉ dùng tệp văn bản/bảng tính đơn giản để nạp và lưu trạng thái.
- **Không** xây dựng định tuyến giao hàng, tối ưu quãng đường vận chuyển, đa luồng hay kết nối mạng.

---

## 2. Đối tượng Sử dụng & Kịch bản Nghiệp vụ Chính

| Vai trò | Nhu cầu sử dụng chính |
| :--- | :--- |
| **Nhân viên kho** | Nhập mới sản phẩm, cập nhật giá bán, nhập bổ sung hàng, nhập lô hàng loạt kèm kiểm tra trùng lặp, xem lại $K$ biến động kho gần nhất, hoàn tác/làm lại các thao tác điều chỉnh kho. |
| **Nhân viên xử lý đơn** | Tìm nhanh sản phẩm theo mã hoặc vài ký tự đầu của tên/mã; tạo đơn hàng; giữ chỗ tồn kho tạm thời cho đơn; xác nhận, đóng gói, giao hàng hoặc hủy đơn; xử lý trước các đơn có độ ưu tiên cao. |
| **Quản lý vận hành** | Thiết lập chính sách khuyến mãi và phí vận chuyển (kể cả nạp từ cấu hình); xuất báo cáo vận hành theo nhiều định dạng; nhận cảnh báo tự động khi hàng xuống dưới ngưỡng an toàn hoặc đơn chuyển trạng thái quan trọng. |

---

## 3. Các Yêu cầu Bắt buộc Chung (MC1–MC3)

### 3.1 MC1 — Đối tượng luôn hợp lệ (Bất biến nghiệp vụ)
1. **Bất biến sản phẩm & tồn kho:**
   - Số lượng tồn kho vật lý và số lượng đang giữ chỗ không bao giờ âm; luôn thỏa: $\text{tồn kho vật lý} \ge \text{lượng giữ chỗ} \ge 0$, và $\text{lượng khả dụng} = \text{tồn kho vật lý} - \text{lượng giữ chỗ}$.
   - Không cho phép giữ chỗ hoặc xuất kho vượt quá lượng khả dụng; không cho phép giải phóng hoặc xác nhận xuất vượt quá lượng đang giữ chỗ.
   - Không được phép xóa một sản phẩm khỏi kho nếu sản phẩm đó đang còn phiếu giữ chỗ hoạt động.
2. **Bất biến giá trị nghiệp vụ (Tiền tệ, Mã SKU, Số lượng):**
   - Số tiền không bao giờ âm (tính bằng đơn vị nguyên nhỏ nhất để tránh sai số làm tròn) và luôn đi kèm đơn vị tiền tệ xác định (`VND` hoặc `USD`). Cấm cộng, trừ hoặc so sánh thứ tự hai khoản tiền khác đơn vị tiền tệ.
   - Mã sản phẩm (`SKU`) không được rỗng, tự chuẩn hóa cắt khoảng trắng đầu/cuối và viết hoa đồng nhất, không chứa khoảng trắng bên trong hoặc ký tự đặc biệt ngoài chữ, số, `-`, `_`.
   - Số lượng hàng hóa luôn nguyên không âm; các thao tác nhập thêm hoặc giữ chỗ phải yêu cầu số lượng dương.
3. **Bất biến trạng thái đơn hàng:**
   - Đơn hàng chỉ được đi theo trình tự hợp lệ: `Nháp → Đã xác nhận → Đã đóng gói → Đã gửi hàng → Đã giao` (hoặc chuyển sang `Đã hủy` trước khi đã gửi hàng).
   - Một đơn hàng đã `Đã gửi hàng`, `Đã giao` hoặc `Đã hủy` trở thành bất biến: mọi thao tác thêm/sửa mặt hàng, đổi giá hay đổi trạng thái đều phải bị từ chối an toàn, giữ nguyên trạng thái trước đó.

### 3.2 MC2 — Vòng đời, Sở hữu tường minh & Quản lý Tài nguyên ngoài bộ nhớ
1. **Vòng đời giữ chỗ tồn kho:**
   - Khi đơn hàng được xác nhận, hệ thống tạo một phiếu giữ chỗ gắn với sản phẩm tương ứng trong kho; nhiều thành phần (đơn hàng, bộ theo dõi hết hạn, nhật ký kiểm toán) cùng tham chiếu tới thông tin giữ chỗ/sản phẩm nhưng quyền kiểm soát duy nhất phải tường minh.
   - Phiếu giữ chỗ có thời hạn hiệu lực (ví dụ 15 phút); nếu đơn hoàn tất xuất kho thì phần giữ chỗ được khấu trừ dứt điểm khỏi tồn kho vật lý; nếu đơn bị hủy hoặc quá hạn theo đồng hồ hệ thống thì lượng giữ chỗ phải được trả về khả dụng và phiếu giữ chỗ bị hủy bỏ sạch sẽ, không để tham chiếu mồ côi.
2. **Tài nguyên ngoài bộ nhớ:**
   - Các thao tác đọc/ghi tệp dữ liệu kho và ghi tệp nhật ký kiểm toán phải tự động đóng tệp đúng thời điểm khi hoàn tất hoặc khi xảy ra ngoại lệ giữa chừng, không làm rò rỉ tài nguyên hệ điều hành.

### 3.3 MC3 — Hành vi nhiều biến thể dễ mở rộng
- Việc tính **giảm giá khuyến mãi** (ví dụ: giảm theo phần trăm đơn hàng, giảm theo bậc số lượng mua, miễn phí vận chuyển theo ngưỡng giá trị hoặc hạng đơn) và **phí vận chuyển** có nhiều quy tắc khác nhau và khách hàng khẳng định sẽ liên tục bổ sung quy tắc mới trong tương lai.
- Khi bổ sung một quy tắc khuyến mãi hoặc phí vận chuyển mới, quy trình xử lý và tính tổng tiền đơn hàng hiện có **không phải sửa đổi** hay kiểm tra phân loại thủ công từng kiểu quy tắc.

---

## 4. Năm Yêu cầu Tự lựa chọn (`SR1`–`SR5`) & Chủ sở hữu

*(Mở rộng lên 5 yêu cầu tự chọn cho 5 thành viên theo biên bản thống nhất Tuần 3 với giảng viên T-Bao; mỗi thành viên chịu trách nhiệm trọn vẹn từ phân tích đến bảo vệ.)*

| Mã | Chủ sở hữu | Mô tả nghiệp vụ thuần & Lý do người dùng cần | Điểm khác biệt so với MC1–MC3 |
| :-: | :---: | :--- | :--- |
| **SR1** | **Hào** | **Hoàn tác (Undo) và làm lại (Redo) thao tác quản trị kho/đơn hàng:** Nhân viên có thể hoàn tác hoặc khôi phục các thao tác điều chỉnh tồn kho, cập nhật giá hoặc cập nhật đơn gần nhất khi thao tác nhầm. Tuy nhiên, hệ thống phải từ chối hoàn tác nếu việc quay lui đó phá vỡ ràng buộc hợp lệ hiện tại (ví dụ: kho hiện tại đã bị đơn khác giữ chỗ nên không thể hoàn tác giảm tồn kho). | Tập trung vào lịch sử thao tác quản trị có thể quay lui an toàn theo trạng thái hiện hành, khác với vòng đời giữ chỗ tự động của MC2. |
| **SR2** | **Được** | **Chuẩn hóa giá trị nghiệp vụ & đối soát chống trùng lặp lô nhập hàng quy mô lớn (chế độ Không làm sập lô — Skip-and-Report):** Mọi tiền tệ có đơn vị, mã SKU và số lượng đều tuân thủ quy tắc chuẩn hóa và so sánh giá trị nhất quán. Khi nhập một lô hàng nghìn đến hàng trăm nghìn dòng từ đối tác, hệ thống xử lý trọn lô mà không dừng đột ngột ở dòng lỗi đầu tiên: dòng hợp lệ đầu tiên được nạp vào kho, các dòng sai dữ liệu hoặc trùng mã SKU (trùng trong cùng lô hoặc trùng với hàng đã có sẵn trong kho) bị từ chối riêng lẻ, đồng thời trả về báo cáo tổng hợp gồm số dòng nạp thành công, số dòng trùng/lỗi và bảng đếm tần suất các mã SKU xuất hiện nhiều lần để phát hiện bất thường. | Giải quyết bài toán chuẩn hóa giá trị cơ sở và kiểm soát chất lượng nhập liệu theo lô quy mô lớn, tách biệt với máy trạng thái đơn hàng hay chính sách giá. |
| **SR3** | **Hân** | **Xuất báo cáo vận hành đa định dạng theo khung cố định & truy vấn tổng doanh thu theo khoảng thời gian:** Quản lý có thể xuất báo cáo tồn kho/đơn hàng theo nhiều định dạng khác nhau với cùng quy trình 3 bước bất biến (thu thập dữ liệu → định dạng nội dung → kết xuất đầu ra), đồng thời tra nhanh tổng giá trị các đơn hợp lệ trong bất kỳ khoảng ngày `[t1, t2]` nào. | Tập trung vào tổng hợp và trình bày dữ liệu vận hành theo khung thống nhất, khác với tính giá từng đơn (MC3). |
| **SR4** | **Long** | **Gợi ý tìm kiếm sản phẩm tức thời theo tiền tố & thông báo tự động khi chạm ngưỡng nghiệp vụ:** Khi nhân viên gõ vài ký tự đầu của tên hoặc mã SKU, hệ thống gợi ý ngay tối đa $K$ sản phẩm khớp theo thứ tự chữ cái; đồng thời tự động phát cảnh báo tới các bộ phận liên quan ngay khi tồn kho khả dụng xuống dưới ngưỡng an toàn hoặc đơn hàng chuyển trạng thái quan trọng. | Xử lý tìm kiếm mờ đầu chuỗi và cơ chế phát sự kiện tách rời giữa kho và bộ phận nhận tin. |
| **SR5** | **Đạt** | **Theo dõi nhật ký $K$ biến động kho gần nhất có giới hạn dung lượng & nạp chính sách từ cấu hình:** Hệ thống duy trì danh sách tối đa $K$ lượt nhập/xuất kho gần nhất (lượt mới tự động thay thế lượt cũ nhất khi đạt trần $K$) phục vụ kiểm toán nhanh; đồng thời đọc các quy tắc khuyến mãi/phí vận chuyển từ tệp cấu hình để tạo bộ quy tắc tương ứng mà nơi xử lý đơn không cần biết chi tiết khởi tạo. | Cửa sổ lịch sử cố định theo thứ tự thời gian phát sinh và tách rời khâu khởi tạo cấu hình bên ngoài. |

---

## 5. Phụ thuộc Bên ngoài (External Dependencies) bằng Ngôn ngữ Nghiệp vụ

1. **Đồng hồ thời gian:** Hệ thống cần lấy thời gian hiện tại để kiểm tra phiếu giữ chỗ quá hạn 15 phút, lọc đơn hàng theo khoảng ngày và đánh dấu thời điểm biến động kho; trong kiểm thử phải thay thế được bằng đồng hồ giả lập để tua nhanh thời gian mà không phải chờ thật.
2. **Lưu trữ tệp dữ liệu:** Nạp danh mục sản phẩm/đơn hàng khi khởi động và lưu lại khi kết thúc, tách biệt hoàn toàn khỏi logic kiểm tra hợp lệ của kho và đơn.
3. **Nhật ký kiểm toán & Thông báo:** Ghi nhận dấu vết các thao tác quan trọng ra tệp hoặc kênh thông báo, có thể thay bằng bộ ghi/bộ nhận giả lập khi kiểm thử tự động.

---

## 6. Bảng Tình huống Biên (Edge Cases) Tổng hợp

| STT | Kịch bản biên / Cố tình vi phạm | Hành vi kỳ vọng của hệ thống |
| :-: | :--- | :--- |
| 1 | Khởi tạo tiền âm, mã SKU rỗng/chứa khoảng trắng giữa chừng, hoặc số lượng âm | Từ chối ngay tại lúc tạo; không tạo ra giá trị không hợp lệ. |
| 2 | Cộng/trừ hoặc so sánh hai khoản tiền khác đơn vị (`VND` với `USD`) | Từ chối thao tác và giữ nguyên số liệu gốc. |
| 3 | Giữ chỗ đúng bằng toàn bộ lượng khả dụng (`reserved == physical`) rồi giữ thêm 1 | Lần đầu thành công (`available == 0`); lần sau từ chối, không làm âm khả dụng. |
| 4 | Xóa sản phẩm đang còn đơn hàng giữ chỗ hoặc điều chỉnh giảm tồn kho thấp hơn lượng đang giữ | Từ chối thao tác để bảo toàn $physical \ge reserved$. |
| 5 | Sửa mặt hàng hoặc hủy đơn khi đơn đã chuyển sang `Đã gửi hàng` / `Đã giao` | Từ chối thay đổi; đơn vẫn giữ nguyên trạng thái và số tiền ban đầu. |
| 6 | Phiếu giữ chỗ vừa chạm mốc hết hạn theo đồng hồ giả lập | Hệ thống giải phóng đúng lượng giữ chỗ trả lại khả dụng của sản phẩm. |
| 7 | Nhập lô 10.000+ dòng có dòng sai giá/SKU, dòng trùng trong lô và dòng trùng kho hiện có (SR2) | Dòng hợp lệ đầu tiên được nạp; các dòng lỗi/trùng bị bỏ qua có thống kê; báo cáo đủ tần suất SKU trùng. |
| 8 | Xảy ra lỗi ghi tệp giữa chừng khi lưu dữ liệu hoặc ghi nhật ký kiểm toán | Tệp đang mở vẫn được đóng sạch sẽ, không mất dữ liệu cũ do ghi dở. |

---

## 7. Xác nhận Thống nhất Nhóm (5 Thành viên)

> *(Ghi chú cộng tác: Hào và Hân dùng chung tài khoản GitHub khi đẩy mã nguồn/tài liệu, nhưng mỗi cá nhân chịu trách nhiệm rà soát và ký tên độc lập cho yêu cầu được phân công.)*

- [x] **Hào** *(Nhóm trưởng — MC2, SR1)*: Đã đối chiếu D1 cá nhân và xác nhận phạm vi.
- [x] **Được** *(Biên tập chính D2 — MC1, SR2)*: Đã tổng hợp và kiểm tra không lộ thuật ngữ thiết kế.
- [ ] **Hân** *(MC3, SR3)*: Đã đối chiếu phần chính sách đa biến thể, báo cáo và phạm vi dịch Python.
- [x] **Long** *(SR4)*: Đã đối chiếu phần gợi ý tiền tố, thông báo ngưỡng và bảng edge cases.
- [x] **Đạt** *(SR5)*: Đã đối chiếu phần nhật ký $K$ lượt gần nhất và các phụ thuộc bên ngoài.
