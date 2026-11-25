# `src/infrastructure/` — Infrastructure / Persistence Layer

- Cài đặt các port do `src/domain/ports/` khai báo:
  - `CsvStorage` (mở/đóng file bằng **RAII**, chỉ nạp khi khởi động và ghi khi lưu/đóng — **CẤM trả lời truy vấn thay DSA Core**).
  - `FileAuditLogger` (**RAII**, giải phóng file handle kể cả khi có ngoại lệ).
  - `SystemClock`.
- Không tự ý ra quyết định nghiệp vụ (ví dụ: không kiểm tra tồn kho âm thay cho `Inventory`).
