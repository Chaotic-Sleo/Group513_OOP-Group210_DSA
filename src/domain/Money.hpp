#pragma once

#include <string>

namespace domain {

// Invariant: amount_ >= 0 in smallest integer unit; currency_ is normalized "VND" or "USD".
class Money {
public:
    explicit Money(long long amount, std::string currency = "VND");

    long long amount() const;
    const std::string& currency() const;
    bool isZero() const;
    Money multiply(long long factor) const;
    std::string format() const;

private:
    bool keepsPromise() const;
    static bool isAsciiWhitespace(char ch);
    static std::string normalizeCurrency(std::string raw);

    long long amount_;
    std::string currency_;
};

bool operator==(const Money& lhs, const Money& rhs);
bool operator!=(const Money& lhs, const Money& rhs);
bool operator<(const Money& lhs, const Money& rhs);
bool operator<=(const Money& lhs, const Money& rhs);
bool operator>(const Money& lhs, const Money& rhs);
bool operator>=(const Money& lhs, const Money& rhs);
Money operator+(const Money& lhs, const Money& rhs);
Money operator-(const Money& lhs, const Money& rhs);

}  // namespace domain
