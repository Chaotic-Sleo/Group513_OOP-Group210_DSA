#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace domain {

// Invariant: value_ is non-empty, trimmed, uppercase ASCII containing only [A-Z0-9_-] with no internal whitespace.
class Sku {
public:
    explicit Sku(std::string raw) : value_(normalizeAndValidate(std::move(raw))) {}

    const std::string& value() const noexcept {
        return value_;
    }

    bool operator==(const Sku& other) const noexcept {
        return value_ == other.value_;
    }

    bool operator!=(const Sku& other) const noexcept {
        return value_ != other.value_;
    }

    bool operator<(const Sku& other) const noexcept {
        return value_ < other.value_;
    }

private:
    static bool isAsciiWhitespace(char ch) noexcept {
        return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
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
            const bool isUpper = (ch >= 'A' && ch <= 'Z');
            const bool isDigit = (ch >= '0' && ch <= '9');
            const bool isPunct = (ch == '-' || ch == '_');
            if (!isUpper && !isDigit && !isPunct) {
                throw std::invalid_argument("SKU contains invalid characters or internal whitespace");
            }
            normalized.push_back(ch);
        }
        return normalized;
    }

    std::string value_;
};

}  // namespace domain
