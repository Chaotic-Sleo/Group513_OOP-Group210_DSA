# D9_oop_submission_guide — Hướng dẫn Chạy, Kiểm chứng & Đóng gói Gói Nộp OOP (`OOPR230279`)

> **Chủ sở hữu đóng gói `D9_OOP`:** Hào (Team Lead) · **Nhóm 5 thành viên:** Hào (Lead), Được, Hân, Long, Đạt  
> **Lĩnh vực:** Kho hàng & Xử lý Đơn hàng Thương mại điện tử *(C++17 + Python 3.12+ — Scope OOP Chương 1–22)*

---

## 1. Cấu trúc Gói Nộp & Đường dẫn Tài liệu OOP (`docs/oop/`)

| Hạng mục | Đường dẫn trong Repository | Chủ sở hữu chính |
| :--- | :--- | :--- |
| **D1 (5 bản độc lập $\le 1$ trang)** | `docs/oop/D1_individual/D1_{Hao,Duoc,Han,Long,Dat}.md` | Cả 5 thành viên |
| **D2 (Yêu cầu nghiệp vụ `MC1–MC3`, `SR1–SR5`)** | `docs/oop/D2_oop_requirements.md` (+ `D2_gop_SR*.md`) | Được biên tập, cả 5 đóng góp |
| **D3 (CRC, Class Diagram, Ownership Map, P1–P5, Competing Decisions, Python Semantics)** | `docs/oop/D3_oop_design_dossier.md` (+ 5 `D3_draft_*.md`) | Hào tổng hợp, 5 phần ký tên |
| **D4 (Mã nguồn 3 tầng + Python 3.12+)** | `src/domain/`, `src/infrastructure/`, `src/presentation/`, `src/main.cpp`, `translation_python/` | 5 thành viên |
| **D5 (Unit Test, Fake, `-Werror`, ASan/UBSan, Lifetime Log, Debug Log)** | `docs/oop/D5_oop_evidence.md` (+ `D5_draft_*.md`) | Được điều phối Debug *(tiếp quản từ Đạt)*, Long ASan, Hào Lifetime Log |
| **D6 (5 Critique $\le 0.5$ trang & Refactor kiểm chứng)** | `docs/oop/D6_oop_eval_refactor.md` (+ `D6_draft_*.md`) | Vòng tròn review 5 thành viên *(đã lược bỏ CR)* |
| **D7 (AI-Audit OOP + 5 Nhật ký AI & Phản tư cá nhân)** | `docs/oop/D7_oop_ai_reflection/` | Long điều phối *(tiếp quản từ Hân)* + 5 bản cá nhân |
| **D8 (Bảo vệ vấn đáp không AI)** | Trình bày trực tiếp + chạy `ecommerce_app --interactive` & CTest | 5 thành viên độc lập |
| **D9 (Hướng dẫn tái lập & chạy demo)** | `docs/oop/D9_oop_submission_guide.md` (tệp này) | Hào |

---

## 2. Hướng dẫn Tái lập 1-Click: Kiểm tra Ranh giới, Build, Test & Python

### 2.1 Trên Ubuntu / Linux (Môi trường chấm ASan/UBSan chính thức)
```bash
# 1. Kiểm tra ranh giới Domain Core thuần C++17 (0 vi phạm)
python3 .agents/hooks/domain_boundary_guard.py --scan-all

# 2. Build & chạy toàn bộ 14/14 Unit Tests dưới ASan + UBSan + Werror
cmake --preset oop-sanitize
cmake --build --preset oop-sanitize
ctest --preset oop-sanitize --output-on-failure

# 3. Chạy Demo 5 thành viên & Menu tương tác
./build/oop-sanitize/ecommerce_app --demo
./build/oop-sanitize/ecommerce_app --interactive

# 4. Kiểm chứng bản dịch hợp đồng Python 3.12+ (Long tiếp quản · khởi tạo Hân)
python3 -m unittest discover -s translation_python -v
pytest translation_python
mypy --strict translation_python
```

### 2.2 Trên Windows (MSYS2 UCRT64 `g++`)
```powershell
# 1. Quét ranh giới Domain Core
python .agents/hooks/domain_boundary_guard.py --scan-all

# 2. Build Debug nghiêm ngặt (-Werror) & chạy đủ 14/14 CTest
cmake --preset win-dev -DENABLE_WERROR=ON
cmake --build --preset win-dev
ctest --preset win-dev --output-on-failure

# 3. Chạy Demo end-to-end (mặc định) hoặc Menu tương tác cho bảo vệ D8
.\build\win-dev\ecommerce_app.exe
.\build\win-dev\ecommerce_app.exe --interactive

# 4. Chạy test bản dịch Python 3.12+
python -m unittest discover -s translation_python -v
```

---

## 3. Kịch bản Demo 4 Phút cho Buổi Bảo vệ OOP (`D8`)

| Mốc thời gian | Nội dung trình bày trực tiếp | Lệnh / Tệp hiển thị |
| :---: | :--- | :--- |
| **0:00 – 0:50** | Giới thiệu kiến trúc 3 tầng sạch (`src/presentation/` chỉ I/O, `src/domain/` thuần C++17 `0` vi phạm, `src/infrastructure/` RAII `CsvStorage`/`FileAuditLogger`, `src/main.cpp` Composition Root duy nhất). | `domain_boundary_guard.py --scan-all` + [D3_oop_design_dossier.md](D3_oop_design_dossier.md) |
| **0:50 – 1:50** | Demo xuyên suốt 5 thành viên: `MC1` (`Sku`/`Money`/`Inventory`), `MC2` (`StockReservation` TTL 900s + RAII CSV round-trip), `MC3` (`PolicyFactory` + 4 chính sách mới + `Order` không sửa), `SR1–SR5`. | `.\build\win-dev\ecommerce_app.exe` |
| **1:50 – 2:45** | Demo cố tình vi phạm cam kết và bị từ chối an toàn (menu `[9]`: `Money(-100)` và `reserveStock(99999)` không đổi tồn kho), kèm test Undo từ chối an toàn (`[5]`) và kiểm thử Fakes (`FakeClock`, `InMemoryStorage`, `SpyLogger`). | `.\build\win-dev\ecommerce_app.exe --interactive` + `ctest --preset win-dev` |
| **2:45 – 3:25** | Trình chiếu Lifetime Log `MC2` khớp Ownership Map (`RESERVATION_CREATED` $\rightarrow$ `COMMITTED`/`EXPIRED`/`RELEASED` $\rightarrow$ `DESTROYED`) và bằng chứng `activeOpenHandles == 0`. | `docs/oop/D5_oop_evidence.md` |
| **3:25 – 4:00** | Trình chiếu bản dịch `translation_python/` (`@dataclass(frozen=True)` + `Protocol` + `mypy --strict`) và bảng so sánh ngữ nghĩa C++17 ↔ Python 3.12+. | `translation_python/test_contracts.py` + `D3_oop_design_dossier.md` |

---

## 4. Checklist Kiểm định Trước Khi Nộp Cuối (Tuần 15)

- [x] `src/domain/` đạt **0 violations** trên `domain_boundary_guard.py --scan-all` (Rule of Zero, 0 raw `new`/`delete`, 0 `dynamic_cast`, 0 `<iostream|fstream|sstream|chrono|random>`).
- [x] `src/presentation/ConsoleCli.{hpp,cpp}` đã tách riêng lớp Presentation hỗ trợ cả `--demo` và `--interactive`.
- [x] `infrastructure::CsvStorage` (RAII) đã nối vào Composition Root (`src/main.cpp`) với `activeOpenHandles() == 0`.
- [x] **14/14 CTest PASS** sạch **0 errors, 0 warnings** dưới `-std=c++17 -Wall -Wextra -Wpedantic -Werror` (cả Debug & Release `-O2 -DNDEBUG`).
- [x] Đã tổng hợp `D3_oop_design_dossier.md`, `D5_oop_evidence.md`, `D6_oop_eval_refactor.md`, `D7_oop_ai_reflection/ai_audit_group.md`, và `D9_oop_submission_guide.md`.
- [x] **Được** hoàn tất cá nhân: `D6_draft_duoc.md`, `D7_Duoc.md`, và `DBG-OOP-05`.
- [x] **Đạt** hoàn tất review chéo Hào (Phần 2 `D6_draft_dat.md`, `D6_oop_eval_refactor.md`) và tick xác nhận `[x]` tại `D2_oop_requirements.md`.
- [x] **CI Ubuntu 14/14:** Đã lưu ảnh chụp GitHub Actions `ubuntu-latest` ASan/UBSan `14/14` + `pytest`/`mypy --strict` xanh (Run #18, `main` `8e023e2`) tại `docs/oop/images/ubuntu_ci_14_of_14.png` và nhúng vào `D5_oop_evidence.md`. *(Change Request đã được lược bỏ khỏi phạm vi bắt buộc.)*
- [ ] **Long** mở PR xác minh tiếp quản (`translation_python/` + `pytest`/`mypy --strict`) và tiếp quản điều phối `AI-Audit` (`D7`).
