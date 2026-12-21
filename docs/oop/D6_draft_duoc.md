# D6_draft_duoc — Đánh giá Chéo OOP cho Hân & Refactor Kiểm chứng (Được)

> **Phân công Review Chéo (`TEAM_PLAN.md`):** Được đánh giá cụm OOP của **Hân** (`MC3` Policies, `SR3` `ReportExporter`, bản dịch Python 3.12+ trên `main`) và trình bày 1 ca Refactor kiểm chứng trên cụm OOP của Được (`MC1` & `SR2`).

---

## Phần 1 — Critique / Peer Technical Review OOP cho Hân ($\le 0.5$ trang)

- **Phạm vi đã đọc trực tiếp trên `main`:** `src/domain/ports/{IPromotionPolicy,IShippingFeePolicy}.hpp`, `src/domain/PricingPolicies.{hpp,cpp}`, `src/domain/ReportExporter.{hpp,cpp}`, `translation_python/{money,policies,test_contracts}.py`, `tests/oop/test_mc3_policies.cpp`.
- **Điểm mạnh đã xác minh:**
  1. **Tương thích LSP & Mở rộng OCP gọn gàng (`MC3`):** `IPromotionPolicy` và `IShippingFeePolicy` kế thừa trực tiếp `ports::IPricingPolicy`, khóa `category() const final` và `calculateAmountCents(...) final` rồi ủy quyền về hàm thuần ảo chuyên biệt (`calculateDiscountCents` / `calculateShippingFeeCents`). Nhờ vậy cả 4 chính sách mới cắm thẳng qua `registerExtendedPolicies(PolicyFactory&)` vào `Order::recalculateTotals()` mà không sửa một dòng code cũ nào.
  2. **Chống tràn số nguyên & Khóa quy trình Template Method (`SR3`):** `PricingPolicies.cpp` tính phần trăm theo `quotient * p + (remainder * p) / 100` kèm `checkedAdd`/`checkedMultiply` bảo vệ `int64_t`. `ReportExporter::exportReport()` để **non-virtual** khóa cứng 3 bước `collectSnapshot -> formatBody -> renderEnvelope`, không kéo `<sstream>`/`<fstream>` (`0` vi phạm boundary), và escape đầy đủ RFC-4180 CSV / Markdown cell.
  3. **Bản dịch Python 3.12+ khớp hợp đồng `Money` C++:** Dùng `@dataclass(frozen=True, slots=True)` bảo toàn immutability + `__hash__`, chặn bẫy `isinstance(True, int) == True` qua `_require_strict_int`, chuẩn hóa ASCII trim/upper và từ chối khác tiền tệ giống hệt `src/domain/Money.cpp` (**11/11** test PASS).
- **Đề xuất cải tiến cụ thể (phát hiện từ mã nguồn):**
  1. **Bất đối xứng kiểm tra `order.revenueCents < 0` trong `ReportExporter::collectSnapshot()` (`ReportExporter.cpp:87-107`):** Khi truyền `revenueIndex != nullptr`, khối `else` duyệt `snapshot.orders` bị bỏ qua nên nếu trong `request.orders` có dòng chứa `revenueCents < 0`, lỗi không bị chặn trước khi `formatOrderRow()` in ra báo cáo. Nên kiểm tra `order.revenueCents >= 0` cho mọi đơn trước khi rẽ nhánh `revenueIndex`.
  2. **Kiểm tra `policyId` toàn khoảng trắng & giảm lặp parser (`PricingPolicies.cpp:49-86, 98`):** Constructor các lớp policy mới hiện mới chặn `policyId_.empty()`, chưa chặn chuỗi chỉ gồm khoảng trắng như `"   "` (khác với chuẩn `Sku`/`Product`); đồng thời bộ hàm `trimWhitespace`/`parseStrictInt64Field` đang lặp lại logic sẵn có trong `PolicyFactory.cpp` (có thể tách helper nội bộ dùng chung sau này).

---

## Phần 2 — Refactor Kiểm chứng trên Cụm OOP `MC1` & `SR2` (Được)

- **Động lực Refactor (`517450b` → `30d09ca` → `044fd1a`):**
  1. Bản cài đặt đầu tiên viết định nghĩa `Money`, `Sku`, `Quantity` gộp hoàn toàn trong `.hpp`, dùng rải rác nhiều loại ngoại lệ chưa đồng nhất với chương trình MINCLASS OOP (Ch.01–14), và chưa có hàm tự kiểm cam kết `keepsPromise()` đồng bộ trên toàn bộ 5 lớp miền nghiệp vụ.
  2. Trong `Product::commitReservation()`, cần bảo đảm tính toán trước toàn bộ giá trị đích (`nextReserved`, `nextPhysical`) trước khi ghi đè biến thành viên để bảo toàn *Strong Exception Safety*.
- **Giải pháp Refactor (Giữ nguyên 100% hợp đồng API bên ngoài):**
  1. Tách trọn vẹn `Money`, `Sku`, `Quantity` thành cặp file khai báo `.hpp` và cài đặt `.cpp` riêng biệt (đăng ký vào `CMakeLists.txt`), giữ đúng phong cách tách giao diện/cài đặt của bài giảng.
  2. Bổ sung `keepsPromise()` và `assert(keepsPromise())` vào cả 5 lớp (`Money`, `Sku`, `Quantity`, `Product`, `Inventory`), thống nhất 2 lớp ngoại lệ quen thuộc (`std::invalid_argument`, `std::runtime_error`), và áp dụng phép tính trước khi gán trong `Product::commitReservation()`.
- **Bằng chứng kiểm chứng sau refactor:**
  - `python .agents/hooks/domain_boundary_guard.py --scan-all` đạt **0 violations**.
  - `test_inventory_invariants` (chạy trên 2 Fake viết tay `FakeProductIndex` và `FakeSkuFrequencyCounter`, không phụ thuộc `src/dsa/`) đạt **90/90 assertions PASS** sạch **0 warnings** ở cả Debug, Release `-O2 -DNDEBUG -Werror`, và Ubuntu WSL ASan/UBSan (`0 leaks, 0 UB`); toàn bộ **14/14 CTest** tích hợp trên `main` đều PASS.
