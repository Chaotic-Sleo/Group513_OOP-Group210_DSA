#pragma once

#include <cassert>
#include <limits>
#include <stdexcept>

namespace domain {

// Invariant: value_ >= 0.
class Quantity {
public:
    explicit Quantity(long long value) : value_(value) {
        if (value_ < 0) {
            throw std::invalid_argument("Quantity cannot be negative");
        }
        assert(keepsPromise());
    }

    long long value() const {
        return value_;
    }

    bool isZero() const {
        return value_ == 0;
    }

private:
    bool keepsPromise() const {
        return value_ >= 0;
    }

    long long value_;
};

inline bool operator==(const Quantity& lhs, const Quantity& rhs) {
    return lhs.value() == rhs.value();
}

inline bool operator!=(const Quantity& lhs, const Quantity& rhs) {
    return !(lhs == rhs);
}

inline bool operator<(const Quantity& lhs, const Quantity& rhs) {
    return lhs.value() < rhs.value();
}

inline bool operator<=(const Quantity& lhs, const Quantity& rhs) {
    return !(rhs < lhs);
}

inline bool operator>(const Quantity& lhs, const Quantity& rhs) {
    return rhs < lhs;
}

inline bool operator>=(const Quantity& lhs, const Quantity& rhs) {
    return !(lhs < rhs);
}

inline Quantity operator+(const Quantity& lhs, const Quantity& rhs) {
    if (lhs.value() > std::numeric_limits<long long>::max() - rhs.value()) {
        throw std::runtime_error("Quantity addition overflow");
    }
    return Quantity(lhs.value() + rhs.value());
}

inline Quantity operator-(const Quantity& lhs, const Quantity& rhs) {
    if (lhs.value() < rhs.value()) {
        throw std::invalid_argument("Quantity subtraction cannot produce negative value");
    }
    return Quantity(lhs.value() - rhs.value());
}

}  // namespace domain
