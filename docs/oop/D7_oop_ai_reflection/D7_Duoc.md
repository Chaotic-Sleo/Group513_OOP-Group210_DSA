# D7 Cá nhân (OOP) - Nhật ký Sử dụng AI & Bài Phản tư (Được)

## 1. Nhật ký Sử dụng AI cho Phần OOP (`MC1`, `SR2`, `translation_python/`, AI-Audit)

| STT | Công cụ | Mục đích sử dụng | File / Phần việc chịu ảnh hưởng | Cách kiểm chứng & chỉnh sửa |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Antigravity AI | Chuẩn hóa `D1_Duoc.md`, biên tập `D2_oop_requirements.md` và lập bảng P1-P5 / Quyết định #2 | `docs/oop/D1_individual/D1_Duoc.md`, `docs/oop/D2_oop_requirements.md`, `docs/oop/D3_draft_duoc.md` | Đối chiếu từng yêu cầu `MC1`-`MC3`, `SR1`-`SR5` với rubric; tự kiểm tra lại các biên `physical >= reserved >= 0` và cơ chế *Skip-and-Report*. |
| 2 | Antigravity AI | Xây dựng `Money`, `Sku`, `Quantity`, `Product`, `Inventory`, 2 Ports và 2 Fakes viết tay | `src/domain/{Money,Sku,Quantity,Product,Inventory}.{hpp,cpp}`, `src/domain/ports/{IProductIndex,ISkuFrequencyCounter}.hpp`, `tests/fakes/Fake*.hpp` | Rà theo giáo trình MINCLASS OOP (Ch.01-14): bản đầu gộp hết Value Object vào `.hpp` và dùng ngoại lệ ngoài phạm vi -> tách riêng `.hpp`/`.cpp`, thêm `keepsPromise()` + `assert(keepsPromise())`, `domain_boundary_guard.py` đạt **0 violations**. |
| 3 | Antigravity AI | Viết unit test hợp lệ / biên / vi phạm cho `MC1` & `SR2`, kiểm tra `deductAvailableStock` | `tests/oop/test_inventory_invariants.cpp`, `src/domain/{Product,Inventory}.{hpp,cpp}` | Biên dịch `-std=c++17 -Wall -Wextra -Wpedantic -Werror` (0 warnings); `test_inventory_invariants` đạt **90/90 assertions PASS** trên `FakeProductIndex` và `FakeSkuFrequencyCounter`. |
| 4 | Antigravity AI | Rà soát bản dịch hợp đồng Python 3.12+ (`translation_python/`), đối chiếu `D6_draft_duoc.md` và tổng hợp `DBG-OOP-05` | `translation_python/{__init__,money,policies,test_contracts}.py`, `docs/oop/D6_draft_duoc.md`, `docs/oop/D5_oop_evidence.md` | Chạy `unittest` (**11/11 OK**), `pytest` (**11 passed**), `mypy --strict` (**0 lỗi**); chặn bẫy `isinstance(True, int) == True` bằng `_require_strict_int`; rà soát `PricingPolicies.cpp` và `ReportExporter.cpp` của Hân (phát hiện nhánh bỏ qua kiểm tra `revenueCents < 0` khi `revenueIndex != nullptr`). |

---

## 2. Bài Phản tư Cá nhân

1. **Chống *Primitive Obsession* và giữ *Tell-Don't-Ask*:** Gom mọi ràng buộc vào 3 Value Object bất biến (`Sku`, `Money`, `Quantity`) giúp chặn ngay tiền âm, lệch đơn vị `"VND"`/`"USD"` hoặc SKU chứa ký tự rác tại đúng một nơi. `Product` không mở setter tồn kho, chỉ nhận hành vi nghiệp vụ (`restock`, `reserve`, `releaseReservation`, `commitReservation`, `deductAvailableStock`) nên bất biến `physicalStock_ >= reservedStock_ >= 0` luôn vững.
2. **Độc lập giữa Domain và tầng cài đặt:** Nhờ `IProductIndex` và `ISkuFrequencyCounter`, **90/90** test chạy hoàn toàn độc lập bằng Fake viết tay, không cần kéo `HashTable` vào kiểm thử đơn vị. Tách `.hpp`/`.cpp` và đặt `keepsPromise()` rõ ràng cũng giúp code sạch warning ở cả Debug lẫn Release `-O2 -DNDEBUG -Werror`.
3. **Kinh nghiệm dịch hợp đồng C++17 sang Python 3.12+:** Khi đối chiếu `Money` C++ với `translation_python/money.py`, mình thấy rõ Python có hai điểm rất dễ lệch hợp đồng: `bool` kế thừa từ `int` và `Protocol` dùng structural typing thay vì kế thừa danh nghĩa. Dùng `@dataclass(frozen=True, slots=True)`, chặn `isinstance(value, bool)` và chạy `mypy --strict` giúp giữ hành vi khớp chặt bản C++.
4. **Mức độ tự chủ khi bảo vệ:** Mình giải thích và lần tay được trọn luồng `Inventory::importBatch()` (kiểm tra `counter.clear()`, tách trùng trong lô với trùng kho, bảo toàn `accepted + duplicate + invalid == totalRows`), lý do cấm xóa hàng đang giữ chỗ, và cơ chế đồng bộ hợp đồng giữa bản C++ và Python.
