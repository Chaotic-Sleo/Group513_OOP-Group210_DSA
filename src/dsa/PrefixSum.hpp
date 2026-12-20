#ifndef DSA_PREFIX_SUM_HPP
#define DSA_PREFIX_SUM_HPP

/*
 * ============================================================================
 * DSA Core Engine: PrefixSum (From Scratch, Manual Arrays + Rule of Five, SR3)
 * ============================================================================
 * Access Pattern : Static/batched time-series revenue buckets with repeated
 *                  range-sum queries [t1, t2] or index-range queries [l, r].
 * Time Complexity:
 *   - buildFromUnsorted(N)   : O(N log N) via dsa::mergeSort + duplicate merge.
 *   - queryIndexRange(l, r)  : O(1) exact.
 *   - queryKeyRange(t1, t2)  : O(log K) binary search + O(1) subtraction
 *                              (K = unique sorted bucket count).
 *   - totalSum()             : O(1).
 * Auxiliary Space: O(K) across three contiguous arrays (keys_, values_, prefix_).
 * Memory Contract: Manual new[] / delete[] with complete Rule of Five
 *                  (destructor, copy ctor, copy-and-swap assign, noexcept move
 *                  ctor/assign with self-assignment guard).
 * ============================================================================
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "dsa/BinarySearchRange.hpp"
#include "dsa/MergeSort.hpp"

namespace dsa {

struct RevenueBucket {
    std::int64_t key = 0;
    std::int64_t value = 0;
};

class PrefixSum {
public:
    PrefixSum() noexcept
        : keys_(nullptr), values_(nullptr), prefix_(nullptr), size_(0), capacity_(0) {
        assert(keepsPromise());
    }

    ~PrefixSum() {
        releaseArrays();
    }

    PrefixSum(const PrefixSum& other)
        : keys_(nullptr), values_(nullptr), prefix_(nullptr), size_(0), capacity_(0) {
        if (other.size_ > 0) {
            std::int64_t* newKeys = nullptr;
            std::int64_t* newValues = nullptr;
            std::int64_t* newPrefix = nullptr;
            try {
                newKeys = new std::int64_t[other.size_];
                newValues = new std::int64_t[other.size_];
                newPrefix = new std::int64_t[other.size_ + 1];
            } catch (...) {
                delete[] newKeys;
                delete[] newValues;
                delete[] newPrefix;
                throw;
            }
            for (std::size_t i = 0; i < other.size_; ++i) {
                newKeys[i] = other.keys_[i];
                newValues[i] = other.values_[i];
            }
            for (std::size_t i = 0; i <= other.size_; ++i) {
                newPrefix[i] = other.prefix_[i];
            }
            keys_ = newKeys;
            values_ = newValues;
            prefix_ = newPrefix;
            size_ = other.size_;
            capacity_ = other.size_;
        }
        assert(keepsPromise());
    }

    PrefixSum& operator=(const PrefixSum& other) {
        if (this != &other) {
            PrefixSum copy(other);
            swap(copy);
        }
        assert(keepsPromise());
        return *this;
    }

    PrefixSum(PrefixSum&& other) noexcept
        : keys_(other.keys_),
          values_(other.values_),
          prefix_(other.prefix_),
          size_(other.size_),
          capacity_(other.capacity_) {
        other.keys_ = nullptr;
        other.values_ = nullptr;
        other.prefix_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    PrefixSum& operator=(PrefixSum&& other) noexcept {
        if (this != &other) {
            releaseArrays();
            keys_ = other.keys_;
            values_ = other.values_;
            prefix_ = other.prefix_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.keys_ = nullptr;
            other.values_ = nullptr;
            other.prefix_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    void swap(PrefixSum& other) noexcept {
        std::swap(keys_, other.keys_);
        std::swap(values_, other.values_);
        std::swap(prefix_, other.prefix_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    void clear() noexcept {
        releaseArrays();
        size_ = 0;
        capacity_ = 0;
        assert(keepsPromise());
    }

    // Sorts raw buckets with dsa::mergeSort, merges duplicate keys, and constructs prefix array.
    // Strong exception safety: existing state is untouched if allocation or overflow throws.
    void buildFromUnsorted(const std::vector<RevenueBucket>& rawPoints) {
        if (rawPoints.empty()) {
            clear();
            return;
        }

        std::vector<RevenueBucket> sorted = rawPoints;
        mergeSort(sorted, [](const RevenueBucket& a, const RevenueBucket& b) {
            return a.key < b.key;
        });

        // Aggregate duplicate timestamps into unique strictly-ascending buckets.
        std::vector<RevenueBucket> merged;
        merged.reserve(sorted.size());
        for (const auto& pt : sorted) {
            if (merged.empty() || merged.back().key != pt.key) {
                merged.push_back(pt);
            } else {
                merged.back().value = checkedAdd(merged.back().value, pt.value,
                                                 "PrefixSum duplicate bucket aggregation overflow");
            }
        }

        PrefixSum next;
        const std::size_t n = merged.size();
        try {
            next.keys_ = new std::int64_t[n];
            next.values_ = new std::int64_t[n];
            next.prefix_ = new std::int64_t[n + 1];
        } catch (...) {
            next.releaseArrays();
            throw;
        }
        next.size_ = n;
        next.capacity_ = n;
        next.prefix_[0] = 0;

        for (std::size_t i = 0; i < n; ++i) {
            next.keys_[i] = merged[i].key;
            next.values_[i] = merged[i].value;
            next.prefix_[i + 1] = checkedAdd(next.prefix_[i], next.values_[i],
                                             "PrefixSum cumulative sum overflow");
        }

        assert(next.keepsPromise());
        swap(next);
    }

    // O(1) inclusive sum over bucket indices [leftIdx, rightIdx].
    std::int64_t queryIndexRange(std::size_t leftIdx, std::size_t rightIdx) const {
        if (size_ == 0 || leftIdx >= size_ || rightIdx >= size_) {
            throw std::out_of_range("PrefixSum index range out of bounds");
        }
        if (leftIdx > rightIdx) {
            throw std::invalid_argument("PrefixSum leftIdx cannot exceed rightIdx");
        }
        return prefix_[rightIdx + 1] - prefix_[leftIdx];
    }

    // O(log K) binary search for closed key interval [minKey, maxKey] + O(1) prefix difference.
    std::int64_t queryKeyRange(std::int64_t minKey, std::int64_t maxKey) const {
        if (size_ == 0 || minKey > maxKey) {
            return 0;
        }
        const IndexRange range = findClosedRange(keys_, size_, minKey, maxKey);
        if (range.empty()) {
            return 0;
        }
        return prefix_[range.end] - prefix_[range.begin];
    }

    std::int64_t totalSum() const noexcept { return size_ == 0 ? 0 : prefix_[size_]; }
    std::size_t size() const noexcept { return size_; }
    std::size_t capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }

    std::int64_t keyAt(std::size_t idx) const {
        if (idx >= size_) {
            throw std::out_of_range("PrefixSum keyAt index out of bounds");
        }
        return keys_[idx];
    }

    std::int64_t valueAt(std::size_t idx) const {
        if (idx >= size_) {
            throw std::out_of_range("PrefixSum valueAt index out of bounds");
        }
        return values_[idx];
    }

    bool keepsPromise() const noexcept {
        if (size_ == 0) {
            return keys_ == nullptr && values_ == nullptr && prefix_ == nullptr && capacity_ == 0;
        }
        return keys_ != nullptr && values_ != nullptr && prefix_ != nullptr &&
               capacity_ >= size_ && prefix_[0] == 0;
    }

    bool verifyIntegrity() const noexcept {
        if (!keepsPromise()) {
            return false;
        }
        for (std::size_t i = 0; i < size_; ++i) {
            if (i > 0 && keys_[i] <= keys_[i - 1]) {
                return false;
            }
            if (prefix_[i + 1] - prefix_[i] != values_[i]) {
                return false;
            }
        }
        return true;
    }

private:
    static std::int64_t checkedAdd(std::int64_t a, std::int64_t b, const char* msg) {
        if (b > 0 && a > (std::numeric_limits<std::int64_t>::max)() - b) {
            throw std::overflow_error(msg);
        }
        if (b < 0 && a < (std::numeric_limits<std::int64_t>::min)() - b) {
            throw std::overflow_error(msg);
        }
        return a + b;
    }

    void releaseArrays() noexcept {
        delete[] keys_;
        delete[] values_;
        delete[] prefix_;
        keys_ = nullptr;
        values_ = nullptr;
        prefix_ = nullptr;
    }

    std::int64_t* keys_;
    std::int64_t* values_;
    std::int64_t* prefix_;
    std::size_t size_;
    std::size_t capacity_;
};

}  // namespace dsa

#endif  // DSA_PREFIX_SUM_HPP
