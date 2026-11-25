# Project Progress (`PROGRESS.md`)

> **Đọc file này đầu mỗi phiên làm việc.** Cập nhật ngắn gọn sau mỗi mốc tuần.

- **Giai đoạn hiện tại:** **Tuần 3 — Khởi động & Conceive**
- **Mốc sắp tới:**
  1. Hoàn tất **D1 cá nhân** (mỗi thành viên viết độc lập <= 1 trang cho cả OOP & DSA *trước khi họp thảo luận thiết kế*)
  2. **Tuần 4 (OOP):** Nộp `D1_OOP` (5 bản) + `D2_OOP`
  3. **Tuần 5 / Ngày 5 (DSA):** Nộp `D1_DSA` (5 bản) + `D2_DSA`

## Đã hoàn thành
- [x] Tổng hợp yêu cầu hợp nhất (`PROJECT_REQUIREMENTS.md`) & chiến lược công cụ (`Needed.md`).
- [x] Chốt 6 quyết định với thầy T-Bao & lập kế hoạch phân công 5 người (`TEAM_PLAN.md`).
- [x] Khởi tạo khung repo, `CMakePresets.json`, CI `ubuntu-latest`, `GEMINI.md` phân cấp, 8 Skills & 3 Hooks.

## Việc cần làm ngay (Tuần 3 → Tuần 4)
- [ ] **Cả 5 bạn (Hào, Được, Hân, Long, Đạt):** Tạo `docs/oop/D1_individual/D1_<Ten>.md` và `docs/dsa/D1_individual/D1_<Ten>.md` (không nhìn bài nhau, không nhắc tên class/pattern/CTDL).
- [ ] **Hào / Long:** Test build & chạy `cmake --preset oop-sanitize` trên Ubuntu máy cá nhân.
- [ ] **Đạt:** Cài `pymupdf` (`pip install -r requirements-dev.txt`) và chạy `scripts/search_pdf.py --toc` kiểm tra khả năng trích xuất `GiaoTrinhDSA.pdf`.
