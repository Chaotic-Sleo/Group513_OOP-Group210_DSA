# D6_draft_long — Peer Technical Review DSA cho Đạt (Long)

> **Phạm vi (`TEAM_PLAN.md` Mục 3 & Tuần 13):** Long thực hiện Peer Technical Review ($\le 0.5$ trang) mã nguồn `dsa::CircularBuffer<T>` (`SR5`) trên `origin/feat/dat-sr5`.

- **Tệp rà soát:** `src/dsa/CircularBuffer.hpp`, `tests/dsa/test_circular_buffer_ro5.cpp`, `benchmarks/DataGenerator.{hpp,cpp}`, `benchmarks/bench_circular_buffer.cpp`.
- **Cấu trúc & FIFO:** Dùng `(head_, count_, capacity_)` tránh nhập nhằng rỗng/đầy; vận hành thuần **FIFO Ring Buffer** theo thứ tự thời gian, **không phải LRU Cache**. `pushOverwrite()`, `popOldest()` đạt $O(1)$ không cấp phát lại.
- **Rule of Five & An toàn bộ nhớ:** Tự quản lý `new T[capacity_]`/`delete[]` đủ 5 hàm đặc biệt: copy ctor có `try/catch`, copy assignment dùng Copy-and-Swap, move `noexcept`, `ensureAllocated()` chặn `% capacity_` sau `std::move`, và `keepsPromise()` giữ invariant.
- **Kết quả kiểm chứng (`g++ 16.1.0`, `-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror`, 0 warnings):**
  - `test_circular_buffer_ro5`: **10,204/10,204 assertions PASS**.
  - Release `-O2 -DNDEBUG` `bench_circular_buffer` (`K=500`, `seed=42`): **284.33x** (`N=10k`), **325.86x** (`N=50k`), **333.59x** (`N=100k`), checksum khớp 100% với bản chạy gốc trên máy Đạt trong JSON commit (`228.61x / 162.53x / 167.66x`).
- **Đề xuất cải thiện:**
  1. `new T[capacity_]` và `T{}` trong `popOldest()`/`clear()` đòi hỏi `T` phải default-constructible và assignable, cản trở lưu trực tiếp Domain object không có default constructor.
  2. `clear()` đặt lại `head_`, `count_` nhưng giữ lũy kế `totalPushed_`/`overwrittenCount_`; `keepsPromise()` nên kiểm tra thêm `overwrittenCount_ <= totalPushed_`.
