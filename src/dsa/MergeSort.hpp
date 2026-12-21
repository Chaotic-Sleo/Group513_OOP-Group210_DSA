#ifndef DSA_MERGE_SORT_HPP
#define DSA_MERGE_SORT_HPP

/*
 * ============================================================================
 * DSA Core Engine: Stable Top-Down MergeSort (From Scratch, Bulk Load MC2b)
 * ============================================================================
 * Access Pattern : One-shot bulk sorting of product/order records prior to
 *                  binary-search range queries or prefix-sum construction.
 * Time Complexity:
 *   - Best / Average / Worst: O(N log N) guaranteed (no quadratic worst case).
 * Auxiliary Space: O(N) single contiguous scratch buffer (allocated once per call).
 * Stability      : Strictly stable — equal elements preserve original relative order.
 * Memory Contract: Internal RAII ScratchBuffer owns new T[N] / delete[] with
 *                  copy & move disabled, preventing leaks even if comp/move throws.
 * ============================================================================
 */

#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

namespace dsa {

namespace detail {

// Internal RAII guard owning one contiguous scratch array for MergeSort.
template <typename T>
class ScratchBuffer {
public:
    explicit ScratchBuffer(std::size_t count) : data_(count > 0 ? new T[count] : nullptr) {}
    ~ScratchBuffer() { delete[] data_; }

    ScratchBuffer(const ScratchBuffer&) = delete;
    ScratchBuffer& operator=(const ScratchBuffer&) = delete;
    ScratchBuffer(ScratchBuffer&&) = delete;
    ScratchBuffer& operator=(ScratchBuffer&&) = delete;

    T* data() noexcept { return data_; }

private:
    T* data_;
};

template <typename T, typename Comp>
void mergeRanges(T* data,
                 T* buffer,
                 std::size_t left,
                 std::size_t mid,
                 std::size_t right,
                 Comp& comp) {
    std::size_t i = left;
    std::size_t j = mid;
    std::size_t out = left;

    while (i < mid && j < right) {
        // Stability invariant: only pick from right half when strictly less than left element.
        if (comp(data[j], data[i])) {
            buffer[out++] = std::move(data[j++]);
        } else {
            buffer[out++] = std::move(data[i++]);
        }
    }

    while (i < mid) {
        buffer[out++] = std::move(data[i++]);
    }
    while (j < right) {
        buffer[out++] = std::move(data[j++]);
    }

    for (std::size_t k = left; k < right; ++k) {
        data[k] = std::move(buffer[k]);
    }
}

template <typename T, typename Comp>
void mergeSortRange(T* data,
                    T* buffer,
                    std::size_t left,
                    std::size_t right,
                    Comp& comp) {
    if (right - left <= 1) {
        return;
    }
    const std::size_t mid = left + (right - left) / 2;
    mergeSortRange(data, buffer, left, mid, comp);
    mergeSortRange(data, buffer, mid, right, comp);
    mergeRanges(data, buffer, left, mid, right, comp);
}

}  // namespace detail

template <typename T, typename Comp = std::less<T>>
void mergeSort(T* data, std::size_t count, Comp comp = Comp()) {
    if (data == nullptr || count <= 1) {
        return;
    }
    detail::ScratchBuffer<T> buffer(count);
    detail::mergeSortRange(data, buffer.data(), 0, count, comp);
}

template <typename T, typename Comp = std::less<T>>
void mergeSort(std::vector<T>& items, Comp comp = Comp()) {
    if (items.size() <= 1) {
        return;
    }
    mergeSort(items.data(), items.size(), comp);
}

}  // namespace dsa

#endif  // DSA_MERGE_SORT_HPP
