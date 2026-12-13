#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

namespace domain {

enum class Currency {
    VND,
    USD
};

inline std::string currencyToString(Currency currency) {
    switch (currency) {
        case Currency::VND:
            return "VND";
        case Currency::USD:
            return "USD";
    }
    throw std::invalid_argument("Unsupported currency");
}

// Invariant: amount_ >= 0 in smallest integer unit; arithmetic and ordering require identical currency.
class Money {
public:
    explicit Money(std::int64_t amount, Currency currency = Currency::VND)
        : amount_(amount), currency_(currency) {
        if (amount_ < 0) {
            throw std::invalid_argument("Money amount cannot be negative");
        }
    }

    std::int64_t amount() const noexcept {
        return amount_;
    }

    Currency currency() const noexcept {
        return currency_;
    }

    bool isZero() const noexcept {
        return amount_ == 0;
    }

    Money add(const Money& other) const {
        requireSameCurrency(other);
        if (amount_ > std::numeric_limits<std::int64_t>::max() - other.amount_) {
            throw std::overflow_error("Money addition overflow");
        }
        return Money(amount_ + other.amount_, currency_);
    }

    Money subtract(const Money& other) const {
        requireSameCurrency(other);
        if (amount_ < other.amount_) {
            throw std::invalid_argument("Money subtraction cannot produce negative amount");
        }
        return Money(amount_ - other.amount_, currency_);
    }

    Money multiply(std::int64_t factor) const {
        if (factor < 0) {
            throw std::invalid_argument("Money multiplication factor cannot be negative");
        }
        if (factor == 0 || amount_ == 0) {
            return Money(0, currency_);
        }
        if (amount_ > std::numeric_limits<std::int64_t>::max() / factor) {
            throw std::overflow_error("Money multiplication overflow");
        }
        return Money(amount_ * factor, currency_);
    }

    std::string format() const {
        return std::to_string(amount_) + " " + currencyToString(currency_);
    }

    bool operator==(const Money& other) const noexcept {
        return currency_ == other.currency_ && amount_ == other.amount_;
    }

    bool operator!=(const Money& other) const noexcept {
        return !(*this == other);
    }

    bool operator<(const Money& other) const {
        requireSameCurrency(other);
        return amount_ < other.amount_;
    }

    bool operator<=(const Money& other) const {
        requireSameCurrency(other);
        return amount_ <= other.amount_;
    }

    bool operator>(const Money& other) const {
        requireSameCurrency(other);
        return amount_ > other.amount_;
    }

    bool operator>=(const Money& other) const {
        requireSameCurrency(other);
        return amount_ >= other.amount_;
    }

private:
    void requireSameCurrency(const Money& other) const {
        if (currency_ != other.currency_) {
            throw std::invalid_argument("Currency mismatch in Money operation");
        }
    }

    std::int64_t amount_;
    Currency currency_;
};

}  // namespace domain
