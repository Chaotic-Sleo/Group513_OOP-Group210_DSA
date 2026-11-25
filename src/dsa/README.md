# `src/dsa/` — DSA Core Engines

- Chứa các cấu trúc dữ liệu và giải thuật tự cài từ đầu của nhóm:
  - `HashTable<K, V>` (Được)
  - `IndexedHeap<K, V, Compare>` & `DualStack` (Hào)
  - `MergeSort<T, Comp>`, `BinarySearchRange`, `PrefixSum` (Hân)
  - `Trie` (Long)
  - `CircularBuffer<T>` (Đạt)
- Cho phép `template<typename K, typename V>` và `new`/`delete` thủ công với điều kiện **Rule of Five đầy đủ + unit test vòng đời riêng** chạy sạch ASan/UBSan.
