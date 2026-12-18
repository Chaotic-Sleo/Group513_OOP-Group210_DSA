#include "domain/Sku.hpp"

#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace domain {

Sku::Sku(std::string raw) : value_(normalizeAndValidate(std::move(raw))) {
    assert(keepsPromise());
}

const std::string& Sku::value() const {
    return value_;
}

bool Sku::keepsPromise() const {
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

bool Sku::isAsciiWhitespace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

bool Sku::isAllowedChar(char ch) {
    const bool isUpper = (ch >= 'A' && ch <= 'Z');
    const bool isDigit = (ch >= '0' && ch <= '9');
    const bool isPunct = (ch == '-' || ch == '_');
    return isUpper || isDigit || isPunct;
}

std::string Sku::normalizeAndValidate(std::string raw) {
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

bool operator==(const Sku& lhs, const Sku& rhs) {
    return lhs.value() == rhs.value();
}

bool operator!=(const Sku& lhs, const Sku& rhs) {
    return !(lhs == rhs);
}

bool operator<(const Sku& lhs, const Sku& rhs) {
    return lhs.value() < rhs.value();
}

}  // namespace domain
