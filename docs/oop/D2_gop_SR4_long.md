# Phần đóng góp `SR4` & Rà soát Edge Cases vào `docs/oop/D2_oop_requirements.md` (Long)

## 1. Đặc tả Yêu cầu Tự lựa chọn `SR4` (Chủ sở hữu: Long)

- **Tên yêu cầu:** Gợi ý tìm kiếm sản phẩm tức thời theo tiền tố & thông báo tự động khi chạm ngưỡng nghiệp vụ.
- **Phạm vi OOP trong `SR4` (Thông báo tự động theo sự kiện nghiệp vụ):**
  - **Mô tả người dùng cần gì:** Khi tồn kho khả dụng của một sản phẩm giảm xuống bằng hoặc thấp hơn ngưỡng an toàn do bộ phận thu mua đặt ra, hệ thống phải tự động gửi cảnh báo tới bộ phận phụ trách nhập hàng. Đồng thời, khi đơn hàng chuyển qua các mốc trạng thái quan trọng (Xác nhận, Đang giao, Đã giao, Đã hủy), hệ thống tự động gửi thông báo tới bộ phận vận hành/kiểm toán mà quy trình xử lý kho và đơn hàng cốt lõi không cần tự biết thông báo đó được gửi đi bằng kênh nào (màn hình, tệp nhật ký, hay hộp thư).
  - **Lý do thuyết phục & tính khác biệt:** Khác với `MC1` (chỉ bảo vệ tính đúng đắn nội tại của tồn kho/đơn hàng) và `MC3` (tính giá khuyến mãi/phí vận chuyển), `SR4` giải quyết bài toán **phản ứng liên bộ phận và tách rời kênh thông báo** khỏi nghiệp vụ bán hàng.

---

## 2. Đóng góp Rà soát Điều "Không bao giờ được sai" & Bảng Tình huống Biên (`SR4`)

| STT | Tình huống / Trường hợp biên (Edge Case)                                                          | Điều kiện nghiệp vụ                     | Hành vi bắt buộc của hệ thống                                                                                         |
| :-: | :------------------------------------------------------------------------------------------------ | :-------------------------------------- | :-------------------------------------------------------------------------------------------------------------------- |
| 1   | Tồn kho khả dụng giảm xuống **đúng bằng ngưỡng an toàn**                                          | Tồn khả dụng bằng đúng ngưỡng           | Phải phát cảnh báo nhập hàng ngay (tính là đã chạm ngưỡng).                                                           |
| 2   | Tồn kho khả dụng giảm xuống **0** (hết sạch hàng)                                                 | Tồn khả dụng bằng 0                     | Hợp lệ và phải phát cảnh báo mức khẩn; không được nhầm với lỗi âm kho.                                                |
| 3   | Tồn kho vẫn **lớn hơn ngưỡng 1 đơn vị**                                                           | Tồn khả dụng bằng ngưỡng cộng 1         | Không phát cảnh báo nhằm tránh gửi tin lặp làm phiền bộ phận thu mua.                                                 |
| 4   | Khởi tạo thông báo tồn kho với số lượng **âm** hoặc ngưỡng **nhỏ hơn hay bằng 0**                 | Số lượng âm hoặc ngưỡng không dương     | Từ chối ngay lập tức, không phát thông báo sai.                                                                       |
| 5   | Mã sản phẩm, tên sản phẩm, mã đơn hoặc bộ phận nhận **bị bỏ trống**                               | Tên hoặc mã là chuỗi rỗng               | Từ chối cấu hình/sự kiện không hợp lệ.                                                                                |
| 6   | Đơn hàng chuyển sang **chính trạng thái hiện tại** (vd: Đã xác nhận $\rightarrow$ Đã xác nhận)    | Trạng thái mới trùng trạng thái cũ      | Không phải sự kiện chuyển trạng thái hợp lệ; từ chối phát thông báo.                                                  |
| 7   | Một bộ phận đăng ký nhận cùng một loại sự kiện **nhiều lần**                                      | Đăng ký trùng                           | Hệ thống chặn đăng ký trùng để không gửi thông báo lặp nhiều lần cho cùng một sự kiện.                                |
| 8   | Kênh gửi thông báo gặp sự cố giữa chừng                                                           | Lỗi truyền tải khi đang phát thông báo  | Báo lỗi minh bạch; **không tăng bộ đếm** số thông báo đã gửi thành công.                                              |
| 9   | Có sự kiện xảy ra nhưng **chưa có bộ phận nào đăng ký** theo dõi                                  | Không có người nhận                     | Hệ thống xử lý an toàn, không lỗi, không làm gián đoạn luồng nghiệp vụ chính.                                         |
| 10  | Đơn hàng qua bước trung gian (vd: Đang đóng gói)                                                  | Chế độ chỉ báo mốc quan trọng           | Bộ phận vận hành không bị làm phiền bởi bước trung gian, trong khi bộ phận kiểm toán toàn phần vẫn nhận đủ thông báo. |
