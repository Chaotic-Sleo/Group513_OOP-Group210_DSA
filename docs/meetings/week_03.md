# Biên bản Họp nhóm Tuần 3 (Khởi động Dự án & Chốt Hạ tầng)

- **Thời gian:** Tuần 3 (Họp online 45 phút)
- **Thư ký ghi biên bản:** Đạt
- **Thành viên tham dự:** Hào (Lead), Được, Hân, Long, Đạt (đủ 5/5)

## 1. Nội dung đã thống nhất
1. **Ghi nhận 6 quyết định đã được thầy T-Bao phê duyệt:**
   - Lĩnh vực chính thức: *Kho hàng & Xử lý Đơn hàng Thương mại điện tử* (không Graph/Shortest Path/DP/Backtracking/GUI framework/SQL ORM).
   - Mở rộng lên **5 yêu cầu tự lựa chọn (`SR1`–`SR5`)** để mỗi thành viên làm chủ trọn vẹn 1 yêu cầu từ D2 → D3 → Code → Test → Bảo vệ D8.
   - Cho phép `new`/`delete` thủ công và `template<typename K, typename V>` tại `src/dsa/` với điều kiện cài đủ **Rule of Five** + bộ unit test vòng đời riêng chạy sạch **ASan/UBSan**; `src/domain/` giữ Rule of Zero và class cụ thể.
   - Nộp **2 bộ báo cáo riêng biệt** (`docs/oop/` và `docs/dsa/`) trỏ chung một repository mã nguồn.
   - Thiết kế biên `Domain ↔ DSA` bằng Pure Abstract Interfaces để sẵn sàng đón Change Request Tuần 11 ở cả tầng OOP lẫn truy vấn DSA.
2. **Thống nhất phân công & lịch trình 15 tuần:** Khóa theo [TEAM_PLAN.md](../../TEAM_PLAN.md), đặt mục tiêu đóng băng lõi sớm ở Tuần 10.
3. **Thống nhất nhịp Git & Review chéo:**
   - Nhánh cá nhân: `feat/<ten>-*`. Mở PR trước **22:00 Thứ 6**, review vòng tròn (`Hào → Được → Hân → Long → Đạt → Hào`) vào **Thứ 7**, merge `main` trước **20:00 Chủ nhật**.

## 2. Phân công hành động ngay (Tuần 3 → Tuần 4)
- **Cả 5 thành viên:** Tự viết độc lập `docs/oop/D1_individual/D1_<Ten>.md` và `docs/dsa/D1_individual/D1_<Ten>.md` ($\le 1$ trang, tuyệt đối không nêu tên class/pattern/CTDL, không nhìn bài nhau trước khi nộp).
- **Hào:** Hoàn tất khung repo, `CMakePresets.json`, CI `ubuntu-latest` và hook kiểm tra ranh giới `src/domain/`.
- **Long & Được:** Kiểm chứng môi trường biên dịch C++17 trên Windows & Ubuntu ASan/UBSan.
- **Hân:** Cài đặt Python 3.12+, `pytest`, `mypy` và tạo khung tài liệu mẫu cho `docs/oop/` & `docs/dsa/`.
- **Đạt:** Hoàn thiện bảng tra cứu `docs/references/dsa_chapters_index.md` (< 150 dòng), kiểm tra script `scripts/search_pdf.py` và lưu trữ biên bản họp hàng tuần.
