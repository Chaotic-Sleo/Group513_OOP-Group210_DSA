# `tests/dsa/` — DSA Correctness, Edge Cases & Rule of Five Lifecycle Tests

- Test mọi edge case (rỗng, 1 phần tử, trùng khóa, xóa phần tử không tồn tại, đầy dung lượng, rehash).
- BẮT BUỘC có test **Rule of Five** riêng cho từng CTDL dùng `new`/`delete` thủ công: copy ctor, copy assign, move ctor, move assign, self-assignment (`a = a`), destruction dưới ASan/UBSan.
