# Project Progress (`PROGRESS.md`)

> **Đọc file này đầu mỗi phiên làm việc.** Cập nhật ngắn gọn sau mỗi mốc tuần.

- **Giai đoạn hiện tại:** **Hoàn tất Tích hợp 5/5 Thành viên + Hồ sơ Hợp nhất (`D3`, `D5`, `D6`, `D7 AI-Audit`, `D9`) trên `main`**
- **Đã hoàn tất kiểm chứng cục bộ:** `domain_boundary_guard.py` (`0 violations`), `win-dev` Debug & `win-benchmark` Release (`-DENABLE_WERROR=ON`, **0 warnings**), **14/14 CTest PASS**, `ecommerce_app.exe` (`--demo` & `--interactive` + RAII `CsvStorage` `activeOpenHandles=0`), `translation_python/` (`unittest` **11/11 OK**), `viz/index.html` (nhúng đủ **6/6** bộ benchmark của 5/5 thành viên).

## Đã hoàn thành
- [x] **Được (`MC1`, `SR2`, tiếp quản `DataGenerator`/`viz`/`D9_DSA`/Debug từ Đạt):** Value Objects, `Product`, `Inventory`, `HashTable<K, V>` Ro5 + Benchmark `MC1` (`4,226.00×`), `DataGenerator` (`10k/50k/100k`), `viz/index.html` offline (6 datasets) + hoàn tất `DBG-OOP-05`, `D6_draft_duoc.md` & `D7_Duoc.md` (OOP & DSA).
- [x] **Hào (`MC2`, `MC2a`, `SR1`, `D9_OOP`):** `Order`, `StockReservation`, `OrderService`, `UndoCommand`, `DualStack<T>` Ro5 (**38/38**), `IndexedHeap<K, V>` Ro5 (**6,514/6,514**, `199.16×`), `test_lifecycle_mc2` (**64/64** — `CHECK()` chạy cả `-DNDEBUG`).
- [x] **Hân (`MC3`, `MC2b`, `SR3`):** 4 chính sách mới + `ReportExporter`, `MergeSort` + `BinarySearchRange` (`1,212.98×`) + `PrefixSum` Ro5 (`13,283.72×`). *(Khởi tạo `translation_python/` & `AI-Audit`, đã bàn giao Long tiếp quản.)*
- [x] **Long (`SR4`, tiếp quản `translation_python/` & `AI-Audit` từ Hân):** `Observers` (**64/64** gồm `Expired`), `Trie` Ro5 (**1,594/1,594**, `172.79×`), Ubuntu ASan lịch sử, `translation_python/` (**11/11**).
- [x] **Đạt (`MC2` RAII/Fakes, `SR5`):** `CsvStorage` / `FileAuditLogger` / `SystemClock` / `PolicyFactory` / Fakes (**75/75** + **42/42**), `CircularBuffer<T>` Ro5 (**10,204/10,204**, `167.66×`), hoàn tất D6 review chéo Hào (OOP & DSA) & xác nhận `D2` (`5/5`). *(Khởi tạo `DataGenerator`/`viz/index.html`/`D9_DSA`, đã bàn giao Được tiếp quản.)*
- [x] **Tầng Presentation & Persistence:** Tạo `src/presentation/ConsoleCli.{hpp,cpp}` (`--demo` + `--interactive`), nối `infrastructure::CsvStorage` RAII vào `src/main.cpp`.
- [x] **Tổng hợp hồ sơ nhóm:** [D3_oop_design_dossier.md](../oop/D3_oop_design_dossier.md), [D3_dsa_design_dossier.md](../dsa/D3_dsa_design_dossier.md), [D5_oop_evidence.md](../oop/D5_oop_evidence.md), [D5_dsa_evidence.md](../dsa/D5_dsa_evidence.md), [D6_oop_eval_refactor.md](../oop/D6_oop_eval_refactor.md), [D6_dsa_peer_review.md](../dsa/D6_dsa_peer_review.md), [AI-Audit OOP](../oop/D7_oop_ai_reflection/ai_audit_group.md), [AI-Audit DSA](../dsa/D7_dsa_ai_reflection/ai_audit_group.md), [D9_oop_submission_guide.md](../oop/D9_oop_submission_guide.md), [D9_dsa_submission_guide.md](../dsa/D9_dsa_submission_guide.md).
- [x] **CI Ubuntu ASan/UBSan 14/14 (`D5`):** Đã chụp & lưu bằng chứng GitHub Actions `ubuntu-latest` (Run #18, `main` `8e023e2`, **14/14 PASS** `1.07s`, `0 violations`, `pytest` 11/11, `mypy --strict` 0 issues) tại `docs/oop/images/ubuntu_ci_14_of_14.png` và `docs/dsa/images/ubuntu_ci_14_of_14.png`, cập nhật `D5` & `D9`.

## Việc còn lại (Không làm thay thành viên / Chờ lịch giảng viên)
- [x] **Được:** Bổ sung cá nhân `D6_draft_duoc.md` (OOP & DSA), `D7_Duoc.md` (OOP & DSA), và `DBG-OOP-05` trong `D5_oop_evidence.md`.
- [x] **Đạt:** Cập nhật cá nhân Phần 2 của `D6_draft_dat.md` (OOP & DSA — review chéo Hào trên `main`), tick xác nhận `[x]` tại `D2_oop_requirements.md` / `D2_dsa_requirements.md`, và lưu ảnh CI Ubuntu ASan/UBSan 14/14 (`ubuntu_ci_14_of_14.png`).
- [ ] **Được (tiếp quản):** Mở PR xác minh tiếp quản module `benchmarks/DataGenerator.*` & `viz/index.html`.
- [ ] **Long (tiếp quản):** Mở PR xác minh tiếp quản module `translation_python/` (`pytest`/`mypy --strict`) và điều phối `AI-Audit` (`D7`).
- [ ] **Tuần 14–15:** Luyện bảo vệ vấn đáp `D8` không AI & nộp đánh giá chéo bảo mật (Peer Rating).
