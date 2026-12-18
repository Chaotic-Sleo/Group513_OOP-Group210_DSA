# Phần đóng góp `SR4` & Rà soát Edge Cases vào `docs/dsa/D2_dsa_requirements.md` (Long)

## 1. Đặc tả Yêu cầu Tự lựa chọn `SR4` (Chủ sở hữu: Long)

- **Tên yêu cầu:** Tìm kiếm gợi ý tức thời theo tiền tố tên/mã sản phẩm.
- **Mô hình Input / Output:**
  - *Input:* Tập mã sản phẩm chuẩn hóa (tăng trưởng lên đến 100.000+ bản ghi), chuỗi tiền tố `prefix` (không phân biệt hoa/thường), và giới hạn `k` số lượng gợi ý mong muốn.
  - *Output:* Danh sách tối đa `k` mã sản phẩm khớp tiền tố xếp theo thứ tự từ điển, tổng số sản phẩm đang khớp tiền tố đó, và trạng thái thành công khi thêm/xóa một mã sản phẩm.
- **Ràng buộc:**
  - Không làm mất hoặc sai lệch các mã còn lại khi xóa một mã có chung phần đầu với mã khác.
  - Chặn thêm trùng làm tăng sai số lượng đếm theo tiền tố; từ chối mã rỗng hoặc chứa ký tự không hợp lệ.
  - Thời gian trả lời truy vấn gợi ý phụ thuộc chủ yếu vào độ dài tiền tố và số kết quả cần lấy, không suy giảm tuyến tính khi tổng số bản ghi tăng gấp $10\times$.

---

## 2. Bảng Trường hợp Biên (Edge Cases) cho `SR4`

| STT | Tình huống biên (Edge Case) | Điều kiện đầu vào | Hành vi bắt buộc của hệ thống |
| :-: | :--- | :--- | :--- |
| 1 | Tập sản phẩm đang **rỗng** | `size == 0` | Mọi truy vấn gợi ý/kiểm tra trả về rỗng hoặc không tồn tại; thao tác xóa trả về thất bại an toàn. |
| 2 | Tiền tố tìm kiếm là **chuỗi rỗng** | `prefix = ""` | Trả về tối đa `k` mã nhỏ nhất theo thứ tự từ điển; bộ đếm tiền tố trả về tổng số mã hiện có. |
| 3 | Giới hạn gợi ý **bằng 0** hoặc **nhỏ hơn 0** | `k == 0` hoặc `k < 0` | Trả về danh sách rỗng khi `k == 0`; từ chối báo lỗi đầu vào không hợp lệ khi `k < 0`. |
| 4 | Không có mã nào khớp tiền tố hoặc số mã khớp **ít hơn `k`** | Số khớp $< k$ hoặc bằng $0$ | Trả về toàn bộ các mã khớp thực có (hoặc rỗng nếu không có), không báo lỗi. |
| 5 | Xóa một mã **là phần đầu của mã khác** (vd: xóa `LAP` khi có `LAP-01`) | Mã ngắn hơn thuộc tiền tố của mã dài | Chỉ đánh dấu bỏ mã ngắn, giữ nguyên hoàn toàn các mã dài hơn và cập nhật đúng bộ đếm tiền tố. |
| 6 | Chèn trùng mã đã tồn tại (kể cả khác hoa/thường như `lap-01` vs `LAP-01`) | Chuẩn hóa ra cùng một mã | Trả về thất bại (không thêm trùng) và không tăng bộ đếm tiền tố thêm lần nữa. |
| 7 | Mã hoặc tiền tố chứa **ký tự ngoài bảng cho phép** (dấu cách, `@`, `#`) | Ký tự không hợp lệ | Từ chối ngay khi thêm mới; trả về rỗng / không tìm thấy khi truy vấn mà không gây lỗi bộ nhớ. |
