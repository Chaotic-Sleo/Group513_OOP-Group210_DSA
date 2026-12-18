#ifndef DSA_DUAL_STACK_HPP
#define DSA_DUAL_STACK_HPP

#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace dsa {

// Custom from-scratch dynamic-array DualStack<T> for SR1 Admin Undo/Redo history.
//
// Complexity:
// - pushUndo(value): Amortized O(1) to push onto undo stack; O(redoSize) to clear invalidated redo tail.
// - popUndoToRedo(): Amortized O(1) (no allocations unless redo buffer grows).
// - popRedoToUndo(): Amortized O(1).
// - topUndo() / topRedo(): O(1).
// - clear(): O(undoSize + redoSize).
// - Space: O(undoCapacity + redoCapacity).
//
// Rule of Five: Manages raw dynamic buffers undoData_ and redoData_ via new[] / delete[].
// Invariant (keepsPromise):
//   undoData_ != nullptr && redoData_ != nullptr &&
//   undoCapacity_ >= 1 && redoCapacity_ >= 1 &&
//   undoSize_ <= undoCapacity_ && redoSize_ <= redoCapacity_.
template <typename T>
class DualStack {
public:
    static constexpr std::size_t kInitialCapacity = 8;

    explicit DualStack(std::size_t initialCapacity = kInitialCapacity)
        : undoCapacity_(initialCapacity < 1 ? 1 : initialCapacity),
          redoCapacity_(initialCapacity < 1 ? 1 : initialCapacity),
          undoSize_(0),
          redoSize_(0),
          undoData_(new T[undoCapacity_]),
          redoData_(new T[redoCapacity_]) {
        assert(keepsPromise());
    }

    ~DualStack() {
        delete[] undoData_;
        delete[] redoData_;
        undoData_ = nullptr;
        redoData_ = nullptr;
        undoSize_ = 0;
        redoSize_ = 0;
        undoCapacity_ = 0;
        redoCapacity_ = 0;
    }

    DualStack(const DualStack& other)
        : undoCapacity_(other.undoCapacity_),
          redoCapacity_(other.redoCapacity_),
          undoSize_(other.undoSize_),
          redoSize_(other.redoSize_),
          undoData_(new T[other.undoCapacity_]),
          redoData_(new T[other.redoCapacity_]) {
        try {
            for (std::size_t i = 0; i < undoSize_; ++i) {
                undoData_[i] = other.undoData_[i];
            }
            for (std::size_t i = 0; i < redoSize_; ++i) {
                redoData_[i] = other.redoData_[i];
            }
        } catch (...) {
            delete[] undoData_;
            delete[] redoData_;
            throw;
        }
        assert(keepsPromise());
    }

    DualStack& operator=(const DualStack& other) {
        if (this == &other) {
            return *this;
        }
        DualStack copy(other);
        swap(copy);
        assert(keepsPromise());
        return *this;
    }

    DualStack(DualStack&& other) noexcept
        : undoCapacity_(other.undoCapacity_),
          redoCapacity_(other.redoCapacity_),
          undoSize_(other.undoSize_),
          redoSize_(other.redoSize_),
          undoData_(other.undoData_),
          redoData_(other.redoData_) {
        other.undoCapacity_ = 1;
        other.redoCapacity_ = 1;
        other.undoSize_ = 0;
        other.redoSize_ = 0;
        other.undoData_ = new T[1];
        other.redoData_ = new T[1];
        assert(keepsPromise());
        assert(other.keepsPromise());
    }

    DualStack& operator=(DualStack&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] undoData_;
        delete[] redoData_;

        undoCapacity_ = other.undoCapacity_;
        redoCapacity_ = other.redoCapacity_;
        undoSize_ = other.undoSize_;
        redoSize_ = other.redoSize_;
        undoData_ = other.undoData_;
        redoData_ = other.redoData_;

        other.undoCapacity_ = 1;
        other.redoCapacity_ = 1;
        other.undoSize_ = 0;
        other.redoSize_ = 0;
        other.undoData_ = new T[1];
        other.redoData_ = new T[1];

        assert(keepsPromise());
        assert(other.keepsPromise());
        return *this;
    }

    void swap(DualStack& other) noexcept {
        std::swap(undoCapacity_, other.undoCapacity_);
        std::swap(redoCapacity_, other.redoCapacity_);
        std::swap(undoSize_, other.undoSize_);
        std::swap(redoSize_, other.redoSize_);
        std::swap(undoData_, other.undoData_);
        std::swap(redoData_, other.redoData_);
    }

    bool keepsPromise() const noexcept {
        return undoData_ != nullptr &&
               redoData_ != nullptr &&
               undoCapacity_ >= 1 &&
               redoCapacity_ >= 1 &&
               undoSize_ <= undoCapacity_ &&
               redoSize_ <= redoCapacity_;
    }

    void pushUndo(T value) {
        if (undoSize_ == undoCapacity_) {
            growUndoBuffer();
        }
        undoData_[undoSize_] = std::move(value);
        ++undoSize_;
        clearRedoStack();
        assert(keepsPromise());
    }

    void popUndoToRedo() {
        if (undoSize_ == 0) {
            throw std::out_of_range("Cannot popUndoToRedo: undo stack is empty");
        }
        if (redoSize_ == redoCapacity_) {
            growRedoBuffer();
        }
        redoData_[redoSize_] = std::move(undoData_[undoSize_ - 1]);
        undoData_[undoSize_ - 1] = T{};
        ++redoSize_;
        --undoSize_;
        assert(keepsPromise());
    }

    void popRedoToUndo() {
        if (redoSize_ == 0) {
            throw std::out_of_range("Cannot popRedoToUndo: redo stack is empty");
        }
        if (undoSize_ == undoCapacity_) {
            growUndoBuffer();
        }
        undoData_[undoSize_] = std::move(redoData_[redoSize_ - 1]);
        redoData_[redoSize_ - 1] = T{};
        ++undoSize_;
        --redoSize_;
        assert(keepsPromise());
    }

    const T& topUndo() const {
        if (undoSize_ == 0) {
            throw std::out_of_range("Cannot peek topUndo: undo stack is empty");
        }
        return undoData_[undoSize_ - 1];
    }

    T& topUndo() {
        if (undoSize_ == 0) {
            throw std::out_of_range("Cannot access topUndo: undo stack is empty");
        }
        return undoData_[undoSize_ - 1];
    }

    const T& topRedo() const {
        if (redoSize_ == 0) {
            throw std::out_of_range("Cannot peek topRedo: redo stack is empty");
        }
        return redoData_[redoSize_ - 1];
    }

    T& topRedo() {
        if (redoSize_ == 0) {
            throw std::out_of_range("Cannot access topRedo: redo stack is empty");
        }
        return redoData_[redoSize_ - 1];
    }

    void clearRedoStack() {
        for (std::size_t i = 0; i < redoSize_; ++i) {
            redoData_[i] = T{};
        }
        redoSize_ = 0;
        assert(keepsPromise());
    }

    void clear() {
        for (std::size_t i = 0; i < undoSize_; ++i) {
            undoData_[i] = T{};
        }
        undoSize_ = 0;
        clearRedoStack();
        assert(keepsPromise());
    }

    std::size_t undoSize() const noexcept { return undoSize_; }
    std::size_t redoSize() const noexcept { return redoSize_; }
    std::size_t undoCapacity() const noexcept { return undoCapacity_; }
    std::size_t redoCapacity() const noexcept { return redoCapacity_; }
    bool canUndo() const noexcept { return undoSize_ > 0; }
    bool canRedo() const noexcept { return redoSize_ > 0; }

private:
    void growUndoBuffer() {
        const std::size_t nextCap = undoCapacity_ * 2;
        T* nextBuf = new T[nextCap];
        for (std::size_t i = 0; i < undoSize_; ++i) {
            nextBuf[i] = std::move(undoData_[i]);
        }
        delete[] undoData_;
        undoData_ = nextBuf;
        undoCapacity_ = nextCap;
    }

    void growRedoBuffer() {
        const std::size_t nextCap = redoCapacity_ * 2;
        T* nextBuf = new T[nextCap];
        for (std::size_t i = 0; i < redoSize_; ++i) {
            nextBuf[i] = std::move(redoData_[i]);
        }
        delete[] redoData_;
        redoData_ = nextBuf;
        redoCapacity_ = nextCap;
    }

    std::size_t undoCapacity_;
    std::size_t redoCapacity_;
    std::size_t undoSize_;
    std::size_t redoSize_;
    T* undoData_;
    T* redoData_;
};

}  // namespace dsa

#endif  // DSA_DUAL_STACK_HPP
