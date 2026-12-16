#include "domain/Money.hpp"

#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

namespace domain {

namespace {

void requireSameCurrency(const Money& lhs, const Money& rhs) {
    if (lhs.currency() != rhs.currency()) {
        throw std::invalid_argument("Currency mismatch in Money operation");
    }
}

}  // namespace

Money::Money(long long amount, std::string currency)
    : amount_(amount), currency_(normalizeCurrency(std::move(currency))) {
    if (amount_ < 0) {
        throw std::invalid_argument("Money amount cannot be negative");
    }
    assert(keepsPromise());
}

long long Money::amount() const {
    return amount_;
}

const std::string& Money::currency() const {
    return currency_;
}

bool Money::isZero() const {
    return amount_ == 0;
}

Money Money::multiply(long long factor) const {
    if (factor < 0) {
        throw std::invalid_argument("Money multiplication factor cannot be negative");
    }
    if (factor == 0 || amount_ == 0) {
        return Money(0, currency_);
    }
    if (amount_ > std::numeric_limits<long long>::max() / factor) {
        throw std::runtime_error("Money multiplication overflow");
    }
    return Money(amount_ * factor, currency_);
}

std::string Money::format() const {
    return std::to_string(amount_) + " " + currency_;
}

bool Money::keepsPromise() const {
    return amount_ >= 0 && (currency_ == "VND" || currency_ == "USD");
}

bool Money::isAsciiWhitespace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

std::string Money::normalizeCurrency(std::string raw) {
    std::size_t start = 0;
    while (start < raw.size() && isAsciiWhitespace(raw[start])) {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && isAsciiWhitespace(raw[end - 1])) {
        --end;
    }

    std::string normalized;
    normalized.reserve(end - start);
    for (std::size_t i = start; i < end; ++i) {
        char ch = raw[i];
        if (ch >= 'a' && ch <= 'z') {
            ch = static_cast<char>(ch - ('a' - 'A'));
        }
        normalized.push_back(ch);
    }

    if (normalized != "VND" && normalized != "USD") {
        throw std::invalid_argument("Unsupported currency (must be VND or USD)");
    }
    return normalized;
}

bool operator==(const Money& lhs, const Money& rhs) {
    return lhs.currency() == rhs.currency() && lhs.amount() == rhs.amount();
}

bool operator!=(const Money& lhs, const Money& rhs) {
    return !(lhs == rhs);
}

bool operator<(const Money& lhs, const Money& rhs) {
    requireSameCurrency(lhs, rhs);
    return lhs.amount() < rhs.amount();
}

bool operator<=(const Money& lhs, const Money& rhs) {
    return !(rhs < lhs);
}

bool operator>(const Money& lhs, const Money& rhs) {
    return rhs < lhs;
}

bool operator>=(const Money& lhs, const Money& rhs) {
    return !(lhs < rhs);
}

Money operator+(const Money& lhs, const Money& rhs) {
    requireSameCurrency(lhs, rhs);
    if (lhs.amount() > std::numeric_limits<long long>::max() - rhs.amount()) {
        throw std::runtime_error("Money addition overflow");
    }
    return Money(lhs.amount() + rhs.amount(), lhs.currency());
}

Money operator-(const Money& lhs, const Money& rhs) {
    requireSameCurrency(lhs, rhs);
    if (lhs.amount() < rhs.amount()) {
        throw std::invalid_argument("Money subtraction cannot produce negative amount");
    }
    return Money(lhs.amount() - rhs.amount(), lhs.currency());
}

}  // namespace domain
