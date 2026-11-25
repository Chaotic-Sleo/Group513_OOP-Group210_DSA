# Tài liệu Yêu cầu Tổng hợp Đồ án Cuối kỳ: OOP & DSA (Bản Chính thức Hợp nhất)

> **Tài liệu nguồn đối chiếu:**
> - **Môn Lập trình Hướng đối tượng (`OOPR230279`):** [OOP_TARGET.pdf](OOP_TARGET.pdf) (ban hành 17/11/2026) & đề cương [GiaoTrinhOOP.pdf](GiaoTrinhOOP.pdf)
> - **Môn Cấu trúc Dữ liệu & Giải thuật (`DASA230179`):** [DSA_TARGET.md](DSA_TARGET.md) (ban hành 27/08/2026) & danh mục 16 chương thực hành
> - **Mục tiêu chất lượng:** Đạt mức **Xuất sắc (4/4)** ở toàn bộ các thành phần Rubric A–E của **cả hai học phần**.

---

## Mục lục

1. [Tổng quan Dự án Hợp nhất & Nguyên tắc Giao thoa](#1-tổng-quan-dự-án-hợp-nhất--nguyên-tắc-giao-thoa)
2. [Phân tích Chọn Lĩnh vực "Điểm ngọt" (Sweet-Spot Domain Analysis)](#2-phân-tích-chọn-lĩnh-vực-điểm-ngọt-sweet-spot-domain-analysis)
3. [Toàn bộ Yêu cầu Chức năng & Kỹ thuật](#3-toàn-bộ-yêu-cầu-chức-năng--kỹ-thuật)
4. [Kiến thức, Phương pháp & Phạm vi Bắt buộc](#4-kiến-thức-phương-pháp--phạm-vi-bắt-buộc)
5. [Kiến trúc Hệ thống Hợp nhất, Sơ đồ & Giao diện](#5-kiến-trúc-hệ-thống-hợp-nhất-sơ-đồ--giao-diện)
6. [Sản phẩm Bàn giao (D1–D9) & Ma trận Chia việc Nhóm 5 Thành viên](#6-sản-phẩm-bàn-giao-d1d9--ma-trận-chia-việc-nhóm-5-thành-viên)
7. [Quy định Sử dụng AI & Liêm chính Học thuật](#7-quy-định-sử-dụng-ai--liêm-chính-học-thuật)
8. [Lộ trình Tích hợp 15 Tuần & Kế hoạch Hoàn thành Sớm](#8-lộ-trình-tích-hợp-15-tuần--kế-hoạch-hoàn-thành-sớm)
9. [Cấu trúc Bảo vệ Vấn đáp (D8) & Rubric Mức Xuất sắc (4/4)](#9-cấu-trúc-bảo-vệ-vấn-đáp-d8--rubric-mức-xuất-sắc-44)
10. [DANH SÁCH ĐỎ — Các "Lối tắt Không Được Chấp Nhận"](#10-danh-sách-đỏ--các-lối-tắt-không-được-chấp-nhận)
11. [Checklist Nộp bài Tổng hợp theo Mốc](#11-checklist-nộp-bài-tổng-hợp-theo-mốc)
12. [Biên bản 6 Quyết định Đã Chốt với Giảng viên (Tuần 3)](#12-biên-bản-6-quyết-định-đã-chốt-với-giảng-viên-tuần-3)

---

## 1. Tổng quan Dự án Hợp nhất & Nguyên tắc Giao thoa

### 1.1 Bảng thông số hợp nhất hai học phần

| Thông số | Học phần OOP (`OOPR230279`) | Học phần DSA (`DASA230179`) | Thống nhất cho Project chung |
| :--- | :--- | :--- | :--- |
| **Giảng viên** | Bao Vu Dinh (T-Bao) (`baovd@hcmute.edu.vn` / `baovd@kmin.edu.vn`) | Bao Vu Dinh (T-Bao) | **Cùng 1 giảng viên** phụ trách |
| **Trọng số điểm đồ án** | **30%** điểm học phần (Chuyên cần 10%, Quá trình 60%, Đồ án 30%; Bonus tối đa +1.0, tổng trần 10.0) | **50%** điểm học phần | Tối đa hóa chất lượng để giữ điểm tuyệt đối ở cả hai môn |
| **Điều kiện qua môn** | Tổng >= 5.0/10; Quá trình >= 4.0/10; Đồ án >= 4.0/10 (cả 3 điều kiện) | Theo quy chế học phần | Đạt >= 4.0/10 tuyệt đối ở đồ án; không vi phạm liêm chính |
| **Quy mô nhóm** | Chuẩn 2–3 SV (hợp nhất theo cho phép của GV) | 4–5 SV | **Nhóm chung 5 thành viên (Hào, Được, Hân, Long, Đạt)** |
| **Lĩnh vực đã duyệt** | Thuộc danh sách chung 2 môn | Thuộc danh sách chung 2 môn | **Kho hàng & Xử lý Đơn hàng Thương mại điện tử** *(đã được GV duyệt)* |
| **Khối lượng / Phạm vi** | 30 giờ/SV; Chương 1–22 (*Mindful Coding: Thinking in Objects*) | Chương 1–16 giáo trình DSA | Tích hợp 100% kiến thức OOP Ch.1–22 + DSA Ch.1–16 |
| **Ngôn ngữ chính** | **C++17** (`-std=c++17 -Wall -Wextra`) | C++ (hoặc ngôn ngữ lớp; hợp nhất chọn **C++17**) | **C++17** thống nhất |
| **Ngôn ngữ thứ hai** | Dịch có giới hạn 2–4 class (C#, Python 3.12, TypeScript 5.x) | Không yêu cầu | Đã chốt **Python (3.12+)** |
| **Môi trường chạy & test** | Sanitizer `-fsanitize=address,undefined` | Đo benchmark 10.000 – 100.000+ bản ghi | Phát triển Windows + **Ubuntu** (chạy ASan/UBSan & Benchmark `-O2`) |
| **Hình thức nộp báo cáo** | D1–D9 theo rubric OOP | D1–D9 theo rubric DSA | **Nộp 2 bộ báo cáo riêng (`docs/oop/` & `docs/dsa/`)**, chung 1 repo mã nguồn |
| **Thứ tự bảo vệ** | Bảo vệ **TRƯỚC** (GV chấm góc nhìn OOP) | Bảo vệ **SAU** (GV chấm góc nhìn DSA) | Kiến trúc phân tách rõ tầng để mỗi buổi bảo vệ đều "sạch" |
| **Quy chế liêm chính** | Quy chế Đạo đức Khoa học số **1047/QĐ-ĐHSPKT** (14/03/2022) | Tương ứng liêm chính học thuật | Nộp trễ (nếu có) tối đa <= 48h bị trừ điểm; cấm đạo văn/ngụy tạo số liệu |

### 1.2 Mục đích cốt lõi của từng môn (5 bước bắt buộc)

Mỗi bài quiz/lab chỉ kiểm tra 1 kỹ năng rời rạc; đồ án kiểm tra năng lực tổng hợp theo đúng 5 bước:

| Bước | Góc nhìn OOP (CLO9 — Capstone) | Góc nhìn DSA (CLO8 — Capstone) |
| :--- | :--- | :--- |
| **1** | **Conceive (Diễn giải):** Ai dùng hệ thống, họ làm gì, điều gì *không bao giờ được sai* | **Mô hình hóa** bài toán (input, output, ràng buộc, edge case) |
| **2** | **Design (Thiết kế):** Mỗi đối tượng giữ cam kết (*invariant*) gì, trách nhiệm gì, ai sở hữu ai | **So sánh** các lựa chọn cấu trúc dữ liệu thực sự khác nhau qua Q1–Q4 |
| **3** | **Implement (Cài đặt & Kiểm thử):** C++17 hiện đại, chứng minh cam kết & vòng đời được giữ | **Cài đặt** giải pháp với >= 2 cấu trúc tự viết từ đầu |
| **4** | **Evaluate / Refactor:** Đánh giá và refactor thiết kế khi có *Change Request* (Tuần 11) | **Đo hiệu năng** thực nghiệm ở quy mô lớn (10k -> 100k+) khớp Big-O |
| **5** | **Operate / Defend:** Bảo vệ cá nhân không AI (*"Tại sao class này giữ cam kết?"*, *"Tại sao composition?"*) | **Bảo vệ cá nhân** không AI (*"Tại sao không chọn cấu trúc khác?"*) |

### 1.3 Nguyên tắc giải quyết giao thoa OOP ↔ DSA (Quan trọng nhất)

- **Điểm xung đột gốc:** Trong `OOP_TARGET.pdf` (Mục 6.4 & 18), *"tự cài đặt cấu trúc dữ liệu hoặc giải thuật"* và *"viết template / thư viện generic"* nằm trong mục Ngoài phạm vi. Tuy nhiên, do giảng viên T-Bao dạy cả hai môn và chỉ đạo gộp chung thành một project — **phần CTDL và giải thuật thực hiện theo yêu cầu DSA**.
- **Chiến lược kiến trúc "Hai mặt cắt hoàn hảo" khi bảo vệ:**
  1. **Tách rạch ròi `Domain Core` (OOP) và `DSA Core` (DSA) thông qua Pure Abstract Interface (`IRecordIndex`, `IPriorityDispatcher`, `IPrefixCatalog`...):**
     - Các thực thể nghiệp vụ OOP (`Product`, `Order`, `StockReservation`, `Money`, `IPromotionPolicy`, `OrderService`) **KHÔNG** chứa logic con trỏ node hay hàm băm/sift-up bên trong. Chúng chỉ giữ *business invariants* và gọi vào các interface kho/chỉ mục qua **Dependency Injection (Constructor Injection)**.
     - Các CTDL tự cài đặt từ đầu của DSA (`HashTable`, `IndexedBinaryHeap`, `Trie`, `MergeSort`...) nằm gọn trong namespace/thư mục `dsa/` và đóng vai trò **cài đặt cụ thể (concrete implementation)** cho các interface nói trên (nối lại tại `main()`).
  2. **Khi bảo vệ OOP trước:** Mở `domain/` + `infrastructure/` + `presentation/` — giảng viên thấy 100% thiết kế hướng đối tượng chuẩn mực, class giữ invariant chặt chẽ, RAII, `unique_ptr`, composition/polymorphism, không bị lẫn code thao tác mảng/heap rối vào nghiệp vụ, **không lạm dụng template generic phức tạp** ở phần nghiệp vụ. *(Theo xác nhận của thầy T-Bao ở Mục 12: tầng `dsa/` được phép dùng `template<typename K, typename V>` và `new`/`delete` thủ công với Rule of Five + unit test vòng đời riêng).*
  3. **Khi bảo vệ DSA sau:** Mở `dsa/` + `benchmarks/` + `persistence/` — giảng viên thấy >= 2 cấu trúc dữ liệu tự cài đặt từ đầu thực sự là động cơ lõi (*"records-and-decision engine"*), có phân tích Q1–Q4, xử lý cặp yêu cầu xung đột thật, đo benchmark 10.000 vs 100.000 bản ghi chứng minh tốc độ vượt trội so với linear scan.

---

## 2. Phân tích Chọn Lĩnh vực "Điểm ngọt" (Sweet-Spot Domain Analysis)

### 2.1 Giao điểm danh sách lĩnh vực hai môn

- `OOP_TARGET.pdf` (Mục 2.2) có **13 lĩnh vực**; `DSA_TARGET.md` (Mục 2.2) có **6 lĩnh vực**.
- **6 lĩnh vực giao nhau trực tiếp** xuất hiện ở cả hai tài liệu gồm:
  1. Thư viện / mượn tài liệu
  2. Đăng ký học phần & danh sách chờ (waitlist)
  3. Hồ sơ & lượt khám / hàng đợi bệnh nhân phòng khám
  4. **Kho hàng & xử lý đơn hàng thương mại điện tử**
  5. Đặt vé sự kiện / rạp phim / xe khách
  6. **Ticket hỗ trợ khách hàng**
- *7 lĩnh vực chỉ có ở OOP* (Bãi giữ xe, Ví điện tử căng tin, Game RPG theo lượt, Nhà thông minh, Ngân hàng đề trắc nghiệm, Mượn thiết bị PTN Khoa, Trình soạn thảo dòng lệnh): **Không nên chọn** trừ khi muốn làm thêm thủ tục nộp *Phiếu đề xuất lĩnh vực riêng <= 1 trang* cho cả hai môn (và nhiều bài như Game RPG hay Trình soạn thảo rất gượng khi đẩy lên quy mô 100.000 bản ghi cho DSA).

### 2.2 Bảng đánh giá 6 lĩnh vực chung theo bộ tiêu chí kép (OOP + DSA)

| Lĩnh vực | Sức mạnh OOP (MC1–MC3, Ownership, Value Obj, CR Tuần 11) | Sức mạnh DSA (Scale 10k–100k+, MC1, MC2, Xung đột không-LRU, >=2 CTDL tự cài) | Khớp nhóm 5 người & Mức độ rủi ro Ngoài phạm vi | Xếp hạng |
| :--- | :--- | :--- | :--- | :---: |
| **4. Kho hàng & Xử lý Đơn hàng TMĐT** | **Cực mạnh:** Tồn kho >= 0 & state machine đơn hàng (MC1); `StockReservation` chuyển giao/hết hạn + RAII CSV/Log (MC2); Khuyến mãi & Phí ship đa biến thể (MC3 -> cực khớp CR Tuần 11); Value objects (`Money`, `Sku`). | **Cực mạnh:** 10k–100k+ SKU & đơn hàng hoàn toàn tự nhiên. MC1 tra cứu SKU/OrderId; MC2 ưu tiên giao gấp + range query giá/ngày; Xung đột thật: *Cập nhật độ ưu tiên / hủy đơn bất kỳ theo ID trong hàng đợi ưu tiên* (`IndexedBinaryHeap` = HashMap + Heap) — **khác hẳn ví dụ LRU Cache**. Bulk load dùng MergeSort + BinarySearch rất hợp lý. | Rất dễ chia 5 module độc lập có cam kết sâu. Không bị trôi sang Graph nếu không làm "định tuyến giao hàng". | **#1 (KHUYẾN NGHỊ SỐ 1)** |
| **6. Ticket Hỗ trợ Khách hàng** | **Rất mạnh:** Ticket đã đóng không sửa, mỗi ticket đúng 1 agent phụ trách (MC1); chuyển giao/điều phối ticket giữa các hàng đợi/agent + RAII log (MC2); quy tắc leo thang & SLA theo gói khách hàng (MC3 -> CR Tuần 11 dễ). | **Rất mạnh:** 10k–100k ticket doanh nghiệp rất thực tế. MC1 tra cứu `TicketId`; MC2 ưu tiên SLA khẩn cấp + duyệt theo ngày/mức SLA; Xung đột thật: nâng cấp độ ưu tiên / đóng ticket đang nằm giữa hàng đợi SLA (`IndexedHeap` + `HashTable`) hoặc tra cứu nhanh + duyệt khoảng thời gian. | Nghiệp vụ gọn, ít edge case lặt vặt, rất dễ chia 5 người. Rủi ro ngoài phạm vi gần như bằng 0. | **#2 (Á QUÂN XUẤT SẮC)** |
| **5. Đặt vé Sự kiện / Rạp phim / Xe khách** | **Mạnh:** Không bán trùng ghế, giá theo loại ghế/khách/ngày lễ (MC1, MC3); giữ chỗ 15 phút tự trả lại -> demo `FakeClock` rất đẹp cho MC2. | **Khá–Mạnh:** 10k–100k vé/suất chiếu hợp lý. MC1 tra cứu mã vé/suất; MC2 lọc suất theo khoảng giờ hoặc ghế trống theo mức giá; cần thiết kế xung đột cẩn thận để không bị gượng hoặc giống LRU. | Trung bình. Dễ bị cám dỗ vẽ giao diện sơ đồ ghế (rủi ro trôi sang UI/Ngoài phạm vi OOP 6.4). | **#3 (Dự phòng)** |
| **1. Thư viện / Mượn tài liệu** | **Tốt:** 1 bản sao chỉ ở 1 người, gia hạn/phạt theo hạng thành viên (MC1–MC3). | **Khá:** 10k–100k đầu sách/bản sao ổn. Nhưng "gần đây" dễ khiến nhóm trượt vào chép LRU Cache Ch.16 (bị cấm ở DSA Mục 18). | Rất phổ biến, nhiều nhóm chọn -> khó tạo dấu ấn nếu phân tích chưa sâu; dễ trùng ý tưởng. | **#4** |
| **2. Đăng ký Học phần & Waitlist** | **Khá:** Sĩ số không vượt, trùng lịch, tiên quyết. | **Trung bình–Yếu:** Khó biện minh quy mô 100.000 lớp học phần/sinh viên ở một trường cho benchmark; waitlist chỉ là FIFO đơn giản. | **Rủi ro cao:** "Điều kiện tiên quyết" và "không trùng lịch / tối ưu lịch" rất dễ trượt sang **Graph (DAG / Topological Sort)** hoặc Backtracking — bị loại ở cả DSA Mục 6.4 và OOP Mục 6.4! | **#5 (Không khuyến nghị)** |
| **3. Hồ sơ & Lượt khám Phòng khám** | **Khá:** Hồ sơ đã ký bất biến, triage đa tiêu chí. | **Trung bình:** Hàng đợi ưu tiên triage tốt, nhưng 100.000 bệnh nhân *đang chờ khám cùng lúc* thiếu tự nhiên (phải chuyển sang lưu 100k hồ sơ lịch sử lượt khám mới hợp lý). | Nghiệp vụ y tế nhiều trạng thái phụ phức tạp, khó giữ gọn trong 30h/SV nếu ôm đồm. | **#6 (Không khuyến nghị)** |

### 2.3 Đề xuất thiết kế chi tiết cho Lĩnh vực #1: Kho hàng & Xử lý Đơn hàng Thương mại điện tử **[ĐÃ ĐƯỢC GIẢNG VIÊN DUYỆT CHÍNH THỨC]**

> *Lĩnh vực này khớp tự nhiên 100% cả OOP Mục 2.2 ("Tồn kho không âm; đơn hàng chỉ đi theo đúng trình tự trạng thái; khuyến mãi và phí vận chuyển thay đổi liên tục") lẫn DSA Mục 2.2 ("tra cứu, duyệt sản phẩm, ưu tiên xử lý đơn gấp, và xem danh sách vừa xem / vừa nhập kho").*

- **Ánh xạ yêu cầu OOP (ví dụ định hướng, cần tự diễn giải lại ở D1/D2 không nêu tên class/pattern trước):**
  - **MC1 (Đối tượng luôn hợp lệ):** Sản phẩm tồn kho vật lý >= lượng giữ chỗ >= 0; Đơn hàng chỉ chuyển trạng thái hợp lệ (`Draft -> Confirmed -> Packed -> Shipped -> Delivered` hoặc `Cancelled` trước khi giao; đơn đã `Shipped`/`Delivered`/`Cancelled` là bất biến, cấm sửa dòng hàng); Mã SKU & Số lượng/Tiền tệ (`Money`) không âm, cùng đơn vị tiền tệ.
  - **MC2 (Vòng đời & Sở hữu tường minh + RAII):** Khi tạo/xác nhận đơn hàng, hệ thống tạo phiếu giữ chỗ (`Reservation`) liên kết tới sản phẩm trong kho (nhiều nơi tham chiếu tới sản phẩm, nhưng kho sở hữu duy nhất `Product`, đơn hàng sở hữu dòng hàng, phiếu giữ chỗ có vòng đời chuyển từ `Active -> Committed` hoặc `Expired/Released` khi quá hạn/hủy đơn mà không để lại dangling pointer). Tài nguyên phi bộ nhớ: RAII ghi nhật ký kiểm toán đơn hàng (`AuditLogWriter`) và nạp/lưu CSV/JSON khi khởi động/thoát kể cả khi phát sinh ngoại lệ.
  - **MC3 (Hành vi nhiều biến thể):** Chính sách tính giá khuyến mãi (theo % đơn hàng, theo bậc số lượng, miễn phí vận chuyển theo hạng/ngưỡng đơn) và chính sách tính mức độ ưu tiên xử lý đơn — thêm chính sách mới hoặc kết hợp quy tắc mới (sẵn sàng đón *Change Request Tuần 11*) mà **không sửa** code tính tổng của `Order`.
  - **Phụ thuộc thay thế được (Fake):** Đồng hồ hệ thống (`IClock` -> `FakeClock` test phiếu giữ chỗ hết hạn sau 15 phút), Bộ sinh mã/ngẫu nhiên (`IIdGenerator` -> `FakeIdGenerator`), Bộ lưu trữ (`IOrderStorage` -> `InMemoryStorage`), Ghi log (`IAuditLogger` -> `SpyLogger`).
  - **Dịch sang Python (2–4 class):** Dịch Value Object `Money`, `Sku` (hoặc `ProductSnapshot`) + Interface chính sách `PromotionPolicy` (`Protocol`/`ABC`) + 2 lớp chính sách cụ thể để so sánh equality/hashing (`__eq__`/`__hash__`), kiểu cấu trúc/vịt vs danh nghĩa (`Protocol` vs `virtual`), immutability (`frozen dataclass`), GC vs deterministic RAII.

- **Ánh xạ yêu cầu DSA (lấy điểm tối đa Ch. 16 + Benchmark + Xung đột thật):**
  - **Quy mô thực nghiệm (DSA Mục 5.3):** Nạp dữ liệu giả lập ở **10.000** và **100.000 bản ghi** (sản phẩm SKU + đơn hàng) tại bước bulk load.
  - **MC1 (Tra cứu chính xác quy mô lớn):** Tra cứu tức thời thông tin sản phẩm theo `SKU` hoặc tra cứu đơn hàng theo `OrderId` khi có 100.000 bản ghi (so sánh thời gian thực nghiệm với quét tuyến tính $O(N)$).
  - **MC2 (Thứ tự / Khoảng / Cực trị):** (a) Điều phối liên tục lấy đơn hàng có độ ưu tiên xử lý cao nhất (theo thời hạn SLA giao gấp + giá trị/hạng đơn) trong luồng đơn đến; và/hoặc (b) Lọc danh sách sản phẩm trong khoảng giá `[min_price, max_price]` hoặc đơn hàng trong khoảng thời gian `[t1, t2]`.
  - **Xung đột thật (DSA Mục 5.4 — KHÔNG dùng lại ví dụ LRU Cache!):**
    - *Xung đột tự nhiên:* Nhân viên vận hành vừa cần **lấy ngay đơn khẩn cấp nhất tiếp theo** (cực trị ưu tiên), vừa thường xuyên nhận yêu cầu **hủy đơn hoặc nâng cấp hỏa tốc cho một `OrderId` bất kỳ đã nằm sẵn trong hàng đợi**. Một Min/Max-Heap thuần chỉ lấy cực trị $O(\log N)$ nhưng tìm `OrderId` mất $O(N)$; một Hash Table tìm `OrderId` trong $O(1)$ nhưng lấy cực trị mất $O(N)$.
    - *Giải pháp Composition chuẩn DSA:* Xây dựng cấu trúc kết hợp **Indexed Priority Queue (Binary Heap tự cài + Hash Table ánh xạ `OrderId -> heap_index`)** luôn giữ đồng bộ vị trí khi `sift_up` / `sift_down` / `swap`, đạt tra cứu & cập nhật ưu tiên/hủy bất kỳ $O(\log N)$ và lấy cực trị $O(\log N)$!
  - **Yêu cầu tự lựa chọn bổ sung (khác biệt, không lặp MC1/MC2):**
    1. *Tìm kiếm gợi ý tức thời theo tiền tố tên/mã sản phẩm* (gõ vài ký tự đầu ra tối đa $K$ sản phẩm khớp theo thứ tự từ điển -> dẫn tự nhiên tới **Trie tự cài**, khớp phạm vi DSA Mục 6.2).
    2. *Hoàn tác (Undo) thao tác điều chỉnh tồn kho/giá gần nhất* của nhân viên kho (Dual Stack hoặc Command Stack) / hoặc *Nhật ký $K$ lô hàng vừa nhập kho gần nhất* (Circular Buffer / Doubly Linked List).
    3. *Báo cáo top-K / phân trang theo khoảng giá từ dữ liệu nạp hàng loạt* (dùng **Merge Sort tự cài + Binary Search** ở bước bulk load, phủ luôn cả CLO4 & CLO6 củng cố!).
  - **>= 2 CTDL tự cài từ đầu trung tâm (thực tế có 3–4 CTDL rõ nét cho 5 thành viên):** (1) **Hash Table tự cài** (Open Addressing Linear Probing với Tombstone hoặc Separate Chaining), (2) **Indexed Binary Heap tự cài**, (3) **Trie tự cài** (có đếm/gợi ý top-K theo tiền tố), (4) **Dynamic/Sorted Array + Merge Sort & Binary Search tự cài** (hoặc Undo Dual Stack / Circular Buffer).
  - *Cảnh báo phạm vi:* Tuyệt đối **KHÔNG** thêm tính năng "tìm đường giao hàng ngắn nhất", "tối ưu lộ trình shipper", hay "gợi ý giỏ hàng bằng đồ thị" vì sẽ vi phạm DSA Mục 6.4 (Graph/Shortest Path/DP/Greedy).

---

## 3. Toàn bộ Yêu cầu Chức năng & Kỹ thuật

### 3.1 Phần OOP (`OOP_TARGET.pdf` Mục 5)

#### A. Ba yêu cầu bắt buộc chung (MC1–MC3)
1. **MC1 — Đối tượng luôn hợp lệ (Invariants):**
   - Ít nhất một thực thể cốt lõi có trạng thái hợp lệ bị ràng buộc bởi quy tắc nghiệp vụ (số lượng không âm, không trùng, đúng trình tự trạng thái, đã chốt thì không sửa...).
   - Hợp lệ ngay từ lúc khởi tạo (constructor); mọi thao tác công khai đều giữ nguyên tính hợp lệ; mọi thao tác vi phạm phải bị từ chối an toàn (throw exception hoặc trả về trạng thái lỗi chuẩn xác) **không để đối tượng rơi vào trạng thái dở dang**.
2. **MC2 — Vòng đời và sở hữu tường minh + RAII phi bộ nhớ:**
   - Ít nhất một chỗ một đối tượng được nhiều nơi biết đến, được chuyển giao quyền sở hữu, hoặc bị hủy trong khi nơi khác còn tham chiếu.
   - Phân định rõ ai sở hữu (`unique_ptr` / thành viên giá trị), ai chỉ quan sát (tham chiếu / con trỏ thô không sở hữu, không để dangling pointer/reference).
   - Ít nhất **một tài nguyên không phải bộ nhớ** (file log, file CSV/JSON dữ liệu...) được giải phóng tự động đúng lúc theo RAII, **kể cả khi xảy ra ngoại lệ**.
3. **MC3 — Hành vi có nhiều biến thể:**
   - Ít nhất một hành vi có nhiều biến thể và khách hàng nêu rõ sẽ còn thêm biến thể mới trong tương lai.
   - Việc thêm một biến thể mới **không được buộc phải sửa code đang dùng hành vi đó** (không dùng chuỗi `if/else` hoặc `switch` theo loại, không dùng `dynamic_cast`).

#### B. Yêu cầu do nhóm tự lựa chọn (OOP Mục 5.2)
- Quy định trong tài liệu: **2–3 thao tác hoặc quy tắc nghiệp vụ bổ sung**, và **"bằng hoặc nhiều hơn số thành viên: mỗi thành viên sở hữu ít nhất một yêu cầu"**. **Đã chốt với thầy T-Bao:** Nhóm 5 thành viên mở rộng lên **5 yêu cầu tự lựa chọn (`SR1`–`SR5`)**, mỗi thành viên sở hữu trọn vẹn 1 yêu cầu (chi tiết xem [TEAM_PLAN.md](TEAM_PLAN.md)).
- Bắt buộc thỏa **cả 3 điều kiện**:
  1. Là thao tác hoặc quy tắc người dùng thực sự cần;
  2. Diễn đạt bằng ngôn ngữ nghiệp vụ, **tuyệt đối không nêu tên class, quan hệ hay pattern**;
  3. Đủ khác biệt, không phải MC1–MC3 viết lại.

#### C. 4 Bằng chứng giữ cam kết và an toàn vòng đời (OOP Mục 5.3)
1. **Kiểm thử toàn diện mọi cam kết:** Bao gồm trường hợp hợp lệ, trường hợp biên, và trường hợp cố tình vi phạm (khởi tạo với dữ liệu sai, gọi thao tác sai trình tự). Tự viết bộ test (`hàm test + assert` hoặc test harness nhỏ của nhóm; không bắt buộc thư viện unit test bên ngoài).
2. **Biên dịch sạch hoàn toàn:** Với `-std=c++17 -Wall -Wextra` — không còn cảnh báo nào (hoặc mỗi cảnh báo bắt buộc còn lại đều phải có giải thích).
3. **Chạy sạch dưới Sanitizer (trên Ubuntu):** Chạy toàn bộ bộ test với `-fsanitize=address,undefined` — không memory leak, không use-after-free, không double-free, không undefined behavior.
4. **Nhật ký vòng đời (Lifetime log):** Ít nhất 1 kịch bản liên quan đến MC2 in ra thời điểm **tạo, chuyển giao và hủy** các đối tượng, kèm **sơ đồ vòng đời hoặc ownership map** giải thích khớp từng dòng log đó.

#### D. Quyết định thiết kế cạnh tranh (OOP Mục 5.4 — Bắt buộc)
- Ít nhất **1 quyết định** có **2 phương án thực sự khả thi** (cả hai đều giải được bài toán nhưng đánh đổi khác nhau — ví dụ: Kế thừa vs Composition cho MC3; `unique_ptr` + observer vs `shared_ptr` cho MC2; Value Object vs Entity; Trách nhiệm đặt ở Entity vs Coordinator; Abstract class vs Pure interface).
- Phải trình bày đủ 5 yếu tố: (1) Phác thảo code/sơ đồ cho cả 2 phương án; (2) So sánh theo bảng 7 tiêu chí (Mục 4.1); (3) Phương án được chọn; (4) Đánh đổi (trade-off) đã chấp nhận; (5) Điều kiện khiến lựa chọn đó không còn đúng nữa.

#### E. Yêu cầu thay đổi giữa kỳ — Change Request (OOP Mục 5.5)
- **Tuần 11:** Giảng viên đưa 1 yêu cầu thay đổi viết bằng ngôn ngữ khách hàng phù hợp với lĩnh vực của nhóm. **Lưu ý đã xác nhận:** Change Request có khả năng yêu cầu thay đổi **cả quy tắc tầng Domain OOP lẫn truy vấn ở tầng DSA** — kiến trúc giao tiếp qua Pure Abstract Index Interfaces & template CTDL phải sẵn sàng cho kịch bản này.
- **Nhiệm vụ trước Tuần 12:**
  1. Cài đặt xong thay đổi vào hệ thống (cả OOP & DSA nếu có);
  2. Nộp **báo cáo tác động ngắn** (thuộc D6): liệt kê file/class phải sửa, file/class không phải sửa, và giải thích vì sao;
  3. Nếu thay đổi buộc sửa nhiều chỗ: chỉ rõ điểm yếu của thiết kế ban đầu và thực hiện (hoặc đề xuất) refactor khắc phục.

---

### 3.2 Phần DSA (`DSA_TARGET.md` Mục 5)

#### A. Hai yêu cầu bắt buộc chung (MC1 & MC2)
1. **MC1 — Tra cứu chính xác ở quy mô lớn:** Lấy ra đúng 1 bản ghi theo một trường khóa quan trọng, tin cậy, ở quy mô mà quét tuyến tính (linear scan) sẽ bị chậm.
2. **MC2 — Truy xuất theo thứ tự / khoảng / mức ưu tiên:** Lĩnh vực có ít nhất 1 thao tác thường xuyên cần đến thứ tự: trả kết quả đã sắp xếp, lấy một khoảng giá trị (range), hoặc lặp đi lặp lại việc lấy phần tử cực trị (ưu tiên cao nhất / sớm nhất) — loại câu hỏi mà Hash Table thuần không thể trả lời.

#### B. Yêu cầu do nhóm tự lựa chọn (DSA Mục 5.2)
- Nhóm thống nhất **5 thao tác bổ sung (`SR1`–`SR5`)** (khớp với yêu cầu mở rộng cho 5 thành viên ở trên) đến từ phân tích riêng của nhóm (không sao chép từ danh sách có sẵn hay nhóm khác).
- Thỏa **3 điều kiện**: (1) Người dùng thực sự cần; (2) Diễn đạt **không nêu tên** cấu trúc dữ liệu; (3) Đủ khác biệt, không lặp lại MC1/MC2.

#### C. Bằng chứng hiệu năng thực nghiệm (DSA Mục 5.3)
- Chứng minh bằng số liệu chạy thật rằng giải pháp MC1/MC2 chạy đúng theo phân tích Big-O lý thuyết và vượt trội so với cách làm tuyến tính (*naive linear scan*).
- Quy mô tối thiểu (nếu lĩnh vực không có cơ sở đặc thù nhỏ hơn):
  - Ít nhất **10.000 bản ghi giả lập**;
  - Đo ở ít nhất **2 mốc quy mô cách nhau >= 1 bậc độ lớn** (order of magnitude), ví dụ **10.000** và **100.000** bản ghi (nên đo thêm mốc trung gian 25k/50k hoặc 200k để vẽ biểu đồ đường mượt khi bảo vệ!).
- **Xác nhận quy mô với giảng viên** vào mốc Ngày 12. Điểm lấy số liệu tự nhiên nhất là bước nạp hàng loạt (bulk load) và truy vấn sau nạp của tầng Persistence.

#### D. Yêu cầu xung đột bắt buộc (DSA Mục 5.4)
- Có ít nhất **1 cặp yêu cầu thực sự xung đột nhau** (không một CTDL đơn lẻ nào đã học xử lý tốt cả hai).
- Giải quyết bằng một trong hai hướng:
  1. **Kết hợp cấu trúc (Composition):** dùng 2 cấu trúc, mỗi cấu trúc lo một vế và giữ chúng **luôn đồng bộ** khi thêm/sửa/xóa.
  2. **Đánh đổi có chủ đích trên một cấu trúc (Trade-off):** chọn 1 cấu trúc, chỉ rõ thao tác nào bị hy sinh và lý do chấp nhận được trong lĩnh vực.
- **Lưu ý đỏ:** Nghiêm cấm chép nguyên ví dụ *LRU Cache* trong Chương 16 giáo trình DSA!

---

## 4. Kiến thức, Phương pháp & Phạm vi Bắt buộc

### 4.1 Khung phương pháp & Cơ chế OOP (`OOP_TARGET.pdf` Mục 6)

#### A. Bộ câu hỏi thiết kế P1–P5 & 7 Tiêu chí đánh giá (Bắt buộc cho MỌI class và quan hệ quan trọng)
- **P1 — Cam kết:** Đối tượng hứa điều gì về trạng thái (*invariant*)? Constructor nào thiết lập cam kết? Thao tác công khai nào có thể phá cam kết, và interface chặn bằng cách nào?
- **P2 — Trách nhiệm:** Ai nắm thông tin cần thiết? Class có quá nhiều hay quá ít trách nhiệm (*cohesion*)? Nơi gọi đang hỏi rồi tự làm hay bảo đối tượng làm (*tell-don't-ask*)?
- **P3 — Vòng đời & Sở hữu:** Ai tạo, ai sở hữu, ai chỉ quan sát, khi nào bị hủy? Copy, move, hay cấm cả hai? Giá trị (*value*) hay thực thể có định danh (*entity*)?
- **P4 — Quan hệ:** "Là-một" (*is-a*) hay "có-một" (*has-a*)? Nếu kế thừa, lớp con có giữ mọi cam kết của lớp cha không (*substitutability*)? Nếu composition, phần có sống lâu hơn toàn thể không?
- **P5 — Biến thiên & Phụ thuộc:** Điều gì sẽ thay đổi, điều gì phải đứng yên khi nó thay đổi? Phụ thuộc nào cần tách sau một interface để thay thế hoặc kiểm thử?
- **7 Tiêu chí đánh giá thiết kế:** (1) `responsibility`, (2) `cohesion`, (3) `coupling`, (4) `substitutability`, (5) `extensibility`, (6) `complexity`, (7) `lifetime safety`. Mọi quyết định đều phải nêu **Trade-off** và **Điều kiện lựa chọn không còn đúng**.

#### B. Bảng 11 cơ chế C++17 & Dịch sang Python bắt buộc (OOP Mục 6.2)

| # | Cơ chế | Chương | Yêu cầu tối thiểu phải có và kiểm chứng được trong code |
| :-: | :--- | :---: | :--- |
| 1 | **Cam kết viết thành văn** | 4 | Mọi class quan trọng có comment ghi rõ invariant ở đầu class và có test kiểm chứng tương ứng. |
| 2 | **Constructor thiết lập cam kết** | 5 | Đối tượng không thể được tạo ở trạng thái sai; dùng `explicit` cho constructor 1 tham số phù hợp; tạo thất bại thì từ chối an toàn (exception). |
| 3 | **Đóng gói & const-correctness** | 3, 4, 6 | Không có setter cho mọi field theo phản xạ; mọi getter/hàm không đổi trạng thái gắn `const`; truyền tham số bằng `const&` khi phù hợp. |
| 4 | **Value object** | 8 | Ít nhất 1 khái niệm được mô hình như giá trị (vd: `Money`, `Sku`), có phép so sánh bằng (`==`, `!=`) có nghĩa. |
| 5 | **RAII** | 7 | Ít nhất 1 tài nguyên không phải bộ nhớ (file log, file dữ liệu) tự giải phóng trong destructor, kể cả khi có ngoại lệ. |
| 6 | **Sở hữu tường minh** | 10, 11 | `std::unique_ptr` (hoặc thành viên giá trị) cho sở hữu ở `domain/`; tham chiếu/con trỏ thô chỉ để quan sát; `std::shared_ptr` chỉ dùng khi có lập luận bắt buộc; **0 `new`/`delete` sở hữu trần ở `domain/`**. *(Ngoại lệ đặc cách cho tầng `dsa/`: xem hàng 7).* |
| 7 | **Rule of zero (và Rule of Five cho DSA)** | 9, 11 | Mặc định không tự viết copy/move/destructor (Rule of Zero ở `domain/`). **Riêng các CTDL tự cài từ đầu ở `dsa/`** (`HashTable`, `IndexedHeap`, `Trie`, `CircularBuffer`...) được phép dùng `new`/`delete` thủ công với điều kiện cài đầy đủ **Rule of Five** + **unit test vòng đời riêng** (copy/move/self-assign/destroy) chạy sạch ASan/UBSan. |
| 8 | **Composition & delegation** | 12, 13 | Ít nhất 1 quan hệ toàn thể–bộ phận (*whole-part*) và 1 chỗ ủy thác hành vi (*delegation*). |
| 9 | **Đa hình có biện minh** | 14–18 | Ít nhất 1 họ kiểu dùng `virtual`/`override` hoặc interface thuần, có `virtual ~Base() = default;`; **cấm chẩn đoán loại bằng `switch`/`if` hoặc `dynamic_cast`**. |
| 10 | **Phụ thuộc thay thế được** | 20 | Ít nhất 1 phụ thuộc bên ngoài (đồng hồ, RNG, lưu trữ, log, thông báo...) truyền vào qua constructor (DI) và có **fake viết tay** chạy trong bộ test. |
| 11 | **Dịch có giới hạn sang Python** | 8, 19 | Dịch **2–4 class** (chứa >= 1 value object hoặc 1 interface) sang **Python 3.12+** (có type hints + `pytest`), giữ nguyên hợp đồng, kèm **bảng so sánh ngữ nghĩa**: equality (`operator==` vs `__eq__`/`__hash__`), sở hữu/RAII vs GC/reference counting/`with`, interface danh nghĩa (`virtual`) vs cấu trúc/vịt (`Protocol`/`ABC`), kiểm soát truy cập (`private`/`const` vs quy ước `_`/`@dataclass(frozen=True)`). |

#### C. Kế thừa, Pattern & Ngoài phạm vi OOP
- **Kế thừa & Pattern (OOP Mục 6.3, Ch. 21 — Strategy, Template Method, Factory, Observer):** Không bắt buộc số lượng tối thiểu. Nếu interface + composition giải quyết tốt hơn cây kế thừa thì dùng composition và giải thích trong báo cáo. Mọi pattern sử dụng phải chứng minh: **(1) Vấn đề thật trong lĩnh vực trước khi gọi tên -> (2) Chi phí thêm vào -> (3) Khi nào không nên dùng**. Cây kế thừa sâu > 2 tầng phải có lập luận riêng theo P4.
- **Ngoài phạm vi OOP (Mục 6.4):** Cấm GUI/Web framework (Qt, ImGui, web app làm giao diện chính), CSDL/ORM, đa luồng/đồng thời/mạng, metaprogramming/reflection, lập trình hàm làm mô hình chính. *(Đã chốt với GV: tự cài CTDL/giải thuật theo yêu cầu DSA và được dùng `template<typename K, typename V>` cho `HashTable`, `IndexedHeap`, `CircularBuffer`... tại `src/dsa/`, đồng thời giữ `src/domain/` không viết thư viện generic).*

---

### 4.2 Khung phương pháp & Phạm vi DSA (`DSA_TARGET.md` Mục 6)

#### A. Khung lựa chọn Chương 16 (Bắt buộc cho MỌI yêu cầu MC1, MC2 và tự lựa chọn)
1. **Bảng so sánh theo 7 tiêu chí:**
   - (1) `find-by-key`, (2) `find-by-position`, (3) chi phí `insert/delete`, (4) `ordered traversal`, (5) `range/neighbour query`, (6) `extremes`, (7) `worst-case vs. average-case`.
2. **Quy trình quyết định Q1–Q4:**
   - **Q1** — Có cần thứ tự không?
   - **Q2** — Loại key là gì, workload ra sao (tỉ lệ đọc/ghi/xóa/truy vấn)?
   - **Q3** — Có chấp nhận được worst-case không (vd: $O(N)$ collision ở Hash Table hay $O(N)$ BST lệch)?
   - **Q4** — Các yếu tố phi tiệm cận là gì (tính định vị bộ nhớ đệm/cache locality, bộ nhớ phụ, chi phí cấp phát node)?
3. **Bắt buộc kết luận:** Nêu rõ **Trade-off đã chấp nhận** và **Điều kiện khiến lựa chọn đó không còn đúng nữa**.

#### B. Cấu trúc được phép & Yêu cầu tự cài đặt (DSA Mục 6.2 & 6.3)
- **Các CTDL trong phạm vi Ch. 1–16:** Dynamic array, sorted array; singly/doubly linked list; stack, queue, deque; hash table; balanced BST (*chỉ cần hiểu khái niệm tự cân bằng, không ép tự cài đặt phép xoay AVL/Red-Black*); binary heap / priority queue; Trie và Union-Find (*chỉ dùng khi yêu cầu tự lựa chọn thực sự cần tìm tiền tố hoặc kiểm tra cùng nhóm*).
- **Yêu cầu tự cài đặt từ đầu (From Scratch):** Tối thiểu **>= 2 cấu trúc dữ liệu quan trọng, thực sự trung tâm** trong thiết kế được chọn qua Q1–Q4 (không lấy 2 cấu trúc quá dễ hoặc trùng chức năng để đối phó).
- **Giải thuật nạp dữ liệu (Mục 6.3):** Merge Sort hoặc Quicksort để chuẩn bị dữ liệu nạp hàng loạt, kết hợp Binary Search để truy vấn; nếu thực sự không cần phải giải thích rõ trong báo cáo.

#### C. Ngoài phạm vi TUYỆT ĐỐI của DSA (DSA Mục 6.4)
- **TUYỆT ĐỐI KHÔNG ĐƯỢC DÙNG / ĐỀ XUẤT:** Biểu diễn và duyệt đồ thị (`Graph`, `BFS`, `DFS`), thuật toán đường đi ngắn nhất (`Dijkstra`, `Bellman-Ford`...), cây khung nhỏ nhất (`Prim`, `Kruskal`), thiết kế thuật toán `Greedy`, `Dynamic Programming`, `Backtracking`, lập luận `P/NP / intractability`.
- Nếu tính năng có dấu hiệu trượt sang các nội dung này -> **phải cắt/điều chỉnh đề bài ngay ở giai đoạn Conceive**.

---

## 5. Kiến trúc Hệ thống Hợp nhất, Sơ đồ & Giao diện

### 5.1 Kiến trúc 3 tầng chuẩn hóa cho hai buổi bảo vệ

Để bảo vệ OOP không bị lẫn code thao tác cấu trúc dữ liệu thô và bảo vệ DSA nhìn thấy rõ động cơ lõi, dự án dùng **kiến trúc 3 tầng** (tầng Core chia 2 sub-layer giao tiếp qua Abstract Interface):

```text
+-------------------------------------------------------------------+
|  1. PRESENTATION (src/presentation/ + optional viz/)              |
|     - CLI Menu / Command Runner / Demo Script                     |
|     - (DSA Optional) Web Visualization tĩnh (HTML + Chart.js)     |
|       đọc file JSON benchmark để minh họa biểu đồ & cấu trúc      |
|     [CẤM]: Chứa quy tắc nghiệp vụ OOP; chứa logic CTDL DSA        |
+-------------------------------------------------------------------+
                                  | gọi
                                  v
+-------------------------------------------------------------------+
|  2. CORE = DOMAIN CORE (OOP)  <---(Pure Abstract Interfaces)--->  |
|            + DSA CORE (DSA Engine)                                |
|                                                                   |
|  [2a. src/domain/ — Trọng tâm bảo vệ OOP]                         |
|   - Entities, Value Objects, Policy Interfaces (Strategy...)      |
|   - Giữ mọi Invariant (MC1), Ownership/Reservation (MC2)          |
|   - Khai báo Interface cho Storage, Clock, Logger & Index Engine  |
|   [CẤM]: #include <fstream>, <chrono>, <random>, thư viện ngoài   |
|                                                                   |
|  [2b. src/dsa/ — Trọng tâm bảo vệ DSA]                            |
|   - Các CTDL tự cài từ đầu (HashTable, IndexedHeap, Trie, Sort)   |
|   - Thực thi mọi truy vấn MC1, MC2, Xung đột, Tự lựa chọn         |
|   - Cài đặt các Index/Queue Interface mà Domain Core khai báo     |
+-------------------------------------------------------------------+
                                  ^ cài đặt interface
                                  |
+-------------------------------------------------------------------+
|  3. INFRASTRUCTURE / PERSISTENCE (src/infrastructure/)            |
|     - CsvStorage / JsonStorage (nạp khi mở, ghi khi lưu/đóng,     |
|       mở/đóng file bằng RAII, trích dẫn nếu dùng JSON header-only)|
|     - SystemClock, FileAuditLogger (RAII)                         |
|     - Hand-written Fakes (tests/fakes/): FakeClock, SpyLogger...  |
|     [CẤM]: Ra quyết định nghiệp vụ (vd tự check tồn kho khi đọc);  |
|            CẤM dùng SQLite WHERE / ORDER BY thay thế DSA Core!    |
+-------------------------------------------------------------------+

* Composition Root (src/main.cpp): Nơi DUY NHẤT khởi tạo lớp thật và
  truyền phụ thuộc qua constructor vào Domain Core.
```

> **Quyết định lưu trữ khuyến nghị:** Dùng **CSV hoặc JSON (RAII file stream)** thay vì SQLite. Việc này vừa thỏa mãn 100% OOP Mục 7.3 (chỉ dùng file văn bản/CSV/JSON, không CSDL) vừa thỏa mãn 100% DSA Mục 7.3 (không rủi ro bị nghi ngờ dùng SQL query). Nếu dùng thư viện JSON header-only (như `nlohmann/json`), phải **trích dẫn nguồn đầy đủ** trong báo cáo & file mã nguồn.

### 5.2 Yêu cầu Sơ đồ (OOP Mục 8) & Visualization (DSA Mục 8)

- **Sơ đồ bắt buộc (OOP):**
  1. **Focused Class Diagram:** Chỉ hiển thị các class và quan hệ quan trọng (Composition, Aggregation, Association, Dependency, Inheritance/Realization) — **bắt buộc khớp 100% với code thực tế**.
  2. **Ownership Map cho kịch bản MC2:** Chỉ rõ ai sở hữu (`unique_ptr`/value), ai quan sát (raw pointer/ref), điểm chuyển giao (`std::move`) và thời điểm hủy — khớp 100% với **Lifetime Log**.
  3. **Thẻ CRC (Class–Responsibility–Collaborator)** cho mọi class quan trọng.
- **Sơ đồ khuyến khích (OOP — rất hữu ích khi vấn đáp):** Object diagram tại một thời điểm cụ thể, Lifetime timeline, Routed-call diagram cho một lời gọi hàm ảo đa hình.
- **Giao diện & Visualization:**
  - OOP: Console rõ ràng là hoàn toàn đủ; giao diện đẹp không cộng điểm kỹ thuật, chỉ hỗ trợ tiêu chí Giao tiếp (Mục E) khi làm rõ hành vi đối tượng.
  - DSA: **Khuyến khích mạnh** làm một trang HTML tĩnh hoặc biểu đồ SVG/HTML đọc dữ liệu benchmark thực tế và trực quan hóa trạng thái Heap/Trie để trình chiếu lúc bảo vệ (tiêu chí Giao tiếp E). Nếu không làm web visualization, phải giải thích ngắn gọn trong D3 và bù bằng output console có chú thích / trace table.

---

## 6. Sản phẩm Bàn giao (D1–D9) & Ma trận Chia việc Nhóm 5 Thành viên

### 6.1 Danh mục Sản phẩm Bàn giao (D1–D9) — Nộp 2 Bộ Báo cáo Riêng (`docs/oop/` & `docs/dsa/`)

> **Quy định đã chốt:** Nhóm nộp **2 bộ hồ sơ báo cáo riêng biệt** theo đúng yêu cầu & rubric của từng môn (`docs/oop/` cho OOP và `docs/dsa/` cho DSA), cùng trỏ về một repo mã nguồn C++17 + Python 3.12+ chung.

| Mã | Nội dung cần chuẩn bị để phủ 100% cả OOP & DSA | Cấp độ | Mốc nộp (OOP / DSA) |
| :-: | :--- | :---: | :--- |
| **D1** | **Bài đọc-hiểu & diễn giải đề bài cá nhân (tối đa 1 trang/người):** Tự phân tích bối cảnh, người dùng, điều "không bao giờ được sai", trường hợp biên và tập trách nhiệm/thao tác ứng viên **trước khi nhóm họp lần đầu**. *(Viết riêng 5 bản cho `docs/oop/D1_individual/` và 5 bản cho `docs/dsa/D1_individual/`).* | Cá nhân (x5) | Conceive (Tuần 4 / Ngày 5) |
| **D2** | **Tài liệu Yêu cầu & Bài toán:** Người dùng, kịch bản sử dụng, ràng buộc, tiêu chí thành công; ánh xạ **MC1–MC3 (OOP)** và **MC1–MC2 (DSA)**; **5 yêu cầu tự lựa chọn (`SR1`–`SR5`)** kèm lý do thuyết phục & **tuyên bố người sở hữu từng yêu cầu**. | Nhóm | Conceive (Tuần 4 / Ngày 5) |
| **D3** | **Hồ sơ Thiết kế & Biện minh (Design Dossier):**<br>• *Bản OOP (`docs/oop/D3_oop_design_dossier.md`):* Thẻ CRC, invariant từng class quan trọng, Focused Class Diagram, Ownership Map (MC2), phân tích P1–P5 & 7 tiêu chí, Quyết định cạnh tranh (Mục 5.4 OOP), Phương án bị loại, Sơ đồ kiến trúc 3 tầng, Bảng so sánh ngữ nghĩa phần dịch Python.<br>• *Bản DSA (`docs/dsa/D3_dsa_design_dossier.md`):* Bảng so sánh 7 tiêu chí & Quy trình Q1–Q4 cho mọi yêu cầu, Giải pháp cặp yêu cầu xung đột (Mục 5.4 DSA), Phương án bị loại, Sơ đồ phân tầng DSA & Visualization.<br>*(Ghi rõ tên cá nhân tác giả ở từng phần biện minh!)* | Nhóm + phần cá nhân rõ ràng | Nháp Tuần 7–8 -> Chính thức Tuần 13 / Ngày 13 |
| **D4** | **Mã nguồn hoàn chỉnh & Lịch sử Git:** Code C++17 (3 tầng + fake viết tay + 5 CTDL template/tự cài từ đầu có Rule of Five), phần dịch **Python 3.12+** (2–4 class giữ hợp đồng), git commit gắn liền với đúng quyền sở hữu thành phần của từng trong 5 thành viên (**Hào, Được, Hân, Long, Đạt**). | Nhóm (truy vết cá nhân) | Vertical slice Tuần 9 -> Hoàn chỉnh Tuần 12 / Ngày 12 |
| **D5** | **Kiểm thử, Nhật ký & Bằng chứng Thực nghiệm:**<br>• Bộ test tự động (cả OOP invariant/vi phạm/fake, **unit test Rule of Five riêng cho CTDL DSA**, & edge cases) có phần do từng cá nhân viết.<br>• Bằng chứng biên dịch sạch `-Wall -Wextra` + chạy sạch **ASan/UBSan**.<br>• **Lifetime Log** (kịch bản MC2) khớp Ownership Map.<br>• **Nhật ký Debug** (minh chứng kiên trì qua lỗi thật về vòng đời/sở hữu/dispatch/CTDL).<br>• **Bằng chứng hiệu năng DSA** (10.000 vs 100.000 bản ghi, so sánh linear scan, diễn giải khớp Big-O). | Nhóm + phần cá nhân | Implement (Tuần 9–12 / Ngày 12–15) |
| **D6** | **Hồ sơ Đánh giá, Peer Review & Refactor:**<br>• Mỗi thành viên (x5) viết **1 nhận xét kỹ thuật (Critique / Peer Technical Review)** về thành phần của bạn cùng nhóm (**tối đa 0.5 trang** dựa trên tiêu chí cụ thể — viết cho cả 2 bộ OOP & DSA).<br>• Mỗi thành viên (x5) thực hiện **1 refactor đã kiểm chứng** (giữ nguyên hành vi, có test chứng minh) HOẶC **1 phương án đã cân nhắc rồi bác bỏ**.<br>• **Báo cáo tác động Change Request Tuần 11** (file/class/query sửa, phần giữ nguyên, lý do, điểm yếu & refactor khắc phục). | Cá nhân (x5) + Nhóm | Evaluate/Refactor (Tuần 13 / Ngày 12–13) |
| **D7** | **Nhật ký sử dụng AI & Bài phản tư (Reflection) cá nhân:** 5 bản riêng biệt cho mỗi môn (nêu rõ công cụ, mục đích, phần công việc, cách tự kiểm chứng; kèm >= 1 **AI-Audit** của nhóm cho mỗi môn) + bài phản tư khó khăn cụ thể đã vượt qua. | Cá nhân (x5) | Operate/Defense (Tuần 14–15) |
| **D8** | **Demo nhóm + Bảo vệ cá nhân (Vấn đáp):** Thực hiện cho cả 2 buổi bảo vệ OOP (4p + 3p/người + 2p) và DSA (3p + 2.5p/người + 2p). Kèm **Đánh giá đóng góp chéo bảo mật (Peer Rating)**. | Nhóm + Cá nhân | Defense (Tuần 14–15) |
| **D9** | **Gói nộp bài cuối cùng:** Đóng gói thành **2 gói riêng** (`D9_OOP` và `D9_DSA`) chứa đủ D1–D7 từng môn, mã nguồn, script build/test/benchmark, slide/visualization và file `README.md`. | Nhóm | Defense (Tuần 14–15) |

### 6.2 Ma trận phân công cho Nhóm 5 Thành viên (**Hào, Được, Hân, Long, Đạt**)

Theo Mục 10 & Mục 11 của cả hai tài liệu, **không có chỗ cho thành viên "chỉ làm báo cáo hoặc chỉ thuyết trình"**. Mọi thành viên trong nhóm 5 người bắt buộc đồng thời sở hữu 1 yêu cầu tự chọn (`SR1`–`SR5`), code OOP + code CTDL tự cài + test vòng đời, phần lập luận P1–P5 & Q1–Q4, critique `D6` và bảo vệ chéo `D8`. *(Chi tiết lịch nộp từng tuần xem tại [TEAM_PLAN.md](TEAM_PLAN.md)).*

| Thành viên | SR sở hữu | Sở hữu Module OOP (`src/domain/` & `infrastructure/`) | Sở hữu Thành phần DSA (`src/dsa/` & `benchmarks/`) | Trách nhiệm Thiết kế & Kiểm thử |
| :---: | :---: | :--- | :--- | :--- |
| **Hào** *(Nhóm trưởng)* | **SR1** | `Order` (State machine), `StockReservation` (MC2), `OrderService`, `UndoCommand` | Kiến trúc Interface `Domain ↔ DSA`; **`IndexedHeap<K, V, Compare>`** (đồng bộ Hash+Heap, **Rule of Five**, giải quyết **DSA-Conflict**) + `DualStack` | Chủ trì tích hợp 3 tầng & Composition Root, Decision cạnh tranh #1, Lifetime Log MC2 + CI Ubuntu |
| **Được** | **SR2** | `Product`, `Inventory` (MC1 tồn kho), Value Objects (`Money`, `Sku`, `Quantity`) | **`HashTable<K, V>`** (template, Linear Probing + Tombstone, **Rule of Five**) cho **DSA-MC1** & kiểm trùng lô 100k bản ghi | P1–P5 cho Entities/VOs; Q1–Q4 cho MC1; Chủ trì biên tập D2; Benchmark MC1 vs Linear Scan |
| **Hân** | **SR3** | `IPromotionPolicy`, `IShippingFeePolicy` (MC3), `ReportExporter` + **Dịch Python 3.12+ (3–4 class)** | **`MergeSort<T, Comp>` + `BinarySearchRange`** (**DSA-MC2b** range query + bulk load) + `PrefixSum` | P1–P5 cho hệ thống đa hình & bảng ngữ nghĩa Python; Q1–Q4 cho MC2b; Chủ trì **Báo cáo tác động CR Tuần 11** & AI-Audit |
| **Long** | **SR4** | `IInventoryObserver`, `IOrderEventListener` + các observer cụ thể + `FakeNotifier` | **`Trie`** (node động **Rule of Five**, `pass_count`, xóa an toàn, top-$K$ gợi ý tiền tố) | P1–P5 cho Observer & **Focused Class Diagram / Thẻ CRC**; Q1–Q4 cho Trie; Chủ trì kiểm tra Ubuntu **ASan/UBSan** |
| **Đạt** | **SR5** | `IClock` (`SystemClock` & `FakeClock`), `CsvStorage` (RAII), `FileAuditLogger` (RAII), `PolicyFactory` + Fakes & Presentation CLI | **`CircularBuffer<T>`** (template, **Rule of Five**, cửa sổ FIFO cố định $K$ — khác LRU Cache) + `DataGenerator` 10k/100k + `viz/index.html` | P1–P5 cho Infrastructure/DI/RAII; Q1–Q4 cho CircularBuffer; Chủ trì Nhật ký Debug & gói `D9_DSA` |

---

## 7. Quy định Sử dụng AI & Liêm chính Học thuật

### 7.1 Phân tầng quyền sử dụng AI (Mục 12 của cả hai môn)

| Tầng hệ thống | Mức cho phép | Trách nhiệm bắt buộc |
| :--- | :--- | :--- |
| **Presentation / Web Visualization** | **Dùng rộng rãi** | Được dùng AI cho menu CLI, format bảng, HTML/CSS/Chart.js, boilerplate kết nối. Chỉ cần **ghi chú ngắn** trong Nhật ký sử dụng AI. |
| **Infrastructure / Persistence** | **Có trách nhiệm giải trình** | Hiểu và giải thích được toàn bộ code đọc/ghi file, đặc biệt cơ chế **RAII** đóng tài nguyên khi gặp ngoại lệ. |
| **Domain Core / DSA Core / Phần dịch Python** | **Có trách nhiệm giải trình cao nhất** | Có thể dùng AI sinh bản nháp, gợi ý thuật toán hoặc dịch thử, nhưng sinh viên phải **hiểu, kiểm chứng, kiểm thử, tự chỉnh sửa và giải thích/trace tay được** khi bảo vệ. |

### 7.2 Bắt buộc có AI-Audit & Nhật ký D7
- **Mỗi nhóm có ít nhất 1 biên bản `AI-Audit` hoàn chỉnh**, ghi lại:
  1. Một gợi ý thiết kế, một class, đoạn CTDL hoặc bản dịch Python do AI tạo ra mà nhóm đã đem đi rà soát.
  2. **Các lỗi hoặc giả định ẩn phát hiện được** (hoặc xác nhận không có kèm chứng minh), tập trung bắt buộc vào 5 nhóm lỗi:
     - *Cam kết bị phá (OOP):* setter thừa, constructor để lọt trạng thái sai, thiếu kiểm tra biên;
     - *Sở hữu bị ẩn (OOP):* `new`/`delete` trần, lạm dụng `shared_ptr` không cần thiết, nguy cơ tham chiếu treo;
     - *Lỗi dispatch (OOP):* thiếu `virtual`/`override`, object slicing, destructor lớp cơ sở không `virtual`;
     - *Sai lệch ngữ nghĩa khi dịch (OOP):* `==` vs `is`, copy vs tham chiếu ngầm, mutability trong Python;
     - *Lỗi / giả định ẩn thuật toán (DSA):* kích thước hash table xấu, tràn số, tái cấp phát sai, thiếu edge case rỗng/trùng khóa, độ phức tạp thực tế không đạt Big-O kỳ vọng.
  3. Nhóm đã **thay đổi, giữ nguyên hay bác bỏ** phần nào sau kiểm tra, kèm lý do kỹ thuật.
- **Nhật ký sử dụng AI cá nhân (D7 — 5 bản riêng):** Ghi rõ: *Công cụ đã dùng — Mục đích — File/phần việc chịu ảnh hưởng — Cách tự kiểm chứng*.
- **Trích dẫn nguồn ngoài:** Mọi đoạn code (như header JSON nếu dùng), sơ đồ hay tài liệu tham khảo phải trích dẫn rõ nguồn và phân biệt 3 mức: *lấy cảm hứng / chỉnh sửa / dùng lại nguyên văn*.
- **Trong buổi bảo vệ (D8):** Tuyệt đối **không có AI**, không tài liệu ngoài gói bài đã nộp, không bạn cùng nhóm nhắc bài. Nếu không trace/chỉnh sửa được đoạn code ghi tên mình, điểm cá nhân bị trừ trực tiếp.

---

## 8. Lộ trình Tích hợp 15 Tuần & Kế hoạch Hoàn thành Sớm

*(Hiện tại đang ở **Tuần 3** — tận dụng lợi thế xuất phát sớm để xong lõi ở Tuần 9–10 và dành Tuần 11–13 cho Change Request, tối ưu hiệu năng và luyện bảo vệ).*

| Mốc thời gian | Giai đoạn | Mốc chính thức OOP (`OOP_TARGET.pdf`) | Mốc tương ứng DSA (`DSA_TARGET.md`) | Kế hoạch thực hiện Tối ưu (Hoàn thành sớm) |
| :---: | :--- | :--- | :--- | :--- |
| **Tuần 3** | Khởi động Conceive | Lập nhóm; chọn hoặc đề xuất lĩnh vực được duyệt | Ngày 3: Chọn/đề xuất lĩnh vực & xác nhận | Đã chốt lĩnh vực #1 (Kho & Đơn hàng TMĐT) & 6 quyết định với thầy T-Bao (Mục 12); setup Git + Ubuntu + CMake + `.agents/` + viết D1 cá nhân. |
| **Tuần 4–5** | Kết thúc Conceive | Nộp **D1** (cá nhân <= 1 trang, trước họp nhóm!) & **D2** (5 yêu cầu tự chọn `SR1`–`SR5` kèm chủ sở hữu) | Ngày 5: Nộp **D1** & **D2** | Hào, Được, Hân, Long, Đạt viết xong D1 độc lập rồi mới họp chốt D2 (`docs/oop/` & `docs/dsa/`). Tuyệt đối **không nhắc tên class/pattern/CTDL** trong D1–D2. |
| **Tuần 6–7** | Design Giai đoạn đầu | Nộp nháp cam kết & sở hữu của **D3** (invariant các class, Ownership Map MC2) | Ngày 5–12: Lựa chọn CTDL ban đầu có Q1–Q4 | Áp dụng đủ P1–P5 (OOP) & Q1–Q4 (DSA) cho từng thành phần. Hoàn thiện thiết kế bộ Interface kết nối Domain <-> DSA Engine. |
| **Tuần 8** | Design Review | Thẻ CRC, Class Diagram tập trung; review chéo trên lớp (**Mốc Object-Based**: chưa cần kế thừa) | Tiếp tục hoàn thiện thiết kế xung đột & >=2 CTDL | Kiểm tra khớp sơ đồ với thiết kế code. Phản biện nội bộ lần 1 (không AI) các cam kết và cấu trúc xung đột. |
| **Tuần 9** | Vertical Slice | 1 kịch bản chạy trọn 3 tầng; MC1 & MC2 chạy được có test; >= 1 fake viết tay | Ngày 7: MC1/MC2 chạy được + khung Persistence | Hoàn thiện bộ khung 3 tầng + CSV/JSON RAII + FakeClock + bộ test chạy sạch trên Ubuntu với **ASan/UBSan**. |
| **Tuần 10** *(Sớm 2 tuần)* | Hoàn thiện Lõi sớm | Đưa trước phần đa hình MC3 & dịch Python nháp | Cài xong >=2 CTDL tự viết, giải pháp xung đột, bộ sinh 10k–100k data | Chạy thử bộ **Benchmark 10.000 & 100.000** bản ghi sớm để phát hiện bottleneck; hoàn chỉnh phần dịch Python & bảng ngữ nghĩa. |
| **Tuần 11** | Change Request | **Nhận Change Request từ GV**; nộp kế hoạch dịch Python; MC3 có hướng thiết kế | Tinh chỉnh thiết kế chuẩn bị D3 chính thức | Xử lý nhanh Change Request của thầy (nhờ thiết kế Strategy/DI đã chuẩn bị sẵn) và ghi chép tức thời số file bị ảnh hưởng. |
| **Tuần 12** | Implement Cuối | Xong MC1–MC3, yêu cầu tự chọn, Change Request, bản dịch Python; **test sạch Sanitizer** | Ngày 12: Xong hết code + **xác nhận quy mô benchmark với GV** | Đông băng tính năng (Feature Freeze). Chốt số liệu benchmark cuối cùng ở chế độ `-O2 -DNDEBUG`, làm xong trang HTML Visualization (nếu dùng). |
| **Tuần 13** | Evaluate / Refactor | Bản Release Candidate; nộp **D3 chính thức** & **D6** (Critique, Refactor, Báo cáo tác động CR) | Ngày 13: Nộp **D3 chính thức** (áp dụng đủ khung Ch.16) & **D6** | Thực hiện **AI-Audit**, viết chéo Critique 0.5 trang (D6), tiến hành 1 refactor sạch có test chứng minh giữ nguyên hành vi, kiểm tra chéo khớp sơ đồ <-> code. |
| **Tuần 14–15** | Operate / Defense | Demo nhóm, Bảo vệ cá nhân (2 phần), nộp **D7**, đánh giá chéo bảo mật & **D9** | Ngày 14–15: Demo nhóm + Benchmark + Bảo vệ cá nhân + **D9** | **Tổ chức 2 buổi Mock Defense nội bộ** (cấm AI, bốc thăm câu hỏi bạn cùng nhóm, trace code giấy). Nộp D9 chuẩn chỉnh. |

---

## 9. Cấu trúc Bảo vệ Vấn đáp (D8) & Rubric Mức Xuất sắc (4/4)

### 9.1 Kịch bản hai buổi bảo vệ (Không AI, Không nhắc bài)

| Phần thi | Buổi 1: Bảo vệ OOP (Tuần 14–15) | Buổi 2: Bảo vệ DSA (Ngày 14–15) |
| :--- | :--- | :--- |
| **1. Demo nhóm** | **~4 phút:** Minh họa MC1–MC3, yêu cầu tự chọn, Change Request Tuần 11; chạy bộ test tự động (kể cả test dùng **fake**); cố tình gây vi phạm 1 cam kết và cho thấy hệ thống từ chối an toàn. | **~3 phút:** Minh họa MC1, MC2, các yêu cầu tự chọn & giải pháp xung đột; trình bày biểu đồ / số liệu **bằng chứng hiệu năng** 10k vs 100k bản ghi. |
| **2. Bảo vệ cá nhân** *(Mỗi SV tự trả lời, cấm gợi ý từ nhóm)* | **~3 phút / thành viên (6 dạng câu hỏi):**<br>1. Giải thích, trace hoặc sửa trực tiếp 1 đoạn code mang tên mình.<br>2. Trace 1 kịch bản runtime: đối tượng nào được tạo, ai sở hữu, khi nào hủy, hoặc **hàm nào thực sự chạy** qua lời gọi đa hình.<br>3. Bảo vệ 1 quyết định thiết kế (nêu rõ đánh đổi + điều kiện không còn đúng).<br>4. Câu hỏi giả định: *"Nếu khách hàng muốn thêm/đổi điều này thì sửa ở đâu?"*<br>5. Câu hỏi về **thành phần của 1 bạn cùng nhóm**.<br>6. Câu hỏi trích từ **nhật ký sử dụng AI** của chính mình. | **~2.5 phút / thành viên (5 dạng câu hỏi):**<br>1. Giải thích, trace hoặc sửa trực tiếp đoạn code CTDL mang tên mình.<br>2. Bảo vệ quyết định chọn CTDL qua Q1–Q4 (đánh đổi + điều kiện lựa chọn sai đi).<br>3. Câu hỏi giả định: *"Nếu workload hoặc yêu cầu này thay đổi thì CTDL có còn phù hợp không?"*<br>4. Câu hỏi về **thành phần của 1 bạn cùng nhóm**.<br>5. Câu hỏi trích từ **nhật ký sử dụng AI** của chính mình. |
| **3. Hỏi đáp cả nhóm** | **~2 phút:** Về phương án bị loại, quyết định cạnh tranh, khác biệt ngữ nghĩa trong bản dịch Python hoặc tình huống giả định. | **~2 phút:** Về phương án bị loại, cách giữ đồng bộ/đánh đổi ở yêu cầu xung đột, hoặc tình huống giả định mở rộng quy mô. |

### 9.2 Rubric Đạt Mức Xuất sắc (4/4) — Bảng kiểm từng tiêu chí

#### A. Bảng kiểm Xuất sắc (4/4) môn OOP (30% điểm môn học)

| Thành phần (Trọng số) | Tiêu chí | Chuẩn bắt buộc để đạt điểm tối đa 4/4 (Xuất sắc) |
| :--- | :--- | :--- |
| **A. Conceive & Phân tích (10%)** | Diễn giải bài toán (D1+D2) | Người dùng, kịch bản, ràng buộc và điều "không bao giờ được sai" chính xác; tìm ra **trường hợp biên trước khi bàn đến bất kỳ class nào**. |
| | Yêu cầu tự lựa chọn | Đủ yêu cầu thực sự, khác biệt rõ, lý do thuyết phục, **mỗi thành viên sở hữu ít nhất 1 yêu cầu**. |
| **B. Thiết kế & Biện minh (25%)** | Cam kết & trách nhiệm (P1–P2) | Invariant cụ thể, **kiểm chứng được** cho mọi class quan trọng (không viết chung chung "dữ liệu hợp lệ"); trách nhiệm đúng chỗ, **không có God object**. |
| | Quan hệ, vòng đời & sở hữu (P3–P4) | Mọi quan hệ gán đúng loại (composition, aggregation, association, dependency, inheritance) kèm lý do; Ownership map rõ ràng, **khớp 100% code**. |
| | Quyết định cạnh tranh (5.4) | Hai phương án đều thực sự khả thi, so sánh đúng 7 tiêu chí, nêu đánh đổi và điều kiện thay đổi rõ ràng. |
| | Biến thiên, đa hình & pattern (P5) | Vấn đề được chỉ ra *trước* khi gọi tên pattern/kế thừa; nêu đủ chi phí và khi nào không dùng. |
| | Đánh giá & Refactor (D6, CR) | Báo cáo tác động CR dự đoán đúng chỗ sửa; refactor **giữ nguyên hành vi và có test chứng minh**. |
| **C. Cài đặt, Kiến trúc & Kiểm thử (30%)** | Giữ cam kết (MC1 + tự chọn) | Mọi thao tác chạy đúng kể cả trường hợp biên; vi phạm bị từ chối an toàn không hỏng trạng thái. |
| | An toàn vòng đời & sở hữu (MC2) | **Sanitizer sạch**; 0 `new`/`delete` sở hữu trần; áp dụng Rule of zero; Lifetime log khớp Ownership map. |
| | Đa hình & tính thay thế (MC3) | Lớp con giữ đúng cam kết lớp cha (Liskov); `override` & `virtual` destructor đúng; thêm biến thể mới **không sửa nơi dùng**. |
| | Kiến trúc & phụ thuộc thay thế (7) | Tách 3 tầng rạch ròi; Domain Core không phụ thuộc Infrastructure; **Fake được dùng thực sự trong test**. |
| | Phần dịch Python | Giữ nguyên hợp đồng; bảng so sánh chỉ đúng mọi khác biệt ngữ nghĩa quan trọng (equality, GC/ownership, interface/duck typing, access control). |
| | Kiểm thử & debug | Test tự động phủ hết cam kết & trường hợp vi phạm; nhật ký debug chứng minh quá trình lặp sửa lỗi thật. |
| **D. Bảo vệ cá nhân (25%)** | Giải thích/trace code của mình | Trôi chảy, chính xác, **không cần gợi ý**. |
| | Trace vòng đời / dispatch | Dự đoán đúng thứ tự tạo, chuyển giao, hủy và **hàm cụ thể được gọi** qua lời gọi đa hình; giải thích được vì sao. |
| | Bảo vệ quyết định thiết kế | Nêu chính xác đánh đổi + điều kiện thay đổi; trả lời đúng câu hỏi giả định sửa ở đâu. |
| | Hiểu phần bạn cùng nhóm | Giải thích đúng về mặt khái niệm kiến trúc toàn hệ thống và thành phần của bạn. |
| | Trách nhiệm giải trình AI | Công bố trung thực, chi tiết; giải thích rõ mình đã tự kiểm chứng điều gì và vì sao. |
| **E. Demo & Giao tiếp (10%)** | Sự rõ ràng & đầy đủ demo | Mọi yêu cầu minh họa rõ; có demo từ chối vi phạm và chạy test với fake. |
| | Giao tiếp & Sơ đồ | Giải thích mạch lạc; sơ đồ khớp code làm sáng tỏ hành vi đối tượng (không dùng hình thức che design yếu). |

#### B. Bảng kiểm Xuất sắc (4/4) môn DSA (50% điểm môn học)

| Thành phần (Trọng số) | Tiêu chí | Chuẩn bắt buộc để đạt điểm tối đa 4/4 (Xuất sắc) |
| :--- | :--- | :--- |
| **A. Conceive & Phân tích (15%)** | Mô hình hóa bài toán (D1+D2) | Input/output/ràng buộc chuẩn xác; **edge case tìm ra trước khi bàn đến bất kỳ CTDL nào**. |
| | Yêu cầu riêng của lĩnh vực | 2–3 thao tác thực sự cần, khác biệt rõ với MC1/MC2, lý do thuyết phục. |
| **B. Thiết kế & Biện minh (20%)** | Bảng so sánh & Q1–Q4 | Đúng, đầy đủ, bám sát đặc thù lĩnh vực cho **mọi yêu cầu**. |
| | Giải quyết yêu cầu xung đột (5.4) | Xung đột thật sự, xử lý hợp lý (composition đồng bộ hoặc trade-off có chủ đích), lập luận chặt chẽ. |
| | Phương án bị loại | Lý do kỹ thuật cụ thể theo workload/Big-O, không nói hời hợt *"vì nó chậm hơn"*. |
| **C. Cài đặt, Kiến trúc & Kiểm thử (30%)** | Tính đúng đắn MC1/MC2 + tự chọn | Mọi thao tác chính xác tuyệt đối, vượt qua mọi edge case (rỗng, trùng khóa, xóa phần tử không tồn tại, đầy dung lượng...). |
| | Cấu trúc tự cài đặt (6.2) | **>= 2 cấu trúc tự viết từ đầu**, thực sự là trung tâm của quyết định Q1–Q4, test kỹ và gắn với chi phí đã phân tích. |
| | Kiểm thử & debug | Test tự động phủ mọi yêu cầu; nhật ký debug ghi nhận quá trình xử lý bug thật. |
| | Kiến trúc & tách tầng Persistence (7) | Tách 3 tầng rạch ròi; Persistence **chỉ nạp/lưu**, tuyệt đối không thực hiện logic truy vấn thay DSA Core. |
| | Bằng chứng hiệu năng (5.3) | Số liệu chạy thật ở **>= 2 mốc quy mô cách nhau >= 10x** (10k và 100k+), so sánh linear scan, diễn giải khớp lý thuyết Big-O. |
| **D. Bảo vệ cá nhân (25%)** | Giải thích/trace code của mình | Trôi chảy, chính xác, không cần gợi ý. |
| | Bảo vệ quyết định thiết kế | Nêu đúng đánh đổi + điều kiện thay đổi; trả lời tốt câu hỏi giả định. |
| | Hiểu phần bạn cùng nhóm | Giải thích đúng khái niệm thành phần của bạn khác. |
| | Trách nhiệm giải trình AI | Công bố đầy đủ, chứng minh đã kiểm chứng & sửa lỗi phần AI sinh ra. |
| **E. Demo & Giao tiếp (10%)** | Rõ ràng & bằng chứng hiệu năng | Minh họa đủ mọi yêu cầu; **trình bày và diễn giải chính xác** số liệu/biểu đồ hiệu năng. |
| | Giao tiếp & Visualization | Lập luận sắc bén; Web visualization/biểu đồ (nếu làm) thực sự giúp nhìn rõ hành vi CTDL hoặc đường cong tăng trưởng. |

### 9.3 Bảng ánh xạ CLO & Thái độ cần chứng minh
- **OOP:** Minh chứng **Chính** cho `CLO1` (Invariant/Domain), `CLO2` (Encapsulation/Value), `CLO5` (Collaboration/CRC), `CLO6` (Polymorphism/Liskov), `CLO8` (Refactor/Patterns/DI), `CLO9` (Capstone); **Củng cố** `CLO3` (RAII/Lifetime), `CLO4` (Rule of Zero/Ownership), `CLO7` (Python translation).
- **DSA:** Minh chứng **Chính** cho `CLO1` (Correctness/Mô hình hóa), `CLO3` (Tự cài CTDL/Debug), `CLO7` (Cấu trúc phân cấp & suy giảm hiệu năng), `CLO8` (Capstone chọn CTDL Ch.16); **Củng cố** `CLO4` (Bulk sort/search), `CLO6` (Divide-and-conquer). *(CLO2 & CLO5 không đánh giá trong đồ án DSA).*
- **Thái độ quan sát được qua bằng chứng:** *Chính xác (Precision)*, *Phán đoán dựa trên bằng chứng*, *Kiên trì (nhật ký debug thật & bài phản tư)*, *Trách nhiệm (Git + sở hữu + tự bảo vệ)*, *Cởi mở với giải pháp khác (phương án bị loại + critique)*, *Liêm chính học thuật*, *Sử dụng AI có trách nhiệm*.

---

## 10. DANH SÁCH ĐỎ — Các "Lối tắt Không Được Chấp Nhận"

> **Cảnh báo:** Vi phạm **bất kỳ mục nào dưới đây** sẽ bị trừ điểm nặng hoặc đánh rớt ngay tại Design Review / Checkpoint Tuần 9 / Ngày 12 / Buổi Bảo vệ (Mục 18 của cả hai tài liệu).

### Nhóm 1: Lỗi phương pháp thiết kế ("Đi tắt")
1. ❌ **Vẽ cây kế thừa, nêu tên Pattern hoặc nêu tên CTDL trước khi phân tích xong** cam kết/trách nhiệm (OOP Mục 5, 6.1) và access pattern Q1–Q4 (DSA Mục 5, 6.1).
2. ❌ **Yêu cầu tự lựa chọn giả tạo** — chỉ là viết lại MC1/MC2/MC3 bằng câu chữ khác.
3. ❌ **Quyết định cạnh tranh hoặc Cặp xung đột gượng ép** — bịa ra một phương án hiển nhiên sai/chậm hơn hẳn chỉ để cho đủ mục 5.4.
4. ❌ **Chép bài mẫu:** CẤM chép lời giải *Kmin Café* của Chương 22 (OOP) rồi đổi tên class; CẤM chép nguyên ví dụ *LRU Cache* của Chương 16 (DSA).

### Nhóm 2: Lỗi thiết kế & lập trình C++ OOP
5. ❌ **Phản xạ getter/setter:** Mọi thuộc tính đều có setter công khai làm mất người giữ invariant.
6. ❌ **God object / "Manager" làm hết mọi việc**, còn các class khác chỉ là struct chứa dữ liệu rỗng tuếch.
7. ❌ **Kế thừa để tái sử dụng code** khi quan hệ không phải "là-một" (*is-a*), hoặc lớp con phải vô hiệu hóa hành vi lớp cha (vi phạm Liskov).
8. ❌ **Chẩn đoán loại bằng `switch`, `if-else` theo type tag hoặc `dynamic_cast`** thay cho đa hình ở MC3.
9. ❌ **Sở hữu mập mờ:** Dùng `new`/`delete` sở hữu trần, hoặc rải `std::shared_ptr` khắp nơi để "khỏi phải nghĩ ai sở hữu".
10. ❌ **Nhồi Pattern cho đủ số lượng:** Đưa Strategy, Factory, Observer vào chỗ không có vấn đề biến thiên tương ứng.
11. ❌ **Fake chỉ để trưng:** Viết class Fake nhưng không có test case nào sử dụng thật sự.
12. ❌ **Dịch Python qua loa:** Để AI dịch theo cú pháp làm mất hợp đồng/cam kết (ví dụ mất ngữ nghĩa equality hoặc mutability) mà không giải thích được khác biệt.

### Nhóm 3: Lỗi Kiến trúc & Phạm vi DSA / OOP
13. ❌ **Rò rỉ logic sang Presentation hoặc Persistence/Infrastructure:** Menu console tự kiểm tra số dư/tồn kho; lớp đọc file tự lọc dữ liệu sai; hoặc dùng SQL `WHERE`/`ORDER BY`/index SQLite thay cho DSA Core.
14. ❌ **Tự cài 2 CTDL tầm thường hoặc trùng chức năng** (vd: tự cài `Stack` và `Queue` dùng mảng, hoặc 2 loại list giống nhau) chỉ để đối phó yêu cầu >= 2 CTDL tự cài của DSA.
15. ❌ **Trôi vào nội dung Ngoài phạm vi:** Bổ sung Graph, BFS/DFS, Shortest Path, Greedy/DP/Backtracking (cấm tuyệt đối ở DSA 6.4); hoặc sa đà GUI framework (Qt/ImGui/Web App chính), CSDL/ORM, đa luồng/mạng (cấm ở OOP 6.4).

### Nhóm 4: Lỗi Kiểm thử, Visualization & Liêm chính
16. ❌ **Kết quả test, log Sanitizer hoặc số liệu Benchmark giả** / chưa từng chạy thật ở quy mô đã cam kết.
17. ❌ **Lấy giao diện / web visualization đẹp che cho thiết kế yếu.**
18. ❌ **Phần biện minh D3 hoặc code Core do AI viết nhưng tác giả không hiểu, không trace và không tự sửa được khi bảo vệ.**
19. ❌ **Đóng góp nhóm lệch mà thiếu minh chứng cá nhân** (tất cả mọi người đều phải có commit + phần sở hữu code + D1 + phần D3 + D6 + D7 + bảo vệ chéo).

---

## 11. Checklist Nộp bài Tổng hợp theo Mốc

### Giai đoạn 1 — Đến Tuần 4 / Ngày 5 (Kết thúc Conceive)
- [ ] **D1 (5 bản cá nhân riêng biệt):** Viết và lưu *trước* buổi họp nhóm thảo luận thiết kế đầu tiên (<= 1 trang/người; 0 tên class/pattern/CTDL).
- [ ] **D2 (Nhóm):** Chốt lĩnh vực; xác nhận đầy đủ MC1–MC3 (OOP) và MC1–MC2 (DSA); 2–5 yêu cầu tự lựa chọn kèm lý do thuyết phục & **tên chủ sở hữu**; xác nhận cặp xung đột thật (DSA) & ứng viên quyết định cạnh tranh (OOP); kiểm tra 100% không dính ngoài phạm vi (không Graph/DP/GUI/DB).

### Giai đoạn 2 — Đến Tuần 7–8 (Design & Mốc Object-Based)
- [ ] **Nháp D3 (OOP):** Cam kết (invariant) cụ thể cho mọi class quan trọng; **Ownership Map cho MC2**; Thẻ CRC & Focused Class Diagram sẵn sàng cho Design Review Tuần 8; phần P1–P5 do chính từng cá nhân viết rõ tên tác giả.
- [ ] **Nháp D3 (DSA):** Bảng 7 tiêu chí & Quy trình Q1–Q4 cho các yêu cầu đã học; xác định >= 2 CTDL tự cài đặt từ đầu là trung tâm của thiết kế.

### Giai đoạn 3 — Đến Tuần 9 / Ngày 7 (Vertical Slice)
- [ ] Một kịch bản hoàn chỉnh chạy xuyên suốt qua 3 tầng (`Presentation -> Domain/DSA Core -> Persistence/Infrastructure`).
- [ ] MC1 & MC2 của cả OOP và DSA chạy được và có test tự động.
- [ ] Đã có ít nhất 1 **Fake viết tay** (`FakeClock` hoặc `InMemoryStorage`) được dùng thực sự trong unit test.
- [ ] Đã chạy thử build `-std=c++17 -Wall -Wextra` và Sanitizer trên Ubuntu sạch lỗi.

### Giai đoạn 4 — Đến Tuần 11–12 / Ngày 12 (Implement Cuối + Change Request)
- [ ] Hoàn tất cài đặt: MC1–MC3 (OOP), MC1–MC2 (DSA), toàn bộ yêu cầu tự chọn, **Change Request Tuần 11** của GV, giải pháp đồng bộ/đánh đổi cho yêu cầu xung đột, và >= 2 CTDL tự cài từ đầu (không dùng STL thay thế ở chỗ trọng tâm).
- [ ] **Bản dịch Python 3.12+ (2–4 class)** chạy được, giữ nguyên hợp đồng, có bộ `pytest` kiểm chứng.
- [ ] **Biên dịch sạch** với `-std=c++17 -Wall -Wextra` (0 warning).
- [ ] **Test sạch dưới Sanitizer** (`-fsanitize=address,undefined` trên Ubuntu: 0 leak, 0 UAF, 0 UB).
- [ ] **Lifetime Log** (kịch bản MC2) & **Nhật ký Debug** hoàn chỉnh.
- [ ] **Đã xác nhận quy mô với GV** tại Ngày 12 và hoàn tất chạy Benchmark ở >= 2 mốc (vd **10.000** và **100.000** bản ghi) kèm so sánh linear scan.
- [ ] Đóng góp của cả 5 thành viên thể hiện rõ trong lịch sử commit Git.

### Giai đoạn 5 — Đến Tuần 13 / Ngày 13 (Evaluate / Refactor & D3 Chính thức)
- [ ] **D3 chính thức hoàn chỉnh:** Đủ P1–P5 + 7 tiêu chí, Quyết định cạnh tranh (OOP), Phương án bị loại (OOP + DSA), Bảng 7 tiêu chí & Q1–Q4 (DSA), Giải pháp cặp xung đột (DSA), Sơ đồ kiến trúc 3 tầng, Bảng so sánh ngữ nghĩa phần dịch Python, Sơ đồ khớp 100% code.
- [ ] **D6 hoàn chỉnh:** 5 bản Critique / Peer Technical Review (<= 0.5 trang/người), 5 refactor đã kiểm chứng hoặc phương án cân nhắc bác bỏ (có test giữ nguyên hành vi), và **Báo cáo tác động Change Request Tuần 11**.
- [ ] **Biên bản AI-Audit** của nhóm hoàn chỉnh (soát đủ 5 nhóm lỗi OOP + DSA).

### Giai đoạn 6 — Đến Tuần 14–15 (Operate / Defense & D9)
- [ ] **D7 hoàn chỉnh (5 bản cá nhân):** Nhật ký sử dụng AI + Bài phản tư cá nhân.
- [ ] Đã nộp đánh giá đóng góp chéo bảo mật (Peer Rating).
- [ ] Từng thành viên (x5) luyện tập thành công **không tài liệu, không AI**: (a) Giải thích/trace/sửa bất kỳ đoạn code nào của mình; (b) Trace vòng đời tạo–chuyển–hủy & lời gọi hàm ảo đa hình; (c) Bảo vệ Q1–Q4 & P1–P5 + trả lời câu hỏi giả định; (d) Giải thích được ở mức khái niệm thành phần của bạn cùng nhóm.
- [ ] **D9 (Gói nộp cuối cùng):** Đầy đủ D1–D7, mã nguồn, test, benchmark, visualization (nếu có) và hướng dẫn chạy.

---

## 12. Biên bản 6 Quyết định Đã Chốt với Giảng viên (Tuần 3)

Các vấn đề giao thoa giữa hai học phần đã được giảng viên **Bao Vu Dinh (T-Bao)** xác nhận chính thức tại Tuần 3 như sau:

1. **Số lượng Yêu cầu tự lựa chọn cho nhóm 5 người:** Mở rộng lên **5 yêu cầu tự lựa chọn (`SR1`–`SR5`)** — mỗi thành viên (**Hào, Được, Hân, Long, Đạt**) sở hữu trọn vẹn 1 yêu cầu riêng.
2. **Quản lý bộ nhớ trong CTDL tự cài đặt của DSA:** Được phép dùng **`new`/`delete` thủ công** trong các cấu trúc tự cài ở `src/dsa/` kèm **Rule of Five đầy đủ + unit test vòng đời riêng** (chạy sạch ASan/UBSan). Tầng `src/domain/` OOP vẫn giữ chuẩn Rule of Zero và `std::unique_ptr`/value members.
3. **Dùng Template cho CTDL tự cài:** Được phép viết **`template<typename K, typename V>`** (và `template<typename T>`) cho `HashTable<K, V>`, `IndexedHeap<K, V, Compare>`, `CircularBuffer<T>`, `MergeSort<T, Comp>` ở tầng `src/dsa/`. Tầng `src/domain/` vẫn giữ class cụ thể, không biến thành thư viện generic.
4. **Hình thức nộp hồ sơ D1–D9:** Nộp **2 bộ báo cáo riêng (`docs/oop/` và `docs/dsa/`)** theo đúng yêu cầu & rubric của từng môn, cùng tham chiếu tới một Git repository mã nguồn chung.
5. **Lĩnh vực đã duyệt:** Thầy đã duyệt cho nhóm chọn **"Kho hàng & Xử lý Đơn hàng Thương mại điện tử"** *(mục tiêu benchmark 10.000 vs 100.000 bản ghi sẽ xác nhận chốt thêm tại Ngày 12 DSA)*.
6. **Phạm vi Change Request Tuần 11:** Change Request của thầy **có khả năng yêu cầu thay đổi cả truy vấn của tầng DSA** (không chỉ quy tắc tầng OOP) — đã thiết kế sẵn lớp Interface `Domain ↔ DSA` và lịch phân công chi tiết tại [TEAM_PLAN.md](TEAM_PLAN.md).
