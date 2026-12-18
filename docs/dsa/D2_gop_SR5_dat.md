# Phần đóng góp `SR5` vào `docs/dsa/D2_dsa_requirements.md` (Đạt)

## 1. Đặc tả Yêu cầu Tự lựa chọn `SR5` (Chủ sở hữu: Đạt)

- **Tên yêu cầu:** Theo dõi nhật ký $K$ biến động kho gần nhất có giới hạn dung lượng & sinh dữ liệu quy mô lớn kiểm chứng hiệu năng.
- **Mô hình Input / Output:**
  - *Input:*
    - Dung lượng cửa sổ nhật ký cố định $K \ge 1$.
    - Luồng liên tục $N$ sự kiện biến động kho ($N$ đạt 10.000, 50.000, 100.000+ sự kiện), mỗi sự kiện gồm `(mã sự kiện, dấu thời gian, mã SKU, số lượng thay đổi, lý do)`.
  - *Output:*
    - Sau mỗi lượt ghi mới: trạng thái cho biết có ghi đè lên bản ghi cũ nhất hay không, bảo đảm kích thước luôn $\le K$.
    - Khi truy vấn kiểm toán: trả về phần tử cũ nhất, mới nhất, phần tử ở vị trí logic $i \in [0, \text{size}-1]$, hoặc toàn bộ danh sách tối đa $K$ biến động gần nhất theo thứ tự cũ $\rightarrow$ mới hoặc mới $\rightarrow$ cũ.
- **Ràng buộc kỹ thuật & phạm vi:**
  - Thời gian ghi mỗi sự kiện mới (kể cả khi cửa sổ đã đầy và phải thay thế phần tử cũ nhất) phải là hằng số, không phụ thuộc $K$ hay $N$, và không cấp phát lại bộ nhớ trong quá trình chạy.
  - Bộ nhớ tiêu thụ bị chặn cứng ở mức tỷ lệ với $K$ (không tăng theo $N$).
  - **Khác biệt rõ với ví dụ cấm (DSA Mục 18):** Đây là cửa sổ lịch sử tuần tự thuần túy theo thời gian (vào trước ra trước khi đầy), **không** có thao tác tra cứu theo khóa để đẩy phần tử lên đầu như cơ chế bộ nhớ đệm thay thế phần tử ít dùng nhất.
  - **Ranh giới Persistence:** Tệp lưu trữ CSV chỉ đọc/ghi dữ liệu ban đầu và kết quả, không tham gia truy vấn hay cắt cửa sổ $K$.

---

## 2. Bảng Trường hợp Biên (Edge Cases) cho `SR5`

| STT | Tình huống biên (Edge Case) | Điều kiện đầu vào | Hành vi bắt buộc của hệ thống |
| :-: | :--- | :--- | :--- |
| 1 | Khởi tạo cửa sổ với dung lượng không dương | $K = 0$ | Từ chối ngay lập tức bằng ngoại lệ tham số không hợp lệ. |
| 2 | Cửa sổ dung lượng tối thiểu | $K = 1$ | Lượt ghi đầu tiên không ghi đè; từ lượt thứ 2 trở đi mọi lượt đều ghi đè phần tử duy nhất. |
| 3 | Đọc hoặc lấy phần tử ra khi cửa sổ đang rỗng | $\text{size} = 0$ | Từ chối an toàn (báo lỗi dưới biên), không truy cập vùng nhớ rác. |
| 4 | Truy cập vị trí logic vượt số phần tử hiện có | $i \ge \text{size}$ | Từ chối an toàn (báo lỗi vượt biên), kể cả khi $i < K$. |
| 5 | Luồng sự kiện lớn quay nhiều vòng liên tiếp | $N = 100{,}000, K = 500$ | Lưu đúng 500 sự kiện cuối (`99,501..100,000`), tổng số lượt ghi đè bằng đúng $N - K = 99{,}500$. |
| 6 | Sao chép sâu, tự gán và di chuyển tài nguyên | Copy / self-assign / move | Bản sao độc lập vùng nhớ; tự gán không làm mất dữ liệu; sau di chuyển nguồn về trạng thái rỗng hợp lệ, không rò rỉ hay giải phóng kép bộ nhớ. |
