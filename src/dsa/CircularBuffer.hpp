#ifndef DSA_CIRCULAR_BUFFER_HPP
#define DSA_CIRCULAR_BUFFER_HPP

/*
 * ============================================================================
 * DSA Core Engine: Fixed-Capacity Overwriting CircularBuffer<T> (Rule of Five)
 * ============================================================================
 * Access Pattern : Bounded FIFO sliding window of the K most recent stock
 *                  movements (SR5). Strictly chronological — NOT an LRU Cache
 *                  (no random-key promotion to most-recent position).
 * Time Complexity:
 *   - pushOverwrite / popOldest / oldest / latest / at(i) : O(1) Avg & Worst
 *   - snapshotOldestToNewest / snapshotNewestToOldest     : O(count_) <= O(K)
 *   - Copy construction / Copy assignment                 : O(K)
 *   - Move construction / Move assignment                 : O(1) noexcept
 * Auxiliary Space: O(K) contiguous dynamic array (new T[K] / delete[]).
 *                  Zero heap reallocation during streaming pushes.
 * Memory Contract: Manual new[] / delete[] with complete Rule of Five
 *                  (destructor, copy ctor, copy-and-swap assign, move ctor,
 *                  move assign) + (head_, count_, capacity_) unambiguous state.
 * ============================================================================
 */

#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dsa {

// Invariant:
//   - Active state    : capacity_ > 0 && data_ != nullptr && head_ < capacity_ && count_ <= capacity_.
//   - Moved-from state: capacity_ == 0 && data_ == nullptr && head_ == 0 && count_ == 0.
template <typename T>
class CircularBuffer {
public:
    explicit CircularBuffer(std::size_t capacity)
        : data_(nullptr),
          capacity_(capacity),
          head_(0),
          count_(0),
          totalPushed_(0),
          overwrittenCount_(0) {
        if (capacity_ == 0) {
            throw std::invalid_argument("CircularBuffer capacity must be >= 1");
        }
        data_ = new T[capacity_];
        assert(keepsPromise());
    }

    // 1. Destructor (Rule of Five)
    ~CircularBuffer() noexcept {
        delete[] data_;
        data_ = nullptr;
        capacity_ = 0;
        head_ = 0;
        count_ = 0;
    }

    // 2. Copy Constructor (Rule of Five) — deep copy preserving logical order & stats
    CircularBuffer(const CircularBuffer& other)
        : data_(other.capacity_ > 0 ? new T[other.capacity_] : nullptr),
          capacity_(other.capacity_),
          head_(0),
          count_(other.count_),
          totalPushed_(other.totalPushed_),
          overwrittenCount_(other.overwrittenCount_) {
        try {
            for (std::size_t i = 0; i < count_; ++i) {
                data_[i] = other.data_[(other.head_ + i) % other.capacity_];
            }
        } catch (...) {
            delete[] data_;
            data_ = nullptr;
            capacity_ = 0;
            count_ = 0;
            throw;
        }
        assert(keepsPromise());
    }

    // 3. Copy Assignment (Rule of Five) — Copy-and-Swap (strong exception & self-assign safe)
    CircularBuffer& operator=(const CircularBuffer& other) {
        if (this != &other) {
            CircularBuffer temp(other);
            swap(temp);
        }
        assert(keepsPromise());
        return *this;
    }

    // 4. Move Constructor (Rule of Five) — O(1) ownership transfer
    CircularBuffer(CircularBuffer&& other) noexcept
        : data_(other.data_),
          capacity_(other.capacity_),
          head_(other.head_),
          count_(other.count_),
          totalPushed_(other.totalPushed_),
          overwrittenCount_(other.overwrittenCount_) {
        other.data_ = nullptr;
        other.capacity_ = 0;
        other.head_ = 0;
        other.count_ = 0;
        other.totalPushed_ = 0;
        other.overwrittenCount_ = 0;
        assert(keepsPromise());
    }

    // 5. Move Assignment (Rule of Five) — self-move safe O(1) ownership transfer
    CircularBuffer& operator=(CircularBuffer&& other) noexcept {
        if (this != &other) {
            delete[] data_;
            data_ = other.data_;
            capacity_ = other.capacity_;
            head_ = other.head_;
            count_ = other.count_;
            totalPushed_ = other.totalPushed_;
            overwrittenCount_ = other.overwrittenCount_;

            other.data_ = nullptr;
            other.capacity_ = 0;
            other.head_ = 0;
            other.count_ = 0;
            other.totalPushed_ = 0;
            other.overwrittenCount_ = 0;
        }
        assert(keepsPromise());
        return *this;
    }

    void swap(CircularBuffer& other) noexcept {
        using std::swap;
        swap(data_, other.data_);
        swap(capacity_, other.capacity_);
        swap(head_, other.head_);
        swap(count_, other.count_);
        swap(totalPushed_, other.totalPushed_);
        swap(overwrittenCount_, other.overwrittenCount_);
    }

    bool keepsPromise() const noexcept {
        if (capacity_ == 0) {
            return data_ == nullptr && head_ == 0 && count_ == 0;
        }
        return data_ != nullptr && head_ < capacity_ && count_ <= capacity_;
    }

    // Pushes item into the ring buffer in O(1).
    // Returns true if the buffer was full and the oldest item was overwritten.
    bool pushOverwrite(const T& item) {
        ensureAllocated();
        bool overwritten = false;
        if (count_ < capacity_) {
            const std::size_t tail = (head_ + count_) % capacity_;
            data_[tail] = item;
            ++count_;
        } else {
            data_[head_] = item;
            head_ = (head_ + 1) % capacity_;
            ++overwrittenCount_;
            overwritten = true;
        }
        ++totalPushed_;
        assert(keepsPromise());
        return overwritten;
    }

    bool pushOverwrite(T&& item) {
        ensureAllocated();
        bool overwritten = false;
        if (count_ < capacity_) {
            const std::size_t tail = (head_ + count_) % capacity_;
            data_[tail] = std::move(item);
            ++count_;
        } else {
            data_[head_] = std::move(item);
            head_ = (head_ + 1) % capacity_;
            ++overwrittenCount_;
            overwritten = true;
        }
        ++totalPushed_;
        assert(keepsPromise());
        return overwritten;
    }

    // Removes and returns the oldest element in O(1).
    T popOldest() {
        if (count_ == 0) {
            throw std::underflow_error("CircularBuffer::popOldest called on empty buffer");
        }
        T item = std::move(data_[head_]);
        data_[head_] = T{};
        head_ = (head_ + 1) % capacity_;
        --count_;
        assert(keepsPromise());
        return item;
    }

    const T& oldest() const {
        if (count_ == 0) {
            throw std::underflow_error("CircularBuffer::oldest called on empty buffer");
        }
        return data_[head_];
    }

    const T& latest() const {
        if (count_ == 0) {
            throw std::underflow_error("CircularBuffer::latest called on empty buffer");
        }
        const std::size_t lastIdx = (head_ + count_ - 1) % capacity_;
        return data_[lastIdx];
    }

    // Random access by logical age: index 0 = oldest, index (size() - 1) = latest.
    const T& at(std::size_t logicalIndex) const {
        if (logicalIndex >= count_) {
            throw std::out_of_range("CircularBuffer::at index out of range");
        }
        return data_[(head_ + logicalIndex) % capacity_];
    }

    std::vector<T> snapshotOldestToNewest() const {
        std::vector<T> result;
        result.reserve(count_);
        for (std::size_t i = 0; i < count_; ++i) {
            result.push_back(data_[(head_ + i) % capacity_]);
        }
        return result;
    }

    std::vector<T> snapshotNewestToOldest() const {
        std::vector<T> result;
        result.reserve(count_);
        for (std::size_t i = count_; i > 0; --i) {
            result.push_back(data_[(head_ + i - 1) % capacity_]);
        }
        return result;
    }

    void clear() {
        for (std::size_t i = 0; i < count_; ++i) {
            data_[(head_ + i) % capacity_] = T{};
        }
        head_ = 0;
        count_ = 0;
        assert(keepsPromise());
    }

    std::size_t size() const noexcept { return count_; }
    std::size_t capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return count_ == 0; }
    bool full() const noexcept { return capacity_ > 0 && count_ == capacity_; }
    std::size_t totalPushed() const noexcept { return totalPushed_; }
    std::size_t overwrittenCount() const noexcept { return overwrittenCount_; }

private:
    void ensureAllocated() const {
        if (capacity_ == 0 || data_ == nullptr) {
            throw std::logic_error("CircularBuffer: cannot push into a moved-from buffer");
        }
    }

    T* data_;
    std::size_t capacity_;
    std::size_t head_;
    std::size_t count_;
    std::size_t totalPushed_;
    std::size_t overwrittenCount_;
};

}  // namespace dsa

#endif  // DSA_CIRCULAR_BUFFER_HPP
