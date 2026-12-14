#pragma once

#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace domain {

// Invariant: amount_ >= 0 in smallest integer unit; currency_ is normalized "VND" or "USD".
class Money {
public:
    explicit Money(long long amount, std::string currency = "VND")
        : amount_(amount), currency_(normalizeCurrency(std::move(currency))) {
        if (amount_ < 0) {
            throw std::invalid_argument("Money amount cannot be negative");
        }
        assert(keepsPromise());
    }

    long long amount() const {
        return amount_;
    }

    const std::string& currency() const {
        return currency_;
    }

    bool isZero() const {
        return amount_ == 0;
    }

    Money multiply(long long factor) const {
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

    std::string format() const {
        return std::to_string(amount_) + " " + currency_;
    }

private:
    bool keepsPromise() const {
        return amount_ >= 0 && (currency_ == "VND" || currency_ == "USD");
    }

    static bool isAsciiWhitespace(char ch) {
        return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
    }

    static std::string normalizeCurrency(std::string raw) {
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

    long long amount_;
    std::string currency_;
};

inline void requireSameCurrency(const Money& lhs, const Money& rhs) {
    if (lhs.currency() != rhs.currency()) {
        throw std::invalid_argument("Currency mismatch in Money operation");
    }
}

inline bool operator==(const Money& lhs, const Money& rhs) {
    return lhs.currency() == rhs.currency() && lhs.amount() == rhs.amount();
}

inline bool operator!=(const Money& lhs, const Money& rhs) {
    return !(lhs == rhs);
}

inline bool operator<(const Money& lhs, const Money& rhs) {
    requireSameCurrency(lhs, rhs);
    return lhs.amount() < rhs.amount();
}

inline bool operator<=(const Money& lhs, const Money& rhs) {
    return !(rhs < lhs);
}

inline bool operator>(const Money& lhs, const Money& rhs) {
    return rhs < lhs;
}

inline bool operator>=(const Money& lhs, const Money& rhs) {
    return !(lhs < rhs);
}

inline Money operator+(const Money& lhs, const Money& rhs) {
    requireSameCurrency(lhs, rhs);
    if (lhs.amount() > std::numeric_limits<long long>::max() - rhs.amount()) {
        throw std::runtime_error("Money addition overflow");
    }
    return Money(lhs.amount() + rhs.amount(), lhs.currency());
}

inline Money operator-(const Money& lhs, const Money& rhs) {
    requireSameCurrency(lhs, rhs);
    if (lhs.amount() < rhs.amount()) {
        throw std::invalid_argument("Money subtraction cannot produce negative amount");
    }
    return Money(lhs.amount() - rhs.amount(), lhs.currency());
}

}  // namespace domain
