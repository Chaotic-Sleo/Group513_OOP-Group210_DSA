# D1 Cá nhân (OOP) — Bài Diễn giải Đề bài Độc lập

- **Thành viên:** Hào
- **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử

## 1. Ai sử dụng hệ thống và họ cần làm gì?
- **Quản lý kho:** Quản trị mặt hàng, chỉnh giá gốc, cấu hình hạn giữ chỗ (mặc định 15 phút), đổi quy định khuyến mãi/vận chuyển, xem báo cáo.
- **Nhân viên kho:** Nhập hàng, xem tồn thực tế/giữ chỗ/khả dụng, đóng gói, xuất kho bàn giao vận chuyển, ghi nhận giao thành công hoặc hoàn hàng, hoàn tác/làm lại thao tác nhầm.
- **Khách hàng / Điều phối đơn:** Đặt mua, thanh toán trong hạn giữ chỗ, theo dõi trạng thái hoặc hủy đơn trước khi xuất kho.

## 2. Những điều "Không bao giờ được phép sai" (Ràng buộc nghiệp vụ)
1. **Cân đối tồn kho:** Luôn giữ `Tồn thực tế >= Đang giữ chỗ >= 0`, `Khả dụng = Tồn thực tế - Đang giữ chỗ`; cấm đặt vượt khả dụng.
2. **Giá & số lượng hợp lệ:** Giá gốc `>= 0đ`, số lượng đặt `> 0`, phí vận chuyển `>= 0đ`, giảm giá tiền hàng không làm tiền hàng âm (chạm sàn `0đ`).
3. **Thứ tự trạng thái đơn:** Chỉ đi theo `Tạo mới -> Giữ chỗ chờ thanh toán -> Đã thanh toán -> Đóng gói -> Đang giao -> Đã giao`; cấm nhảy cóc và phải thanh toán xong mới đóng gói/xuất kho.
4. **Xuất kho & bất biến kết thúc:** Tồn thực tế chỉ trừ khi xuất kho (`Đang giao`), giao thất bại thì hoàn kho. Chỉ hủy trước `Đang giao`, giải phóng giữ chỗ **đúng một lần**. Đơn `Đã giao`/`Đã hủy` là bất biến.
5. **Hoàn tác / làm lại an toàn:** Áp dụng cho thao tác quản trị (nhập hàng, sửa giá/tồn, sửa đơn nháp); từ chối nếu làm khả dụng âm hoặc đụng đơn đã xuất kho/đã giao/đã hủy.

## 3. Các tình huống biên (Edge cases) & Chuyển giao/Biến thiên
- **Tình huống biên:**
  1. *Tranh chấp tồn cuối:* Kho còn 5 món khả dụng, hai đơn liên tiếp đặt 3 món — đơn sau bị từ chối.
  2. *Thanh toán muộn:* Quá hạn giữ chỗ (15 phút) và đã hoàn kho, khách mới thanh toán — từ chối.
  3. *Hủy sai lúc / hủy trùng:* Hủy đơn không tồn tại, hủy khi đã `Đang giao`, hoặc hủy 2 lần (không hoàn kho 2 lần).
  4. *Ưu đãi vượt tiền hàng:* Tiền hàng dừng ở `0đ`, vẫn tính riêng phí vận chuyển `>= 0đ`.
  5. *Hoàn tác đụng giữ chỗ:* Hoàn tác phiếu nhập 10 món nhưng 6 món đang bị đơn khác giữ chỗ — từ chối.
  6. *Tắt đột ngột:* Dữ liệu kho, đơn và nhật ký vận hành không bị mất hay lưu sai lệch.
- **Chuyển giao & biến thiên:** Phiếu giữ chỗ có vòng đời tạm theo đồng hồ thực (tạo khi đặt, chốt khi xuất kho, trả kho khi hết hạn/hủy). Chính sách khuyến mãi tiền hàng và phí vận chuyển (khu vực, khối lượng, ngưỡng miễn phí) đổi liên tục theo mùa, tách khỏi quy trình xử lý đơn.

## 4. Tập trách nhiệm ứng viên (Candidate Responsibilities)
1. **Danh mục & tồn kho:** Quản lý giá gốc, tồn thực tế, giữ chỗ, khả dụng và chống bán vượt tồn.
2. **Giữ chỗ theo thời hạn:** Cấp giữ chỗ tạm, kiểm tra quá hạn và hoàn kho đúng một lần.
3. **Vòng đời đơn hàng:** Kiểm soát chuyển trạng thái, khóa bất biến kết thúc và xuất/hoàn kho.
4. **Khuyến mãi & vận chuyển:** Áp dụng độc lập hai nhóm quy định giá dễ thay đổi theo chiến dịch.
5. **Hoàn tác / làm lại:** Lưu thao tác quản trị và kiểm tra tính hợp lệ trước khi quay lui.
6. **Cảnh báo & báo cáo:** Báo tồn kho thấp và tổng hợp báo cáo tồn kho, doanh thu.
7. **Thời gian, lưu trữ & nhật ký:** Cung cấp đồng hồ, nạp/lưu dữ liệu bền vững và ghi vết biến động.
