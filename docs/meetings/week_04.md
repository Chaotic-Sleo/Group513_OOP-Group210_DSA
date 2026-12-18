# Biên bản Họp nhóm Tuần 4 (Hợp nhất D1 → Chốt D2_OOP)

- **Thời gian:** Tuần 4 (Họp online 40 phút — diễn ra **SAU** khi cả 5 thành viên hoàn tất bản D1 cá nhân độc lập)
- **Thư ký ghi biên bản:** Đạt
- **Thành viên tham dự:** Hào (Lead), Được, Hân, Long, Đạt (đủ 5/5)

## 1. Kiểm tra mốc D1 Cá nhân (OOP)
- Xác nhận nguyên tắc liêm chính: mỗi thành viên hoàn thành bản `D1_<Ten>.md` độc lập ($\le 1$ trang, thuần ngôn ngữ nghiệp vụ, không chứa tên class/pattern/CTDL) trước giờ họp.
- So sánh chéo các góc nhìn độc lập giúp phát hiện thêm nhiều trường hợp biên thực tế:
  - Giữ chỗ hàng hết hạn đúng mốc 15 phút (14p59s chưa trả, 15p00s phải giải phóng ngay).
  - Xử lý ngoại lệ khi ghi file lưu trữ hoặc file nhật ký kiểm toán đang mở.
  - Đơn hàng chuyển giả sang chính trạng thái hiện tại, tồn kho giảm đúng bằng 0 hoặc đúng bằng ngưỡng an toàn.

## 2. Thống nhất ranh giới Domain & Hợp nhất `D2_OOP`
1. **Khóa danh sách 3 yêu cầu bắt buộc OOP (`MC1`–`MC3`)** bằng ngôn ngữ khách hàng:
   - `MC1`: Tồn kho không âm (`vật lý >= giữ chỗ >= 0`), đơn hàng đi đúng trình tự trạng thái và khóa cứng khi đã giao/hủy, giá trị tiền tệ nhất quán đơn vị.
   - `MC2`: Chuyển giao quyền giữ chỗ rõ ràng theo vòng đời đơn hàng + tự động đóng/giải phóng tệp lưu trữ và tệp nhật ký kiểm toán kể cả khi gặp sự cố.
   - `MC3`: Quy tắc khuyến mãi và phí vận chuyển đa biến thể, cho phép bổ sung quy tắc mới trong tương lai mà không sửa luồng tính tổng đơn hàng.
2. **Xác nhận 5 yêu cầu tự chọn (`SR1`–`SR5`) khác biệt rõ với `MC1`–`MC3`:**
   - `SR1` (Hào): Hoàn tác/làm lại thao tác quản trị an toàn.
   - `SR2` (Được): Chuẩn hóa đơn vị giá trị & đối soát chống trùng lặp lô nhập lớn.
   - `SR3` (Hân): Xuất báo cáo vận hành đa định dạng theo 3 bước chuẩn & xem doanh thu theo khoảng ngày.
   - `SR4` (Long): Gợi ý sản phẩm theo tiền tố & thông báo tự động khi chạm ngưỡng nghiệp vụ.
   - `SR5` (Đạt): Theo dõi nhật ký $K$ biến động kho gần nhất có giới hạn dung lượng & khởi tạo quy tắc tính phí/khuyến mãi từ tệp cấu hình.
3. **Liệt kê phụ thuộc bên ngoài (Đạt phụ trách):** Đồng hồ hệ thống, tệp lưu trữ dữ liệu, tệp nhật ký kiểm toán và kênh gửi thông báo đều phải tách biệt khỏi quy tắc nghiệp vụ cốt lõi để dễ thay thế khi kiểm thử tự động.

## 3. Hành động tiếp theo (Tuần 4 → Tuần 5)
- **Được:** Biên tập bản gộp chính `docs/oop/D2_oop_requirements.md` từ các phần đóng góp `MC1`–`MC3` & `SR1`–`SR5`.
- **Đạt:** Hoàn tất phần đóng góp `SR5` (`docs/oop/D2_gop_SR5_dat.md`, `docs/dsa/D2_gop_SR5_dat.md`) và chuẩn bị thiết kế các interface biên tầng hạ tầng (`IClock`, `IPersistence`, `IAuditLogger`).
- **Cả nhóm:** Chuẩn bị chốt `D1_DSA` & `D2_DSA` cho mốc Tuần 5 (DSA Ngày 5).
