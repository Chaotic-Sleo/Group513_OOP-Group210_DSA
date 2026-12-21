#ifndef DSA_BINARY_SEARCH_RANGE_HPP
#define DSA_BINARY_SEARCH_RANGE_HPP

/*
 * ============================================================================
 * DSA Core Engine: BinarySearchRange (From Scratch, Range Filtering MC2b)
 * ============================================================================
 * Access Pattern : Closed-interval [minKey, maxKey] queries on pre-sorted arrays.
 * Time Complexity:
 *   - lowerBound / upperBound / countInClosedRange: O(log N) avg & worst.
 *   - findClosedRange                             : O(log N) avg & worst.
 *   - queryClosedRange                            : O(log N + M), M = output count.
 * Auxiliary Space: O(1) for index/count queries; O(M) for materialized range copy.
 * Precondition   : Input range MUST be sorted in non-decreasing order under (keyOf, comp).
 * ============================================================================
 */

#include <cstddef>
#include <functional>
#include <vector>

namespace dsa {

struct IndexRange {
    std::size_t begin = 0;  // inclusive
    std::size_t end = 0;    // exclusive

    std::size_t count() const noexcept { return end > begin ? (end - begin) : 0; }
    bool empty() const noexcept { return begin >= end; }
};

struct IdentityKey {
    template <typename T>
    const T& operator()(const T& value) const noexcept {
        return value;
    }
};

// Returns smallest index i in [0, count] such that !comp(keyOf(data[i]), target) (i.e. key >= target).
template <typename T, typename Key, typename KeyExtractor = IdentityKey, typename Comp = std::less<Key>>
std::size_t lowerBound(const T* data,
                       std::size_t count,
                       const Key& target,
                       KeyExtractor keyOf = KeyExtractor(),
                       Comp comp = Comp()) {
    if (data == nullptr || count == 0) {
        return 0;
    }
    std::size_t lo = 0;
    std::size_t hi = count;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;  // overflow-safe midpoint
        if (comp(keyOf(data[mid]), target)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

// Returns smallest index i in [0, count] such that comp(target, keyOf(data[i])) (i.e. key > target).
template <typename T, typename Key, typename KeyExtractor = IdentityKey, typename Comp = std::less<Key>>
std::size_t upperBound(const T* data,
                       std::size_t count,
                       const Key& target,
                       KeyExtractor keyOf = KeyExtractor(),
                       Comp comp = Comp()) {
    if (data == nullptr || count == 0) {
        return 0;
    }
    std::size_t lo = 0;
    std::size_t hi = count;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;  // overflow-safe midpoint
        if (!comp(target, keyOf(data[mid]))) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

// Returns half-open index span [begin, end) covering all elements with minKey <= key <= maxKey.
template <typename T, typename Key, typename KeyExtractor = IdentityKey, typename Comp = std::less<Key>>
IndexRange findClosedRange(const T* data,
                           std::size_t count,
                           const Key& minKey,
                           const Key& maxKey,
                           KeyExtractor keyOf = KeyExtractor(),
                           Comp comp = Comp()) {
    if (data == nullptr || count == 0 || comp(maxKey, minKey)) {
        return {0, 0};
    }
    const std::size_t begin = lowerBound(data, count, minKey, keyOf, comp);
    const std::size_t end = upperBound(data, count, maxKey, keyOf, comp);
    if (begin >= end) {
        return {0, 0};
    }
    return {begin, end};
}

template <typename T, typename Key, typename KeyExtractor = IdentityKey, typename Comp = std::less<Key>>
std::size_t countInClosedRange(const std::vector<T>& sortedData,
                               const Key& minKey,
                               const Key& maxKey,
                               KeyExtractor keyOf = KeyExtractor(),
                               Comp comp = Comp()) {
    return findClosedRange(sortedData.data(), sortedData.size(), minKey, maxKey, keyOf, comp)
        .count();
}

template <typename T, typename Key, typename KeyExtractor = IdentityKey, typename Comp = std::less<Key>>
std::vector<T> queryClosedRange(const std::vector<T>& sortedData,
                                const Key& minKey,
                                const Key& maxKey,
                                KeyExtractor keyOf = KeyExtractor(),
                                Comp comp = Comp()) {
    const IndexRange range =
        findClosedRange(sortedData.data(), sortedData.size(), minKey, maxKey, keyOf, comp);
    std::vector<T> out;
    if (range.empty()) {
        return out;
    }
    out.reserve(range.count());
    for (std::size_t i = range.begin; i < range.end; ++i) {
        out.push_back(sortedData[i]);
    }
    return out;
}

}  // namespace dsa

#endif  // DSA_BINARY_SEARCH_RANGE_HPP
