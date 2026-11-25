# Architecture Decision Log (`DECISIONS.md`)

> Tóm tắt các quyết định thiết kế đã chốt (External Memory ngắn gọn giữa các phiên chat).

- **ADR-001 (Tuần 3 — Lĩnh vực):** Chọn **"Kho hàng & Xử lý Đơn hàng Thương mại điện tử"** (duyệt bởi thầy T-Bao). Tuyệt đối không thêm tính năng định tuyến giao hàng (Graph/Shortest Path) để giữ đúng phạm vi DSA Ch.1–16.
- **ADR-002 (Tuần 3 — 5 Yêu cầu tự chọn):** Mở rộng lên `SR1`–`SR5` cho 5 thành viên: Hào (SR1 Undo/Redo), Được (SR2 Value Objects & đối soát lô), Hân (SR3 Đa định dạng báo cáo & doanh thu đoạn), Long (SR4 Gợi ý tiền tố & thông báo ngưỡng), Đạt (SR5 Nhật ký K lượt gần nhất & nạp chính sách từ config).
- **ADR-003 (Tuần 3 — Bộ nhớ & Template):** `src/domain/` giữ Rule of Zero + `std::unique_ptr` + class cụ thể. `src/dsa/` được phép dùng `template<typename K, typename V>` và `new`/`delete` thủ công với điều kiện **Rule of Five đầy đủ + unit test vòng đời riêng sạch ASan/UBSan**.
- **ADR-004 (Tuần 3 — Phân tách tầng đón CR Tuần 11):** `Domain Core` chỉ giao tiếp với `DSA Core` và `Infrastructure` qua Pure Abstract Interfaces (`src/domain/ports/`), wiring duy nhất tại `src/main.cpp`. Sẵn sàng đón Change Request Tuần 11 ở cả tầng OOP lẫn truy vấn DSA.
- **ADR-005 (Tuần 3 — Lưu trữ Persistence):** Dùng **CSV/JSON (RAII file stream)** thay cho SQLite để tránh mọi rủi ro rò rỉ truy vấn sang tầng Persistence.
- **ADR-006 (Tuần 3 — Báo cáo & Ngôn ngữ dịch):** Nộp **2 bộ báo cáo riêng** (`docs/oop/` và `docs/dsa/`) trỏ chung 1 repo. Dịch 2–4 class sang **Python 3.12+** (`translation_python/`).
