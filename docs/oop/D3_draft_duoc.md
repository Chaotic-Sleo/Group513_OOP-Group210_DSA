# D3_draft_duoc - Hồ sơ Thiết kế OOP (Phần của Đặng Thành Được)

> **Chủ sở hữu:** Đặng Thành Được (`itsD4C`) · **Yêu cầu phụ trách:** `MC1` (Bất biến thực thể & Value Objects) + `SR2` (Chuẩn hóa giá trị & đối soát chống trùng lặp lô nhập hàng) + Bản dịch hợp đồng **Python 3.12+** (`translation_python/`) & điều phối **AI-Audit (`D7`)**.  
> **Phạm vi file mã nguồn:** `src/domain/Money.hpp/.cpp`, `src/domain/Sku.hpp/.cpp`, `src/domain/Quantity.hpp/.cpp`, `src/domain/Product.hpp/.cpp`, `src/domain/Inventory.hpp/.cpp`, `src/domain/ports/IProductIndex.hpp`, `src/domain/ports/ISkuFrequencyCounter.hpp`, `translation_python/{__init__,money,policies,test_contracts}.py`  
> **Chuẩn C++ áp dụng:** C++17 (`-std=c++17 -Wall -Wextra -Wpedantic`), bám sát MINCLASS OOP Ch.01–14 (`keepsPromise()` + `assert(keepsPromise())`, Rule of Zero, `std::unique_ptr`, toán tử tự do) kết hợp Pure Abstract Interfaces (`ADR-004`).

---

## 1. Thẻ CRC (Class – Responsibility – Collaborator)

| Class | Trách nhiệm (Responsibilities) | Cộng tác viên (Collaborators) | File |
| :--- | :--- | :--- | :--- |
| **`Money`** | Lưu số tiền nguyên không âm (`long long`) kèm đơn vị chuẩn hóa (`"VND"` / `"USD"`); từ chối tiền âm/sai đơn vị/tràn số; so sánh bằng & cộng/trừ/nhân an toàn. | `Product` | [Money.hpp](../../src/domain/Money.hpp) |
| **`Sku`** | Chuẩn hóa mã SKU (cắt khoảng trắng hai đầu, chuyển in hoa ASCII), kiểm tra chỉ chứa `[A-Z0-9_-]`, so sánh bằng/thứ tự từ điển. | `Product`, `Inventory`, `IProductIndex`, `ISkuFrequencyCounter` | [Sku.hpp](../../src/domain/Sku.hpp) |
| **`Quantity`** | Bảo đảm số lượng nguyên không âm (`>= 0`), hỗ trợ kiểm tra `isZero()`, cộng chống tràn và trừ không âm. | `Product` | [Quantity.hpp](../../src/domain/Quantity.hpp) |
| **`Product`** | Giữ toàn vẹn bất biến tồn kho (`physicalStock_ >= reservedStock_ >= 0`), tên hàng không rỗng, đơn giá hợp lệ; thực thi `restock`, `reserve`, `releaseReservation`, `commitReservation`, `deductAvailableStock` *(tích hợp SR1 Undo)*, `updateUnitPrice`, `rename`. | `Sku`, `Money`, `Quantity`, `Inventory` | [Product.hpp](../../src/domain/Product.hpp) |
| **`Inventory`** | Sở hữu bộ chỉ mục sản phẩm (`IProductIndex`), bảo đảm tính duy nhất của `Sku`, chặn xóa sản phẩm đang giữ chỗ (`reservedStock > 0`), và điều phối `importBatch()` theo cơ chế *Skip-and-Report* (`SR2`). | `Product`, `IProductIndex`, `ISkuFrequencyCounter` | [Inventory.hpp](../../src/domain/Inventory.hpp) |
| **`IProductIndex`** | Giao diện thuần ảo tách tầng nghiệp vụ OOP khỏi cài đặt CTDL lưu/tra cứu `Product` theo `Sku`. | `Inventory`, `ProductHashIndex`, `FakeProductIndex` | [IProductIndex.hpp](../../src/domain/ports/IProductIndex.hpp) |
| **`ISkuFrequencyCounter`** | Giao diện thuần ảo đếm tần suất xuất hiện `Sku` trong một lô nhập hàng và lọc các mã bị trùng (`count >= minCount`). | `Inventory`, `HashSkuFrequencyCounter`, `FakeSkuFrequencyCounter` | [ISkuFrequencyCounter.hpp](../../src/domain/ports/ISkuFrequencyCounter.hpp) |

---

## 2. Phân tích Thiết kế P1–P5 cho Từng Class

### 2.1 Nhóm Value Objects (`Money`, `Sku`, `Quantity`)
- **P1 - Cam kết (*Invariants*):**
  - `Money`: `amount_ >= 0` (đơn vị nguyên nhỏ nhất, tránh sai số dấu phẩy động) và `currency_` sau chuẩn hóa chỉ thuộc `"VND"` hoặc `"USD"`. Kiểm tra tại constructor + `assert(keepsPromise())`; mọi phép `+`, `-`, `<`, `<=`, `>`, `>=` giữa khác loại tiền tệ ném `std::invalid_argument`; tràn `long long` ném `std::runtime_error`.
  - `Sku`: `value_` không rỗng, đã cắt khoảng trắng hai đầu, viết hoa toàn bộ, chỉ chứa `[A-Z0-9_-]` (không chứa khoảng trắng ở giữa).
  - `Quantity`: `value_ >= 0`, phép trừ nhỏ hơn 0 ném `std::invalid_argument`, phép cộng tràn ném `std::runtime_error`.
- **P2 - Trách nhiệm & Giao tiếp:** Mỗi Value Object tự lo chuẩn hóa và tự kiểm tra luật của chính mình thay vì để `Product` hay `Inventory` lặp lại `if (price < 0)` hay tự `toupper(sku)` rải rác nhiều nơi. Không có setter phản xạ.
- **P3 - Vòng đời & Sở hữu:** Đều là *Value Objects* bất biến (không có hàm thay đổi giá trị bên trong sau khi tạo; cộng/trừ/nhân trả về bản mới), giữ **Rule of Zero** (dùng thành viên `long long` và `std::string`).
- **P4 - Quan hệ:** `Product` **có** (*has-a* theo giá trị) `Sku`, `Money`, `Quantity`.
- **P5 - Biến thiên & Phụ thuộc:** Nếu sau này cần thêm đơn vị tiền tệ (vd: `"EUR"`, `"JPY"`), chỉ sửa duy nhất `Money::normalizeCurrency()` và `Money::keepsPromise()` mà không đụng `Product` hay `Inventory`.

### 2.2 Thực thể `Product`
- **P1 - Cam kết:** `physicalStock_ >= reservedStock_ >= 0`; `name_` đã cắt khoảng trắng và khác rỗng; `sku_` và `unitPrice_` luôn hợp lệ; không cho đổi đơn vị tiền tệ khi `updateUnitPrice()`. Mỗi hàm thay đổi trạng thái (`restock`, `reserve`, `releaseReservation`, `commitReservation`, `deductAvailableStock`, `updateUnitPrice`, `rename`) đều kiểm tra điều kiện đầu vào trước khi ghi nhận vào biến thành viên (bảo đảm nếu ném ngoại lệ thì trạng thái cũ giữ nguyên hoàn toàn) và kết thúc bằng `assert(keepsPromise())`.
- **P2 - Trách nhiệm (*Tell-Don't-Ask*):** Không mở `setPhysicalStock()` / `setReservedStock()` cho bên ngoài tự sửa từng biến rời rạc (vì dễ làm `reservedStock_ > physicalStock_`). Thay vào đó `Inventory` gọi thẳng hành vi nghiệp vụ (`reserve()`, `releaseReservation()`, `commitReservation()`, `deductAvailableStock()`).
- **P3 - Vòng đời:** Tuân thủ **Rule of Zero**, lưu theo giá trị trong `IProductIndex`.
- **P4 - Quan hệ:** Composition chặt với `Sku`, `Money`, `Quantity`.
- **P5 - Biến thiên:** Tách rời khỏi nơi lưu trữ (`HashTable`), chỉ tập trung vào luật tồn kho của 1 sản phẩm.

### 2.3 Bộ điều phối `Inventory` & Hai Interface Biên (`IProductIndex`, `ISkuFrequencyCounter`)
- **P1 - Cam kết:** `index_ != nullptr` (kiểm tra trong constructor, bảo đảm bằng `keepsPromise()`); không cho thêm trùng `Sku` trong `addProduct()`; không cho `removeProduct()` khi `!existing.reservedStock().isZero()`; `importBatch()` chạy chế độ *Skip-and-Report* (bắt ngoại lệ từng dòng sai để không làm sập toàn bộ lô nhập).
- **P2 - Trách nhiệm:** `Inventory` quản lý tập sản phẩm và điều phối đối soát lô; việc lưu trữ/băm/dò tìm đặt sau `IProductIndex`, việc đếm tần suất đặt sau `ISkuFrequencyCounter`.
- **P3 - Vòng đời & Chống Dangling Pointer (liên kết MC2):** `Inventory` giữ quyền sở hữu duy nhất `std::unique_ptr<ports::IProductIndex> index_` (Constructor Injection, Rule of Zero). Các module bên ngoài (`Order`, `StockReservation`) tham chiếu sản phẩm bằng `Sku` (Value Object) và gọi qua `Inventory` - tuyệt đối không giữ con trỏ `Product*` thô lâu dài vì `HashTable` khi `rehash()` sẽ cấp phát mảng mới và di chuyển vùng nhớ các `Slot`.
- **P4 - Quan hệ:** `Inventory` ủy thác qua giao diện trừu tượng `IProductIndex` và `ISkuFrequencyCounter` (mối quan hệ sử dụng/ủy thác).
- **P5 - Biến thiên & Sẵn sàng cho CR Tuần 11:** Nhờ `IProductIndex`, unit test OOP dùng `FakeProductIndex` và `FakeSkuFrequencyCounter` chạy độc lập không cần `src/dsa/`; khi chạy thật, `main.cpp` bơm `ProductHashIndex` và `HashSkuFrequencyCounter` vào; nếu CR Tuần 11 cần đổi cấu trúc lưu trữ hoặc thêm chỉ mục phụ, `Inventory` không phải viết lại thuật toán.

---

## 3. Quyết định Thiết kế Cạnh tranh #2: Value Object vs Entity cho `Money` & `Sku`

### 3.1 Hai phương án khả thi
- **Phương án A (ĐƯỢC CHỌN) - Mô hình hóa `Money` và `Sku` như Value Objects bất biến:**
  ```cpp
  class Money {
      long long amount_;
      std::string currency_;
  public:
      explicit Money(long long amount, std::string currency = "VND");
      Money multiply(long long factor) const; // trả về đối tượng Money mới
  };
  bool operator==(const Money& lhs, const Money& rhs); // bằng nhau theo giá trị
  ```
- **Phương án B - Mô hình hóa `Money` và `Sku` như các đối tượng có thể thay đổi trực tiếp (*Mutable Entity / Raw Primitives*):**
  ```cpp
  class MutableMoney {
      int id_;
      long long amount_;
  public:
      void setAmount(long long newAmount); // sửa trực tiếp tại chỗ
      bool sameObject(const MutableMoney& other) const; // so sánh theo định danh/địa chỉ
  };
  ```

### 3.2 Bảng so sánh theo 7 tiêu chí OOP
| Tiêu chí | Phương án A: Value Object (`Money`, `Sku`) | Phương án B: Mutable Entity / Primitives rời |
| :--- | :--- | :--- |
| **1. Trách nhiệm (`Responsibility`)** | Luật tiền không âm, chuẩn hóa `"vnd" -> "VND"`, chuẩn hóa SKU nằm gọn 1 chỗ. | Hàm kiểm tra phải lặp lại ở nhiều service/constructor khác nhau. |
| **2. Độ kết dính (`Cohesion`)** | Cao: mọi thao tác tiền tệ gắn chặt dữ liệu `amount_ + currency_`. | Thấp: dễ tách rời `long long price` và `std::string currency` dẫn tới cộng nhầm tiền tệ. |
| **3. Mức phụ thuộc (`Coupling`)** | Thấp: truyền theo giá trị/`const&`, dùng làm key cho `HashTable<Sku, Product>` tự nhiên. | Cao: sửa giá tại 1 chỗ vô tình làm đổi giá ở đối tượng khác đang dùng chung tham chiếu. |
| **4. Tính thay thế (`Substitutability`)** | Hai `Money(10000, "VND")` hoặc hai `Sku(" sku-1 ")` và `Sku("SKU-1")` thay thế nhau hoàn toàn. | Khác định danh/con trỏ dù cùng số tiền hoặc cùng mã chuỗi. |
| **5. Khả năng mở rộng (`Extensibility`)** | Dễ bổ sung đơn vị tiền hoặc đổi quy tắc chuẩn hóa SKU tại 1 class duy nhất. | Sửa quy tắc SKU phải đi rà toàn bộ các chỗ đọc `std::string`. |
| **6. Độ phức tạp (`Complexity`)** | Thêm 2 class nhỏ (~70–120 dòng/file), rất dễ đọc theo MINCLASS Ch.08. | Ít class hơn lúc đầu nhưng phát sinh nhiều nhánh kiểm tra phòng thủ về sau. |
| **7. An toàn vòng đời (`Lifetime Safety`)** | Tuyệt đối an toàn: không trạng thái nửa vời, không lỗi *aliasing* do đột biến ngầm. | Dễ dính *aliasing bug* hoặc biến key trong `HashTable` bị sửa ngầm làm sai bucket! |

### 3.3 Kết luận, Đánh đổi & Điều kiện mất hiệu lực
- **Lựa chọn:** Chọn **Phương án A (Value Object bất biến)** cho `Money`, `Sku`, `Quantity`, còn `Product` đóng vai trò **Entity** (có định danh `sku_` bất biến nhưng trạng thái tồn kho và giá thay đổi theo thời gian).
- **Đánh đổi chấp nhận (*Trade-off*):** Tốn thêm chi phí tạo đối tượng mới khi cộng/trừ `Money` hoặc chuẩn hóa chuỗi `Sku` lúc khởi tạo, và tốn thêm code viết các toán tử tự do `==`, `!=`, `<`, `+`, `-`.
- **Điều kiện lựa chọn không còn đúng nữa:** Nếu hệ thống chuyển sang xử lý ngoại tệ có tỷ giá biến động theo thời gian thực cần lưu lịch sử biến động từng giao dịch tiền như một chứng từ riêng (khi đó đối tượng mang định danh giao dịch chứ không còn là `Money` thuần túy), hoặc nếu đường nóng (*hot path*) cần hàng chục triệu phép tính trên giây mà cấp phát `std::string currency_` cho từng đối tượng `Money` gây nghẽn bộ nhớ (khi đó phải chuyển sang mã tiền tệ cố định kích thước 1 byte).

*(Bảng đối chiếu ngữ nghĩa C++17 ↔ Python 3.12+ cho `translation_python/` được trình bày tập trung tại Mục 7 của `D3_oop_design_dossier.md`.)*
