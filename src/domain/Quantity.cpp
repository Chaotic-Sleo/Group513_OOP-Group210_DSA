#include "domain/Quantity.hpp"

#include <cassert>
#include <limits>
#include <stdexcept>

namespace domain {

Quantity::Quantity(long long value) : value_(value) {
    if (value_ < 0) {
        throw std::invalid_argument("Quantity cannot be negative");
    }
    assert(keepsPromise());
}

long long Quantity::value() const {
    return value_;
}

bool Quantity::isZero() const {
    return value_ == 0;
}

bool Quantity::keepsPromise() const {
    return value_ >= 0;
}

bool operator==(const Quantity& lhs, const Quantity& rhs) {
    return lhs.value() == rhs.value();
}

bool operator!=(const Quantity& lhs, const Quantity& rhs) {
    return !(lhs == rhs);
}

bool operator<(const Quantity& lhs, const Quantity& rhs) {
    return lhs.value() < rhs.value();
}

bool operator<=(const Quantity& lhs, const Quantity& rhs) {
    return !(rhs < lhs);
}

bool operator>(const Quantity& lhs, const Quantity& rhs) {
    return rhs < lhs;
}

bool operator>=(const Quantity& lhs, const Quantity& rhs) {
    return !(lhs < rhs);
}

Quantity operator+(const Quantity& lhs, const Quantity& rhs) {
    if (lhs.value() > std::numeric_limits<long long>::max() - rhs.value()) {
        throw std::runtime_error("Quantity addition overflow");
    }
    return Quantity(lhs.value() + rhs.value());
}

Quantity operator-(const Quantity& lhs, const Quantity& rhs) {
    if (lhs.value() < rhs.value()) {
        throw std::invalid_argument("Quantity subtraction cannot produce negative value");
    }
    return Quantity(lhs.value() - rhs.value());
}

}  // namespace domain
