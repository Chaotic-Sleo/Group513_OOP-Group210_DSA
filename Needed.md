# Needed.md — Hệ sinh thái Công cụ, Skills, Rules, Hooks, MCP & Chiến lược Context Window

> Tài liệu hướng dẫn thiết lập môi trường kỹ thuật và tối ưu **Antigravity AI** cho đồ án hợp nhất **OOP (C++17 + Python 3.12+) & DSA**, thiết kế riêng cho cấu hình máy hiện tại (**Windows + Ubuntu + MSYS2 `g++ 15.2.0` + CMake + Git + Python 3.14**) và nhóm **5 thành viên**.

---

## Mục lục

1. [Nguyên tắc Cốt lõi: Tối ưu Năng suất nhưng Bảo vệ 100% Không AI](#1-nguyên-tắc-cốt-lõi-tối-ưu-năng-suất-nhưng-bảo-vệ-100-không-ai)
2. [Chiến lược Tối ưu Context Window (Context Engineering)](#2-chiến-lược-tối-ưu-context-window-context-engineering)
3. [Workspace Rules (`GEMINI.md` phân cấp)](#3-workspace-rules-gemini-md-phân-cấp)
4. [8 Workspace Skills đề xuất (`.agents/skills/`)](#4-8-workspace-skills-đề-xuất-agentsskills)
5. [Lifecycle Hooks (`.agents/hooks.json`)](#5-lifecycle-hooks-agentshooksjson)
6. [Plugins & MCP Servers (Chọn lọc chống Tool Bloat)](#6-plugins--mcp-servers-chọn-lọc-chống-tool-bloat)
7. [Toolchain, Môi trường Kỹ thuật & Cấu trúc Repo chuẩn](#7-toolchain-môi-trường-kỹ-thuật--cấu-trúc-repo-chuẩn)
8. [Checklist Thiết lập Nhanh 60 phút ngay Tuần 3](#8-checklist-thiết-lập-nhanh-60-phút-ngay-tuần-3)

---

## 1. Nguyên tắc Cốt lõi: Tối ưu Năng suất nhưng Bảo vệ 100% Không AI

Đồ án có một ràng buộc sống còn (Mục 12 & Mục 14 của cả `OOP_TARGET.pdf` và `DSA_TARGET.md`):
- **Tầng Presentation & Web Visualization:** Được dùng AI thoải mái để tăng tốc.
- **Tầng Domain Core, DSA Core, Infrastructure (RAII) & Python Translation:** AI chỉ được đóng vai trò *trợ lý nháp, phản biện, viết harness test, rà soát lỗi* — **tuyệt đối không dùng AI viết code kiểu "copy-paste mù"** vì khi bảo vệ vấn đáp cá nhân (chiếm 25% điểm mỗi môn) không có AI và bạn phải tự trace bộ nhớ, giải thích lời gọi hàm ảo, sửa code tại chỗ và trình bày **AI-Audit**.

Do đó, toàn bộ Rules / Skills / Hooks dưới đây được thiết kế theo triết lý **"AI giúp ép kỷ luật thiết kế & kiểm chứng (P1–P5, Q1–Q4, Sanitizer, Benchmark), đồng thời giữ Context Window luôn tinh gọn để AI suy luận sâu và chính xác nhất."**

---

## 2. Chiến lược Tối ưu Context Window (Context Engineering)

Dựa trên cơ chế vận hành của hệ thống tùy biến Antigravity (`agy-customizations`):

### 2.1 Quản lý ngân sách Rules & Progressive Disclosure
- **Giới hạn hệ thống:** Mỗi file rule `GEMINI.md` có trần **24 KB**; tổng tất cả rule `always_on` dùng chung ngân sách **20.000 tokens** (vượt quá sẽ bị giáng cấp thành con trỏ đường dẫn).
- **Giải pháp:**
  1. Giữ **`GEMINI.md` ở thư mục gốc thật ngắn (< 3 KB / ~80–100 dòng)** — chỉ chứa luật bất biến và trỏ đường dẫn tới tài liệu chi tiết.
  2. Tách luật chuyên sâu vào **`GEMINI.md` theo từng thư mục con** (`src/domain/`, `src/dsa/`, `docs/`). Antigravity chỉ tự nạp file rule của thư mục đang thao tác!
  3. Đưa toàn bộ checklist dài, rubric, mẫu bảng P1–P5/Q1–Q4 vào **Skills** (`.agents/skills/*/SKILL.md` + thư mục con `references/`). Ở trạng thái bình thường, hệ thống **chỉ nạp tên + 1 dòng mô tả** của Skill (~50 tokens/skill), chỉ nạp nội dung đầy đủ khi bạn hoặc Agent gọi đúng Skill đó.

### 2.2 CẢNH BÁO ĐỎ: Xử lý file `GiaoTrinhDSA.pdf` (174 MB, ~810 trang)
- Qua kiểm tra trực tiếp tệp `GiaoTrinhDSA.pdf` trong workspace: tệp nặng **174.09 MB**, khoảng **810 trang**, chứa **232 hình ảnh** và font mã hóa CID (không có ToUnicode chuẩn).
- **NGUYÊN TẮC CẤM TUYỆT ĐỐI:** **KHÔNG BAO GIỜ** kéo thả, `@GiaoTrinhDSA.pdf`, hoặc yêu cầu Agent `read_file` trực tiếp vào tệp này — làm vậy sẽ **làm nổ hoặc tràn đặc Context Window ngay lập tức** (hoặc thất bại do kích thước file).
- **Cách thay thế chuẩn mực:**
  - Cài `pymupdf` (`pip install pymupdf`) và dùng script Python trong skill `textbook-pdf-search` để chỉ trích xuất đúng 1–3 trang chứa từ khóa cần tìm ra file text tạm nhỏ hoặc terminal output ngắn.
  - Chạy **1 lần duy nhất** ở Tuần 3 để tạo file mục lục rút gọn `docs/references/dsa_chapters_index.md` (< 150 dòng) ánh xạ *Số Chương -> Tên chủ đề -> Khoảng trang*, sau này tra cực nhanh mà tốn chưa tới 1% context.
  - Tương tự, sau khi đã có `PROJECT_REQUIREMENTS.md`, **không cần nạp lại** `OOP_TARGET.pdf` (23 trang), `GiaoTrinhOOP.pdf` (17 trang) và `DSA_TARGET.md` (65 KB) vào các cuộc hội thoại code hằng ngày — chỉ tham chiếu từng mục cần thiết trong `PROJECT_REQUIREMENTS.md`.

### 2.3 External Memory Pattern (`docs/state/`) — "Bộ nhớ ngoài" xuyên phiên chat
Thay vì để một cuộc hội thoại dài hàng trăm lượt khiến model bị loãng và quên kiến trúc, chia trạng thái dự án thành 3 file markdown siêu gọn (< 150 dòng mỗi file) và cập nhật sau mỗi mốc:
1. **`docs/state/CONTEXT_INDEX.md`:** Bản đồ file toàn repo, tên class -> file path -> thành viên sở hữu (**Hào, Được, Hân, Long, Đạt**). Giúp Agent tìm đúng file trong 1 lượt mà không cần `Get-ChildItem`/grep mù.
2. **`docs/state/DECISIONS.md`:** Tóm tắt các quyết định kiến trúc đã chốt (ADR ngắn cho từng P1–P5, Q1–Q4, giải pháp cặp xung đột, quyết định cạnh tranh).
3. **`docs/state/PROGRESS.md`:** Tuần hiện tại, checklist đang làm dở, lỗi đang debug, bước tiếp theo. Khi mở một hội thoại mới hoàn toàn, chỉ cần gõ `@docs/state/PROGRESS.md` là Agent nắm 100% bối cảnh trong 2 giây.

### 2.4 Vệ sinh Phiên làm việc (Session Hygiene) & Slash Commands nên dùng
- **Quy tắc 1 Module / 1 Task = 1 Hội thoại riêng:** Không gộp từ Conceive -> Code HashTable -> Debug ASan -> Dịch Python -> Viết D6 trong cùng 1 thread.
- **Các Slash Commands tích hợp của Antigravity nên khai thác triệt để:**
  - `/plan`: Bật chế độ lập kế hoạch trước khi viết code một module mới hoặc trước khi refactor Change Request Tuần 11.
  - `/grill-me`: Cực kỳ giá trị cho đồ án này! Dùng ở cuối mỗi giai đoạn để AI đóng vai thầy T-Bao "vặn" từng giả định thiết kế (P1–P5 / Q1–Q4) trước khi nhóm nộp bài.
  - `/compact`: Khi một phiên debug dài hơn ~20–30 lượt, chạy `/compact` để nén lịch sử nhưng giữ lại các quyết định/file đang sửa.
  - `/learn`: Khi vừa tìm ra cách sửa lỗi môi trường (vd: cờ biên dịch trên Ubuntu hay fix cảnh báo `-Wall -Wextra`), gọi `/learn` để lưu kinh nghiệm cho các phiên sau.
  - `/teamwork` hoặc subagent `research`: Khi cần đọc/kiểm tra chéo nhiều file cùng lúc (vd: rà soát toàn bộ repo xem có vi phạm ranh giới tầng hay không), đẩy sang subagent để giữ context chính sạch sẽ.
- **Chuyển hướng Log dài:** Khi chạy benchmark 100.000 bản ghi hoặc log build/sanitizer dài, luôn redirect output ra `artifacts/logs/*.txt` hoặc truyền qua bộ lọc (`tail` / script tổng hợp bảng) thay vì in hàng nghìn dòng lên stdout làm rác context.

---

## 3. Workspace Rules (`GEMINI.md` phân cấp)

Tạo cấu trúc rules phân tầng để tối ưu token (file con chỉ kích hoạt khi làm việc ở thư mục tương ứng):

| Đường dẫn file | Phạm vi kích hoạt | Dung lượng mục tiêu | Nội dung cốt lõi cần có |
| :--- | :--- | :---: | :--- |
| **`GEMINI.md`** *(root)* | Mọi thao tác trong dự án | **< 2.5 KB** | • **Analysis-First:** Cấm sinh cây kế thừa, tên pattern hay CTDL nếu chưa ghi nhận P1–P5 hoặc Q1–Q4.<br>• **3-Tier Boundary:** Cấm I/O ở `domain/`, cấm business logic ở `presentation/` & `infrastructure/`, cấm query SQL/file ở `persistence/`.<br>• **C++17 Strict:** `-std=c++17 -Wall -Wextra`; `domain/` dùng Rule of Zero + 0 `new`/`delete` trần; `dsa/` được phép `template<typename K, typename V>` & `new`/`delete` có **Rule of Five + lifetime unit test** sạch ASan/UBSan.<br>• **AI Academic Integrity:** Khi viết code ở Core, luôn giải thích ngắn gọn Invariant/Ownership/Big-O đi kèm; không làm tràn context bằng đọc `GiaoTrinhDSA.pdf`. |
| **`src/domain/GEMINI.md`** | Chỉ khi chạm `src/domain/` | < 2 KB | • Đầu mọi class quan trọng bắt buộc có comment block `// Invariant: ...`.<br>• Constructor dùng `explicit` nếu 1 tham số; từ chối trạng thái sai bằng exception.<br>• Cấm setter hàng loạt; hàm không đổi trạng thái bắt buộc gắn `const`; Rule of Zero & không template generic.<br>• Cấm `#include <fstream>`, `<iostream>`, `<chrono>`, `<random>`. Dùng pure interface + Constructor Injection. |
| **`src/dsa/GEMINI.md`** | Chỉ khi chạm `src/dsa/` | < 2 KB | • Mọi CTDL tự cài bắt buộc ghi rõ **Access Pattern & Big-O (Worst/Avg + Space)** ở header.<br>• Được phép dùng `template<typename K, typename V>` & `new`/`delete` thủ công nhưng BẮT BUỘC đủ **Rule of Five** + test copy/move/self-assign riêng.<br>• Cấm dùng `std::unordered_map`, `std::map`, `std::priority_queue` làm cấu trúc trung tâm thay thế phần tự cài đặt; cấm Graph/DP/Backtracking. |
| **`docs/GEMINI.md`** | Chỉ khi soạn D1–D9 | < 2 KB | • Tách rõ chuẩn 2 bộ báo cáo riêng `docs/oop/` và `docs/dsa/` theo đúng rubric từng môn.<br>• D1–D2 tuyệt đối không chứa tên class, pattern hay CTDL.<br>• D3 phải điền đủ: 7 tiêu chí + P1–P5/Q1–Q4 + Trade-off + Điều kiện sai đi.<br>• Mọi số liệu hiệu năng & sanitizer phải trích từ log chạy thật trong `artifacts/`, cấm bịa số liệu. |

### Template mẫu cho Root `GEMINI.md` (nhỏ gọn ~1.9 KB, sẵn sàng sử dụng)

```markdown
# Project Rules: Unified OOP & DSA Capstone (C++17 + Python 3.12+)

## 1. Design Before Code (Mandatory)
- NEVER propose class hierarchies, design patterns, or data structures before analyzing invariants/responsibilities (P1–P5) and access patterns (Q1–Q4).
- NEVER write getters/setters reflexively, "Manager" God objects, `switch`/`dynamic_cast` on type tags, or Graph/DP/Backtracking features (out of DSA Ch.1–16 scope).

## 2. Architecture & Dependency Boundaries
- `src/presentation/`: I/O & UI only. NO business rules, NO DSA logic.
- `src/domain/`: OOP Domain Core. Pure C++17, NO generic templates, NO `#include <iostream|fstream|chrono|random>`.
- `src/dsa/`: From-scratch DSA engines (templates allowed) implementing domain port interfaces.
- `src/infrastructure/`: RAII CSV/JSON storage, system clock/logger, and test fakes. Storage only loads/saves—NEVER executes queries.
- `src/main.cpp`: The ONLY Composition Root wiring dependencies via constructor injection.

## 3. Modern C++17 & Safety Defaults
- Compile cleanly with `-std=c++17 -Wall -Wextra` and pass `-fsanitize=address,undefined` on Ubuntu.
- In `src/domain/`: prefer value members & `std::unique_ptr`, Rule of Zero, zero raw owning `new`/`delete`.
- In `src/dsa/`: manual `new`/`delete` is allowed ONLY with full **Rule of Five** + dedicated copy/move/lifetime unit tests passing ASan/UBSan.

## 4. Context Window & Academic Integrity
- Keep OOP (`docs/oop/`) and DSA (`docs/dsa/`) reports separate while sharing the same codebase.
- NEVER read `GiaoTrinhDSA.pdf` directly; use `scripts/search_pdf.py`.
- Read `@docs/state/PROGRESS.md` at session start; explain invariants, ownership, or Big-O for Core code so owners can defend without AI.
```

---

## 4. 8 Workspace Skills đề xuất (`.agents/skills/`)

Lưu tại `.agents/skills/<tên-skill>/SKILL.md` (có thể kèm `references/` và `scripts/`). Các skill này giữ quy trình dài ra khỏi context thường trực và chỉ kích hoạt đúng lúc cần:

| # | Tên Skill | Khi nào kích hoạt (`description`) | Quy trình & Output mà Skill thực thi |
| :-: | :--- | :--- | :--- |
| 1 | `oop-design-p1-p5` | Khi phân tích class mới, rà soát thiết kế OOP, viết D3 hoặc chuẩn bị Design Review | Ép đi tuần tự **P1 (Invariant) -> P2 (Cohesion/Tell-don't-ask) -> P3 (Lifetime/Ownership) -> P4 (Is-a vs Has-a/Liskov) -> P5 (Variation/DI)**, chấm điểm theo 7 tiêu chí, xuất thẻ CRC, định dạng `// Invariant:` ở header và kiểm tra điều kiện không còn đúng. |
| 2 | `dsa-design-q1-q4` | Khi phân tích bài toán dữ liệu, viết D3 phần DSA, hoặc thiết kế cặp xung đột | Lập bảng so sánh 7 tiêu chí (find-by-key, find-by-position, insert/delete, ordered traversal, range, extremes, worst vs avg), chạy qua **Q1–Q4 (Chương 16)**, chỉ rõ trade-off, điều kiện lựa chọn sai đi và phương án bị loại cụ thể. |
| 3 | `cpp-build-sanitize-test` | Khi biên dịch, chạy unit test hoặc kiểm tra rò rỉ bộ nhớ | Chạy cấu hình CMake chuẩn: trên Windows test logic nhanh; qua WSL/Ubuntu chạy `cmake --preset oop-sanitize` với `-std=c++17 -Wall -Wextra -fsanitize=address,undefined`, lưu log ngắn và báo cáo ngay warning/leak/UAF/double-free. |
| 4 | `dsa-benchmark-runner` | Khi đo hiệu năng MC1/MC2 và xuất số liệu/biểu đồ D5 | Build bản Release `-O2 -DNDEBUG` (**không bật sanitizer** để đo đúng tốc độ thực!), sinh tập dữ liệu giả lập 10.000 và 100.000+ bản ghi, chạy đối chứng CTDL tự cài vs Linear Scan, tính hệ số tăng trưởng thực tế so với Big-O và xuất file CSV/JSON sang `artifacts/benchmarks/` + biểu đồ. |
| 5 | `ai-audit-and-log` | Khi kiểm tra code do AI hỗ trợ sinh ra, hoàn thiện D7 hoặc chuẩn bị nộp checkpoint | Thực hiện rà soát 5 nhóm lỗi bắt buộc (OOP: broken invariants, hidden ownership, dispatch errors, Python semantic drift; DSA: edge cases, complexity drift), đọc vết từ `.agents/logs/ai_usage_raw.jsonl` để tạo biên bản `AI-Audit` và mẫu Nhật ký D7 cá nhân chuẩn liêm chính. |
| 6 | `python-contract-translator` | Khi dịch 2–4 class C++ sang Python 3.12+ và viết bảng so sánh ngữ nghĩa | Sinh mã Python dùng `dataclass(frozen=True)` (cho Value Object), `Protocol`/`ABC` (cho Interface), type hints chặt; chạy `pytest` + `mypy --strict`; xuất bảng đối chiếu ngữ nghĩa 4 trục: Equality/Hash, Ownership/RAII vs GC/`with`, Nominal vs Structural/Duck typing, Access Control. |
| 7 | `defense-mock-grill` | Khi nhóm luyện bảo vệ D8 hoặc kiểm tra chéo kiến thức bạn cùng nhóm | Đọc code thực tế và danh sách phân công 5 thành viên (**Hào, Được, Hân, Long, Đạt**), đóng vai giảng viên T-Bao hỏi xoay vòng đúng format 2 buổi (OOP 3p + DSA 2.5p): bắt trace bộ nhớ, hỏi hàm ảo nào chạy, hỏi câu giả định đổi yêu cầu, hỏi chéo module của bạn khác, chấm điểm lỗ hổng cần ôn. |
| 8 | `textbook-pdf-search` | Khi cần tra cứu định nghĩa, khái niệm hoặc code mẫu chuẩn từ `GiaoTrinhDSA.pdf` / `GiaoTrinhOOP.pdf` | Chạy script `scripts/search_pdf.py --pdf GiaoTrinhDSA.pdf --query "..." --max-pages 3` (dùng `pymupdf`) để chỉ xuất đúng trang liên quan dạng plain text ngắn, **tuyệt đối bảo vệ Context Window khỏi file 174 MB**. |

> **Built-in Skills sẵn có của Antigravity nên tận dụng thêm:**
> - **`generative_ui`:** Gọi khi cần trực quan hóa nhanh lược đồ vùng nhớ/ownership map hoặc đồ thị benchmark trực tiếp trong khung chat lúc thảo luận thiết kế.
> - **`agy-customizations`:** Dùng để rà soát cú pháp chuẩn khi nhóm bắt đầu tạo các file `.agents/skills/` và `.agents/hooks.json`.

---

## 5. Lifecycle Hooks (`.agents/hooks.json`)

Theo tài liệu Antigravity (`hooks.json`), các hook chạy **đồng bộ**, nên mọi script đính kèm phải xử lý bằng Python siêu nhẹ trong **< 1 giây**. Đề xuất cấu hình 3 hook tự động hóa kỷ luật nhóm:

1. **`domain-boundary-guard` (`PostToolUse`, matcher: `"edit_file|write_file"`):**
   - *Chức năng:* Mỗi khi AI hoặc người dùng sửa file trong `src/domain/`, script Python quét nhanh file vừa sửa trong ~50ms để cảnh báo tức thì nếu phát hiện `#include <fstream>`, `<iostream>`, `<chrono>`, `<random>`, từ khóa `new ` / `delete `, hoặc `dynamic_cast`.
   - *Giá trị:* Chặn ngay lỗi kiến trúc OOP (Mục 7 & 18) từ lúc viết dòng code đầu tiên, không đợi tới Tuần 12 mới sửa dây chuyền.
2. **`ai-activity-tracker` (`PostToolUse`, matcher: `"edit_file|write_file"`):**
   - *Chức năng:* Ghi 1 dòng JSON nhẹ (`timestamp`, `file_path`, `layer`) vào `.agents/logs/ai_usage_raw.jsonl` mỗi khi AI chỉnh sửa file mã nguồn.
   - *Giá trị:* Cuối kỳ cả 5 thành viên có nhật ký thời gian thật để đối chiếu viết **D7 (Nhật ký sử dụng AI)** chính xác 100%, không bị quên hay sót file.
3. **`session-context-bootstrap` (`SessionStart`):**
   - *Chức năng:* Tự động tiêm một `systemMessage` ngắn (< 100 tokens) nhắc Agent: *"Đọc `docs/state/PROGRESS.md` trước khi bắt đầu; không mở trực tiếp `GiaoTrinhDSA.pdf`; nhớ giữ ranh giới 3 tầng."*
   - *Giá trị:* Đảm bảo 100% các phiên chat mới của cả 5 thành viên không bao giờ "quên luật" hay làm tràn context.

---

## 6. Plugins & MCP Servers (Chọn lọc chống Tool Bloat)

### 6.1 Cảnh báo "MCP Tool Bloat" & Quy tắc Chọn lọc
Mỗi MCP Server được kết nối sẽ nạp toàn bộ định nghĩa các tools của nó (thường 10–30 tools = **1.500–5.000 tokens cố định**) vào *mọi lượt hội thoại*. Cài tràn lan nhiều MCP sẽ bóp nghẹt Context Window và làm giảm chất lượng suy luận của model.
- **Nguyên tắc vàng:** **KHÔNG cài MCP cho những gì CLI làm tốt hơn** (`git`, `gh`, `cmake`, `g++`, `pytest`, `search_pdf.py` đều gọi trực tiếp qua terminal bằng 0 token tool definition!). Chỉ chọn tối đa **2–3 Plugins / MCP thực sự đem lại giá trị khác biệt**.

### 6.2 Plugins trên Agent Marketplace nên cài
1. **Context7 (`antigravity-plugins-partners/plugin/context7`) — KHUYÊN DÙNG #1:**
   - *Tác dụng:* Tra cứu tài liệu API chính xác theo phiên bản cho C++17 STL, CMake Presets, Python 3.12+ (`typing.Protocol`, `dataclasses`), `pytest`, `mypy`, Mermaid, Chart.js — chỉ bơm đúng đoạn docs cần thiết vào context, tránh AI bịa cú pháp cũ/sai.
2. **Elephant-Goldfish Model (`antigravity-plugins-official/plugin/egm`) — KHUYÊN DÙNG #2:**
   - *Tác dụng:* Kết hợp lưu giữ ý tưởng theo ngữ cảnh và đọc duyệt lại tài liệu với "con mắt mới" (*fresh eyes*). Cực kỳ hợp để phản biện các tài liệu D2, D3 (kiểm tra xem P1–P5/Q1–Q4 đọc từ góc nhìn người ngoài có còn lỗ hổng hay ngụy biện không).
3. *(Tùy chọn cho quy trình Git nhóm 5 người)* **CodeRabbit (`antigravity-plugins-partners/plugin/coderabbit`)** hoặc **Qodo (`antigravity-plugins-partners/plugin/qodo`):**
   - *Tác dụng:* Hỗ trợ rà soát diff khi mở Pull Request giữa 5 thành viên. *(Lưu ý: chỉ dùng để phát hiện bug kỹ thuật tham khảo; từng cá nhân vẫn phải tự đọc code và tự viết nhận xét **D6 <= 0.5 trang** bằng lời văn của chính mình).*

### 6.3 MCP Servers ngoài (`~/.gemini/config/mcp_config.json`) — Đánh giá thực tế
- **GitHub MCP:** *Không cần thiết* nếu nhóm cài GitHub CLI (`gh`) vì `gh pr list`, `gh issue list` chạy qua shell nhanh hơn và tốn **0 token** thường trực.
- **Memory / Knowledge Graph MCP:** *Không khuyên dùng* cho nhóm 5 người vì dữ liệu nằm cục bộ trên máy cá nhân, không đồng bộ được qua Git cho 4 bạn còn lại — thay bằng `docs/state/DECISIONS.md` trong Git tốt hơn nhiều.
- **SQLite MCP:** *Không dùng* (dự án dùng CSV/JSON RAII theo khuyến nghị OOP + DSA).

---

## 7. Toolchain, Môi trường Kỹ thuật & Cấu trúc Repo chuẩn

### 7.1 Kiểm tra thực tế máy bạn & Bổ sung Ubuntu
Kết quả kiểm tra trực tiếp trên máy Windows của bạn:
- **Đã có sẵn:** `g++ 15.2.0` (MSYS2 UCRT64), `cmake`, `git`, `python 3.14`, `node`, `npx`, `dotnet`, `gdb`.
- **Phát hiện vấn đề quan trọng:** Bản `g++` MSYS2 UCRT64 hiện tại **thiếu `libasan` và `libubsan`** (chạy `-fsanitize=address,undefined` trực tiếp trên MSYS2 UCRT64 sẽ lỗi link!).
- **Giải pháp chuẩn (tận dụng Ubuntu bạn đã cài sẵn):**
  - Cài đủ bộ công cụ trên **Ubuntu** bằng 1 lệnh:
    ```bash
    sudo apt update && sudo apt install -y \
      build-essential g++ clang cmake ninja-build \
      valgrind gdb clang-tidy clang-format \
      python3-pip python3-pytest python3-mypy python3-matplotlib
    pip install pymupdf
    ```
  - Dùng Windows để code hằng ngày (VS Code / Antigravity IDE), và dùng **Ubuntu** (hoặc WSL / Dual-boot / VM / GitHub Actions `ubuntu-latest`) để:
    1. Chạy kiểm chứng bắt buộc `-fsanitize=address,undefined` (OOP Mục 5.3).
    2. Chạy đo **Benchmark DSA 10.000 – 100.000+ bản ghi** ở chế độ tối ưu ổn định (`-O2 -DNDEBUG`, không vướng overhead của Windows Defender real-time scan).

### 7.2 Cấu hình `CMakePresets.json` (3 Profiles tách biệt)
Thiết lập sẵn 3 preset rõ ràng để không bao giờ trộn lẫn Sanitizer với Benchmark:
1. **`dev-debug`** (Windows / Ubuntu): `-std=c++17 -Wall -Wextra -Wpedantic -g -O0` — Dùng khi code & debug nhanh.
2. **`oop-sanitize`** (Ubuntu / CI Linux): `-std=c++17 -Wall -Wextra -Werror -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined` — Dùng để chứng minh 0 cảnh báo, 0 leak, 0 UAF, 0 UB cho OOP Mục 5.3.
3. **`dsa-benchmark`** (Ubuntu / Windows Release): `-std=c++17 -Wall -Wextra -O2 -DNDEBUG` (**Tắt hoàn toàn sanitizer!**) — Dùng để chạy đo thời gian thực nghiệm DSA Mục 5.3 ở mốc 10k và 100k+.

### 7.3 Công cụ Python, Sơ đồ & Visualization
- **Python 3.12+ (cho phần dịch OOP Mục 6.2 & scripts):**
  - `pytest` (kiểm thử giữ nguyên hợp đồng với bản C++), `mypy --strict` (kiểm tra kiểu tĩnh đối chiếu với hệ thống kiểu tĩnh C++), `matplotlib` (tạo biểu đồ benchmark dự phòng dạng PNG/SVG), `pymupdf` (`fitz` — tìm kiếm nhanh trong `GiaoTrinhDSA.pdf`).
- **Sơ đồ thiết kế (OOP Mục 8):**
  - Dùng **Mermaid** ngay trong file Markdown (Focused Class Diagram, Sequence/Routed-call, Ownership Map) — ưu điểm lớn nhất là lưu dạng text trong Git, dễ diff, **luôn giữ được khớp 100% với code khi refactor**, có thể render sang SVG/PNG bằng `npx @mermaid-js/mermaid-cli` (`mmdc`).
- **Web Visualization (DSA Mục 8 — khuyến khích):**
  - Một file `viz/index.html` tĩnh gọn nhẹ dùng **Chart.js** (CDN) đọc file `artifacts/benchmarks/results.json` để vẽ trực quan đường cong $O(1)$ / $O(\log N)$ vs $O(N)$ (10k vs 100k) và hiển thị snapshot mảng Heap / nhánh Trie. Tốn ít công, nhìn cực chuyên nghiệp lúc bảo vệ 3 phút.

### 7.4 Cấu trúc Thư mục Repo chuẩn cho 5 Thành viên

```text
DACK_OOP&DSA/
├── GEMINI.md                     # Root rule (< 2.5 KB)
├── PROJECT_REQUIREMENTS.md       # Yêu cầu tổng hợp chính thức
├── TEAM_PLAN.md                  # Phân công 5 thành viên & lịch nộp Tuần 3 -> 15
├── Needed.md                     # Tài liệu công cụ, skills, hooks & context strategy
├── CMakeLists.txt
├── CMakePresets.json             # dev-debug / oop-sanitize / dsa-benchmark
├── README.md                     # Hướng dẫn build, chạy test, ASan, benchmark
├── .github/workflows/ci.yml      # Tự động build + test ASan/UBSan + pytest trên ubuntu-latest
├── .agents/
│   ├── hooks.json                # Guard biên giới tầng + tracker nhật ký AI
│   ├── skills/                   # 8 Workspace Skills (SKILL.md + scripts/ + references/)
│   └── logs/                     # ai_usage_raw.jsonl (gitignore hoặc giữ để làm D7)
├── docs/
│   ├── GEMINI.md                 # Rule soạn tài liệu D1–D9 riêng từng môn
│   ├── state/                    # External Memory (<150 dòng/file)
│   │   ├── CONTEXT_INDEX.md
│   │   ├── DECISIONS.md
│   │   └── PROGRESS.md
│   ├── references/
│   │   └── dsa_chapters_index.md # Mục lục gọn trích 1 lần từ GiaoTrinhDSA.pdf
│   ├── meetings/                 # Biên bản họp nhóm hàng tuần (week_03.md...)
│   ├── oop/                      # BỘ BÁO CÁO RIÊNG CHO OOP (D1–D9)
│   │   ├── D1_individual/        # 5 bản D1 của Hào, Được, Hân, Long, Đạt
│   │   ├── D2_oop_requirements.md
│   │   ├── D3_oop_design_dossier.md
│   │   ├── D5_oop_evidence.md
│   │   ├── D6_oop_eval_refactor.md
│   │   └── D7_oop_ai_reflection/
│   └── dsa/                      # BỘ BÁO CÁO RIÊNG CHO DSA (D1–D9)
│       ├── D1_individual/        # 5 bản D1 của Hào, Được, Hân, Long, Đạt
│       ├── D2_dsa_requirements.md
│       ├── D3_dsa_design_dossier.md
│       ├── D5_dsa_evidence.md
│       ├── D6_dsa_peer_review.md
│       └── D7_dsa_ai_reflection/
├── src/
│   ├── main.cpp                  # Composition Root DUY NHẤT
│   ├── presentation/             # CLI menu / command runner
│   ├── domain/                   # OOP Domain Core (có src/domain/GEMINI.md)
│   │   └── ports/                # Pure Abstract Interfaces ngăn cách Domain <-> DSA/Infra
│   ├── dsa/                      # DSA From-scratch Engines (có src/dsa/GEMINI.md)
│   └── infrastructure/           # CSV/JSON RAII Storage, SystemClock, FileLogger
├── tests/
│   ├── fakes/                    # FakeClock, SpyLogger, InMemoryStorage (dùng thật trong test!)
│   ├── oop/                      # Test Invariant, Violation rejection, Lifecycle log, MC3
│   └── dsa/                      # Unit test CTDL tự cài, Rule of Five & mọi edge case
├── benchmarks/                   # Sinh 10k / 100k+ records & đo độ phức tạp thực nghiệm
├── translation_python/           # 2–4 class dịch sang Python 3.12+ kèm pytest + mypy
├── viz/                          # Trang HTML tĩnh + Chart.js (DSA Mục 8)
└── artifacts/                    # Output logs/JSON/CSV chạy thật (không đẩy file tạm rác vào git)
```

### 7.5 Quy trình Git & CI cho Nhóm 5 Người (Bằng chứng Mục 10 & 11)
- **Nhánh & Commit:** Mỗi thành viên tạo branch riêng theo module sở hữu (`feat/hao-order-heap`, `feat/duoc-hashtable-inventory`, `feat/han-policies-range-py`, `feat/long-observer-trie`, `feat/dat-raii-circular`), commit đều đặn bằng chính tài khoản Git của mình theo chuẩn Conventional Commits (`feat(domain): ...`, `feat(dsa): ...`, `test(oop): ...`, `refactor(domain): ...`).
- **Pull Request bắt buộc Review chéo:** Mọi PR merge vào `main` cần ít nhất 1 bạn khác approve theo vòng tròn (`Hào → Được → Hân → Long → Đạt → Hào`) — lưu lại lịch sử review thật làm tư liệu cho **D6** và biên bản họp nhóm ngắn trong `docs/meetings/`.
- **GitHub Actions CI (`.github/workflows/ci.yml`):** Tự động chạy trên `ubuntu-latest` mỗi khi mở PR/push vào `main`:
  1. Build & chạy toàn bộ C++ tests với `oop-sanitize` (`-Wall -Wextra -Werror -fsanitize=address,undefined`).
  2. Chạy `pytest` & `mypy --strict` cho `translation_python/`.
  3. Nhờ vậy, chỉ cần push code lên GitHub là có ngay bằng chứng chạy sạch Sanitizer trên Linux!

---

## 8. Checklist Thiết lập Nhanh 60 phút ngay Tuần 3

- [x] **Hoàn tất chốt với giảng viên:** Đã chốt lĩnh vực **"Kho hàng & Xử lý Đơn hàng Thương mại điện tử"**, mở rộng **5 yêu cầu tự chọn**, `new`/`delete` Rule of Five + `template<typename K, typename V>` cho DSA, nộp 2 bộ báo cáo riêng, và cài plugin **Context7**.
- [ ] **Bước 1 (10 phút):** Khởi tạo Git repository (`git init`), tạo `.gitignore` (loại `build/`, `*.exe`, `artifacts/logs/`, và cân nhắc gitignore 3 file PDF giáo trình nặng 174 MB để không push nhầm lên GitHub!).
- [ ] **Bước 2 (5 phút):** *(Tùy chọn)* Cài thêm plugin **Elephant-Goldfish Model** từ Marketplace để hỗ trợ rà soát độc lập tài liệu `D2`/`D3`.
- [ ] **Bước 3 (15 phút):** Trên Ubuntu, cài đặt `g++`, `cmake`, `ninja-build`, `python3-pytest`, `python3-mypy`, `pymupdf` và chạy thử một bài hello-world có `-fsanitize=address,undefined` để chắc chắn ASan hoạt động mượt.
- [ ] **Bước 4 (15 phút):** Tạo sẵn bộ khung thư mục repo (`docs/oop/`, `docs/dsa/`), root `GEMINI.md`, các file `docs/state/` và `scripts/search_pdf.py` (trích ngay mục lục `GiaoTrinhDSA.pdf` thành `docs/references/dsa_chapters_index.md`).
- [ ] **Bước 5 (15 phút):** Chia sẻ [TEAM_PLAN.md](TEAM_PLAN.md) cho cả 5 bạn (**Hào, Được, Hân, Long, Đạt**) và yêu cầu mỗi người **viết D1 cá nhân độc lập** trước buổi họp nhóm đầu tiên!
