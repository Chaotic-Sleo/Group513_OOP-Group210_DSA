# D6_draft_long — Peer Technical Review DSA cho Đạt (Long)

> **Phạm vi phân công (`TEAM_PLAN.md` Mục 3 & Tuần 13):** Long thực hiện Peer Technical Review ($\le 0.5$ trang) đối với cấu trúc dữ liệu `CircularBuffer<T>` (`SR5`) của thành viên **Đạt**.

---

## Trạng thái hiện tại: **CHỜ CODE CỦA ĐẠT**

Repository `Chaotic-Sleo/ProjectDSA-OOP` hiện mới có code của **Được** (`feat/duoc-core-sr2`) và chưa có mã nguồn `src/dsa/CircularBuffer.hpp` hoặc unit test/benchmark `SR5` của **Đạt**. Long giữ nguyên tắc trung thực, không viết nhận xét giả định khi chưa đọc code thật.

### Khung tiêu chí chuẩn bị sẵn để review ngay khi Đạt mở PR (`CircularBuffer<T>`)
1. **Thiết kế Ring Buffer (`front` & `count`):** Kiểm tra xem Đạt dùng cặp `(front, count)` thay vì `(front, rear)` để tránh nhập nhằng trạng thái rỗng/đầy (`DSA Class 02 Ch07`), và có dùng toán tử chia dư `% capacity` an toàn không.
2. **Rule of Five & Memory Safety (`new[]` / `delete[]`):** Kiểm tra đủ 5 hàm đặc biệt (`~CircularBuffer`, copy constructor, copy assignment, move constructor, move assignment), chống self-assignment, giải phóng đúng `delete[]`, và kiểm tra trường hợp `capacity == 0`.
3. **Hành vi ghi đè FIFO & Edge cases:** Khi bộ đệm đầy $K$ phần tử mà đẩy thêm phần tử mới, phần tử cũ nhất có bị ghi đè đúng quy tắc không; đọc khi rỗng có từ chối an toàn không.
4. **Độ phức tạp & Benchmark `SR5`:** Xác nhận `push`, `pop`, `latest` đều đạt $O(1)$ và không cấp phát lại bộ nhớ khi chạy dòng sự kiện lớn.
