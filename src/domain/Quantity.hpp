#pragma once

namespace domain {

// Invariant: value_ >= 0.
class Quantity {
public:
    explicit Quantity(long long value);

    long long value() const;
    bool isZero() const;

private:
    bool keepsPromise() const;

    long long value_;
};

bool operator==(const Quantity& lhs, const Quantity& rhs);
bool operator!=(const Quantity& lhs, const Quantity& rhs);
bool operator<(const Quantity& lhs, const Quantity& rhs);
bool operator<=(const Quantity& lhs, const Quantity& rhs);
bool operator>(const Quantity& lhs, const Quantity& rhs);
bool operator>=(const Quantity& lhs, const Quantity& rhs);
Quantity operator+(const Quantity& lhs, const Quantity& rhs);
Quantity operator-(const Quantity& lhs, const Quantity& rhs);

}  // namespace domain
