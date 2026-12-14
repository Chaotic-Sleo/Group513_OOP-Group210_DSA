#pragma once

#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace domain {

// Invariant: value_ is non-empty, trimmed, uppercase ASCII containing only [A-Z0-9_-] with no internal whitespace.
class Sku {
public:
    explicit Sku(std::string raw) : value_(normalizeAndValidate(std::move(raw))) {
        assert(keepsPromise());
    }

    const std::string& value() const {
        return value_;
    }

private:
    bool keepsPromise() const {
        if (value_.empty()) {
            return false;
        }
        for (char ch : value_) {
            if (!isAllowedChar(ch)) {
                return false;
            }
        }
        return true;
    }

    static bool isAsciiWhitespace(char ch) {
        return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
    }

    static bool isAllowedChar(char ch) {
        const bool isUpper = (ch >= 'A' && ch <= 'Z');
        const bool isDigit = (ch >= '0' && ch <= '9');
        const bool isPunct = (ch == '-' || ch == '_');
        return isUpper || isDigit || isPunct;
    }

    static std::string normalizeAndValidate(std::string raw) {
        std::size_t start = 0;
        while (start < raw.size() && isAsciiWhitespace(raw[start])) {
            ++start;
        }
        std::size_t end = raw.size();
        while (end > start && isAsciiWhitespace(raw[end - 1])) {
            --end;
        }
        if (start >= end) {
            throw std::invalid_argument("SKU cannot be empty or whitespace-only");
        }

        std::string normalized;
        normalized.reserve(end - start);
        for (std::size_t i = start; i < end; ++i) {
            char ch = raw[i];
            if (ch >= 'a' && ch <= 'z') {
                ch = static_cast<char>(ch - ('a' - 'A'));
            }
            if (!isAllowedChar(ch)) {
                throw std::invalid_argument("SKU contains invalid characters or internal whitespace");
            }
            normalized.push_back(ch);
        }
        return normalized;
    }

    std::string value_;
};

inline bool operator==(const Sku& lhs, const Sku& rhs) {
    return lhs.value() == rhs.value();
}

inline bool operator!=(const Sku& lhs, const Sku& rhs) {
    return !(lhs == rhs);
}

inline bool operator<(const Sku& lhs, const Sku& rhs) {
    return lhs.value() < rhs.value();
}

}  // namespace domain
