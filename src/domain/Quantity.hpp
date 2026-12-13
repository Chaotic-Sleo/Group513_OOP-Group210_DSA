#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace domain {

// Invariant: value_ >= 0.
class Quantity {
public:
    explicit Quantity(std::int64_t value) : value_(value) {
        if (value_ < 0) {
            throw std::invalid_argument("Quantity cannot be negative");
        }
    }

    std::int64_t value() const noexcept {
        return value_;
    }

    bool isZero() const noexcept {
        return value_ == 0;
    }

    Quantity add(const Quantity& other) const {
        if (value_ > std::numeric_limits<std::int64_t>::max() - other.value_) {
            throw std::overflow_error("Quantity addition overflow");
        }
        return Quantity(value_ + other.value_);
    }

    Quantity subtract(const Quantity& other) const {
        if (value_ < other.value_) {
            throw std::invalid_argument("Quantity subtraction cannot produce negative value");
        }
        return Quantity(value_ - other.value_);
    }

    bool operator==(const Quantity& other) const noexcept {
        return value_ == other.value_;
    }

    bool operator!=(const Quantity& other) const noexcept {
        return value_ != other.value_;
    }

    bool operator<(const Quantity& other) const noexcept {
        return value_ < other.value_;
    }

    bool operator<=(const Quantity& other) const noexcept {
        return value_ <= other.value_;
    }

    bool operator>(const Quantity& other) const noexcept {
        return value_ > other.value_;
    }

    bool operator>=(const Quantity& other) const noexcept {
        return value_ >= other.value_;
    }

private:
    std::int64_t value_;
};

}  // namespace domain
